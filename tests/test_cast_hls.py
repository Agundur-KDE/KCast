import importlib.util
from pathlib import Path
import unittest
from unittest.mock import patch

spec = importlib.util.spec_from_file_location(
    "cast_hls", Path(__file__).resolve().parents[1] / "package/contents/code/cast_hls.py"
)
cast_hls = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cast_hls)


class HlsPlaybackOptionsTest(unittest.TestCase):
    url = "https://example.test/hls/playlist.m3u8"

    def options(self, manifest):
        with patch.object(cast_hls, "read_manifest", return_value=(manifest, self.url)):
            return cast_hls.playback_options(self.url)

    def test_transport_stream_vod(self):
        options = self.options("#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXT-X-ENDLIST\n")
        self.assertEqual(options, {
            "content_type": "application/vnd.apple.mpegurl", "stream_type": "BUFFERED"
        })

    def test_live_transport_stream(self):
        self.assertEqual(self.options("#EXTM3U\n#EXT-X-TARGETDURATION:4\n")["stream_type"], "LIVE")

    def test_fragmented_mp4(self):
        options = self.options('#EXTM3U\n#EXT-X-MAP:URI="init.mp4"\n#EXT-X-ENDLIST\n')
        self.assertEqual(options["media_info"], {
            "hlsSegmentFormat": "FMP4", "hlsVideoSegmentFormat": "FMP4"
        })

    def test_master_playlist(self):
        master = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=200000\nvideo/index.m3u8\n"
        media = '#EXTM3U\n#EXT-X-TARGETDURATION:4\n#EXT-X-MAP:URI="init.mp4"\n'
        redirected = "https://example.test/redirected/master.m3u8"
        variant = "https://example.test/redirected/video/index.m3u8"
        with patch.object(cast_hls, "read_manifest", side_effect=[(master, redirected), (media, variant)]) as read:
            options = cast_hls.playback_options(self.url)
        self.assertEqual(read.call_args_list[1].args, (variant,))
        self.assertEqual(options["stream_type"], "LIVE")
        self.assertEqual(options["media_info"]["hlsSegmentFormat"], "FMP4")

    def test_unavailable_manifest(self):
        with patch.object(cast_hls, "urlopen", side_effect=OSError):
            options = cast_hls.playback_options(self.url)
        self.assertEqual(options, {
            "content_type": "application/vnd.apple.mpegurl", "stream_type": "BUFFERED"
        })


if __name__ == "__main__":
    unittest.main()
