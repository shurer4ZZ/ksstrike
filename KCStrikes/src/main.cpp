#include "TrueDirectionalMovementAPI.h"
#include "shared.h"

namespace
{
	enum Dir { kNone = -1, kUp, kDown, kLeft, kRight, kCenter };
	enum class Phase { kWatch, kWindow, kCooldown };

	struct Config
	{
		float window = 3.f, cooldown = 10.f, bonus = 10.f, penalty = 0.2f;
		bool  log = true;
	} cfg;

	TDM_API::IVTDM1* tdm = nullptr;

	Phase            phase = Phase::kWatch;
	float            now = 0.f, phaseEnd = 0.f;
	RE::ActorHandle  target;
	bool             targetWasAttacking = false;
	int              wanted = kNone;
	float            releasedAt = -1.f;  // когда игрок отпустил силовую атаку
	float            swingMult = 0.f;    // множитель текущего замаха (для двух клинков)
	RE::ActorHandle  swingVictim;
	std::mt19937     rng{ std::random_device{}() };

	float ReadFloat(const char* a_key, float a_def)
	{
		char buf[32]{};
		GetPrivateProfileStringA("General", a_key, "", buf, sizeof(buf), ".\\Data\\SKSE\\Plugins\\KCStrikes.ini");
		char*       end = nullptr;
		const float v = std::strtof(buf, &end);
		return end != buf ? v : a_def;
	}

	void LoadConfig()
	{
		cfg.window = ReadFloat("fWindowSeconds", cfg.window);
		cfg.cooldown = ReadFloat("fCooldownSeconds", cfg.cooldown);
		cfg.bonus = ReadFloat("fCorrectMult", cfg.bonus);
		cfg.penalty = ReadFloat("fWrongMult", cfg.penalty);
		cfg.log = ReadFloat("bLog", 1.f) != 0.f;
		Shared::size = ReadFloat("fArrowSize", Shared::size);
	}

	// Ближняя атака: замах, удар, доводка. Лук и удар щитом не считаются.
	bool IsMeleeAttacking(RE::Actor* a_actor)
	{
		const auto s = a_actor->AsActorState()->GetAttackState();
		return s >= RE::ATTACK_STATE_ENUM::kDraw && s <= RE::ATTACK_STATE_ENUM::kFollowThrough;
	}

	// Направление по имени события атаки, например attackPowerStartForwardLeftHand
	int DirectionOf(const RE::BGSAttackData* a_data)
	{
		if (!a_data) {
			return kNone;
		}
		std::string e = a_data->event.c_str();
		for (auto& c : e) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		// "Left/RightHand" обозначает руку, а не направление
		for (const auto* hand : { "lefthand", "righthand" }) {
			for (auto p = e.find(hand); p != std::string::npos; p = e.find(hand)) {
				e.erase(p, std::strlen(hand));
			}
		}
		const auto has = [&](const char* s) { return e.find(s) != std::string::npos; };
		if (has("sprint")) return kNone;
		if (has("inplace")) return kCenter;
		if (has("forward")) return kUp;
		if (has("back")) return kDown;
		if (has("left")) return kLeft;
		if (has("right")) return kRight;
		return kCenter;
	}

	void Hide() { Shared::arrow = -1; }

	void Reset()
	{
		phase = Phase::kWatch;
		target = {};
		swingVictim = {};
		targetWasAttacking = false;
		releasedAt = -1.f;
		swingMult = 0.f;
		Hide();
	}

	void StartCooldown()
	{
		phase = Phase::kCooldown;
		phaseEnd = now + cfg.cooldown;
		Hide();
	}

	bool Project(RE::Actor* a_actor)
	{
		const auto root = a_actor->Get3D();
		if (!root) {
			return false;
		}
		static REL::Relocation<float(*)[4][4]>      worldToCam{ RELOCATION_ID(519579, 406126) };
		static REL::Relocation<RE::NiRect<float>*> port{ RELOCATION_ID(519618, 406160) };

		float x = 0.f, y = 0.f, z = 0.f;
		RE::NiCamera::WorldPtToScreenPt3(*worldToCam.get(), *port.get(), root->worldBound.center, x, y, z, 1e-5f);
		if (z <= 0.f) {
			return false;
		}
		Shared::x = x;
		Shared::y = 1.f - y;
		return true;
	}

	void Tick(RE::PlayerCharacter* a_player, float a_delta)
	{
		now += a_delta;

		// Ловим момент самого удара игрока
		const auto state = a_player->AsActorState()->GetAttackState();
		if (state == RE::ATTACK_STATE_ENUM::kNone) {
			releasedAt = -1.f;
			swingMult = 0.f;
		} else if (releasedAt < 0.f && (state == RE::ATTACK_STATE_ENUM::kSwing || state == RE::ATTACK_STATE_ENUM::kHit)) {
			const auto process = a_player->GetActorRuntimeData().currentProcess;
			const auto data = process && process->high ? process->high->attackData.get() : nullptr;
			if (data && data->data.flags.any(RE::AttackData::AttackFlag::kPowerAttack)) {
				releasedAt = now;
			}
		}

		if (!tdm || !tdm->GetTargetLockState()) {
			if (phase == Phase::kWindow) {
				StartCooldown();
			}
			targetWasAttacking = false;
		}
		if (phase == Phase::kCooldown && now >= phaseEnd) {
			phase = Phase::kWatch;
		}
		if (!tdm || !tdm->GetTargetLockState()) {
			return;
		}

		const auto handle = tdm->GetCurrentTarget();
		const auto actor = handle.get();
		if (handle != target) {
			if (phase == Phase::kWindow) {
				StartCooldown();
			}
			target = handle;
			targetWasAttacking = false;
		}
		if (!actor || actor->IsDead()) {
			if (phase == Phase::kWindow) {
				StartCooldown();
			}
			return;
		}

		const bool attacking = IsMeleeAttacking(actor.get());

		if (phase == Phase::kWatch && targetWasAttacking && !attacking) {
			phase = Phase::kWindow;
			phaseEnd = now + cfg.window;
			wanted = std::uniform_int_distribution<int>(kUp, kCenter)(rng);
			if (cfg.log) logger::info("Окно открыто, направление {}", wanted);
		}
		targetWasAttacking = attacking;

		if (phase != Phase::kWindow) {
			return;
		}
		if (now > phaseEnd) {
			Hide();
			// Удар отпущен вовремя, но ещё не долетел: ждём его
			if (!(releasedAt >= 0.f && releasedAt <= phaseEnd)) {
				StartCooldown();
			}
			return;
		}
		Shared::timeLeft = (phaseEnd - now) / cfg.window;
		Shared::arrow = Project(actor.get()) ? wanted : -1;
	}

	float MultiplierFor(RE::Actor* a_victim, const RE::HitData& a_hit)
	{
		using Flag = RE::HitData::Flag;
		const auto aggressor = a_hit.aggressor.get();
		if (!a_victim || !aggressor || !aggressor->IsPlayerRef()) return 1.f;
		if (!a_hit.flags.any(Flag::kPowerAttack) || a_hit.flags.any(Flag::kBash)) return 1.f;
		if (a_hit.weapon && (a_hit.weapon->IsBow() || a_hit.weapon->IsCrossbow() || a_hit.weapon->IsStaff())) return 1.f;

		const auto victim = a_victim->GetHandle();
		if (swingMult > 0.f && victim == swingVictim) {
			return swingMult;  // второй клинок того же замаха
		}
		if (phase != Phase::kWindow || victim != target) return 1.f;

		const float released = releasedAt >= 0.f ? releasedAt : now;
		if (released > phaseEnd) return 1.f;

		const auto* data = a_hit.attackData.get();
		const int   dir = DirectionOf(data);
		if (cfg.log) logger::info("Силовая: {} -> {}, нужно {}", data ? data->event.c_str() : "?", dir, wanted);
		if (dir == kNone) return 1.f;

		swingMult = dir == wanted ? cfg.bonus : cfg.penalty;
		swingVictim = victim;
		StartCooldown();
		return swingMult;
	}

	struct HitHook
	{
		static void thunk(RE::Actor* a_victim, RE::HitData& a_hit)
		{
			const float mult = MultiplierFor(a_victim, a_hit);
			if (mult != 1.f) {
				a_hit.totalDamage *= mult;
				if (cfg.log) logger::info("Урон x{} = {}", mult, a_hit.totalDamage);
			}
			func(a_victim, a_hit);
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> site{ RELOCATION_ID(37673, 38627), REL::Relocate(0x3C0, 0x4A8) };
			if (*reinterpret_cast<std::uint8_t*>(site.address()) != 0xE8) {
				logger::error("Хук урона не установлен: неожиданный код по адресу");
				return;
			}
			func = SKSE::GetTrampoline().write_call<5>(site.address(), thunk);
		}
	};

	struct UpdateHook
	{
		static void thunk(RE::PlayerCharacter* a_player, float a_delta)
		{
			func(a_player, a_delta);
			Tick(a_player, a_delta);
		}
		static inline REL::Relocation<decltype(thunk)> func;

		static void Install()
		{
			REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_PlayerCharacter[0] };
			func = vtbl.write_vfunc(0xAD, thunk);
		}
	};

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostPostLoad:
			tdm = static_cast<TDM_API::IVTDM1*>(TDM_API::RequestPluginAPI(TDM_API::InterfaceVersion::V1));
			if (!tdm) logger::error("True Directional Movement не найден");
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			LoadConfig();
			HitHook::Install();
			UpdateHook::Install();
			Overlay::Install();
			logger::info("KCStrikes готов");
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			Reset();
			break;
		}
	}
}

SKSEPluginInfo(
	.Version = { 0, 1, 0, 0 },
	.Name = "KCStrikes",
	.Author = "KCStrikes",
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary
);

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, SKSE::InitInfo{ .trampoline = true, .trampolineSize = 64 });
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
