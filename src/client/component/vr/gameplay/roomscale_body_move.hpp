#pragma once

#include <array>
#include <cmath>

namespace vr::gameplay::roomscale_body
{
	using vec3 = std::array<float, 3>;
	using vec2 = std::array<float, 2>;

	// Result of sweeping the player's collision volume from start to end.
	struct sweep
	{
		float fraction{1.f};
		vec3 normal{};
		bool blocked_at_start{};
	};

	constexpr float step_height = 18.f; // Native player step size, game units.
	constexpr float min_walkable_normal = .7f;
	constexpr float max_speed = 160.f; // Units per second; a brisk physical walk.
	constexpr float settle_speed = 20.f; // Residual catch-up while the player is using the stick.
	constexpr float min_distance = .02f;

	// Distance the body may walk this command. It follows the head's own travel
	// and otherwise only settles: quickly while the stick is idle, slowly while
	// the player is walking, so a head position that is unreachable (past a wall
	// or over a ledge) can never hold the body against native locomotion.
	inline float budget(const float head_travel, const bool stick_idle, const float frame_seconds) noexcept
	{
		if (!std::isfinite(head_travel) || head_travel < 0.f || !std::isfinite(frame_seconds) || frame_seconds <= 0.f) return 0.f;
		const auto seconds = frame_seconds < .1f ? frame_seconds : .1f;
		const auto settle = (stick_idle ? max_speed : settle_speed) * seconds;
		const auto wanted = head_travel * 1.5f + settle;
		const auto cap = max_speed * 2.f * seconds;
		return wanted < cap ? wanted : cap;
	}
	inline vec2 limit(vec2 wanted, const float allowed) noexcept
	{
		if (!std::isfinite(wanted[0]) || !std::isfinite(wanted[1]) || !std::isfinite(allowed) || allowed <= 0.f) return {};
		const auto length = std::hypot(wanted[0], wanted[1]);
		if (length < min_distance) return {};
		if (length <= allowed) return wanted;
		return {wanted[0] * allowed / length, wanted[1] * allowed / length};
	}

	// Walk the body horizontally by `wanted` the way native ground movement
	// would: slide along walls, climb steps, follow slopes down, and refuse to
	// leave the ground. The head may lean over cover or a ledge; the body stays.
	// `trace(start, end)` returns a `sweep` of the player's volume.
	template <class Trace>
	bool plan(const vec3& origin, const vec2 wanted, Trace&& trace, vec3& result)
	{
		const auto lerp = [](const vec3& a, const vec3& b, float t) {
			if (t < 0.f) t = 0.f;
			if (t > 1.f) t = 1.f;
			return vec3{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
		};
		const auto travelled = [&](const vec3& position) {
			return std::hypot(position[0] - origin[0], position[1] - origin[1]);
		};
		const auto slide = [&](const vec3& from, const vec2 delta) {
			const vec3 to{from[0] + delta[0], from[1] + delta[1], from[2]};
			const sweep first = trace(from, to);
			if (first.blocked_at_start) return from;
			auto position = lerp(from, to, first.fraction);
			if (first.fraction >= 1.f || first.normal[2] >= min_walkable_normal) return position;
			const auto length = std::hypot(first.normal[0], first.normal[1]);
			if (length < .001f) return position;
			const vec2 normal{first.normal[0] / length, first.normal[1] / length};
			vec2 rest{delta[0] * (1.f - first.fraction), delta[1] * (1.f - first.fraction)};
			const auto into = rest[0] * normal[0] + rest[1] * normal[1];
			if (into >= 0.f) return position;
			rest = {rest[0] - normal[0] * into, rest[1] - normal[1] * into};
			if (std::hypot(rest[0], rest[1]) < min_distance) return position;
			const vec3 along{position[0] + rest[0], position[1] + rest[1], position[2]};
			const sweep second = trace(position, along);
			if (!second.blocked_at_start) position = lerp(position, along, second.fraction);
			return position;
		};

		const auto distance = std::hypot(wanted[0], wanted[1]);
		if (!std::isfinite(distance) || distance < min_distance) return false;
		auto best = slide(origin, wanted);
		if (travelled(best) < distance * .98f)
		{
			const vec3 up{origin[0], origin[1], origin[2] + step_height};
			const sweep rise = trace(origin, up);
			const auto raised = lerp(origin, up, rise.fraction);
			if (!rise.blocked_at_start && raised[2] - origin[2] > 1.f)
			{
				const auto over = slide(raised, wanted);
				const vec3 down{over[0], over[1], origin[2]};
				const sweep drop = trace(over, down);
				const auto landed = lerp(over, down, drop.fraction);
				const bool floor = drop.fraction >= 1.f || drop.normal[2] >= min_walkable_normal;
				if (!drop.blocked_at_start && floor && travelled(landed) > travelled(best) + min_distance) best = landed;
			}
		}
		if (travelled(best) < min_distance) return false;

		const vec3 below{best[0], best[1], best[2] - step_height};
		const sweep ground = trace(best, below);
		if (ground.blocked_at_start || ground.fraction >= 1.f || ground.normal[2] < min_walkable_normal) return false;
		const auto settled = lerp(best, below, ground.fraction);
		// Never commit a position the collision system itself reports as solid.
		if (trace(settled, settled).blocked_at_start) return false;
		result = settled;
		return true;
	}
}
