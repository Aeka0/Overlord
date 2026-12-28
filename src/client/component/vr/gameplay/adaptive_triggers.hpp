#pragma once
#include "../controller_input.hpp"

// PS VR2 Sense adaptive triggers through the community PlayStation VR2 Toolkit
// driver. Inactive unless that driver and its API library are present.
namespace vr::gameplay::weapons::adaptive_triggers
{
	// A confirmed shot fired by this physical hand's Trigger (0=left, 1=right).
	void shot(int hand, controller_input::clock::time_point at) noexcept;
}
