#pragma once
#include <string>

namespace game
{
	struct pmove_t;
	struct pml_t;
}

namespace vr::gameplay::roomscale_body
{
	// Called after native PM_WalkMove / PM_AirMove for predicted and
	// authoritative player movement alike. `nested_air` reports that this walk
	// move ran PM_AirMove itself (the command that starts a jump).
	void after_move(game::pmove_t* pm, game::pml_t* pml, bool on_ground, bool nested_air = false) noexcept;
	std::string status();
}
