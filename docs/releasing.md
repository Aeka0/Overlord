# Release preparation

A source publication, a client overlay and a complete playable distribution are
different artifacts. CI builds a Windows x64 client overlay; it does not publish
releases or deploy to a server.

## Source publication

- Start from a clean main checkout with recursively initialized submodules.
- Preserve the GPL, third-party notices, dependency pins and asset provenance.
- Resolve the outstanding origin/permission items in
  [source-provenance.md](source-provenance.md) before public redistribution.
- Exclude local research, old Git metadata, captures, credentials and generated
  files. Review the actual tracked file list rather than relying.gitignore.
- Review repository permissions, Actions settings and private vulnerability
  reporting when creating the public GitHub repository.
- Dependency update PRs are not configured automatically. Review dependency
  changes intentionally.

## Build and package

Build RelWithDebInfo for normal gameplay and Debug for diagnosis. See
[development.md](development.md). Before packaging, run
`tests/vr/client_feature_parity_tests.py` against the selected build's EXE/PDB
pair, including when selecting Release. Missing feature entry points or
read-only mutable storage must block the candidate. Release uses ordinary
optimization with WPO disabled across build inputs. Build
`vr-aggregate-publication-tests` in Release before packaging; the packager runs
its publication/readback/reset check and audits the client EXE/PDB automatically.
After building and auditing,
create an overlay with:

~~~bat
python tools\package_client.py --configuration RelWithDebInfo
~~~

The archive under `output/packages/<version-name>/` includes the executable, application manifest,
input bindings, artwork, loose project scripts, the Khronos OpenXR loader and
license notices. It excludes PDBs, user settings, logs, original game files and
raw ZoneTool assets. Retain matching PDBs privately; they can contain local source paths.

The compiled `h2_vr_sounds.ff` bundles twenty-two hit/kill recordings and five
fist-impact recordings, alongside the existing feedback and ducking scripts.
The feedback set includes two MWII (2022) kill recordings and four MWIII (2023)
hit/kill recordings; MWII reuses MW2019's hit recording.
MW4 uses the same five prepared PCM recordings as MWAnyGame/PBZ. They come from
the COD26 Steam Season 1.5 `ingame_mp` bank (`hit_marker_3d` variants 1–3,
`mp_kill_alert` and `mp_headshot_alert`). Encode the prepared WAVs as verified
1024-sample-block FLACs under `loaded_sound/killfeed/` and use the corresponding
MWIII single-recording alias definitions as templates for the five `kf_mw4_*`
aliases in `data/zone_source/h2_vr_sounds.csv`.
Editable aliases and normalized FLAC inputs live in the Git-ignored
`.local/Sounds/h2_vr_sounds/`; original supplied punch files stay under
`.local/Sounds/`. Only the compiled sound zone and its manifest are tracked.
Ordinary client builds do not need the private sources or ZoneTool. After
changing audio, rebuild and read back the combined zone with:

~~~bat
python tools/build_sound_zone.py --h2-root "<MW2CR directory>" --zone-tool "<H2 ZoneTool executable>"
~~~

The asset build uses an isolated workspace directory with Windows junctions
(symbolic links on other hosts), and checks every compiled recording. H2 requires FLAC inputs with
constant 1024-sample blocks; re-encode new inputs losslessly before compiling.


The overlay requires a legally owned game and the base H2-Mod data required by
the installation. The client build does not compile data/zone_source/ and
data/zonetool/ into fastfiles. Do not advertise an overlay as a complete
first-install package until the required data has been assembled with
redistribution rights and tested on a clean game installation.

For a local candidate from an uncommitted working tree, use
`--staging-directory release`; the candidate goes into `release/<version-name>/`
(currently `release/Beta 8/`). Add `--base-data <installed-cdata-directory>` to
include the explicitly selected base H2-Mod fastfiles. The packager admits only
zone names present in `data/zone_source`, checks the official-language resource
set, and uses the current repository's scripts and sound patches. It does not
copy the original game, profiles, captures or caches. `release-info.json` records
the configuration, version, resource list and whether base data was included.
Local staging includes the selected build's PDB for private deployment and crash
analysis. The ordinary archive mode omits PDBs and still requires a clean,
committed candidate.
Local staging marks `acceptance_status=candidate`, `runtime_acceptance=pending`
and `delivery_ready=false`. Packaging and deployment for testing do not promote
that status to an accepted delivery.

## Runtime acceptance and delivery gate

Follow [Release validation](release-validation.md) before declaring a candidate
deliverable. The exact staged Release executable must start in a fresh process,
load a campaign level into playable gameplay, and pass the affected runtime
path. Reproduce a repaired loading failure with the same level and startup path.
Record desktop and HMD results separately for the supported scope.

Build, static-audit, launcher and archive success are prerequisite evidence.
Runtime acceptance must still be recorded against the actual staged artifact.
Known unresolved crashes, failed loading or missing game output block delivery.
Keep incomplete candidates available for local retesting without calling them
an accepted release.

VR builds do not use the inherited upstream updater or SSH deployment workflow.
Legacy MOTD, featured panels and Wordle are temporarily disabled at both native
startup and Lua registration. Static project and contributor links remain active.
The old implementation is retained for later restoration, but needs a VR-owned
feed and fixes to cache validation/cancellation before its opt-in is restored.
Install updates manually from this project's Releases page. The OpenXR loader is built by the client dependency target from the pinned SDK
using tools/build_openxr_loader.py; the batch entry point delegates to that same helper.

## Tag and publish

Set the display name, four-part Windows file version and prerelease flag in
`version.json`, complete the delivery gate, then tag the validated source used
for published binaries.
Premake generates the EXE and runtime version from that file; the launcher uses
the same value for every language. Git metadata remains diagnostic provenance,
with an explicit `unknown` value in snapshots without history. The displayed
product version is independent of commit counts and tags.

Record the supported game build, runtime, tested headset/controllers and tested
missions. State outstanding compatibility and HMD checks. Upload only reviewed
artifacts and make the corresponding source and dependency pins available.
GitHub Actions success is not headset acceptance.
