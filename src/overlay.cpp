#include "shared.h"

#include <d3d11.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>

namespace
{
	bool            ready = false;
	IDXGISwapChain* swapChain = nullptr;

	bool Init()
	{
		const auto renderer = RE::BSGraphics::Renderer::GetSingleton();
		if (!renderer) return false;
		auto&      rt = renderer->GetRuntimeData();
		const auto device = reinterpret_cast<ID3D11Device*>(rt.forwarder);
		const auto context = reinterpret_cast<ID3D11DeviceContext*>(rt.context);
		swapChain = reinterpret_cast<IDXGISwapChain*>(rt.renderWindows[0].swapChain);
		if (!device || !context || !swapChain) return false;

		ImGui::CreateContext();
		ImGui::GetIO().IniFilename = nullptr;
		return ImGui_ImplDX11_Init(device, context);
	}

	void Draw()
	{
		const int  arrow = Shared::arrow;
		const auto ui = RE::UI::GetSingleton();
		if (arrow < 0 || !ui || ui->GameIsPaused()) return;
		if (!ready && !(ready = Init())) return;

		DXGI_SWAP_CHAIN_DESC desc{};
		if (FAILED(swapChain->GetDesc(&desc))) return;
		auto& io = ImGui::GetIO();
		io.DisplaySize = { static_cast<float>(desc.BufferDesc.Width), static_cast<float>(desc.BufferDesc.Height) };
		io.DeltaTime = 1.f / 60.f;

		ImGui_ImplDX11_NewFrame();
		ImGui::NewFrame();

		auto*        list = ImGui::GetBackgroundDrawList();
		const float  s = Shared::size * io.DisplaySize.y / 1080.f;
		const ImVec2 c{ Shared::x * io.DisplaySize.x, Shared::y * io.DisplaySize.y };
		const ImU32  on = IM_COL32(255, 196, 40, 255);
		const ImU32  off = IM_COL32(200, 200, 200, 90);
		const ImU32  edge = IM_COL32(0, 0, 0, 200);

		// Порядок: верх, низ, лево, право
		const ImVec2 dirs[4] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
		for (int i = 0; i < 4; ++i) {
			const ImVec2 d = dirs[i], n{ -d.y, d.x };
			const ImVec2 tip{ c.x + d.x * s * 2.4f, c.y + d.y * s * 2.4f };
			const ImVec2 base{ c.x + d.x * s * 1.3f, c.y + d.y * s * 1.3f };
			const ImVec2 a{ base.x + n.x * s * 0.7f, base.y + n.y * s * 0.7f };
			const ImVec2 b{ base.x - n.x * s * 0.7f, base.y - n.y * s * 0.7f };
			list->AddTriangleFilled(tip, a, b, i == arrow ? on : off);
			list->AddTriangle(tip, a, b, edge, 2.f);
		}
		list->AddCircleFilled(c, s * 0.55f, arrow == 4 ? on : off);
		list->AddCircle(c, s * 0.55f, edge, 0, 2.f);

		// Полоска оставшегося времени
		const float w = s * 2.f, top = c.y + s * 2.8f;
		list->AddRectFilled({ c.x - w, top }, { c.x - w + 2.f * w * Shared::timeLeft, top + s * 0.18f }, on);

		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	}

	struct PresentHook
	{
		static void thunk(std::uint32_t a_arg)
		{
			func(a_arg);
			Draw();
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
}

void Overlay::Install()
{
	REL::Relocation<std::uintptr_t> site{ RELOCATION_ID(75461, 77246), 0x9 };
	if (*reinterpret_cast<std::uint8_t*>(site.address()) != 0xE8) {
		logger::error("Хук отрисовки не установлен: неожиданный код по адресу");
		return;
	}
	PresentHook::func = SKSE::GetTrampoline().write_call<5>(site.address(), PresentHook::thunk);
}
