# Mobile Web Companion implementation status

This document tracks the Viewer-side foundation separately from a working remote-control product.

## Current implemented foundation

- Command and state data types are defined in `hybridworld/companion/`.
- A bridge interface, default null transport, command validation/dispatch, and JSON protocol are present.
- Viewer-control mode is designed to default to `DesktopLocal`; remote commands are gated by the mobile-stream-active check.
- The SL adapter currently maps movement, camera operations, normalized screen picking, and the InRealm mode toggle to Viewer APIs.
- The protocol contract is documented in `docs/contracts/mobile-web-stream-v1.md`.

## Not yet production-ready

- No web/mobile transport implementation or browser UI is included. Null transport is the safe default.
- No Companion activation floater/action has been wired to switch control mode and start a transport.
- Clean Feed lifecycle is still an interface/foundation; native window/UI state capture, restore, crash recovery, and persisted quality selection need real Viewer settings bindings.
- Quality presets currently have no native render/window implementation.
- Pick results advertise Touch/Sit/Pay as candidate actions, but action execution is deliberately fail-closed pending verified native selection, permission, and payment confirmation plumbing.
- Chat send is not connected to native chat/IM flows; channel and recipient validation plus normal SL restrictions must be preserved.
- World-state, chat, radar, and pick-result publication need a real transport and event-source integration.
- Boost.JSON availability, compile/link requirements, and Firestorm target registration still need verification against the actual Windows/MSVC build.

## Safety invariants

1. Default startup must remain `DesktopLocal` with a no-op transport and no listener, polling loop, encoder, or render-frame capture.
2. Remote commands must be rejected unless Mobile Web Stream is explicitly active.
3. Exiting Companion must stop the transport and return control to the desktop.
4. No action may bypass normal SL permissions, object ownership/capability checks, IM restrictions, or explicit payment confirmation.
5. Do not add WebRTC, FFmpeg, x264, NVENC, `glReadPixels`, or per-frame capture to the Viewer.
6. Keep Companion control mode orthogonal to Player/Creator and Standard/InRealm rendering modes.

## Required verification before calling this usable

- Build the Firestorm Viewer target with the supported Windows/MSVC toolchain.
- Confirm all Companion sources are registered and Boost.JSON is linked or compiled correctly.
- Add unit tests for JSON schema validation, malformed/oversized inputs, normalized pick bounds, default mode, null transport, and exit-to-desktop behavior.
- Run login, teleport, movement, camera, InRealm toggle, and desktop-control recovery smoke tests.
- Verify idle/default mode adds no listener, polling, capture, or measurable render-loop work.
