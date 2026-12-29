#pragma once

// Данные, которые игровой поток передаёт потоку отрисовки
namespace Shared
{
	inline std::atomic<int>   arrow{ -1 };     // -1 = скрыто, иначе Dir
	inline std::atomic<float> timeLeft{ 0.f }; // 1..0
	inline std::atomic<float> x{ 0.5f };       // позиция на экране 0..1
	inline std::atomic<float> y{ 0.5f };
	inline float              size = 34.f;     // пиксели при высоте 1080
}

namespace Overlay
{
	void Install();
}
