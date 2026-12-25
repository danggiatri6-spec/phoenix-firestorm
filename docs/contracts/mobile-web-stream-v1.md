# Mobile Web Stream v1 contract
Reserved interface only: no Viewer listener, capture, encoder, Sidecar process, or background polling is enabled.

Three orthogonal state axes: user mode Player/Creator (Player/Creator controller); render mode StandardSecondLife/InRealmParcelMode (InRealmModeController); terminal control DesktopLocal/MobileWebStream (CompanionBridge). Default DesktopLocal uses Null transport: no port, thread, or extra periodic work.

Viewer must not link WebRTC, FFmpeg, x264/NVENC, codec libraries, or use glReadPixels/render-loop readback. Future WGC + WebRTC capture belongs in external Sidecar. Any future local endpoint binds only 127.0.0.1, never public interfaces.

Envelope: {"v":1,"type":"name","payload":{}}. v integer exactly 1; type string; payload required. Reject malformed JSON, unknown version, invalid required fields, non-finite numeric values, and unknown command types.

Viewer→Mobile world_state: region/parcel/user_mode/audio_stream_url strings; inrealm_active boolean. chat: channel/sender_id/sender_name/text strings, ts integer Unix seconds. radar: entries array of avatar_id/name strings, pos three finite numbers, distance finite number. pick_result: object_id/name strings, actions string array.

Mobile→Viewer move: x/y finite [-1,1], run/fly/stand_up booleans. camera: delta_yaw/pitch/zoom finite numbers, toggle_mouselook boolean. tap_pick: u/v normalized [0,1]. object_action: object_id nonempty and action touch|sit|pay. send_chat: channel/target_id/text strings, nonempty text. toggle_inrealm: enabled boolean. set_quality preset 480p24|540p30|720p30|idle5.

TPV safety: phone UI always exposes InRealm exit/toggle; desktop can reclaim control with one action, setting DesktopLocal before transport stop. Desktop input remains authoritative in DesktopLocal. Audio URL is metadata; Clean Feed must not interrupt native FMOD streaming. Clean Feed persists full desktop window/fps/UI/quality snapshot before changes and restores on exit or crash recovery.