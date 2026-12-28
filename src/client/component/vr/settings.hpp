#pragma once
#include "debug_options.hpp"
#include "controller_pose_pipeline.hpp"
#include <array>
#include <algorithm>
#include <cmath>

namespace vr::settings
{
	struct number_setting
	{
		const char* name;
		float default_value, min, max, step;
		float display_scale{1.f}; // Native units per launcher unit.
		// Reciprocal display uses 100 * display_scale / native value;
		// step is then expressed in displayed percentage points.
		bool display_reciprocal{};
	};

	inline constexpr const char* turn_mode = "vr_turnMode";
	inline constexpr number_setting scripted_head_gain{"vr_scriptedHeadScale", .1f, 0.f, .25f, .01f};
	inline constexpr const char* disable_lens_flare = "vr_disableLensFlare";
	inline constexpr const char* camera_bob = "vr_cameraBob";
	inline constexpr const char* recoil = "vr_recoil";
	inline constexpr const char* recoil_penalty = "vr_recoilPenalty";
	struct choice_setting
	{
		const char* name;
		std::array<const char*, 8> values; // Seven choices plus native enum terminator.
		int default_index{};
		std::array<const char*, 8> label_keys{}; // Launcher localization keys, paired with values.
	};
	inline constexpr choice_setting killfeed_style{
		.name = "vr_killfeedStyle",
		.values = {"off", "bocw", "mw_classic", "mw2019", "mw2022", "mw2023", "mw4"},
		.default_index = 3,
		.label_keys = {"choice.disabled", "choice.bocw", "choice.mwClassic", "choice.mw2019",
			"choice.mw2022", "choice.mw2023", "choice.mw4"}};
	inline constexpr choice_setting cheat_health{
	    .name = "vr_cheatHealth",
	    .values = {"off", "demigod", "god"},
	    .label_keys = {"choice.disabled", "choice.demigod", "choice.god"}};
	inline constexpr choice_setting cheat_notarget{.name = "vr_cheatNotarget",
	                                               .values = {"off", "on"},
	                                               .label_keys = {"choice.disabled", "choice.enabled"}};
	inline constexpr choice_setting cheat_ammo{
	    .name = "vr_cheatAmmo",
	    .values = {"off", "reserve", "infinite"},
	    .label_keys = {"choice.disabled", "choice.infiniteReserve", "choice.infiniteAmmo"}};
	inline constexpr choice_setting runtime_backend{
		.name = "vr_runtimeBackend",
		.values = {"openxr", "openvr"},
		.label_keys = {"choice.openxr", "choice.openvr"}};
	inline constexpr choice_setting controller_pose_mode{
		.name = "vr_controllerPoseMode",
		.values = {"standard", "legacy"},
		.default_index = 1,
		.label_keys = {"choice.standardControllerPose", "choice.legacyControllerPose"}};
	inline constexpr choice_setting weapon_grip_mode{.name = "vr_weaponGripMode",
	                                                 .values = {"hold", "toggle"},
	                                                 .label_keys = {"choice.hold", "choice.toggle"}};
	inline constexpr choice_setting melee_weapon{
		.name = "vr_meleeWeapon",
		.values = {"default", "ghost", "baton", "karambit", "ending", "bloody"},
		.label_keys = {"choice.meleeDefault", "choice.meleeGhost", "choice.meleeBaton",
			"choice.meleeKarambit", "choice.meleeEnding", "choice.meleeBloody"}};
	inline constexpr choice_setting handedness{.name = "vr_handedness",
	                                          .values = {"right", "left"},
	                                          .label_keys = {"choice.rightHand", "choice.leftHand"}};
	inline constexpr choice_setting desktop_eye{.name = "vr_desktopEye",
	                                           .values = {"left", "right"},
	                                           .default_index = 1,
	                                           .label_keys = {"choice.leftEye", "choice.rightEye"}};
	inline constexpr choice_setting body_pose_mode{.name = "vr_bodyPoseMode",
	                                              .values = {"inferred", "head_locked"},
	                                              .label_keys = {"choice.inferredBody", "choice.headLockedBody"}};
	inline constexpr choice_setting tracer_style{
		.name = "vr_tracerStyle",
		.values = {"native", "blaze", "cerulean", "royal", "anime", "independence_1776", "rainbow"},
		.label_keys = {"choice.tracerNative", "choice.tracerBlaze", "choice.tracerCerulean", "choice.tracerRoyal",
			"choice.tracerAnime", "choice.tracer1776", "choice.tracerRainbow"}};
	inline constexpr std::array choices{
	    runtime_backend,
	    handedness,
	    desktop_eye,
	    body_pose_mode,
	    controller_pose_mode,
	    weapon_grip_mode,
	    melee_weapon,
	    tracer_style,
	    killfeed_style,
	    choice_setting{
	        .name = turn_mode, .values = {"smooth", "snap"}, .label_keys = {"choice.smooth", "choice.snap"}},
	    choice_setting{.name = recoil_penalty,
	                   .values = {"all", "long", "off"},
	                   .default_index = 1,
	                   .label_keys = {"choice.allWeapons", "choice.longWeapons", "choice.off"}},
	    cheat_health,
	    cheat_notarget,
	    cheat_ammo};
	static_assert(
	    []
	    {
		    for (const auto& field : choices)
		    {
			    if (field.default_index < 0 || field.default_index >= int(field.values.size()) ||
			        !field.values[field.default_index])
				    return false;
			    bool terminated = false;
			    for (std::size_t i = 0; i < field.values.size(); ++i)
			    {
				    if (!field.values[i])
				    {
					    terminated = true;
					    continue;
				    }
				    if (terminated || !field.label_keys[i] || !*field.label_keys[i])
					    return false;
			    }
			    if (!terminated)
				    return false;
		    }
		    return true;
	    }(),
	    "Every choice must be null-terminated with a valid default and launcher label");
	inline constexpr std::array stabilization_toggles{
	    "vr_desktopStabilization", "vr_headStabilization", "vr_handStabilization"};
	inline constexpr std::array stabilization_strengths{
	    number_setting{"vr_desktopStabilizationStrength", 50, 0, 100, 1},
	    number_setting{"vr_headStabilizationStrength", 30, 0, 100, 1},
	    number_setting{"vr_handStabilizationStrength", 40, 0, 100, 1}};
	struct boolean_setting
	{
		const char* name;
		bool default_value;
		// Native quality limits use 0 for Off and 1..max for enabled quality.
		// The launcher exposes a Bool and retains an existing nonzero quality.
		int max_enabled_value{1};
	};
	inline constexpr boolean_setting recording_mode{"vr_recordingMode", false};
	inline constexpr number_setting recording_dim{"vr_recordingDim", 65.f, 0.f, 100.f, 1.f};
	inline constexpr boolean_setting quick_reload{"vr_quickReload", true};
	inline constexpr boolean_setting support_grip_lock{"vr_supportGripLock", true};
	inline constexpr boolean_setting chambering_guide{"vr_chamberingGuide", false};
	inline constexpr boolean_setting physical_ladders{"vr_physicalLadders", true};
	inline constexpr boolean_setting smart_ammo_selection{"vr_smartAmmoSelection", true};
	inline constexpr boolean_setting discard_ammo_penalty{"vr_discardAmmoPenalty", false};
	inline constexpr boolean_setting hide_hud{"vr_hideHud", false};
	inline constexpr boolean_setting disable_blur{"vr_disableBlur", false};
	inline constexpr boolean_setting depth_of_field{"r_dof_limit", false, 3};
	inline constexpr boolean_setting motion_blur{"r_mbLimit", false, 3};
	inline constexpr boolean_setting subtitles{"vr_subtitles", true};
	inline constexpr boolean_setting disable_dog_pounce{"vr_disableDogPounce", true};
	inline constexpr boolean_setting ads_comfort{"vr_adsComfort", true};
	inline constexpr boolean_setting virtual_crosshair{"vr_virtualCrosshair", false};
	inline constexpr boolean_setting ads_sprint{"vr_adsSprint", true};
	inline constexpr boolean_setting exo_punch{"vr_exoPunch", false};
	inline constexpr boolean_setting hei_round{"vr_heiRound", false};
	inline constexpr boolean_setting hidden_area_mesh{"vr_hiddenAreaMesh", true};
	// Standard and Legacy retain independent calibration choices. The initialized
	// flags let the launcher seed from shared angles once, then retain custom hands.
	inline constexpr std::array hand_angles_independent{
	    boolean_setting{"vr_standardHandAnglesIndependent", false},
	    boolean_setting{"vr_handAnglesIndependent", false}};
	inline constexpr std::array hand_angles_initialized{
	    boolean_setting{"vr_standardHandAnglesInitialized", false},
	    boolean_setting{"vr_handAnglesInitialized", false}};
	inline constexpr auto toggles = []
	{
		constexpr std::array gameplay{recording_mode,
		                              support_grip_lock,
		                              quick_reload,
		                              chambering_guide,
		                              physical_ladders,
		                              smart_ammo_selection,
		                              discard_ammo_penalty,
		                              hide_hud,
		                              disable_blur,
		                              depth_of_field,
		                              motion_blur,
		                              subtitles,
		                              disable_dog_pounce,
		                              ads_comfort,
		                              ads_sprint,
		                              virtual_crosshair,
		                              exo_punch,
		                              hei_round,
		                              hand_angles_independent[0], hand_angles_independent[1],
		                              hand_angles_initialized[0], hand_angles_initialized[1],
		                              boolean_setting{disable_lens_flare, false},
		                              boolean_setting{camera_bob, true},
		                              boolean_setting{recoil, true},
		                              boolean_setting{stabilization_toggles[0], false},
		                              boolean_setting{stabilization_toggles[1], false},
		                              boolean_setting{stabilization_toggles[2], false},
		                              hidden_area_mesh};
		std::array<boolean_setting, gameplay.size() + debug_options::names.size()> result{};
		std::copy(gameplay.begin(), gameplay.end(), result.begin());
		for (std::size_t i{}; i < debug_options::names.size(); ++i)
			result[gameplay.size() + i] = {debug_options::names[i], false};
		return result;
	}();
	inline constexpr number_setting turn_speed{"vr_turnSpeed", 90.f, 15.f, 360.f, 5.f};
	inline constexpr float default_world_scale = 39.3700787f;
	inline constexpr number_setting world_scale{
		"vr_worldScale", default_world_scale, .01f, 10000.f, 1.f, default_world_scale, true};
	inline constexpr number_setting first_person_scale{
		"vr_firstPersonScale", 1.f, .2f, 1.f, .01f, .01f};
	inline constexpr number_setting render_scale{
		"vr_renderScale", 1.f, .5f, 1.2f, .05f, .01f};
	inline constexpr number_setting sharpening{
		"vr_sharpening", 0.f, 0.f, 1.f, .05f, .01f};
	inline constexpr number_setting snap_angle{"vr_snapAngle", 30.f, 5.f, 90.f, 5.f};
	inline constexpr number_setting aim_assist_strength{"vr_aimAssistStrength", 0.f, 0.f, 100.f, 1.f};
	inline constexpr number_setting enemy_melee_damage{"vr_enemyMeleeDamageScale", .5f, .1f, 2.f, .1f};
	inline constexpr number_setting grenade_throw_speed{
	    "vr_grenadeThrowSpeedScale", 2.5f, .25f, 10.f, .25f, 2.5f};
	// Advanced runtime tuning only; launcher saves/reset preserve this value.
	inline constexpr number_setting football_throw_speed{"vr_footballThrowSpeedScale", 1.5f, 1.f, 3.f, .1f};
	inline constexpr float max_aim_assist_degrees = 10.f;
	inline float aim_assist_degrees(float strength) noexcept
	{
		return std::isfinite(strength)
		           ? std::clamp(strength, aim_assist_strength.min, aim_assist_strength.max) *
		                 (max_aim_assist_degrees / aim_assist_strength.max)
		           : 0.f;
	}
	inline constexpr float max_hand_offset = .5f;
	// One grip-local point determines both wrist placement and its rotation
	// centre. Position and angle calibration remain independent. Retain the
	// existing Legacy defaults for previously accepted controller setups.
	inline constexpr number_setting hand_inward{
	    "vr_handOffsetInward", 0.f, -max_hand_offset, max_hand_offset, .01f};
	inline constexpr number_setting hand_back{
	    "vr_handOffsetBack", 0.f, -max_hand_offset, max_hand_offset, .01f};
	inline constexpr number_setting hand_up{"vr_handOffsetUp", 0.f, -max_hand_offset, max_hand_offset, .01f};
	inline constexpr number_setting hand_pitch{"vr_handAnglePitch", 0.f, -180.f, 180.f, 1.f};
	inline constexpr number_setting hand_yaw{"vr_handAngleYaw", 0.f, -180.f, 180.f, 1.f};
	inline constexpr number_setting hand_roll{"vr_handAngleRoll", 0.f, -180.f, 180.f, 1.f};
	inline constexpr std::array hand_angles{hand_pitch, hand_yaw, hand_roll};
	inline constexpr std::array hand_alignment{
	    hand_inward, hand_back, hand_up, hand_pitch, hand_yaw, hand_roll};
	struct alignment_preset
	{
		const char* id;
		const char* label;
		std::array<float, hand_alignment.size()> values;
	};
	inline constexpr std::array alignment_presets{
	    alignment_preset{"none", "None", {0, 0, 0, 0, 0, 0}}};
	// Application calibration in OpenXR grip coordinates, independent of the
	// retained legacy settings. Both banks default to no position or angle
	// adjustment in their own frame; zero does not add a hidden wrist baseline.
	// See docs/vr-runtime-rendering.md for provenance and removal boundaries.
	inline constexpr std::array standard_hand_alignment{
		number_setting{"vr_standardHandOffsetInward", 0.f, -max_hand_offset, max_hand_offset, .01f},
		number_setting{"vr_standardHandOffsetBack", 0.f, -max_hand_offset, max_hand_offset, .01f},
		number_setting{"vr_standardHandOffsetUp", 0.f, -max_hand_offset, max_hand_offset, .01f},
		number_setting{"vr_standardHandAnglePitch", 0.f, -180.f, 180.f, 1.f},
		number_setting{"vr_standardHandAngleYaw", 0.f, -180.f, 180.f, 1.f},
		number_setting{"vr_standardHandAngleRoll", 0.f, -180.f, 180.f, 1.f}};
	inline constexpr std::array independent_hand_angles{
	    std::array{number_setting{"vr_leftHandAnglePitch", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_leftHandAngleYaw", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_leftHandAngleRoll", 0.f, -180.f, 180.f, 1.f}},
	    std::array{number_setting{"vr_rightHandAnglePitch", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_rightHandAngleYaw", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_rightHandAngleRoll", 0.f, -180.f, 180.f, 1.f}}};
	inline constexpr std::array standard_independent_hand_angles{
	    std::array{number_setting{"vr_standardLeftHandAnglePitch", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_standardLeftHandAngleYaw", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_standardLeftHandAngleRoll", 0.f, -180.f, 180.f, 1.f}},
	    std::array{number_setting{"vr_standardRightHandAnglePitch", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_standardRightHandAngleYaw", 0.f, -180.f, 180.f, 1.f},
	               number_setting{"vr_standardRightHandAngleRoll", 0.f, -180.f, 180.f, 1.f}}};
	inline const auto& active_hand_alignment() noexcept
	{
		return controller_pose_pipeline::selected() == controller_pose_pipeline::mode::standard
			? standard_hand_alignment : hand_alignment;
	}
	inline constexpr std::array numbers{turn_speed, world_scale, first_person_scale,
										standard_hand_alignment[0], standard_hand_alignment[1],
										standard_hand_alignment[2], standard_hand_alignment[3],
										standard_hand_alignment[4], standard_hand_alignment[5],
	                                    snap_angle,
	                                    aim_assist_strength,
	                                    enemy_melee_damage,
	                                    grenade_throw_speed,
	                                    recording_dim,
	                                    hand_inward,
	                                    hand_back,
	                                    hand_up,
	                                    hand_pitch,
	                                    hand_yaw,
	                                    hand_roll,
	                                    independent_hand_angles[0][0], independent_hand_angles[0][1], independent_hand_angles[0][2],
	                                    independent_hand_angles[1][0], independent_hand_angles[1][1], independent_hand_angles[1][2],
	                                    standard_independent_hand_angles[0][0], standard_independent_hand_angles[0][1], standard_independent_hand_angles[0][2],
	                                    standard_independent_hand_angles[1][0], standard_independent_hand_angles[1][1], standard_independent_hand_angles[1][2],
	                                    stabilization_strengths[0],
	                                    stabilization_strengths[1],
	                                    stabilization_strengths[2],
	                                    render_scale,
	                                    sharpening};
}
