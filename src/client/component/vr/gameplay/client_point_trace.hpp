#pragma once
#include "game/game.hpp"
#include "hands/pose_math.hpp"
#include <utils/hook.hpp>

namespace vr::gameplay
{
	// H2 client physics, frontend only. Callers choose the hit mask and
	// how to handle an origin already inside a solid.
	inline constexpr std::uintptr_t client_point_trace_address = 0x1403C70D0;
	inline game::trace_t client_point_trace(const hands::vec& start, const hands::vec& end,
	                                       unsigned short skip, int mask)
	{
		game::trace_t hit{};
		game::Bounds point{};
		unsigned flags{};
		utils::hook::invoke<void>(client_point_trace_address, &hit, start.data(), end.data(),
		                          &point, skip, mask, &flags);
		return hit;
	}
}
