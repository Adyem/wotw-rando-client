"""Consume local client notifications during an offline randomized game.
The stock launcher normally drains this queue. Never send or store payloads.
"""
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


def receive(pid, seconds):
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
                if receiver.poll(250):
                    receiver.recv_multipart()
                    count += 1
    finally:
        kernel.CloseHandle(handle)
        print(f'Drained {count} local events.')


if __name__ == '__main__':
    receive(int(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 0)
