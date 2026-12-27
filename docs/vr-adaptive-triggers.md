# PS VR2 adaptive triggers

Overlord can drive the PS VR2 Sense controllers' adaptive triggers on PC. Sony's
official SteamVR driver does not expose them, and neither OpenXR nor OpenVR has
an interface for them, so this feature requires the community
[PlayStation VR2 Toolkit](https://github.com/BnuuySolutions/PSVR2Toolkit)
driver. Without it nothing is loaded and other headsets are unaffected. The
toolkit is unofficial, unaffiliated with Sony and for non-commercial use.

## Settings

The launcher exposes both under VR Settings > Other > Trigger feedback; they use
the shared validated save and reset path.

| Console variable | Launcher control | Default | Meaning |
| --- | --- | --- | --- |
| `vr_adaptiveTriggers` | PS VR2 adaptive triggers | `1` | Enables the effects. |
| `vr_adaptiveTriggerStrength` | Adaptive trigger strength, 0–100% | `1` | Scales resistance and kick, 0 to 1. Zero disables the effects. |

`vr_adaptive_trigger_status` prints whether the toolkit library was found, whether
its driver is connected, command counts and each hand's current state/effect.

## Behavior

Only the Trigger that currently owns a firing contact receives an effect; the
other trigger stays free for grabbing and menus.

| State | Effect |
| --- | --- |
| Firearm control hand | A weapon-style pull whose travel and resistance depend on weapon class: light for SMGs, firmer for rifles and pistols, heavy and late for snipers, shotguns and launchers. |
| Underbarrel firing grip | The heaviest pull, on the hand holding the module's firing contact. |
| Confirmed shot | A short trigger vibration. Consecutive shots within 250 ms keep it running at the measured rate of fire, so automatic weapons buzz at their own cadence. |
| Empty weapon | A slack trigger after the last shot's kick. |
| Menu, pause, lost focus, no firing grip, scripted or vehicle control | Off. |

The controller firmware has no one-shot kick, so a shot temporarily replaces
the resting pull with vibration. Fire cadence is measured from confirmed shot
events rather than read from unverified native weapon fields.

## Implementation

| File | Responsibility |
| --- | --- |
| `component/vr/adaptive_trigger_effects.hpp` | Portable effect values, binary command layout, per-class pulls, shot cadence and selection |
| `component/vr/gameplay/adaptive_triggers.cpp` | Gameplay state sampling, settings, and the toolkit client |
| `component/vr/gameplay/weapon_feedback.cpp` | Reports confirmed shots alongside existing haptics |

The toolkit records its install directory in `%TEMP%\psvr2tk_capi_path.txt`.
The client loads `psvr2_toolkit_capi.dll` from there the first time an effect is
wanted, claims a client slot and sends one command per changed trigger. The
toolkit call waits for its driver to acknowledge, so all toolkit calls run on a
dedicated worker thread; gameplay only publishes the latest wanted pair. A
missing library or inactive driver is retried every five seconds. The driver
clears a client's effects when the process exits. The command layout is defined
locally from the documented parameters; no toolkit or Sony header is included.

## Verification

`vr-engine-stereo-probe-smoke` covers parameter clamping, the binary layout,
per-class selection, strength scaling, empty and module states, and cadence
tracking. These checks do not establish controller behavior: delivery latency,
effect feel and the per-class values require acceptance on PS VR2 hardware with
the toolkit installed.
