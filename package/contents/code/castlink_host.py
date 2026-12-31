#!/usr/bin/env python3
"""Chrome Native Messaging host and session-local KCast handoff."""

import json
import os
from pathlib import Path
import re
import stat
import struct
import sys
import time
from urllib.parse import urlsplit
from uuid import uuid4


MAX_MESSAGE = 1024 * 1024
ID_PATTERN = re.compile(r"[a-f0-9]{32}")
EXTENSION_ID_PATTERN = re.compile(r"[a-p]{32}")


def inbox():
    runtime = Path(os.environ["XDG_RUNTIME_DIR"])
    path = runtime / "kcast-castlink"
    path.mkdir(mode=0o700, exist_ok=True)
    info = path.lstat()
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
        raise ValueError("Invalid KCast session directory.")
    return path


def read_message(stream):
    header = stream.read(4)
    if len(header) != 4:
        raise ValueError("Invalid native message header.")
    size = struct.unpack("=I", header)[0]
    if not 0 < size <= MAX_MESSAGE:
        raise ValueError("Invalid native message size.")
    body = stream.read(size)
    if len(body) != size:
        raise ValueError("Incomplete native message.")
    return json.loads(body)


def write_message(stream, response):
    body = json.dumps(response, ensure_ascii=False).encode("utf-8")
    stream.write(struct.pack("=I", len(body)) + body)
    stream.flush()


def validate_request(request):
    if not isinstance(request, dict) or type(request.get("version")) is not int or request["version"] != 1 or request.get("action") != "cast":
        raise ValueError("Unsupported CastLink request.")
    url = request.get("url")
    if not isinstance(url, str) or not url or re.search(r"[\x00-\x20\x7f]", url):
        raise ValueError("Invalid stream URL.")
    parts = urlsplit(url)
    if parts.scheme not in ("http", "https") or not parts.hostname or parts.username is not None or parts.password is not None:
        raise ValueError("Only HTTP(S) URLs without credentials are supported.")
    # Validate the optional port without changing signed URL bytes.
    _ = parts.port
    return url


def handoff(url):
    directory = inbox()
    request_id = uuid4().hex
    paths = {suffix: directory / f"{request_id}.{suffix}" for suffix in ("tmp", "request", "claimed", "accepted")}
    try:
        with paths["tmp"].open("x", encoding="utf-8") as output:
            json.dump({"id": request_id, "url": url}, output)
        paths["tmp"].replace(paths["request"])
        deadline = time.monotonic() + 8
        while time.monotonic() < deadline:
            if paths["accepted"].exists():
                return
            time.sleep(0.1)
        raise ValueError("KCast did not accept the stream. Check that the KCast widget is active.")
    finally:
        for path in paths.values():
            path.unlink(missing_ok=True)


def take_request():
    directory = inbox()
    for path in sorted(directory.glob("*.request")):
        if not ID_PATTERN.fullmatch(path.stem):
            continue
        claimed = path.with_suffix(".claimed")
        try:
            path.replace(claimed)
            print(claimed.read_text(encoding="utf-8"))
            return
        except FileNotFoundError:
            continue


def accept_request(request_id):
    if not ID_PATTERN.fullmatch(request_id):
        raise ValueError("Invalid request ID.")
    directory = inbox()
    claimed = directory / f"{request_id}.claimed"
    try:
        claimed.replace(directory / f"{request_id}.accepted")
    except FileNotFoundError:
        pass


def register_host(browser, extension_id):
    browsers = {"chromium": "chromium", "chrome": "google-chrome"}
    if browser not in browsers or not EXTENSION_ID_PATTERN.fullmatch(extension_id):
        raise ValueError("Usage: castlink_host.py --register {chromium|chrome} EXTENSION_ID")
    config = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
    directory = config / browsers[browser] / "NativeMessagingHosts"
    directory.mkdir(parents=True, exist_ok=True)
    manifest = directory / "de.agundur.kcast.json"
    origin = f"chrome-extension://{extension_id}/"
    origins = [origin]
    if manifest.exists():
        existing = json.loads(manifest.read_text(encoding="utf-8"))
        origins = sorted(set(existing.get("allowed_origins", []) + origins))
    data = {
        "name": "de.agundur.kcast",
        "description": "KCast native messaging host",
        "path": str(Path(__file__).resolve()),
        "type": "stdio",
        "allowed_origins": origins,
    }
    manifest.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    print(manifest)


def main():
    os.umask(0o077)
    if sys.argv[1:] == ["--take"]:
        take_request()
        return
    if len(sys.argv) == 3 and sys.argv[1] == "--accept":
        accept_request(sys.argv[2])
        return
    if len(sys.argv) == 4 and sys.argv[1] == "--register":
        register_host(sys.argv[2], sys.argv[3])
        return

    try:
        url = validate_request(read_message(sys.stdin.buffer))
        handoff(url)
        response = {"version": 1, "ok": True}
    except (ValueError, OSError, KeyError) as error:
        response = {"version": 1, "ok": False, "error": str(error)}
    write_message(sys.stdout.buffer, response)


if __name__ == "__main__":
    main()
