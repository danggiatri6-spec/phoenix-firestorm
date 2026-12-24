# Mobile Web Companion implementation status

This document tracks the Viewer-side foundation separately from a working remote-control product.

## Implemented foundation

- Command and state data types, bridge interface, default null transport, command validation/dispatch, and JSON protocol are present in `hybridworld/companion/`.
- Viewer control defaults to `DesktopLocal`; remote commands are gated by the mobile-stream-active check.
- The SL adapter maps basic movement, camera operations, normalized screen picking, and the InRealm mode toggle to Viewer APIs.
- The protocol contract and Clean Feed lifecycle are documented.
- Clean Feed entry now requires a valid snapshot and successful persistence before changing UI or quality settings.
- Clean Feed apply failures attempt rollback. A failed rollback retains the persisted recovery marker.
- Exit/restart recovery clears the persisted marker only after successful restore.
- Incoming control messages are capped at 16 KiB; chat text is capped at 1 KiB; object IDs and command strings are bounded; camera deltas are bounded; unknown commands are rejected.
- Regression test source now covers null transport defaults, malformed/oversized messages, invalid movement/camera/chat commands, and Clean Feed persistence/rollback/recovery behavior.
- **Phase 1-2 stream path (reference implementation, Linux/X11 verified only):**
  - External Sidecar `hybridworld/companion/sidecar/inrealm_stream_sidecar.py`: ffmpeg capture (`x11`/`gdigrab`/`lavfi`) -> aiortc VP8 -> WebRTC, publisher signaling client, session creation and one-shot watch ticket issuing. See its `README.md`.
  - Gateway contract `docs/contracts/mobile-web-stream-gateway-v1.md` (implemented in `inrealm2back`; phone player in `inrealm2front/web/watch/`).
  - `set_quality` re-negotiation of the capture preset from the watch page; hardened on 2026-12-24 so quality is per-watcher state (one watcher's preset change never restarts or resizes another watcher's peer, and new watchers inherit the session default rather than the last requested preset).
  - Optional Opus audio track (`--audio lavfi|pulse|alsa|dshow`), 48 kHz stereo, tested end-to-end in headless Chrome with `--audio lavfi`; real microphone/system-audio capture not yet verified.
  - Sidecar resilience hardening (unit-tested): FFmpeg stderr continuously drained by a bounded-buffer daemon thread to prevent stdout stalls; periodic publisher app-level `ping` keeps gateway/Redis publisher presence alive when no watchers are active.
  - `inrealm_companion_bridge.cpp` `pushPickResult` now passes `boost::json::string_view` so it compiles with Boost.JSON 1.75-1.83 headers.
  - Standalone Linux harness `tests/companion_standalone/run.sh` compiles and runs `tests/test_companion_interface.cpp` with an SL-adapter stub; it passed with g++ 11 / C++17 and Boost.JSON 1.83 headers (system Boost 1.74 lacks Boost.JSON).

## Not yet production-ready

- No WebRTC transport inside the Viewer (by design), no Companion activation floater/action, no touch-control commands (Companion Bridge is not yet carried over the stream), no audio device picker, no QR code, no public TURN deployment. The Sidecar currently uses **software VP8 only**; hardware encoding (NVENC/QSV/AMF/Media Foundation) is not implemented.
- No Companion activation floater/action is wired to switch control mode and start a transport.
- Clean Feed has a transactional controller and expanded snapshot schema, but no concrete Firestorm host adapter persists/restores native window geometry, fullscreen state, UI visibility, floater visibility, render quality, or frame-rate settings.
- Quality presets have no native render/window implementation.
- Pick results advertise Touch/Sit/Pay as candidate actions, but action execution remains fail-closed pending verified native selection, permission, and payment confirmation plumbing.
- Chat send is not connected to native chat/IM flows; channel and recipient validation plus normal SL restrictions must be preserved.
- World-state, chat, radar, and pick-result publication still need real transport and event-source integration.
- The standalone C++ regression test is only built by `tests/companion_standalone/run.sh` (ad-hoc Linux harness); it is not yet registered in the repository's CMake/MSVC test pipeline.
- Boost.JSON availability, compile/link requirements, and Firestorm target registration still need verification against the actual Windows/MSVC build.

## Safety invariants

1. Default startup remains `DesktopLocal` with a no-op transport and no listener, polling loop, encoder, or render-frame capture.
2. Remote commands are rejected unless Mobile Web Stream is explicitly active.
3. Exiting Companion must stop transport and return control to the desktop.
4. No action may bypass normal SL permissions, object ownership/capability checks, IM restrictions, or explicit payment confirmation.
5. Do not add WebRTC, FFmpeg, x264, NVENC, `glReadPixels`, or per-frame capture to the Viewer. Capture and WebRTC belong in an external Sidecar.
6. Keep Companion control mode orthogonal to Player/Creator and Standard/InRealm rendering modes.

## Required verification before calling this usable

- Register and run the standalone Companion regression tests.
- Build the Firestorm Viewer target with the supported Windows/MSVC toolchain.
- Confirm all Companion sources are registered and Boost.JSON is linked or compiled correctly.
- Run login, teleport, movement, camera, InRealm toggle, and desktop-control recovery smoke tests.
- Verify idle/default mode adds no listener, polling, capture, or measurable render-loop work.
- Verify Clean Feed transaction rollback and restart recovery using a concrete Viewer host adapter.
- Verify the WebRTC Sidecar and mobile browser end-to-end on desktop and mobile networks (on Linux/X11 with a 640x360@12 software VP8 stream, headless Chrome /watch decoded live video and processed revoke; real Windows Firestorm window capture, real phone, TURN relay remain unverified).
