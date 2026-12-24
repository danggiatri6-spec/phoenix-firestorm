# InRealm on Firestorm 7.2.5 — integration status

Target repository: `danggiatri6-spec/phoenix-firestorm`
Target branch: `migration/inrealm-firestorm-7.2.5`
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


## Player / Creator performance work — first pass

- Confirmed that Firestorm's media framework already supports deferred media-source creation: `LLViewerMediaImpl::createMediaSource()` refuses to create a source while its priority is `PRIORITY_UNLOADED`. The Player design should use this existing lifecycle instead of disabling or removing CEF globally.
- Confirmed that `LLAppViewer::init()` creates the `LLVoiceClient` singleton and `LLVoiceClient::init()` initializes the WebRTC client object. This is distinct from starting a voice session or microphone capture; future lazy-start work must target connection/device activation, not remove the core voice singleton.
- Confirmed that `LLInventoryModelBackgroundFetch` documents the existing login-time background inventory hierarchy fetch. Inventory optimization is deferred until its AISv3/link/current-outfit/HUD behavior can be preserved and tested.
- Fixed `InRealmSlHostBridge::renderWorldPass()`: when the mode is Standard SL, it now stops after audio-state coordination and does not render cached InRealm scene geometry. This prevents stale InRealm content from continuing to draw after leaving the mode.
- This is a narrow correctness fix, not the completed Player/Creator mode system. No CEF process suppression, inventory fetch change, voice connection change, Creator menu gating, or Player graphics preset is claimed as implemented.
- Commit: `07d8d5e67b75f04dee3d513ed0367ee1c55cd5d0`.


## Player / Creator mode foundation

- Added the persistent Boolean setting `InRealmCreatorMode`, defaulting to Player (`false`). This is deliberately separate from `ViewerRenderMode`, which continues to represent Standard SL versus InRealm scene rendering.
- Added a Build-menu toggle for Creator mode using Firestorm's existing generic `CheckControl` / `ToggleControl` listeners. This provides a post-login mode state entry without changing authentication or requiring a relog.
- Player mode is explicitly intended to retain the native appearance/outfit system, AO and animation playback, EEP environment/sky controls, audio/music, social features, movement, and InRealm scene playback.
- The initial mode-state commit only added persistence and the menu toggle. The subsequent Creator tool entry-point gate is documented below. Creator background work, CEF deferral, and measurable performance changes remain outstanding.


### Creator tool entry-point gate

- Replaced the Creator Mode menu action with a dedicated toggle listener. Switching back to Player closes the Build floater so its active editing panels do not remain open.
- Guarded the main object-build, GLTF material-edit, land-build, and land-edit command paths. Player-mode calls are safely ignored before camera/tool state is changed.
- Added a final guard in `LLFloaterTools::onOpen()` so direct floater invocations cannot keep the Build tools open in Player mode.
- This is a functional access/lifecycle gate, not yet a complete performance profile: it prevents opening the main Build floater and those known entry paths, but does not yet defer every creator subsystem or unload already initialized shared libraries.


### Central Build-mode enforcement

- Added the Player/Creator check to `LLToolMgr::canEdit()`, `buildEnabledOrActive()`, `toggleBuildMode()`, and `enterBuildMode()`. This covers the normal Build menu toggle and the keyboard shortcut path, not only object/land context-menu actions.
- Blocked the `LLToolMgr` event API's `selectTool` operation in Player mode as well, so menu shortcuts and external tool-selection requests cannot silently switch into Focus/Move/Edit/Create/Land build tools.
- Switching Creator off now calls Firestorm's native `leaveBuildMode()` cleanup before saving Player mode, so the toolset/camera/floater teardown follows the existing Viewer lifecycle.
- Creator mode remains an additional application-level gate; parcel permissions and RLVa build restrictions remain in force in Creator mode.

### Direct Tools-menu callback enforcement

- Added a Player-mode guard to the separate `Tools.SelectTool` menu listener. This closes the direct menu path in addition to the `LLToolMgr` event API gate.
- Guarded linked-part editing and linked-part/face cycling callbacks, and suppresses the corresponding next-part menu enable state in Player mode.
- Routed Link and Unlink through Creator-mode-aware handlers; their enable callbacks now also return false in Player mode. This prevents the direct commit callbacks from bypassing the central Build-mode gate.
- Ordinary non-editing Tools actions remain unchanged.
- Commit: `98d707fc44b6d1442ca314536f2b25252023788d`.
- Validation: source-level callback paths were inspected and updated. No Firestorm build or runtime test was run; compiler/API compatibility and in-viewer behavior remain unverified.

### Creator-only particle and GLTF authoring callbacks

- Guarded the particle editor action and its menu-enable callback so Player mode cannot open the particle authoring floater.
- Guarded the Advanced-menu GLTF scene Open, Save As, Upload Selection, and GLTF Asset Editor actions. These are authoring/import/export workflows; normal GLTF/PBR scene rendering remains available to Player mode.
- This uses the existing Creator-mode setting and leaves Firestorm's media/CEF lifecycle untouched.
- Commit: `e539dbcb5abd296857c76a0ef09e897664bbff70`.
- Validation: source-level listener inspection only. No Firestorm compile or runtime test was run.

- Follow-up menu-state fix: the Advanced GLTF menu's shared `enable_gltf()` predicate now returns false in Player mode. This hides/disables the GLTF authoring submenu actions at the menu-state layer as well as guarding their handlers. GLTF scene rendering itself is not disabled.
- Commit: `3b03c75452e220828444655e3cefa05456d311a2`.


### Advanced terrain authoring callback gate

- Added Player-mode guards to Advanced terrain rebuild and local terrain paint-map create/delete callbacks. Player mode now ignores these maintenance/authoring actions before terrain state or local material settings are changed.
- This is handler-level protection; menu visibility/enable-state polish for these specific Advanced terrain entries remains a separate follow-up.
- Commit: `300a2e790083f5344bb700b7ae46bd3ea1c8c5c0`.
- Validation: source edits committed; no Firestorm compile or runtime test was run.


### Terrain menu-state enforcement

- Extended the Creator-mode predicate used by the local terrain paint-map menu enable callback. It now requires both Creator mode and the existing terrain-bake shader capability.
- Wired the same enable predicate to Rebuild Terrain and Delete Local Paintmap, so these Advanced > Terrain entries are disabled in Player mode rather than appearing actionable and silently doing nothing.
- Handler-level guards from the preceding commit remain as defense in depth.
- Code commits: `73ab28f2f35b15c991149703a7e943502026384c` and `6ff749553308e68eb69ac48f8c0d5e697674f239`.
- Validation: inspected the C++ predicate and corresponding XUI callbacks. No Firestorm compile or runtime test was run.


### Lazy Build floater initialization

- Found an eager initialization path in `LLViewerWindow`: it called `LLFloaterReg::getInstance("build")` during Viewer window setup. `getInstance()` constructs the floater and loads its XUI when no instance exists; registration alone does not do this.
- Removed the unconditional startup construction. Player startup now leaves the Build floater uninstantiated.
- Added lazy construction to the Creator-only Build toggle and `LLToolMgr::enterBuildMode()`, so the floater is created on the first legitimate Creator Build entry. Existing object/land edit actions that call `showInstance("build")` continue to use the normal lazy path.
- This defers the Build floater UI and its panel construction; it does not claim to unload shared viewer libraries or remove all Creator code from the executable.
- Code commits: `d09c1a32a99f352da8474376ba8b812aedc3a2ef`, `c08621d485aaaebddb7b083233abf7e85dc9277e`, and `ccad5ebe3abafb2c4a8e36ff0d40af8b2701df3e`.
- Validation: inspected the registration, instance-construction, startup, and Build-entry paths. No Firestorm compile or runtime test was run; direct Build entry paths and global-pointer assumptions still require runtime validation.

### Player login floater-restore filter

- Found a second path that could undo the lazy-creation benefit: after login, `LLFloaterReg::showInitialVisibleInstances()` walks every registered floater and recreates any window whose persistent visibility control was left true in the previous session.
- Before that generic restore pass, Player mode now clears the persisted visibility flags for the Creator-only Build, Build Options, Bulk Upload, GLTF Asset Editor, Material Editor, Live Material Editor, Script Colors, Model Upload, and Script Upload floaters.
- Creator mode retains the normal saved-window restoration behavior. This does not globally alter floater registration or interfere with Player-facing windows such as outfit, animation playback, environment, chat, or media UI.
- Commit: `260a6f37b3efc4b394e0b9825877bab7c1d75344`.
- Validation: inspected the login restore call site, visibility-control naming/registration, and the exact source diff. No Firestorm compile or runtime test was run.


### Creator → Player floater teardown

- Switching from Creator to Player now closes the complete Creator-only floater set used by the login restore filter: Build, Build Options, Bulk Upload, GLTF Asset Editor, Material Editor, Live Material Editor, Script Colors, Model Upload, and Script Upload.
- The active Build toolset is exited first through `LLToolMgr::leaveBuildMode()`; the floater teardown then uses `LLFloaterReg::hideInstance()`, which only closes an existing instance and does not instantiate missing windows.
- Existing handler-level Creator checks remain in place as defense in depth.
- Commit: `891a2ba3b6ab79b5aecd5a4244baa0465469a0fb`.
- Validation: source diff reviewed and floater names cross-checked against the Player login restore filter. No Firestorm build or runtime mode-switch test has been run.


### Player-mode central tool enforcement

- `LLToolMgr::setCurrentTool()` now rejects direct activation of the world-authoring tools (translate, create, terrain brush, face edit, and land selection) while `InRealmCreatorMode` is false, falling back to the normal pie/select tool. This is a central guard beneath menu, shortcut, toolbar, and toolset entry points.
- Creator → Player also explicitly restores `gBasicToolset` and selects `LLToolPie`, including the case where the Build floater was already hidden and `leaveBuildMode()` therefore returned early.
- Commits: `0a53097ba85b2198acaf5c1ae87ff4921ede6b17`, `ad0b92092d0e64fb1f9620e41da177e56dc48ff3`.
- Validation: checked the tool classes against the existing includes and tool registrations in `lltoolmgr.cpp`; source review only. Build and runtime interaction tests remain required.


### Player-mode native authoring closure (2026-12-24, source + standalone policy tests only)

- Added dependency-free policy header `indra/newview/llinrealmauthoringpolicy.h` for inventory item creation and upload action classification; Player mode blocks `lsl`/`material` creation and all `upload_*` inventory actions while leaving `def_*` folder preferences and Player inventory/outfit/notecard/gesture/wearable creation untouched.
- File > Upload menu enable predicates and handlers now all check `InRealmCreatorMode` (`LLFileEnableUpload`, `LLFileEnableUploadModel`, `LLFileEnableUploadMaterial`, image/model/material/sound/anim/bulk upload and `FSFileImportLinkset`). Central file-picker callbacks `upload_single_file` and both `upload_bulk` overloads are also guarded so a dialog opened before switching to Player cannot upload after the switch.
- Model uploader and material editor are guarded at multiple levels: `LLFloaterModelPreview::showModelPreview`, `loadHighLodModel` and `onOpen`; `LLMaterialEditor::onOpen` (closes the floater when not in Creator mode), `importMaterial`, `loadMaterialFromFile`, `uploadMaterialFromModel`, `loadLive`, `applyToSelection`, `canModifyObjectsMaterial`, `canSaveObjectsMaterial` and `capabilitiesAvailable`.
- Central `LLSelectMgr` object-authoring packet entry points are guarded beneath menus/shortcuts/right-click/context commands: `linkObjects`, `unlinkObjects`, `confirmUnlinkObjects`, `sendLink`, `sendDelink`, `doDelete`, `selectDelete`, `selectForceDelete`, `canDoDelete`. View-menu `handle_object_delete`, `handle_force_delete` and `enable_object_delete` also check Creator mode.
- `LLToolMgr` authoring tool guard is unified in `is_inrealm_authoring_tool` (now including `LLToolCompScale` and `LLToolCompRotate`) and applied in `LLToolset::selectTool` and `selectToolByIndex` as well as `setCurrentTool`, fixing a state bug where `LLToolset::mSelectedTool` was overwritten with a rejected tool before `setCurrentTool()` substituted `LLToolPie`.
- Server-side parcel permission split (backend `inrealm2back`): scene instance reads (`GET /parcels/{id}/instances`) now only require authenticated SL identity so Players can render scenes, and return server-verified `canBuild`; new `GET /parcels/{id}/build-permission` endpoint reports `canBuild` to the Viewer. All instance write endpoints still enforce `_require_parcel_build_access`, which now checks `access.enabled` explicitly in code as well as SQL. The Viewer C++ does not yet poll `/build-permission` asynchronously to auto-switch `InRealmCreatorMode` — that binding and SL simulator native build rights still need live Viewer verification.
- Validation run on Linux: `tests/creator_player_guard/run.sh` compiles and runs `test_policy.cpp` with `g++ -std=c++17 -Wall -Wextra -Werror` and runs `test_source_guards.py` (8 static source tests, all passing). Full Firestorm C++ files were **not** compiled (MSVC/Linux Firestorm toolchain unavailable here); runtime Player/Creator tests in a running Viewer remain required.

### Viewer scene save/publish wiring fix (2026-12-24, standalone C++ + live HTTP wire verified; MSVC not compiled)

- Fixed `InRealmSceneBuilder::saveAndPublishSceneAsync` (previously unreachable from UI/chat and broken in 5 ways):
  - Status checks passed the outer LLSD result to `getStatusFromLLSD` instead of `result["http_result"]`, which read missing keys as 0 and reported every HTTP 4xx/5xx as success. Now checks the inner `http_result` map, `HttpStatus` and `success` boolean, and surfaces truncated `error_body` text.
  - GLB upload called `putAndSuspend(LLSD(mp_bytes))`, which `LLSDSerialize::toXML` serializes instead of sending raw multipart bytes. Now sends raw `BufferArray` multipart via `postRawAndSuspend` to the new backend `POST /api/v1/scenes/{id}/assets/{asset_path:path}` route.
  - Manifest emitted `kind` and `pendingUpload` keys (and fake placeholder `.glb` paths) rejected by Scene Pack v1 `validate_manifest`. `buildManifestJson` now emits only schema keys, ASCII-sanitized collision-free `assets/models/<stem>-<hash>.glb` paths, and codepoint-safe 160-char titles/names. Placeholder or cloud-only items without a local GLB are rejected up front with a clear message rather than failing after creating an empty scene.
  - Publish used `POST` + `X-HTTP-Method-Override: PATCH` (backend returns 405) and ignored the result. Now calls `POST /api/v1/scenes/{id}/publish` and verifies returned `status == "published"`.
  - Basename collisions between files from different folders are avoided via a deterministic FNV-1a path hash suffix in `inrealm_scene_pack_policy.h`.
- Added `/inrealm save_scene [title]` chat command (also `/88 save_scene` or channel 88 `save_scene`), guarded by `InRealmCreatorMode`, reporting results via `SystemMessageTip`.
- Declared previously undeclared Debug Settings entries in `settings.xml`: `InRealmCloudApiBase` (persisted), `InRealmGatewayToken` (persisted), `InRealmViewerSecret` (session-only, Persist=0) and `InRealmOwnerApiKey` (session-only Owner API key, Persist=0).
- Backend companion endpoints live in `inrealm2back` commit `dbbfaa8` (`POST .../publish`, `POST .../unpublish`, `POST .../assets/{path}`).
- Verification: `tests/scene_publish_guard/run.sh` (g++ C++17 `-Wall -Wextra -Werror` policy binary + 3 static source tests), 8 existing Creator/Player guard tests, and a live uvicorn HTTP wire test sending exact C++ `BufferArray` multipart bytes (create 201 -> asset POST 201 -> revision 201 -> publish 200 `published`). Full Viewer MSVC build and in-Viewer chat command test remain **not run**.

### Server build-permission -> Creator/Player mode gate (2026-12-24, standalone C++ + static verified; MSVC not compiled)

- `llinrealmauthoringpolicy.h` adds pure `ServerBuildPermission {Unknown, Allowed, Denied}` plus `canEnterAuthoringMode()` / `shouldForceExitAuthoring()`.
- New `indra/newview/llinrealmcreatorgate.h` + implementation in `llviewermenu.cpp` (`namespace inrealm_gate`): owns the active server answer, `toggleCreatorMode()` refuses entering Creator mode when Denied (shows tip), `applyServerPermission()` force-switches to Player mode (clears `InRealmCreatorMode`, `leaveBuildMode()`, restores `LLToolPie`, hides Creator floaters) with a one-time tip on transition into Denied. `LLInRealmToggleCreatorMode` now delegates to `inrealm_gate::toggleCreatorMode()`.
- `InRealmSlHostBridge::fetchParcelBuildPermissionAsync` calls `GET /api/v1/inrealm/parcels/{uuid}/build-permission` with the same signed SL identity headers when a parcel becomes active (and again once the avatar name resolves). Parcel-change, offline (`InRealmCloudApiBase` empty), null parcel and shutdown all reset the gate to Unknown/inactive, so standalone Firestorm / ordinary SL parcels keep native building unaffected.
- Only `managed: true` answers gate the Viewer: parcels not provisioned for InRealm (no ACL row) do not force Player mode. A `managed: true, canBuild: false` answer forces Player; `canBuild: true` allows the local toggle. Network failure fails open for the UI toggle while the server still rejects unauthorized writes.
- Backend companion change in `inrealm2back`: `GET /parcels/{uuid}/build-permission` now also returns `managed` (access row exists), covering disabled ACL (managed true, canBuild false) and unprovisioned parcels (managed false).
- Verification: `tests/creator_player_guard/run.sh` (g++ C++17 `-Wall -Wextra -Werror` policy test incl. gate truth table + 9 static tests) and `tests/scene_publish_guard/run.sh` pass; backend `tests/test_inrealm_parcel_access.py` etc. 14 pytest passed. MSVC build and live Viewer parcel-crossing behavior remain **not run**.

### Mobile Web stream audit (still not implemented end-to-end)

Inspection of the current companion scaffold found:

- `InRealmCompanionBridge` defaults to `NullCompanionTransport`; no concrete WebSocket/WebRTC transport implementation was found in the companion directory.
- No Viewer lifecycle call to `startTransport()` was found in `llappviewer.cpp`, `llviewerdisplay.cpp`, `llviewerwindow.cpp`, or `llstartup.cpp`.
- The companion bridge carries JSON control/state messages only. No continuous frame capture, hardware video encoder, WebRTC publisher, media relay/SFU, or browser-side live player is wired.
- The SL adapter deliberately leaves object actions, chat send, and quality changes unimplemented; these handlers currently fail closed or do nothing.
- Therefore the existing companion classes are a protocol/control scaffold, not a working mobile video stream. Do not mark mobile streaming complete based on these files.

Required implementation sequence: (1) choose and document the media transport/deployment boundary; (2) implement authenticated stream-session creation and short-lived publish/view tokens; (3) implement Viewer frame capture and hardware/software encoding with bounded CPU/GPU cost; (4) connect to a WebRTC-compatible media relay; (5) implement the mobile browser player and reconnect/quality handling; (6) wire mobile control only after role/permission checks; (7) test LAN, NAT/TURN, mobile Safari/Chrome, and multiple viewers.
