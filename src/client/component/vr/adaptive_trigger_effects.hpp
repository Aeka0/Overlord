#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

// Portable PS VR2 Sense adaptive-trigger policy. No runtime, engine or toolkit
// calls: the client in gameplay/adaptive_triggers.cpp owns delivery.
namespace vr::adaptive_triggers
{
	using clock = std::chrono::steady_clock;

	// Values of the controller firmware's trigger-effect modes.
	enum class mode : std::uint8_t
	{
		off = 0,
		feedback = 1, // Constant push-back from a position onward.
		weapon = 2, // Resistance between two positions, then release.
		vibration = 3, // Motor arm vibrates from a position onward.
		slope = 5, // Resistance ramps between two positions.
	};

	// Trigger travel is divided into positions 0..9; strengths are 0..8.
	struct effect
	{
		mode kind{mode::off};
		std::array<std::uint8_t, 4> parameters{};
		bool operator==(const effect&) const = default;
	};

	inline std::uint8_t level(const float value, const int low, const int high) noexcept
	{
		if (!std::isfinite(value)) return static_cast<std::uint8_t>(low);
		return static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(value)), low, high));
	}
	inline effect off() noexcept { return {}; }
	inline effect feedback(const int position, const float strength) noexcept
	{
		const auto force = level(strength, 0, 8);
		if (!force) return {};
		return {mode::feedback, {level(float(position), 0, 9), force}};
	}
	inline effect weapon(const int start, const int end, const float strength) noexcept
	{
		const auto force = level(strength, 0, 8);
		if (!force) return {};
		const auto first = level(float(start), 2, 7);
		return {mode::weapon, {first, level(float(end), first + 1, 8), force}};
	}
	inline effect vibration(const int position, const float amplitude, const float hertz) noexcept
	{
		const auto size = level(amplitude, 0, 8);
		const auto rate = level(hertz, 0, 255);
		if (!size || !rate) return {};
		return {mode::vibration, {level(float(position), 0, 9), size, rate}};
	}
	inline effect slope(const int start, const int end, const float start_strength, const float end_strength) noexcept
	{
		const auto first = level(float(start), 0, 8);
		return {mode::slope, {first, level(float(end), first + 1, 9), level(start_strength, 1, 8), level(end_strength, 1, 8)}};
	}

	// Binary layout of the controller command: 32-bit mode, four padding bytes
	// and a 48-byte parameter block whose leading bytes are mode-specific.
	struct wire_command
	{
		std::int32_t mode{};
		std::array<std::uint8_t, 4> padding{};
		std::array<std::uint8_t, 48> data{};
	};
	static_assert(sizeof(wire_command) == 56);
	inline wire_command to_wire(const effect& value) noexcept
	{
		wire_command out{};
		out.mode = static_cast<std::int32_t>(value.kind);
		if (value.kind != mode::off) std::copy(value.parameters.begin(), value.parameters.end(), out.data.begin());
		return out;
	}

	// H2 runtime weapon classes, as verified in gameplay/weapon_recoil.hpp.
	enum class weapon_class : int
	{
		rifle = 0,
		sniper = 1,
		machine_gun = 2,
		smg = 3,
		shotgun = 4,
		pistol = 5,
		grenade_launcher = 6,
		rocket_launcher = 7,
	};

	struct hand_state
	{
		bool fires{}; // This hand's Trigger currently owns a firing contact.
		int weapon_class{-1};
		bool empty{}; // Nothing to fire: a slack trigger, like a dead action.
		bool module{}; // Underbarrel launcher/shotgun firing grip.
		bool operator==(const hand_state&) const = default;
	};

	struct pull
	{
		int start{}, end{};
		float strength{}, kick{}; // Resistance and per-shot vibration, 0..8.
	};
	inline pull pull_for(const hand_state& state) noexcept
	{
		if (state.module) return {2, 7, 8, 8};
		switch (static_cast<weapon_class>(state.weapon_class))
		{
		case weapon_class::pistol: return {3, 5, 5, 5};
		case weapon_class::smg: return {2, 4, 3, 4};
		case weapon_class::rifle: return {2, 4, 4, 5};
		case weapon_class::machine_gun: return {2, 5, 6, 7};
		case weapon_class::sniper: return {4, 6, 7, 8};
		case weapon_class::shotgun: return {3, 6, 7, 8};
		case weapon_class::grenade_launcher:
		case weapon_class::rocket_launcher: return {2, 7, 8, 8};
		default: return {2, 4, 4, 5}; // Unknown firearms get the rifle pull.
		}
	}

	// Observed fire cadence. The firmware has no one-shot kick, so a confirmed
	// shot briefly replaces the resting pull with vibration; consecutive shots
	// keep it running at the weapon's own measured rate of fire.
	class shot_tracker
	{
		clock::time_point last_{};
		std::chrono::milliseconds interval_{};
		bool seen_{};

	public:
		static constexpr std::chrono::milliseconds single_kick{90}, sustained_limit{250};
		void reset() noexcept { *this = {}; }
		void shot(const clock::time_point at) noexcept
		{
			if (seen_ && at <= last_) return; // Duplicate or older event.
			const auto gap = seen_ ? std::chrono::duration_cast<std::chrono::milliseconds>(at - last_) : std::chrono::milliseconds{};
			interval_ = seen_ && gap <= sustained_limit ? gap : std::chrono::milliseconds{};
			last_ = at;
			seen_ = true;
		}
		// Vibration frequency in hertz while a kick is due, otherwise zero.
		float frequency(const clock::time_point now) const noexcept
		{
			if (!seen_ || now < last_) return 0.f;
			const auto age = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_);
			if (interval_.count() > 0)
			{
				// Bridge to the next expected shot so automatic fire feels continuous.
				if (age > std::min(interval_ * 3 / 2, sustained_limit)) return 0.f;
				return std::clamp(1000.f / float(interval_.count()), 5.f, 40.f);
			}
			return age <= single_kick ? 35.f : 0.f;
		}
	};

	// `scale` is the user's strength setting, 0..1; zero disables every effect.
	inline effect select(const hand_state& state, const float kick_hertz, const float scale) noexcept
	{
		if (!state.fires || !std::isfinite(scale) || scale <= 0.f) return off();
		const auto shape = pull_for(state);
		const auto gain = std::min(scale, 1.f);
		if (kick_hertz > 0.f)
		{
			// At least a perceptible buzz whenever the resting pull is audible.
			const auto kicked = vibration(shape.start, std::max(1.f, shape.kick * gain), kick_hertz);
			if (kicked.kind != mode::off) return kicked;
		}
		// The last round still kicks; afterwards the dead trigger goes slack.
		if (state.empty) return off();
		return weapon(shape.start, shape.end, std::max(1.f, shape.strength * gain));
	}
}
