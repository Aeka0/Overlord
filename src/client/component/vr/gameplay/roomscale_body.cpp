#include <std_include.hpp>
#include "roomscale_body.hpp"
#include "roomscale_body_move.hpp"
#include "../head_pose_bridge.hpp"
#include "game/dvars.hpp"
#include "game/game.hpp"
#include "loader/component_loader.hpp"

namespace vr::gameplay::roomscale_body
{
	namespace
	{
		game::dvar_t* enabled{};
		std::atomic_uint64_t requests{}, moved_count{}, blocked{}, airborne{};
		std::atomic<float> last_remaining{}, last_budget{};
	}

	void after_move(game::pmove_t* const pm, game::pml_t* const pml, const bool on_ground, const bool nested_air) noexcept
	{
		if (!enabled || !enabled->current.enabled || !pm || !pml || !pm->ps) return;
		// Path-node generation reuses PM_WalkMove with a temporary state.
		if (pm->ps == reinterpret_cast<const game::playerState_s*>(
			&game::g_entities[game::LOCAL_PLAYER_ENTITY_NUM].client)) return;

		const auto time = pm->cmd.serverTime;
		vec2 remaining{};
		float head_travel{};
		if (!head_pose_bridge::roomscale_body_request(time, remaining, head_travel)) return;
		++requests;

		vec2 moved{};
		auto* const ps = pm->ps;
		// A walk move that jumped, or any upward motion, belongs to the engine:
		// touching the origin there would cancel the start of the jump.
		const bool grounded = on_ground && !nested_air && !(ps->velocity[2] > 0.f) &&
			!(ps->pm_flags & (game::PMF_MANTLE | game::PMF_LADDER));
		const bool stick_idle = pm->cmd.forwardmove == 0 && pm->cmd.rightmove == 0;
		const auto allowed = budget(head_travel, stick_idle, pml->frametime);
		const auto wanted = limit(remaining, allowed);
		last_remaining = std::hypot(remaining[0], remaining[1]);
		last_budget = allowed;
		if (!grounded) ++airborne;
		else if (wanted[0] != 0.f || wanted[1] != 0.f)
		{
			const auto trace = [pm](const vec3& start, const vec3& end) {
				game::trace_t native{};
				game::PM_playerTrace(pm, &native, start.data(), end.data(), &pm->bounds, 0, pm->tracemask);
				return sweep{native.fraction, {native.normal[0], native.normal[1], native.normal[2]},
					native.startsolid || native.allsolid};
			};
			const vec3 origin{ps->origin[0], ps->origin[1], ps->origin[2]};
			vec3 result{};
			if (plan(origin, wanted, trace, result) &&
				std::isfinite(result[0]) && std::isfinite(result[1]) && std::isfinite(result[2]))
			{
				moved = {result[0] - origin[0], result[1] - origin[1]};
				ps->origin[0] = result[0];
				ps->origin[1] = result[1];
				ps->origin[2] = result[2];
				++moved_count;
			}
			else ++blocked;
		}
		// Always commit, including zero: prediction replays and airborne frames
		// must leave the camera compensation consistent with the native origin.
		head_pose_bridge::roomscale_body_commit(time, moved);
	}

	std::string status()
	{
		return std::format("  roomscale_body: enabled={} requests={} moved={} blocked={} airborne={} last_remaining_units={:.3f} last_budget_units={:.3f}\n",
			enabled && enabled->current.enabled, requests.load(), moved_count.load(), blocked.load(), airborne.load(),
			last_remaining.load(), last_budget.load());
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			enabled = dvars::register_bool("vr_roomscaleBody", true, game::DVAR_FLAG_SAVED,
				"Walk the collision body under the headset during ordinary gameplay");
		}
	};
}

REGISTER_COMPONENT(vr::gameplay::roomscale_body::component)
