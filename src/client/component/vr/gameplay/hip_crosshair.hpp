#pragma once
#include "../directional_ui.hpp"
#include "weapon_identity.hpp"

namespace vr::engine_stereo_view { struct slot_pair; }

namespace vr::gameplay::hip_crosshair
{
	using directional_ui::vec3;
	using directional_ui::waypoint;
	struct binding
	{
		weapons::weapon_identity owner{};
		std::uint64_t rear_revision{}, reference{};
	};
	bool visible(const binding& source, const engine_stereo_view::slot_pair& views) noexcept;

	template<class Trace>
	bool target(const vec3& origin, const vec3& forward, float units, Trace&& trace, vec3& out)
	{
		const float length = std::sqrt(spatial_panel::dot(forward, forward));
		if (!(units > 0 && length > 0) || !std::isfinite(length)) return false;
		vec3 end{};
		for (unsigned i = 0; i < 3; ++i)
		{
			end[i] = origin[i] + forward[i] * (10.f * units / length);
			if (!std::isfinite(end[i])) return false;
		}
		const auto hit = trace(origin, end);
		const float fraction = hit.startsolid || hit.allsolid ? 0.f : hit.fraction;
		if (!(fraction >= 0 && fraction <= 1)) return false;
		for (unsigned i = 0; i < 3; ++i)
			out[i] = origin[i] + (end[i] - origin[i]) * fraction;
		return true;
	}

	inline int feedback_slot(std::string_view material) noexcept
	{
		if (material == "h2_damage_feedback" || material == "damage_feedback") return 0;
		return material == "h2_damage_feedback_headshot" ? 1 : -1;
	}

	// The visible X occupies the upper square of H2's 1:2 feedback images.
	// Crop the transparent lower half before allocating a marker tile.
	inline void align_feedback(waypoint& marker, directional_ui::rectangle& bounds) noexcept
	{
		bounds.bottom = .5f * (bounds.y + bounds.bottom);
		marker.anchor = {.5f * (bounds.x + bounds.right), .5f * (bounds.y + bounds.bottom)};
	}
}
