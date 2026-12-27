#include <std_include.hpp>
#include "hip_crosshair.hpp"
#include "ads_alignment.hpp"
#include "client_point_trace.hpp"
#include "native_scripted_control.hpp"
#include "underbarrel_runtime.hpp"
#include "weapon_interaction.hpp"
#include "weapon_render_owner.hpp"
#include "weapon_render_pose.hpp"
#include "../engine_stereo_bridge.hpp"
#include "../native_waypoints.hpp"
#include "../settings.hpp"
#include "component/console.hpp"
#include "game/dvars.hpp"
#include "loader/component_loader.hpp"
#include <utils/hook_validation.hpp>

namespace vr::gameplay::hip_crosshair
{
	namespace
	{
		game::dvar_t* option{};
		struct draw_info
		{
			unsigned weapon{};
			bool alternate{};
			float x{}, y{};
		};
		thread_local draw_info* observing{};

		// Only the ordinary weapon branch calls this site. The optional
		// centre was already drawn at 36C9B4 with the same virtual offsets.
		void sides(int client, unsigned weapon, bool alternate, float* color,
		           float x, float y, float alpha, float scale)
		{
			if (observing && !client) *observing = {weapon, alternate, x, y};
			utils::hook::invoke<void>(0x14036CF70, client, weapon, alternate, color, x, y, alpha, scale);
		}

		bool locate(const draw_info& draw, native_waypoints::group& group)
		{
			if (!draw.weapon || !weapons::firing_enabled() ||
			    !scripted_control::predicted_firing_allowed()) return false;
			const auto held = weapons::current_hold();
			const auto input = controller_input::latest_interaction();
			const auto pose = weapons::current_muzzle();
			if (held.weapon != draw.weapon || !input.focused || input.orientation_settling || pose.optic.active ||
			    !weapons::ads_alignment::tracked_hold(input, held) ||
			    !weapons::ready(pose, held, input.reference_generation, controller_input::clock::now()))
				return false;

			auto origin = pose.position;
			auto forward = pose.axis[0];
			if (draw.alternate)
			{
				hands::anchor module{};
				if (!weapons::underbarrel::presented_muzzle(held, pose.reference_generation,
				        pose.input_sequence, module)) return false;
				origin = module.position;
				forward = hands::rotate(module.rotation, {1, 0, 0});
			}
			group.crosshair = {held.id(), held.rear_revision, pose.reference_generation};
			auto& marker = group.marker;
			const auto* screen = game::ScrPlace_GetView();
			if (!screen) return false;
			// Both pictures use alignment 2. Remove H2's screen-space sway
			// once and retain the native spread around the physical bore.
			marker.viewport = {screen->realViewportSize[0], screen->realViewportSize[1]};
			marker.anchor = {.5f * marker.viewport[0] + draw.x * screen->scaleVirtualToReal[0],
			                 .5f * marker.viewport[1] + draw.y * screen->scaleVirtualToReal[1]};
			if (!utils::native_memory::read_bytes(marker.tangent.data(),
			        reinterpret_cast<const void*>(0x141BC2510), sizeof(marker.tangent))) return false;
			return target(origin, forward, pose.units_per_meter,
			              [](const vec3& from, const vec3& to) { return client_point_trace(from, to, 0, 0x280e831); },
			              marker.world);
		}

		void draw(int client)
		{
			const auto stock = [client] { utils::hook::invoke<void>(0x14036C690, client); };
			// Same predicted weapon position fraction read by H2 at 36C6CD.
			// Hide during both ADS blends, even for sights retaining a centre.
			if (client || !option || !option->current.enabled || !engine_stereo_bridge::is_active() ||
			    *reinterpret_cast<const float*>(0x141BB3FFC) != 0.f)
				return stock();

			auto before = native_waypoints::commands();
			draw_info info{};
			{
				auto* previous = std::exchange(observing, &info);
				const auto restore = gsl::finally([previous] { observing = previous; });
				stock();
			}
			const auto after = native_waypoints::commands();
			if (!before.base || before.base != after.base || after.used <= before.used ||
			    after.used - before.used > 8192) return;
			native_waypoints::group group{};
			if (!locate(info, group)) return;

			// Keep the same world anchor for every picture. A wide spread at
			// high resolution can exceed one atlas tile even for small sides.
			while (after.used - before.used >= 4)
			{
				const auto* command = reinterpret_cast<const void*>(before.base + before.used);
				const auto size = native_hud_quad::field<std::uint16_t>(command, 0);
				if (size < 4 || size > after.used - before.used) break;
				const native_waypoints::cursor next{before.base, before.used + size};
				if (native_hud_quad::is_command(command, size))
					native_waypoints::record(group, before, next);
				before = next;
			}
		}

		template<std::size_t N>
		bool matches(std::uintptr_t address, const std::uint8_t (&bytes)[N])
		{
			std::array<std::uint8_t, N> mask{};
			mask.fill(0xff);
			return bool(utils::hook_validation::verify_masked_bytes(
			    reinterpret_cast<void*>(address), {bytes, mask.data(), N}));
		}
	}

	bool visible(const binding& source, const engine_stereo_view::slot_pair& views) noexcept
	{
		const auto held = weapons::current_hold();
		weapon_render_pose::snapshot scene{};
		return held.can_fire() && held.id() == source.owner && held.rear_revision == source.rear_revision &&
		       weapon_render_pose::for_scene(views, scene, source.owner) &&
		       weapons::same_render_carrier(held, scene.muzzle.owner) &&
		       scene.muzzle.reference_generation == source.reference && !scene.muzzle.optic.active;
	}

	class component final : public component_interface
	{
		void post_unpack() override
		{
			const auto& setting = settings::virtual_crosshair;
			option = dvars::register_bool(setting.name, setting.default_value, game::DVAR_FLAG_SAVED,
			                              "Place the native hip-fire crosshair along the VR muzzle ray");
			constexpr std::uint8_t owner_call[]{0xe8,0x97,0x4a,0,0};
			constexpr std::uint8_t ads[]{0xf3,0x44,0x0f,0x10,0x05,0x26,0x79,0x84,0x01};
			constexpr std::uint8_t center_call[]{0xe8,0xd7,0x03,0,0};
			constexpr std::uint8_t sides_call[]{0xe8,0x8a,0x05,0,0};
			constexpr std::uint8_t trace[]{0x48,0x83,0xec,0x68,0x48,0x8b,0x84,0x24,0xa0,0,0,0};
			if (!matches(0x140367BF4, owner_call) || !matches(0x14036C6CD, ads) ||
			    !matches(0x14036C9B4, center_call) || !matches(0x14036C9E1, sides_call) ||
			    !matches(client_point_trace_address, trace))
			{
				console::error("[VR crosshair] native hip-fire signatures rejected\n");
				return;
			}
			utils::hook::call(0x14036C9E1, sides);
			utils::hook::call(0x140367BF4, draw);
		}
	};
}
REGISTER_COMPONENT(vr::gameplay::hip_crosshair::component)
