"""Consume local client notifications during an offline randomized game.
Only request a local new-game seed refresh and an ordered empty read as a barrier.
"""
import json
import ctypes
from ctypes import wintypes
from pathlib import Path
import sys
import time

sys.path.insert(0, str(Path(__file__).parent / 'build' / 'ipc-tools'))
import zmq

kernel = ctypes.WinDLL("kernel32", use_last_error=True)
kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
kernel.OpenProcess.restype = wintypes.HANDLE
kernel.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
kernel.CloseHandle.argtypes = [wintypes.HANDLE]


class Reload:
    def __init__(self, folder):
        self.folder = folder
        self.peer = None
        self.token = None
        self.finished = None

    def step(self, receiver, frames):
        if frames and len(frames) == 2:
            peer, raw = frames
            if self.peer is None:
                self.peer = peer
            if self.token and self.peer == peer:
                try:
                    message = json.loads(raw)
                except (ValueError, UnicodeError):
                    return
                if isinstance(message, dict) and message.get('type') == 'response' and message.get('id') == self.token and message.get('payload') == []:
                    self.finished = self.token
                    self.token = None
                    (self.folder / 'source-ready.txt').write_text(str(self.finished), encoding='ascii')
        request = self.folder / 'source-request.txt'
        if self.peer is None or not request.is_file():
            return
        try:
            token = int(request.read_text(encoding='ascii'))
        except (OSError, ValueError):
            return
        if not 0 < token < 2147483647 or token in (self.token, self.finished):
            return
        self.token = token
        for cmd in (dict(method='load_new_game_source'), dict(method='get_uberstates', payload=[], id=token)):
            receiver.send_multipart([self.peer, json.dumps(dict(type='request', **cmd)).encode()])


def receive(pid, seconds, folder=None):
    reload = Reload(folder) if folder and folder.name == 'WorldSession' else None
    handle = kernel.OpenProcess(0x00100000, False, pid)
    if not handle:
        return
    deadline = time.monotonic() + seconds if seconds else None
    count = 0
    try:
        with zmq.Context() as context, context.socket(zmq.ROUTER) as receiver:
            receiver.linger = 0
            receiver.maxmsgsize = 1024 * 1024
            try:
                receiver.bind('tcp://127.0.0.1:31414')
            except zmq.ZMQError as error:
                if error.errno == zmq.EADDRINUSE:
                    print('A launcher is already listening.')
                    return
                raise
            while kernel.WaitForSingleObject(handle, 0) == 258:
                if deadline and time.monotonic() > deadline:
                    break
                frames = receiver.recv_multipart() if receiver.poll(250) else None
                if frames:
                    count += 1
                if reload:
                    reload.step(receiver, frames)
    finally:
        kernel.CloseHandle(handle)
        print(f'Drained {count} local events.')


if __name__ == '__main__':
    receive(int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 0, Path(sys.argv[3]) if len(sys.argv) > 3 else None)
