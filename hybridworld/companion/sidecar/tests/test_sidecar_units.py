"""Unit tests for the Stream Sidecar helpers (no network or display needed)."""
from __future__ import annotations

import os
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import inrealm_stream_sidecar as sidecar  # noqa: E402


class CapturePlanningTests(unittest.TestCase):
    def test_resolve_preset_defaults_and_overrides(self) -> None:
        self.assertEqual(sidecar.resolve_preset("480p24", None, None), (854, 480, 24))
        self.assertEqual(sidecar.resolve_preset("720p30", None, None), (1280, 720, 30))
        self.assertEqual(sidecar.resolve_preset("480p24", "640x360", 12), (640, 360, 12))
        with self.assertRaises(ValueError):
            sidecar.resolve_preset("480p24", "641x360", None)
        with self.assertRaises(ValueError):
            sidecar.resolve_preset("480p24", "wide", None)
        with self.assertRaises(ValueError):
            sidecar.resolve_preset("480p24", None, 0)

    def test_x11_command_uses_local_display_and_raw_output(self) -> None:
        spec = sidecar.CaptureSpec(source="x11", width=640, height=360, fps=12, display=":99.0", x=10, y=20)
        command = sidecar.build_capture_command(spec)
        self.assertEqual(command[0], "ffmpeg")
        self.assertIn("x11grab", command)
        self.assertIn(":99.0+10,20", command)
        self.assertIn("640x360", command)
        self.assertEqual(command[-1], "pipe:1")
        self.assertIn("rawvideo", command)
        self.assertIn("yuv420p", command)
        # Never binds a port or asks ffmpeg to listen.
        self.assertNotIn("-listen", command)

    def test_gdigrab_can_target_a_window_title(self) -> None:
        spec = sidecar.CaptureSpec(source="gdigrab", width=854, height=480, fps=24, window_title="InRealm Viewer")
        command = sidecar.build_capture_command(spec)
        self.assertIn("gdigrab", command)
        self.assertIn("title=InRealm Viewer", command)
        desktop = sidecar.build_capture_command(sidecar.CaptureSpec(source="gdigrab", width=854, height=480, fps=24))
        self.assertIn("desktop", desktop)

    def test_lavfi_command_is_a_synthetic_self_test_source(self) -> None:
        command = sidecar.build_capture_command(sidecar.CaptureSpec(source="lavfi", width=320, height=180, fps=5))
        self.assertIn("testsrc2=size=320x180:rate=5", " ".join(command))

    def test_unsupported_source_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            sidecar.build_capture_command(sidecar.CaptureSpec(source="rtsp", width=640, height=360, fps=12))


class FrameAssemblyTests(unittest.TestCase):
    def test_yuv_frame_assembly_handles_padded_line_stride(self) -> None:
        # 854 wide produces a 864-byte Y line stride in PyAV; the filler must
        # copy row by row instead of assuming tightly packed planes.
        spec = sidecar.CaptureSpec(source="lavfi", width=854, height=480, fps=24)
        track = sidecar.ScreenCaptureTrack(spec)
        w, h = spec.width, spec.height
        y = bytes([200]) * (w * h)
        u = bytes([16]) * (w * h // 4)
        v = bytes([240]) * (w * h // 4)
        frame = track._frame_from_yuv(y + u + v)
        self.assertEqual(frame.width, w)
        self.assertEqual(frame.height, h)
        self.assertEqual(frame.format.name, "yuv420p")
        y_plane = memoryview(frame.planes[0])
        self.assertEqual(y_plane[0], 200)
        self.assertEqual(y_plane[w - 1], 200)
        stride = frame.planes[0].line_size
        self.assertGreater(stride, w)
        self.assertEqual(y_plane[stride], 200)  # second row starts at the padded stride
        self.assertEqual(y_plane[w], 0)  # padding bytes are never filled with pixel data
        u_plane = memoryview(frame.planes[1])
        self.assertEqual(u_plane[0], 16)
        v_plane = memoryview(frame.planes[2])
        self.assertEqual(v_plane[0], 240)
        track.stop()


class AudioCaptureTests(unittest.TestCase):
    def test_audio_commands_emit_48k_stereo_s16le(self) -> None:
        lavfi = sidecar.build_audio_capture_command(sidecar.AudioSpec(source="lavfi"))
        joined = " ".join(lavfi)
        self.assertIn("sine=frequency=440:sample_rate=48000", joined)
        self.assertIn("-ac 2", joined)
        self.assertIn("-ar 48000", joined)
        self.assertEqual(lavfi[-2:], ["s16le", "pipe:1"])
        self.assertIn("pulse", sidecar.build_audio_capture_command(sidecar.AudioSpec(source="pulse")))
        alsa = sidecar.build_audio_capture_command(sidecar.AudioSpec(source="alsa", device="hw:1,0"))
        self.assertIn("hw:1,0", alsa)
        dshow = sidecar.build_audio_capture_command(sidecar.AudioSpec(source="dshow", device="Stereo Mix"))
        self.assertIn("audio=Stereo Mix", dshow)
        with self.assertRaises(ValueError):
            sidecar.build_audio_capture_command(sidecar.AudioSpec(source="dshow"))
        with self.assertRaises(ValueError):
            sidecar.build_audio_capture_command(sidecar.AudioSpec(source="wasapi"))

    def test_audio_track_reads_20ms_frames_from_lavfi(self) -> None:
        import asyncio
        import shutil

        if shutil.which("ffmpeg") is None:
            self.skipTest("ffmpeg not installed")
        track = sidecar.AudioCaptureTrack(sidecar.AudioSpec(source="lavfi"))

        async def read_two() -> list[object]:
            try:
                first = await track.recv()
                second = await track.recv()
                return [first, second]
            finally:
                track.stop()

        frames = asyncio.run(read_two())
        self.assertEqual(frames[0].sample_rate, 48000)
        self.assertEqual(frames[0].samples, 960)
        self.assertEqual(frames[0].format.name, "s16")
        self.assertEqual(frames[0].layout.name, "stereo")
        self.assertEqual(frames[1].pts, 960)
        self.assertGreater(track.frames_read, 0)

    def test_parse_args_audio_defaults_and_validation(self) -> None:
        parsed = sidecar.parse_args(["--owner-key", "k"])
        self.assertEqual(parsed.audio, "none")
        parsed = sidecar.parse_args(["--owner-key", "k", "--audio", "lavfi"])
        self.assertEqual(parsed.audio, "lavfi")
        with self.assertRaises(SystemExit):
            sidecar.parse_args(["--owner-key", "k", "--audio", "wasapi"])


class GatewayHelperTests(unittest.TestCase):
    def test_signaling_url_maps_http_schemes(self) -> None:
        created = {"id": "ss_abc"}
        self.assertEqual(
            sidecar._signaling_url(created, "http://127.0.0.1:8000"),
            "ws://127.0.0.1:8000/api/v1/stream/sessions/ss_abc/signal",
        )
        self.assertEqual(
            sidecar._signaling_url(created, "https://api.inrealm.cc"),
            "wss://api.inrealm.cc/api/v1/stream/sessions/ss_abc/signal",
        )

    def test_ice_servers_convert_to_aiortc_objects(self) -> None:
        servers = sidecar._ice_server_objects([
            {"urls": "stun:stun.example:3478"},
            {"urls": ["turns:turn.example:5349"], "username": "u", "credential": "c"},
            {"urls": []},
        ])
        self.assertEqual(len(servers), 2)
        self.assertEqual(servers[0].urls, ["stun:stun.example:3478"])
        self.assertEqual(servers[1].username, "u")
        self.assertEqual(servers[1].credential, "c")
        self.assertEqual(sidecar._ice_server_objects([]), [])

    def test_presets_match_companion_quality_values(self) -> None:
        self.assertEqual(set(sidecar.PRESETS), {"480p24", "540p30", "720p30"})

    def test_parse_args_requires_owner_key(self) -> None:
        previous = os.environ.pop("INREALM_OWNER_API_KEY", None)
        try:
            with self.assertRaises(SystemExit):
                sidecar.parse_args(["--api-base", "http://127.0.0.1:8000"])
        finally:
            if previous is not None:
                os.environ["INREALM_OWNER_API_KEY"] = previous
        parsed = sidecar.parse_args(["--owner-key", "k", "--preset", "540p30", "--size", "640x360", "--fps", "12"])
        self.assertEqual(parsed.preset, "540p30")
        self.assertEqual(parsed.size, "640x360")


if __name__ == "__main__":
    unittest.main()
