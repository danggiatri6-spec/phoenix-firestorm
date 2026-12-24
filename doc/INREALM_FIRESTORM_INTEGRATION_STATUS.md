# InRealm on Firestorm 7.2.5 — integration status

Target repository: `danggiatri6-spec/phoenix-firestorm`
Target branch: `Firestorm_7.2.5`
Upstream baseline audited: `4ac201fdc56127de27de34567286885f4e75d194`

## Completed in this branch

- Added the recovered InRealm module family under `hybridworld/inrealm_mode/` (8 headers and 7 implementation files).
- Registered the seven InRealm implementation files in the existing Firestorm `viewer_SOURCE_FILES` list in `indra/newview/CMakeLists.txt`.
- Preserved Firestorm's existing CMake source list; the change is additive at the Firestorm-maintainer insertion marker.
- Removed the duplicate `handleChatCommand(const std::string&, int32_t)` declaration from the copied bridge header.
- Kept the TinyGLTF integration aligned with Firestorm: the scene builder includes `tinygltf/tiny_gltf.h` and does not define a second `TINYGLTF_IMPLEMENTATION`.

## Registered translation units

- `inrealm_asset_loader.cpp`
- `inrealm_mode_controller.cpp`
- `inrealm_parcel_filter.cpp`
- `inrealm_scene_builder.cpp`
- `inrealm_sl_host_bridge.cpp`
- `inrealm_terrain_renderer.cpp`
- `inrealm_water_renderer.cpp`

## Explicitly not claimed

This is source placement and CMake source registration only. No Firestorm Windows/MSVC, macOS, or Linux build was run in this environment. No runtime initialization, render-pipeline hooks, avatar/object visibility interception, menu/hotkey wiring, or audio coordination has been enabled. Those remain separate stages and must be validated against compiler diagnostics and viewer regression tests before enabling InRealm behavior.

The next safe step is to compile this branch in a Firestorm build environment, resolve real compile/link errors, and only then wire runtime behavior behind a default-OFF feature gate.


## Latest migration-branch sync and GPU lifecycle work

- Created working branch `migration/inrealm-firestorm-7.2.5` from the existing `Firestorm_7.2.5` branch. The Firestorm branch already contained the additive seven-file CMake source registration; it was preserved.
- Synchronized all 15 InRealm module headers/sources from the audited `sl-hybrid-viewer:migration/firestorm-7.2.5` branch, including coroutine lifecycle generation guards, GL state restoration, GLB cache pruning, explicit GL resource release APIs, and deferred terrain GPU deletion.
- Updated `InRealmSlHostBridge::renderWorldPass()` to drain deferred terrain GPU deletions before the Standard SL early return.
- Added an actual Firestorm shutdown call in `indra/newview/llviewerwindow.cpp`: `hybridworld::inrealm::releaseInRealmGpuResources();` at the start of `LLViewerWindow::shutdownGL()`, before Firestorm's pipeline and GL teardown.

## Still not complete

- The InRealm bridge is not yet initialized from Firestorm startup, and its world/post-alpha render passes, visibility filters, menu and hotkey callbacks are not yet wired into the viewer. The shutdown call is safe as an idempotent release of zero-initialized static GPU state even before runtime initialization, but the full mode is not yet active.
- No Windows/MSVC, macOS, or Linux compile has been run. No GitHub Actions workflow run was associated with the latest commit.
- The Firestorm render integration must call the bridge world pass consistently for deferred terrain deletion to drain during normal operation; this call path still needs to be wired and verified.
- Audio coordination, viewer singleton shutdown order, parcel callback teardown, and full login/teleport/parcel-crossing regression remain open.


## Deferred terrain deletion render-loop hook

- Added `InRealmSlHostBridge::processPendingGpuDeletes()` as a narrow operation that does not render scene content.
- Added a guarded call in `indra/newview/llviewerdisplay.cpp` after the viewer reaches `STATE_STARTED`: it checks `InRealmSlHostBridge::instanceExists()` before accessing the singleton, then drains pending terrain GL deletes once per active display frame.
- This avoids using `renderWorldPass()` merely for cleanup (that method has scene-render behavior and must remain a separate, explicit world-pass integration).
- The call is after startup gating and within the normal display path, where the viewer's GL context is current. Minimized/background early-return paths do not drain until display resumes or final shutdown.
