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

#pragma once

// Данные, которые игровой поток передаёт потоку отрисовки
namespace Shared
{
	inline std::atomic<int>   arrow{ -1 };     // -1 = скрыто, иначе Dir
	inline std::atomic<float> timeLeft{ 0.f }; // 1..0
	inline std::atomic<float> x{ 0.5f };       // позиция на экране 0..1
	inline std::atomic<float> y{ 0.5f };
	inline float              size = 20.f;     // пиксели при высоте 1080
}

namespace Overlay
{
	void Install();
}
