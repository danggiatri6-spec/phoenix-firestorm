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
