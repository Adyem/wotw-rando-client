"""Check the randomizer refresh handshake without touching a running client."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from WorldEvents import Reload


class Peer:
    def __init__(self):
        self.sent = []

    def send_multipart(self, frames):
        self.sent.append((frames[0], json.loads(frames[1])))


with TemporaryDirectory() as test:
    folder = Path(test)
    pending = folder / 'source-request.txt'
    ready = folder / 'source-ready.txt'
    client = Peer()
    bridge = Reload(folder)
    pending.write_text('127', encoding='ascii')
    bridge.step(client, None)
    assert not client.sent
    bridge.step(client, [b'game', b'{}'])
    assert [cmd['method'] for _, cmd in client.sent] == ['load_new_game_source', 'get_uberstates']
    assert client.sent[1][1]['payload'] == []
    ack = b'{"type":"response","id":127,"payload":[]}'
    bridge.step(client, [b'other', ack])
    bridge.step(client, [b'game', b'{"type":"response","id":126,"payload":[]}'])
    assert not ready.exists() and len(client.sent) == 2
    bridge.step(client, [b'game', ack])
    assert ready.read_text() == '127' and len(client.sent) == 2
    pending.write_text('128', encoding='ascii')
    bridge.step(client, None)
    assert len(client.sent) == 4 and client.sent[-1][1]['id'] == 128
    bridge.step(client, [b'game', ack])
    assert ready.read_text() == '127'
    print('Seed refresh ordering, retries and stale acknowledgments passed.')
