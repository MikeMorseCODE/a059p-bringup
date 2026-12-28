"""Exercise the RAM reader on a PTY with an unread, backpressured log port."""
import hashlib
import os
from pathlib import Path
import pty
import select
import subprocess
import tempfile
import time

SERIAL = (Path(__file__).resolve().parents[1] / 'probe/serial.sh').read_text()
DATA = bytes(range(256)) * 1024


def check(command):
    host, gs0 = pty.openpty()
    logs, gs1 = pty.openpty()
    script = SERIAL.replace('/dev/ttyGS0', os.ttyname(gs0))
    script = script.replace('/dev/ttyGS1', os.ttyname(gs1)).replace('/dev/kmsg', '/dev/zero')
    script += """
gs0_open || exit 1
gs1_start
echo ready
gs0_header || exit 2
head -c "$SZ" <&3 > data
echo "$SZ $NOW"
"""
    with tempfile.TemporaryDirectory() as work:
        proc = subprocess.Popen(['sh', '-c', script], cwd=work, stdout=subprocess.PIPE,
                                start_new_session=True)
        try:
            def receive(fd, marker):
                result = b''
                end = time.monotonic() + 8
                while marker not in result:
                    assert select.select([fd], [], [], max(0, end - time.monotonic()))[0], result
                    chunk = os.read(fd, 4096)
                    assert chunk, result
                    result += chunk
                return result

            def send(pending):
                os.set_blocking(host, False)
                while pending:
                    assert select.select([], [host], [], 5)[1], f'stalled with {len(pending)} left'
                    pending = pending[os.write(host, pending):]
                os.set_blocking(host, True)

            receive(proc.stdout.fileno(), b'ready\n')
            assert select.select([logs], [], [], 5)[0], 'GS1 never started'
            if command:
                os.write(host, b'ping\n')
                receive(host, b'GS0 PONG')
                os.write(host, command + b'\n')
                receive(host, b'GS0 SHELL')
                os.write(host, b'stty raw -echo; echo BE"G"IN; head -c 262144 <&3 | sha256sum\n')
                receive(host, b'BEGIN')
                send(memoryview(DATA))
                receive(host, hashlib.sha256(DATA).hexdigest().encode())
                os.write(host, b'echo SER"IAL"_OK; exit\n')
                assert b'SERIAL_OK' in receive(host, b'GS0 HEADER')
                os.write(host, b'ping\n')
                receive(host, b'GS0 PONG')
            # Header and body in a single stream, including NUL, LF and XON/XOFF.
            pending = memoryview(f'{len(DATA)} 123456\n'.encode() + DATA)
            send(pending)
            assert proc.wait(timeout=5) == 0
            assert proc.stdout.read().strip() == f'{len(DATA)} 123456'.encode()
            assert (Path(work) / 'data').read_bytes() == DATA
        finally:
            proc.kill()
            proc.wait()
            for fd in (host, gs0, logs, gs1):
                os.close(fd)
    print(f'{command or "legacy"}: {len(DATA)} bytes matched with GS1 unread')


if __name__ == '__main__':
    for mode in (None, b'shell', b'0'):
        check(mode)
