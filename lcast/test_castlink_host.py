#!/usr/bin/env python3
"""Exercise the actual native host's framing and rejected inputs."""
import json
from pathlib import Path
import struct
import subprocess
import sys

host = Path(sys.argv[1]).resolve()


def send(message):
    body = json.dumps(message).encode('utf-8')
    return run(struct.pack('=I', len(body)) + body)


def run(data):
    result = subprocess.run([str(host), 'chrome-extension://aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa/'],
                            input=data, capture_output=True, check=True, timeout=10)
    size = struct.unpack('=I', result.stdout[:4])[0]
    assert size == len(result.stdout) - 4, 'Invalid native response frame'
    response = json.loads(result.stdout[4:])
    assert response['version'] == 1 and response['ok'] is False, response
    assert isinstance(response['error'], str) and response['error'], response
    return response


for url in ('file:///tmp/stream.m3u8', 'https://user:password@example.test/stream',
            'https://@example.test/stream', 'https://example.test/line\nbreak', 'https://'):
    send({'version': 1, 'action': 'cast', 'url': url})
send({'version': 2, 'action': 'cast', 'url': 'https://example.test/stream'})
send({'version': 1, 'action': 'other', 'url': 'https://example.test/stream'})
run(struct.pack('=I', 1024 * 1024 + 1))
run(struct.pack('=I', 10) + b'{}')
print('CastLink native host validation and framing passed.')
