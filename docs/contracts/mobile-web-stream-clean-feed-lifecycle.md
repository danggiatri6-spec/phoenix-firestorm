# Clean Feed lifecycle and recovery implementation plan

This plan is intentionally Viewer-only. It does not add a network listener, encoder, render capture, or periodic polling.

## State machine

States:
- `Desktop`: ordinary desktop window and UI; no Clean Feed snapshot is pending.
- `Entering`: capture a complete snapshot and persist it before mutating Viewer settings.
- `CleanFeed`: UI suppression and selected quality preset are active; native audio continues normally.
- `Restoring`: restore the snapshot and clear the persisted recovery record only after restoration succeeds.
- `RecoveryPending`: a prior run left a valid snapshot; on next startup restore it before enabling Companion or accepting remote commands.

Allowed transitions:
- Desktop → Entering → CleanFeed
- Entering → Desktop if capture/persist fails (no UI or quality mutation)
- Entering → Desktop with a retained recovery marker if apply and rollback both fail
- CleanFeed → Restoring → Desktop
- CleanFeed → RecoveryPending after abnormal process termination (represented by persisted record, not a live runtime state)
- RecoveryPending → Restoring → Desktop

## Snapshot schema

The versioned `CleanFeedSnapshot` must include:
- Schema version and validity marker.
- Desktop window width and height, plus maximized/fullscreen state.
- Current UI visibility state and the list of Companion-hidden floaters that were visible before entry.
- Current native render quality settings affected by the selected preset.
- Current frame-rate limit / idle throttle state, if modified.
- No credentials, chat content, parcel data, or audio URL.

## Transaction rules

1. Capture the full snapshot without changing Viewer state.
2. Persist snapshot with version and valid marker. Persistence must return success.
3. Apply quality preset and Clean Feed UI changes. Host callbacks must report success/failure.
4. If any apply step fails, restore from snapshot. Clear the marker only if restore succeeds; otherwise retain it for startup recovery.
5. On exit, first disable remote command acceptance and stop transport; then restore UI, window, quality, FPS/idle state.
6. Clear the persisted recovery marker only after successful restore.
7. If restore or marker clearing fails, retain the snapshot and keep Companion disabled so a later retry is possible.
8. Desktop reclaim must be a local Viewer action and must not depend on mobile transport health.

## UI restore details

Do not globally destroy or unregister floaters. Hide/suppress only the explicitly inventoried desktop panels, and preserve their pre-entry visibility. Keep chat, outfit/AO/animation controls, EEP/sky, native FMOD audio, teleport/map, and InRealm scene rendering available to mobile Companion as specified by the product design.

## Quality preset mapping

The Companion preset is a policy label, not a direct numeric render setting. Native Viewer settings should be mapped in one adapter and snapshot their previous values. The initial implementation should only alter settings confirmed supported by the current Firestorm build; unknown or unavailable controls remain unchanged. `idle5` must apply only while idle and return to the selected active preset when input resumes.

## Tests required

- Capture/persist failure leaves desktop untouched.
- Enter twice updates preset without overwriting the original snapshot.
- Exit restores exact prior values, including UI visibility and window dimensions.
- Restart recovery restores a valid persisted snapshot before Companion startup.
- Invalid/old snapshot version is rejected without mutating current Viewer state.
- Restore failure retains recovery marker and disables Companion.
- Desktop reclaim works if mobile transport disconnects or stalls.
- Default startup and Desktop state perform no polling, listener creation, capture, or extra render-loop work.
