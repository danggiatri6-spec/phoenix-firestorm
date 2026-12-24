# InRealm Completion Backlog

Updated: 2026-12-24

A feature is not complete merely because a class, setting, menu item, API route, or placeholder exists.

## Completion states
- NOT_STARTED: no end-to-end implementation.
- IN_PROGRESS: code exists, but at least one required user flow is missing.
- CODED_UNVERIFIED: committed code has not been built or exercised.
- VERIFIED: build, tests, and runtime evidence meet acceptance criteria.

## P0 — Core product capabilities

### 1. Creator / Player dual mode — IN_PROGRESS
Existing: persistent InRealmCreatorMode setting (default Player), Build-menu toggle, central Build/tool gating, several authoring callback guards, lazy Build floater construction, and Player login floater-restore filtering.

Remaining:
- Audit every Creator-only menu, toolbar, context menu, shortcut, event API, floater, and callback for bypasses.
- Creator -> Player must close every Creator-only floater and exit active tools/camera states, not only the main Build floater.
- Player -> Creator must restore authoring UI predictably without relogging.
- Keep parcel build permission and RLVa restrictions independent of Creator mode.
- Preserve Player outfit, AO/animation, EEP, audio, chat/social, movement, and scene playback.
- Define/test the exact capability matrix and run Firestorm build + interactive regression.

Acceptance: Player cannot invoke authoring through any UI/shortcut/API; Creator can use supported tools subject to native permissions; switching modes leaves no authoring state active in Player; Player features remain intact.

### 2. PC Viewer -> mobile Web browser live streaming — NOT_STARTED
Required:
- Capture live rendered frames in the PC Viewer.
- Authenticated short-lived session and signalling.
- Mobile browser joins through URL/QR without installing an app.
- Adaptive bitrate/resolution, reconnect/network-change handling, portrait/landscape/fullscreen.
- Owner revocation and scene/parcel visibility enforcement.
- Separate passive viewing from optional chat/voice/interactive controls.

Architecture decision: evaluate WebRTC as primary low-latency transport with signalling/session service and TURN fallback. Streaming is optional; SL Native and local scenes must work without cloud. A static Web Viewer or GLB preview is not live streaming.

Acceptance: desktop can start/stop and issue URL/QR; current Android/iOS browsers can join with measured latency/adaptive quality; expired/revoked sessions are denied; reconnect and background/foreground are tested.

## P1 — Viewer integration and scene workflows

### 3. Firestorm native InRealm runtime integration — IN_PROGRESS
Existing: module sources registered in CMake; deferred GPU deletion and shutdown cleanup hooks.
Remaining: startup initialization; world/post-alpha render passes; real avatar/object visibility hooks; menu/hotkeys and parcel callbacks; audio/GPU lifecycle; Windows/MSVC, macOS, Linux builds where available; login/teleport/parcel-crossing regressions.

### 4. Parcel visibility policy — IN_PROGRESS
Use one authoritative polygon-footprint policy in actual render hooks; replace legacy AABB and hardcoded vertical bands with configured per-layer min/max; test irregular boundaries, crossings, teleport, region changes, avatars, objects, and vertical transitions.

### 5. Local .inrealm scene mode — IN_PROGRESS
Implement package discovery/library, safe import, persistent local storage, open/close lifecycle, and local asset loading. Must work without cloud credentials/network; cloud sync remains optional.

### 6. Creator save/publish workflow — IN_PROGRESS
Remove hardcoded development owner key; use supported per-owner authentication (no shared production secret embedded in public Viewer); send actual HTTP PATCH; check response before success; replace hardcoded Windows path with cross-platform file picker/path handling.

## P1 — Security and reliability

### 7. Viewer identity proof — NOT_STARTED
Remove trust in a shared HMAC secret embedded in a distributed Viewer. Design server-verifiable identity that prevents modified clients claiming another SL avatar UUID. Keep privileged actions disabled until secure.

### 8. Native asset and GLB safety — IN_PROGRESS
Enforce trusted origins, redirect rejection, bounded response sizes, timeouts, and integrity checks on every native fetch path. Validate GLB buffer/view/accessor/stride/offset/count/range arithmetic. Add malformed-file and fuzz tests.

### 9. Gateway heartbeat Owner authentication — CODED_UNVERIFIED
Frontend fix committed in inrealm2front branch fix/gateway-status-auth, commit 9ff2fe4. Request now passes authHeaders(false). Browser/backend integration test and merge remain.

## P2 — Avatar and admin experience

### 10. Avatar Catalog — IN_PROGRESS
Complete outfit cards, folder selection, cover/preview association, Wear/Replace actions, empty/error states, and account-scoped persistence. Preserve full Avatar Look semantics (body parts, clothing, attachments, gestures), not clothing-only. Test missing/deleted folders, cross-device behavior, and thumbnails.

### 11. Repository and documentation alignment — IN_PROGRESS
Confirm canonical frontend/backend repositories and deployment sources. Align README/API contracts/status docs. Record branch, commit, automated tests, build, and runtime evidence per feature.

## Development rules
- Firestorm is the final Viewer target; sl-hybrid-viewer is reference implementation.
- Keep InRealm and Imago separate.
- Source edit != build; build != runtime test.
- Never mark VERIFIED without evidence.
- Finish existing work before adding features.
