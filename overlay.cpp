// KCStrikes - directional power attacks for Skyrim
// Copyright (C) 2026 shurer4ZZ
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
// SPDX-License-Identifier: GPL-3.0-or-later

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

		// Палитра интерфейса Skyrim: серебро и тонкая тёмная обводка
		const ImU32 bright = IM_COL32(244, 240, 228, 255);
		const ImU32 dim = IM_COL32(170, 170, 165, 85);
		const ImU32 edge = IM_COL32(10, 10, 10, 210);
		const ImU32 glow = IM_COL32(255, 248, 225, 40);

		// Порядок: верх, низ, лево, право
		const ImVec2 dirs[4] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
		for (int i = 0; i < 4; ++i) {
			const ImVec2 d = dirs[i];
			const auto   at = [&](float along, float side) {
				return ImVec2{ c.x + (d.x * along - d.y * side) * s, c.y + (d.y * along + d.x * side) * s };
			};
			// Наконечник с вырезом, как метки компаса
			const ImVec2 p[4] = { at(2.4f, 0.f), at(1.15f, 0.55f), at(1.45f, 0.f), at(1.15f, -0.55f) };
			if (i == arrow) {
				list->AddPolyline(p, 4, glow, ImDrawFlags_Closed, s * 0.45f);
				list->AddPolyline(p, 4, glow, ImDrawFlags_Closed, s * 0.25f);
			}
			list->AddTriangleFilled(p[0], p[1], p[2], i == arrow ? bright : dim);
			list->AddTriangleFilled(p[0], p[2], p[3], i == arrow ? bright : dim);
			list->AddPolyline(p, 4, edge, ImDrawFlags_Closed, 1.5f);
		}

		// Центр: ромб
		const float  r = s * 0.6f;
		const ImVec2 q[4] = { { c.x, c.y - r }, { c.x + r, c.y }, { c.x, c.y + r }, { c.x - r, c.y } };
		if (arrow == 4) {
			list->AddPolyline(q, 4, glow, ImDrawFlags_Closed, s * 0.45f);
			list->AddPolyline(q, 4, glow, ImDrawFlags_Closed, s * 0.25f);
		}
		list->AddConvexPolyFilled(q, 4, arrow == 4 ? bright : dim);
		list->AddPolyline(q, 4, edge, ImDrawFlags_Closed, 1.5f);

		// Тонкая полоска времени сходится к середине, как шкалы здоровья
		const float w = s * 2.f * Shared::timeLeft, y = c.y + s * 2.85f, h = s * 0.08f;
		list->AddRectFilled({ c.x - w - 1.f, y - h - 1.f }, { c.x + w + 1.f, y + h + 1.f }, edge);
		list->AddRectFilled({ c.x - w, y - h }, { c.x + w, y + h }, bright);
		for (const float x : { c.x - s * 2.15f, c.x + s * 2.15f }) {
			list->AddQuadFilled({ x, y - s * 0.22f }, { x + s * 0.14f, y }, { x, y + s * 0.22f }, { x - s * 0.14f, y }, bright);
		}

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
