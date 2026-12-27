# Launcher VR settings



The desktop launcher exposes **Play / Language / VR Settings / Help / About**.



## Personalization

Personalization appears between Gameplay and Cheats. `vr_meleeWeapon` offers
Default, Ghost Dance, Baton, Karambit, Endgame Blade and Bloodied Blade. Default
uses Ghost Dance and follows Green Beret; named choices override cheat melee
substitution. Save/Launch/Reset use the shared native choice catalog, with
Default at index 0. The Endgame story sequence keeps its own weapon ownership.
See [melee customization](vr-melee-customization.md) for grip, deployment,
damage and asset boundaries.

## Body posture
Basics > Body posture > Equipment positioning exposes `vr_bodyPoseMode`:
`inferred` (default, Body estimation) or `head_locked` (Follow head).
Inference reduces movement of chest equipment and weapon holsters during small
head turns and leans. Follow head moves those anchors immediately with headset
position and horizontal heading, keeping them upright during head pitch/roll.
Rendering and grab/stow volumes share the selected frame. Save, Launch and Reset
use the shared choice configuration path; Reset restores inference. See
[body-mounted equipment](vr-body-equipment.md) for scope and headset checks.

## Handedness

Basics > Handedness exposes `vr_handedness`: `right` (default) or `left`.
It selects the initial hand when the carry inventory starts or resets and when
native script/keyboard selection equips another weapon. Fresh inventory snapshot
initialization and the non-carry fallback use the same preference. Manual pickups,
hand transfers and restored inventory grips keep their actual hands.

This setting does not swap controller bindings, body slots or authored grip roles.
AT4, Stinger and Javelin retain right-hand control and left-hand support: automatic
left-hand equipment is carry-only until the right hand acquires the control grip.
Save/reset and native enum indices use the shared choice configuration path.

## Desktop preview eye

Basics > Stabilization > Desktop preview eye exposes `vr_desktopEye`: `left`
(native index 0) or `right` (native index 1, default). The choice is available
whether desktop stabilization is enabled or disabled. It changes the desktop
mirror source and the recording-frame projection to the selected eye without
changing the headset's stereo views or weapon handedness.

Save and Launch use the shared validated choice configuration path. New profiles,
profiles without this setting and Reset retain the existing right-eye preview.

## World size calibration

Calibration starts with World size, displayed as a percentage (100% by default).
Larger percentages make the world appear larger. The launcher converts this to
the existing `vr_worldScale` using `100 * default_world_scale / percentage`.
The native default and supported range (0.01 to 10000 game units per metre) are
unchanged; native config values remain in game units per metre. Fractional
percentages are supported, and unchanged drafts retain saved native precision.

Changes use the shared validated auto-save and reset path and apply on the next
game launch. This changes the shared head/stereo/controller spatial scale,
including tracked displacement and interaction reach. It does not add a player
height offset. In-game console changes still require `vr_reinit`.

Calibration also exposes Hands and weapon size, from 20% to 100% (original
size). This saves `vr_firstPersonScale` directly: 80% is `0.8`, 20% is `0.2`.
It sizes first-person meshes, grip positions and detachable reload parts together,
with tracked wrists and anatomical reach retained. World size remains independent.
Restart the game to apply it; `vr_reinit` does not change an already selected size.
See [first-person size](vr-first-person-size.md) for the transform/render contract
and remaining headset acceptance.

## Disable risk settings before launch

Clicking **Launch game** runs a fresh check beside the launcher executable.
Missing/invalid supported game EXEs, `amd_ags_x64.dll`, `bink2w64.dll`, and the
OpenXR loader when OpenXR is selected are blocking red items. SSAA must be
explicitly saved as 1 (Off); other or unknown values also block startup. Shader
preloading, sun/spot shadow caching and filling remaining video memory are yellow
warnings, including profiles that do not establish explicit safe values. Warnings
may be accepted for that launch only. There is no persistent warning-suppression option.

Filling remaining video memory reduces the performance of streaming and other
VR-related software; its warning recommends disabling the option.

Each repairable row offers **Fix**. SSAA, shader preloading, shadow caching and
filling remaining video memory are repaired separately with the existing atomic
profile writer. A missing
OpenXR loader is restored from the matching SDK DLL embedded in the launcher.
Original game EXEs/DLLs must be restored from the game installation. OpenVR is
statically linked, and the TLS helper is already embedded; neither requires an
additional sibling DLL. File/config inspection and repairs run on the ordered
file worker. The native host performs a fresh gate before spawning the child,
so a new blocking problem or unacknowledged warning returns to the dialog.

**VR Settings > Debug > Disable all risk settings** immediately saves the native
game configuration without starting the game. It disables SSAA, shader caching
(frontend precaching and level preloading), cached sun shadows and cached spot
shadows, as well as filling remaining video memory. A status message beside the
button reports success or a retryable error.
Other settings, bindings and any unsaved VR draft are preserved.

The action uses the same profile selection and atomic writer as VR settings.
It writes `r_ssaaSamples = 1`, `r_preloadShadersFrontendAllow = 0`,
`r_preloadShaders = 0`, `sm_cacheSunShadow = Disabled`,
`sm_cacheSpotShadows = Disabled` and `r_fill_texture_memory = 0`. Named and
hexadecimal-hash assignments are merged together, including duplicates.
The game reads the saved values on its
next start; this action does not delete cache files or alter a running game.

## VR backend selection

**VR Settings > Basics > VR backend** uses the shared choice catalog: OpenXR
(default/recommended) and OpenVR (manual backup). A valid selection saves
immediately; a failed save restores the prior choice and remains retryable.
The upcoming game reads that saved choice in its child process, before
loading its binary and constructing the runtime. No launcher restart is needed.
The active game keeps one backend until it exits.

The choice is stored in the existing native profile as `vr_runtimeBackend`.
Save/reset, UTF-8 profiles and native enum indices share the normal setting
validation. A launcher start uses its saved choice; direct `-singleplayer` starts
use the saved choice unless `H2V_VR_BACKEND` explicitly overrides it for diagnosis.
Backend changes do not rewrite controller calibration or switch the vendor's
system-wide OpenXR registration.

OpenXR resolves its runtime during initialization: explicit `XR_RUNTIME_JSON`
wins, a positively identified connected Steam Link HMD can choose SteamVR/OpenXR,
and other connections retain the configured runtime. VD may use either VDXR or
SteamVR, so the presence of its Streamer alone does not decide the runtime.
OpenVR always uses SteamVR, including its supported VD and native-headset routes.
No additional runtime dropdown is required. `vr_status` reports the effective
runtime, selection source and evidence; `vr_reinit` repeats the initialization
decision after reconnecting. See [installation and runtime selection](client-installation.md#runtime-selection).

## First-use setup and quick guide



The six-step guide opens automatically only when the working directory contains
the supported, readable game executable and the effective native profile has no
VR assignments. The check shares the loader's executable selection and supported
size, reads only its signature, and does not launch the game. A missing executable,
failed profile read, existing VR configuration (including advanced VR dvars), or
missing bridge metadata never triggers setup. A flat-game profile without VR
settings is eligible. Skipping keeps the applied choices and initializes an untouched first run with the current defaults.



The steps are language; controller preset and turning; visual comfort; weapon
interaction and aim assistance; single-hand and ammunition penalties; author and
GitHub. Device choices reuse the shared calibrated preset catalog. Other devices
use neutral alignment; no device detection or unverified calibration is implied.
All preferences start from the current settings. Language, controller presets
and valid VR changes save immediately and synchronize the full settings editor.
Numeric input uses the shared limits: incomplete or out-of-range text is never
written. Failed toggles and dropdown choices return to the last applied value;
failed numeric edits stay available for correction or retry. Skip retains all
applied choices, discards unfinished numeric text and initializes an untouched
first run with the current defaults. Finish returns to the launcher. Read/write
errors remain retryable without overwriting the last successful configuration.



VR Settings > Basics > Quick guide reopens the same flow with the current draft,
including unrelated unsaved settings. Both editors share numeric limits, preset
data, validation and atomic profile merging. Native configuration inheritance
also works when launcher language preferences have already created the profile
folder. All settings categories and the guide have extra trailing content padding.



Guide behavior and styling live in `src/launcher-ui/src/App.tsx`,
`useSettings.ts`, and `styles.css`. Settings descriptions and help content reuse
the shared locale resources. Both editors use the native defaults, limits and
choice catalogs. Valid numeric guide changes are coalesced while typing; incomplete
text remains editable and is never written.

The Win32 host displays a local React page through WebView2. The production
HTML, JavaScript, CSS and original WOFF fonts are embedded in the client EXE.
The home page shows only the launch action and the editable runtime selector
over the original launcher artwork. Shared top navigation opens settings,
language, help and credits. Settings use
category navigation, independent sidebar/content scroll areas, shared rows and
a Reset control at the bottom of the left sidebar. Valid VR changes save
automatically; numeric typing is coalesced and invalid text is never written.
No page reserves a bottom action bar. The launcher uses a fixed dark theme and an integrated
title bar with native dragging, maximization and edge resizing. Typography retains the
original embedded Latin faces and Windows glyph fallback.

Launching creates a new instance of the same EXE in game mode, preserves
startup arguments and the selected backend, then closes the launcher. The game
process bypasses WebView2 initialization.


## Language



Launcher language defaults to English. English and Simplified Chinese apply
immediately, including navigation, setting descriptions, dropdown options,
validation/status messages, and accessibility labels. Switching languages
preserves the unsaved VR draft and active settings category. Chinese uses system
CJK fonts only for missing glyphs; supported glyphs keep the English decorative
fonts. Chinese headings use a heavier weight.



The native bridge atomically saves only the launcher locale ID in
`players2/h2-mod/launcher.json`, relative to the game directory. This separate
launcher preference does not write the game's language setting or VR dvars.
Missing, malformed, unsupported, or oversized preferences fall back to English.
Read/write errors are shown; a failed save keeps the previously applied language.



The game-language dropdown is a session-only preview with English and Simplified
Chinese choices. It does not save, change native game settings, or download assets.



### Localization source map



- `src/client/resources/launcher/locales/en.json`: English message catalog and fallback.
- `src/client/resources/launcher/locales/zh-CN.json`: Simplified Chinese translations.
- `src/client/resources/launcher/i18n.js`: ES5 translation, interpolation, fallback,
  and safe text/attribute updates.
- `src/client/resources/launcher/app.js`: Launcher interaction and state management.
- `src/client/launcher/localization.hpp`: Supported locale/resource registry and
  bounded preference parsing.
- `src/client/launcher/localization.cpp`: Embedded script composition and preference I/O.



Add a locale catalog, its RCDATA resource, and a registry entry to enable a new
language. Keep semantic keys and interpolation parameters consistent with English.
Use `data-i18n`, `data-i18n-aria-label`, and `data-i18n-title` for static content;
dynamic UI state stores message keys so it can be retranslated. Catalogs are
embedded in the executable; installed launchers need no external translation files.



## VR Settings



Visual comfort includes **Disable blur** (`vr_disableBlur`, off by default).
**Other > Hide all HUD** (`vr_hideHud`, off by default) hides native game HUD and
spatial HUD while preserving menus. See [presentation options](vr-presentation-options.md)
for rendering boundaries.



VR Settings has six categories: **Basics** contains the quick guide, VR backend,
turning (the third section, directly below VR backend) and visual comfort;
**Calibration** contains controller alignment; **Gameplay** contains aiming,
weapon interaction and throwable speed; **Cheats** contains
no recoil, health protection, native notarget and ammunition modes, all off by default;
**Other** contains
hit / kill audio, live stream preview, Hide all HUD and PS VR2 trigger feedback; **Debug** contains optional diagnostic probes. Switching categories keeps
unsaved changes and the scroll position of each category. The left sidebar's Save
button saves all categories; Reset restores the entire draft's defaults.

Other's Trigger feedback group holds PS VR2 adaptive triggers (`vr_adaptiveTriggers`, on by
default) and Adaptive trigger strength (`vr_adaptiveTriggerStrength`: displayed as 0–100%,
default 100%, step 5%). They act only when the PlayStation VR2 Toolkit driver is present;
see [vr-adaptive-triggers.md](vr-adaptive-triggers.md).

Other's Hit / kill audio (`vr_killfeedStyle`) defaults to Modern Warfare (2019).
Disabled, Black Ops Cold War, Modern Warfare Classic, Modern Warfare II (2022),
Modern Warfare III (2023) and MW4 are also available.
MW2019 replaces the hit sound with a kill or headshot-kill sound on lethal damage;
MWII keeps MW2019's hit sound and uses its own kill and headshot-kill recordings.
MWIII has distinct hit, headshot-hit, kill and headshot-kill recordings.
MW4 cycles three shared hit recordings for nonlethal body and head hits, with
separate recordings for kills and headshot kills.
BOCW cycles its hit variants and layers the kill sound, while Classic uses one
sound for all hits. Only the local player's damage to living targets is considered,
and death notifications determine kills. All presets briefly lower combat audio
and music while preserving dialogue. Combat groups retain 40-60% volume (five
percentage points below the previous mix); music retains 60%. The 50 groups fit
in five batches of ten. The GSC feedback script owns recovery: it fades in over
10 ms, holds until 150 ms after the last feedback and fades back over 180 ms.
The selection is saved for the next game
launch; Reset restores MW2019. There is no in-game settings menu for this feature.


Cheats uses the recommendation to complete the campaign once as its heading
description. Its first row is a boolean switch, off by default, that requests a
one-time unlock of all missions and intel rewards. Off does nothing; the launcher
does not offer an action to reverse an existing unlock. The selection belongs to
the current launcher window, is passed only on launch, and is discarded when the
window closes. It is not a persistent VR setting and
does not mark missions completed or intel collected. The game applies the explicit
value after the campaign menu is created, using native profile setup, finish and
save commands, then reads back the profile-backed menu value. The process-owned
request is consumed once even if the menu or Lua VM is recreated. Failures are
logged without interrupting the menu; readback does not prove a successful disk
write, which still needs a restart check. Demigod/God cannot prevent scripted deaths. Infinite reserves locks carried
reserve pools at 500 while retaining normal reload/chambering; Infinite ammo
reuses the existing sustained-shot behavior. See [native cheat integration](vr-official-cheats.md).



Gameplay's Enemy close combat group exposes `vr_enemyMeleeDamageScale`
(0.1–2.0, default 0.5, step 0.1) and `vr_disableDogPounce` (default on).
The multiplier applies to incoming enemy AI melee, including dog bites; 1.0
restores native damage. Disabling dog pounces selects the native ordinary bite
branch before the player knockdown sequence begins. Dogs remain able to attack.
These policies apply only when VR is enabled. See [enemy combat](vr-enemy-combat.md)
for the native boundaries and acceptance checks.



Gameplay > Weapon interaction includes `vr_weaponGripMode` (`hold` by default).
`toggle` keeps an acquired gun or ordinary support grip after Grip is released;
the next press releases it through the existing stow/exchange/drop transaction.
Equipment and mechanical parts retain their hold controls. The shared native
choice catalog supplies both modes, defaults, validation and config persistence.

`vr_supportGripLock` (default on) independently keeps an acquired ordinary
support grip attached regardless of controller distance or palm direction.
Hold mode releases on Grip button-up; toggle mode releases on the next press.
Disabling it restores spatial breakaway. Initial acquisition still requires a
fresh press near the contact, and mechanical/reload grips keep their own rules.

The same group includes `vr_smartAmmoSelection` (default on).
New waist draws prioritize the primary magazine when it is absent or its loaded
ammunition is exhausted. Otherwise they select a grenade for an empty, sufficiently
open M203 or empty GP-25, or a shell for a partially filled underbarrel shotgun tube.
Grip chooses the other supply; disabling the option restores the original
modifier behavior. See [underbarrel interaction](vr-underbarrel-runtime.md).

The former Ammo Drop preview is now the saved `vr_discardAmmoPenalty` toggle
(default off). Enabling it loses all remaining rounds when a discarded magazine
or speedloader expires or hits the world, and when live revolver rounds are
cleared. Releasing a held container at the waist recovers its exact payload;
catching a falling container preserves it. Forced cleanup is exempt. Save,
load, reset and launch use the shared boolean settings contract.



Gameplay's Throwables group exposes the general throw-speed multiplier
(`vr_grenadeThrowSpeedScale`): displayed as 0.1–4.0, default 1, step 0.1.
The shared schema converts launcher units to native velocity gain using a factor
of 2.5, preserving the default throw strength and existing profiles in this range.
Native console/config units are 0.25–10.0, default 2.5, step 0.25. The additional football multiplier
remains an advanced runtime setting and is excluded from the frontend schema;
launcher Save and Reset preserve its existing configuration line.



The embedded IE11 view uses a custom DOM scrollbar with wheel/touch scrolling,
thumb dragging, track clicks and keyboard arrows, Page Up/Down, Home/End. The
sidebar supports Up/Down and Home/End. Invalid input reveals its category before
receiving focus. The scrollbar hides when all content fits.



Dropdowns use a shared custom list with arrow-key navigation, Enter/Space to
confirm, Escape to cancel, and dismissal on outside click, scroll or resize.



**Basics > Controller alignment > Preset** controls the three position offsets
and three angles together. **None** is the only built-in preset and sets all six
to zero in either controller pose mode. New profiles and Restore all defaults
use the same zero values. Zero selects that mode's grip origin without a hidden
wrist offset. Manual nonzero values display **Custom**; selecting Custom preserves
the current draft for editing.


The preset is inferred from the six numeric values on load, save and manual
input, so existing profiles retain their calibration and console edits are
recognized. Numerically identical input such as 0.0 still matches. Only the
six dvars are saved; there is no separate preset identifier or migration. Preset
selection leaves other unsaved settings and advanced wrist-pivot calibration
unchanged. Save or Launch applies the draft through the existing settings path.



**Gameplay > Recoil** raises the tracked muzzle after each confirmed shot using
the weapon's native gun-kick pitch velocity. Signed and descending native ranges
are valid; the expected absolute velocity is converted over a 50 ms impulse
with a posture multiplier: standing 3x, crouched 2x, prone 1x. Each shot samples
actual native movement posture. Cumulative climb is capped at 55 degrees;
the single-hand penalty adds a further 4x impulse when applicable, except while prone.
The muzzle settles back over time while
automatic fire accumulates climb. **Cheats > No recoil** defaults off and disables
muzzle recoil when enabled. Its checkbox inversely maps to the existing
`vr_recoil` dvar (`true` means normal recoil), so saved profiles keep their behavior.
The recoil switch is absent from the first-use guide; **Single-hand penalty**
remains in both the guide and Gameplay and applies 4 times the normal impulse when
the firing gun has no support grip and the player is standing or crouched. Choices are **All weapons / Long weapons /
Off**; the default is **Long weapons**. Long weapons include native rifle,
sniper, machine gun, submachine gun, shotgun, grenade-launcher and rocket-launcher classes.
TMP, Mini Uzi and PP2000 (including variants) are explicitly short weapons and
skip the long-only penalty; All weapons applies the 4x penalty to them while standing or crouched.
Both options save with the other VR settings.
The firing wrist and fingers pitch with the receiver about the tracked wrist
position. An attached support hand follows the foregrip with arm IK; free hands
and the other firing hand keep their own pose. Raw controller input is unchanged.



Weapon-specific recoil tuning is applied after the posture multiplier and before
the single-hand penalty. See the [recoil developer guide](vr-weapon-recoil.md)
for the current weapon table, native names, calculation, integration boundaries,
and regression tests.



| Control | Saved dvar | Default | Range |
| --- | --- | --- | --- |
| Turn style | `vr_turnMode` | `smooth` | `smooth`, `snap` |
| Smooth speed | `vr_turnSpeed` | 90 degrees/second | 15 to 360 |
| Snap angle | `vr_snapAngle` | 30 degrees | 5 to 90 |
| Near-eye sight attraction (Gameplay > Aiming) | `vr_adsComfort` | true | boolean |
| Virtual crosshair (Gameplay > Aiming) | `vr_virtualCrosshair` | false | boolean |
| VR aim assist strength | `vr_aimAssistStrength` | 0 (off) | 0 to 100 |
| No recoil (Cheats; inverted checkbox) | `vr_recoil` | true (checkbox off) | boolean |
| Single-hand penalty | `vr_recoilPenalty` | `long` | `all`, `long`, `off` |
| Invincibility mode | `vr_cheatHealth` | `off` | `off`, `demigod`, `god` |
| Invisibility mode | `vr_cheatNotarget` | `off` | `off`, `on` |
| Infinite ammo mode | `vr_cheatAmmo` | `off` | `off`, `reserve`, `infinite` |
| EXO Punch (Cheats > Fun features) | `vr_exoPunch` | false | boolean |
| Disable lens flares in VR | `vr_disableLensFlare` | false | boolean |
| Movement camera bob | `vr_cameraBob` | true | boolean |
| Live stream preview mode | `vr_recordingMode` | false | boolean |
| Preview exterior dimming | `vr_recordingDim` | 65% | 0–100%, step 1 |
| Detailed view diagnostics | `vr_debugViewProbes` | false | boolean; restart required |
| Automatic diagnostic reports | `vr_debugAutoSnapshots` | false | boolean; restart required |
| CPU performance capture | `vr_debugPerfCapture` | false | boolean; restart required |
| Scene surface diagnostics | `vr_debugSceneModels` | false | boolean; restart required; records only during an explicit capture |
| Menu input recording | `vr_debugMenuInput` | false | boolean; restart required; bounded startup/recovery CSV windows |
| Weapon event recording | `vr_debugWeaponEvents` | false | boolean; restart required; native reload, closed-bolt and equipment observations |
| Vehicle steering recording | `vr_debugVehicle` | false | boolean; restart required; recent snowmobile input history |
| Magazine well geometry | `vr_reloadWellDebug` | false | boolean; restart required |
| Handle slap geometry | `vr_hkSlapDebug` | false | boolean; restart required |
| Bolt and handle geometry | `vr_boltDebug` | false | boolean; restart required |
| Feed cover geometry | `vr_coverPushDebug` | false | boolean; restart required |
| Hand inward | `vr_handOffsetInward` | 0 m | -0.5 to 0.5 m |
| Hand backward | `vr_handOffsetBack` | 0 m | -0.5 to 0.5 m |
| Hand upward | `vr_handOffsetUp` | 0 m | -0.5 to 0.5 m |
| Hand pitch | `vr_handAnglePitch` | 0 degrees | -180 to 180 degrees |
| Hand yaw | `vr_handAngleYaw` | 0 degrees | -180 to 180 degrees |
| Hand roll | `vr_handAngleRoll` | 0 degrees | -180 to 180 degrees |



Live stream preview mode and its exterior dimming are under Other. It marks the desktop
capture angle in both eyes with a white frame, dims the exterior and displays
the localized caption below the frame. It follows the game language independently
of the launcher's language. The caption tells players that the preview can be
disabled from the launcher's VR settings page. The actual
desktop capture stays clean. Save and Launch use the existing saved dvar path;
turning it off removes all three guide elements. Dimming defaults to 65%; 0% keeps
the exterior brightness and 100% hides exterior scenery completely. The left-eye
guide maps the right-eye capture's angular bounds into its own projection, with
normal parallax for nearby objects. Existing console-saved values are loaded,
and Restore defaults turns the draft off and resets dimming to 65%. See
[recording-frame rendering](vr-runtime-rendering.md#recording-frame-in-both-eyes)
for clipping and composition guarantees.



Movement camera bob is under Basics > Visual comfort. It covers armed and
unarmed walking, sprinting, crouch movement and crawling; headset tracking is
independent. See [VR movement camera bob](vr-camera-bob.md) for native contracts
and headset acceptance checks.



Position offsets select one rigid point in the controller's grip frame, shared
by rendering and physical interactions. Inward remains mirrored per hand.
The point follows controller rotation and whole-body physical turning; head
looking and aim-angle calibration do not translate it. Tune the offsets so a
rotation about your physical wrist leaves the virtual wrist stationary. A value
that only makes one neutral pose look correct can still move the wrist during
rotation. Defaults and presets are tuning starting points, not anatomical
measurements. Existing values are retained and may need recalibration after this
change. Shared definitions live in `src/client/component/vr/settings.hpp`.

The separate `vr_wristPivot*` and `vr_standardWristPivot*` controls are retired.
Saved entries are preserved by launcher saves but no longer affect hand poses;
the selected `vr_handOffset*` or `vr_standardHandOffset*` bank now defines the
complete calibrated wrist point and its rotation centre.


In shared mode, the three angle controls under **Calibration > Controller
alignment** rotate both hands and their held weapons about the controller's local axes:
positive pitch tilts up, positive yaw turns left, positive roll tilts the right
side down. Negative pitch lowers the aim; zero on all three restores the runtime
aim orientation. Angle calibration does not change the position correction.
Console commands use the same names, for example
`vr_handAnglePitch -20`, and take effect on the next input frame.
Live changes reset melee motion history for 200 ms so calibration cannot be
mistaken for a strike; the calibrated model remains visible and held.

Under **Calibration > Controller alignment**, **Adjust hands separately** enables
physical left/right pitch/yaw/roll. The first activation copies the shared angles;
later toggles keep each mode's saved values. **Reset this hand** restores only
that hand to zero. **Mirror other hand** copies pitch and reverses yaw/roll once.
The settings follow the controller through hand exchanges, dual weapons and
magazine handling. Position offsets use the existing shared grip-local point.

Legacy uses `vr_handAnglesIndependent` and `vr_leftHandAnglePitch/Yaw/Roll` /
`vr_rightHandAnglePitch/Yaw/Roll`. Standard uses
`vr_standardHandAnglesIndependent` and `vr_standardLeftHandAnglePitch/Yaw/Roll` /
`vr_standardRightHandAnglePitch/Yaw/Roll`. These slash lists denote separate
commands, for example `vr_rightHandAngleYaw 15`; enable the bank with
`vr_handAnglesIndependent 1`. Console edits take effect on the next input frame.
The launcher saves `vr_handAnglesInitialized` / `vr_standardHandAnglesInitialized`
to remember its first-time copy. `vr_input_status` reports the active mode and
effective angles for each physical hand.



Save writes the existing `players2/h2-mod/config.cfg` relative to the game
directory. Before the first profile initialization, the launcher reads the same
default/Battle.net source profile used by the game's existing initialization.
There is no separate launcher settings file or runtime override loop. The game
loads these saved dvars normally; console changes saved by the game can be read
on the next launcher run.

Native output may use either readable dvar names or `0x` hash names. The
launcher resolves both forms for every shared choice, toggle and numeric field;
the last valid assignment wins. Saving removes both forms before writing one
readable assignment, so an old hash alias cannot restore a previous value.



Save re-reads and merges only the shared settings registry, preserves other
configuration and bindings, and uses the existing atomic file writer. Input is
validated at both the HTML and C++ boundaries. Missing settings use the shared
defaults; invalid saved values are ignored. Reads are bounded to 4 MiB and bridge
payloads to 4 KiB. Errors remain visible and do not report a successful save.



Restore defaults changes the draft. Save commits it; Launch also saves a dirty
draft and refuses to launch if validation or persistence fails. Close without
saving discards the draft.



Debug options are read from the same bounded profile parser once, after the
launcher closes and before the game binary is loaded. Direct `-singleplayer`
starts use that same path. The loaded selection is immutable for the process:
console edits and `vr_reinit` cannot install or remove probes mid-frame.
`vr_status` reports the actual selection as `debug_loaded`, independently of
later dvar edits. Missing or malformed values leave probes off.



The Debug page also shows the running executable's build configuration. A
`Debug` build remains unoptimized and retains compiler debugging checks even
with every probe off. Use `RelWithDebInfo` for gameplay/performance comparisons:
it optimizes for speed, uses the release CRT and disables JMC/RTC instrumentation
while retaining PDB symbols. This is build information, not a saved setting;
the launcher cannot change compiler optimization in an already built executable.



Detailed view diagnostics enables frontend call stacks, view/global memory
hashes, initializer byte differences, the view event ring, optional parent-PC
capture and artifact/code snapshots. Automatic reports enables the watchdog's
periodic full-status/live-trace/artifact persistence; its existing terminal
checkpoint policy still applies. Startup, manual status, crash and stall
reports remain available independently. CPU performance capture installs the
four scene-job observation wrappers and creates the bounded recorder's worker;
recording still starts explicitly with `vr_perfStart` and stops with
`vr_perfStop`. If unloaded, `vr_perfStart` explains how to enable it next launch.

Audio output diagnostics (`vr_debugAudioOutput`) records the game's output
device, native start result and session volume/mute state in `vr_status` and
`overlord-audio.txt`. It defaults off and follows the same frozen startup
selection as other Debug probes. With it off, no audio diagnostic hooks, COM
queries or file writes are installed. Changing it requires a game restart.



The renderer's required stereo transaction tracking, hook validation, bootstrap
execution/readback proof and eye-resource isolation are independent of Debug.
GPU timestamp queries remain hard-disabled in the client. See the
[rendering performance review](vr-render-performance-review.md) for findings
and the hardware comparison procedure.



The lens-flare option suppresses draws in the verified native VR flare hook.
Native geometry allocation and bookkeeping remain intact, and non-stereo draws
retain their previous behavior. This does not disable unrelated bloom, lighting
or every possible authored effect. `vr_flare_status` includes `disabled_draws`.



### Virtual crosshair

Gameplay > Aiming > Virtual crosshair enables H2's native hip-fire reticle.
It defaults off. The console command `vr_virtualCrosshair 1` enables it and
`vr_virtualCrosshair 0` disables it. Hide all HUD takes precedence.

Both eyes see the same point along the active muzzle, at the first client
trace contact or 10 metres away in clear space. The line is straight even
for launchers. It does not predict projectile drop, aim assist, pellet
dispersion or whether a shot will clear cover. Changing this option leaves
firing and damage untouched.

H2 supplies the centre, moving sides, colour and opacity. Native hit and
headshot pictures follow that point only when the game emits them. The
reticle disappears during ADS transitions and while the optic is active.
Only the gun driving H2's HUD gets a reticle. An alternate draw requires a
matching underbarrel muzzle. Weapons without a native reticle stay clear.

Headset checks should cover near cover versus open space, rapid swings,
automatic fire, switching weapons, ADS in both directions, underbarrel
mode and real hit feedback. Offline geometry checks do not establish
in-game timing or binocular comfort.

### Aim assist

Aim assist strength maps linearly to the maximum angle from the VR barrel:
`0` disables it, `50` selects within 5 degrees, and `100` selects within 10 degrees
(cone half-angle). The console command `vr_aimAssistStrength <0-100>` takes effect
on the next admitted controller-muzzle shot and is saved through the normal game
config. The launcher edits that same value in **Settings > Gameplay > Aiming**.



Selection uses the native enemy AI set and native shoot-at point, with the
verified zodiac distance ceiling of 1300 game units and a muzzle-to-target cover
trace. It changes the bullet direction; it does not rotate the tracked head or
hand model. Native ammunition, pellet spread, penetration and damage remain in
the existing firing path. Scripted vehicle shots and NPC shots use their own
paths. `vr_fire_status` reports strength, angle, applied/no-target/error counts.
Zero performs no target or visibility queries. See
[controller firing](vr-controller-interaction.md#holding-authority-and-firing).



Validation:



- Generate with `tools/premake5 vs2022 --with-vr-tests`; build and run
  `vr-launcher-settings-tests` for config preservation, round trips, duplicates,
  malformed inputs and numeric boundaries.
- Run `npm --prefix src/launcher-ui test` for numeric drafts, unit conversion,
  localization, help search and message lifetime behavior.
- Run `python tools/verify_launcher.py --client <built-client.exe>` for the
  actual embedded WebView2 bridge and both launcher fonts.
- Real HMD acceptance still requires checking both turning modes, wrist
  alignment and flare visibility in-game with the compiled client.
