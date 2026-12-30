"""Send a direct HLS manifest to the default Cast receiver."""

import argparse
import ipaddress
import os
from pathlib import Path
import shutil
import sys
from urllib.parse import urljoin
from urllib.request import urlopen


def read_manifest(url):
    try:
        with urlopen(url, timeout=5) as response:
            manifest = response.read(1024 * 1024).decode("utf-8-sig", errors="replace")
            return manifest, response.geturl()
    except (OSError, ValueError):
        return "", url


def playback_options(url):
    options = {
        "content_type": "application/vnd.apple.mpegurl",
        "stream_type": "BUFFERED",
    }
    manifest, base_url = read_manifest(url)
    lines = manifest.splitlines()
    # A master playlist describes variants; inspect a media playlist for
    # the segment format and live/VOD distinction. Keep the master URL intact.
    for index, line in enumerate(lines[:-1]):
        if line.startswith("#EXT-X-STREAM-INF:"):
            variant = lines[index + 1].strip()
            if variant and not variant.startswith("#"):
                manifest, _ = read_manifest(urljoin(base_url, variant))
                break

    if "#EXT-X-TARGETDURATION:" in manifest and "#EXT-X-ENDLIST" not in manifest:
        options["stream_type"] = "LIVE"
    if "#EXT-X-MAP:" in manifest:
        options["media_info"] = {
            "hlsSegmentFormat": "FMP4",
            "hlsVideoSegmentFormat": "FMP4",
        }
    return options


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--catt", help="Path to the CATT executable")
    parser.add_argument("device")
    parser.add_argument("url")
    args = parser.parse_args()

    # pipx and virtualenv installations may use another Python interpreter.
    catt = args.catt or shutil.which("catt")
    if catt:
        python = Path(catt).resolve().with_name("python")
        if python.is_file() and python.parent != Path(sys.executable).parent:
            # Preserve the invocation for both the standalone script and
            # LCast's embedded Python resource (python -c).
            os.execv(python, [str(python), *sys.orig_argv[1:]])

    from catt.api import CattDevice

    try:
        ipaddress.ip_address(args.device)
    except ValueError:
        device = CattDevice(name=args.device)
    else:
        device = CattDevice(ip_addr=args.device)
    device.play_url(args.url, resolve=False, **playback_options(args.url))
    print("Receiver confirmed playback", flush=True)


if __name__ == "__main__":
    main()
