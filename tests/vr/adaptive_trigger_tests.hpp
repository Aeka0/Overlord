#pragma once
#include "component/vr/adaptive_trigger_effects.hpp"
#include "test_support.hpp"

inline void expect_adaptive_trigger_effects()
{
	using vr::tests::require;
	using namespace vr::adaptive_triggers;
	using namespace std::chrono_literals;

	require(weapon(0, 20, 99) == effect{mode::weapon, {2, 8, 8}} && weapon(7, 3, 4) == effect{mode::weapon, {7, 8, 4}},
		"weapon effect parameters stay inside the firmware's accepted ranges");
	require(weapon(3, 5, 0) == off() && feedback(4, 0) == off() && vibration(2, 0, 30) == off() && vibration(2, 4, 0) == off(),
		"zero strength is reported as an explicit off effect");
	require(vibration(12, 20, 900) == effect{mode::vibration, {9, 8, 255}} && slope(9, 0, 0, 20) == effect{mode::slope, {8, 9, 1, 8}} &&
		feedback(-3, 3.4f) == effect{mode::feedback, {0, 3}},"other effect parameters are clamped");

	const auto wire = to_wire(weapon(3, 5, 6));
	require(wire.mode == 2 && wire.data[0] == 3 && wire.data[1] == 5 && wire.data[2] == 6 && wire.data[3] == 0 &&
		wire.padding == std::array<std::uint8_t, 4>{},"weapon command matches the controller's binary layout");
	const auto buzz = to_wire(vibration(2, 5, 12));
	require(buzz.mode == 3 && buzz.data[0] == 2 && buzz.data[1] == 5 && buzz.data[2] == 12,"vibration command matches the controller's binary layout");
	require(to_wire(off()).mode == 0 && to_wire(off()).data == std::array<std::uint8_t, 48>{},"off command carries no parameters");

	const hand_state pistol{true, int(weapon_class::pistol)}, rifle{true, int(weapon_class::rifle)},
		sniper{true, int(weapon_class::sniper)}, unknown{true, 42};
	require(select({}, 0, 1) == off() && select({false, int(weapon_class::rifle)}, 30, 1) == off(),"a hand without a firing grip keeps a free trigger");
	require(select(pistol, 0, 1) == effect{mode::weapon, {3, 5, 5}} && select(sniper, 0, 1) == effect{mode::weapon, {4, 6, 7}},
		"each weapon class has its own resting pull");
	require(select(unknown, 0, 1) == select(rifle, 0, 1),"an unknown firearm class falls back to the rifle pull");
	require(select(rifle, 0, 0) == off() && select(rifle, 0, -1) == off() && select(rifle, 12, 0) == off(),"zero strength disables every effect");
	require(select(sniper, 0, .5f).parameters[2] < select(sniper, 0, 1).parameters[2] && select(pistol, 0, .01f).parameters[2] == 1,
		"the strength setting scales resistance without silently removing it");
	hand_state empty = rifle;empty.empty = true;
	require(select(empty, 0, 1) == off() && select(empty, 12, 1).kind == mode::vibration,"an empty weapon goes slack after its last shot's kick");
	hand_state module{true, -1, false, true};
	require(select(module, 0, 1) == effect{mode::weapon, {2, 7, 8}},"an underbarrel firing grip has the heaviest pull");
	require(select(rifle, 12, 1) == effect{mode::vibration, {2, 5, 12}},"a confirmed shot replaces the pull with a kick at the fire rate");

	shot_tracker shots;const clock::time_point start{10s};
	require(shots.frequency(start) == 0,"no shot means no kick");
	shots.shot(start);
	require(shots.frequency(start + 50ms) == 35 && shots.frequency(start + 91ms) == 0 && shots.frequency(start - 1ms) == 0,
		"a single shot produces one short kick");
	shots.shot(start + 100ms);
	require(std::abs(shots.frequency(start + 120ms) - 10) < .01f && shots.frequency(start + 249ms) > 0 && shots.frequency(start + 251ms) == 0,
		"automatic fire vibrates at its measured cadence until the next shot is overdue");
	shots.shot(start + 100ms);shots.shot(start + 60ms);
	require(std::abs(shots.frequency(start + 120ms) - 10) < .01f,"duplicate and older shot events do not change the cadence");
	shots.shot(start + 110ms);
	require(shots.frequency(start + 111ms) == 40,"very fast fire is limited to a frequency the motor can render");
	shots.shot(start + 1000ms);
	require(shots.frequency(start + 1050ms) == 35 && shots.frequency(start + 1100ms) == 0,"a slow follow-up shot is a single kick again");
	shots.reset();
	require(shots.frequency(start + 1050ms) == 0,"releasing the weapon forgets its cadence");
}
