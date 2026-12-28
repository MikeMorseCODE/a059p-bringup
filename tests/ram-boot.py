"""Test the runner, the UFS lock and the boot.img checker without a phone.

    python3 tests/ram-boot.py [boot.img]    with an image, also corrupt copies of it
"""
import contextlib
import importlib.util
import io
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]


def load(name):
    spec = importlib.util.spec_from_file_location(name.replace('-', '_'),
                                                  ROOT / f'scripts/{name}.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def quiet(call, *args):
    with contextlib.redirect_stdout(io.StringIO()):
        return call(*args)


def test_runner():
    run = load('ram-boot')
    run.time.sleep = lambda _: None
    sent = []
    port = SimpleNamespace(write=sent.append)
    quiet(run.finish, port, True)
    assert not sent, 'stay-booted must not write to the phone'
    quiet(run.finish, port, False)
    assert sent == [run.RETURN]
    for args in (('flash', 'boot', 'x'), ('-s', 'X', 'erase', 'super'), ('reboot',)):
        try:
            run.fastboot('/bin/true', *args)
        except ValueError:
            continue
        raise AssertionError(f'fastboot {args} was allowed')
    usb = dict(vid=0x18d1, pid=0xd003)
    assert run.split_ports([
        SimpleNamespace(device='COM21', location='1-4:x.2', **usb),
        SimpleNamespace(device='COM20', location='1-4:x.0', **usb),
        SimpleNamespace(device='COM3', location='1-5:x.0', vid=1, pid=2),
    ]) == ('COM20', 'COM21')
    print('runner: stay-booted, fastboot allow-list and port order ok')


def test_lock():
    source = (ROOT / 'probe/ram-check.sh').read_text()
    lock = re.search(r'^lock_disks\(\) \{.*?^\}', source, re.S | re.M)[0]
    # A stub blockdev keeps the state in files, so plain files stand in for disks.
    stub = '''blockdev() {
	case "$1" in
	--setro) [ "${2##*/}" = "$STUCK" ] || echo 1 > "$2" ;;
	--getro) cat "$2" ;;
	esac
}
'''
    with tempfile.TemporaryDirectory() as work:
        script = stub + lock.replace('-b "$disk"', '-e "$disk"').replace('/dev/sd', work + '/sd')
        script += '\nlock_disks'

        def locked(stuck=''):
            for disk in ('sda', 'sda1', 'sdb', 'sdc', 'sdd', 'sde', 'sdf'):
                Path(work, disk).write_text('0\n')
            if stuck == 'missing':
                Path(work, 'sdf').unlink()
            return subprocess.run(['sh', '-c', script],
                                  env={**os.environ, 'STUCK': stuck}).returncode == 0

        assert locked()
        assert all(p.read_text() == '1\n' for p in Path(work).iterdir())
        assert not locked('sda1'), 'a writable partition must fail'
        assert not locked('missing'), 'a missing disk must fail'
    print('UFS lock: all locked passes, writable or missing disk fails')


def test_image(path):
    check = load('check-ram-boot').check_image
    good = Path(path).read_bytes()
    quiet(check, good)
    size, = struct.unpack_from('<I', good, 8)
    dtb, kernel, ksize, rsize, _, rd = struct.unpack_from('<4Q8sQ', good, 4096 + 64)

    def damaged(name, offset, data):
        bad = bytearray(good)
        bad[offset:offset + len(data)] = data
        try:
            quiet(check, bytes(bad))
        except SystemExit as e:
            print(f'image: {name} rejected, {e}')
        else:
            raise AssertionError(f'{name} was accepted')

    damaged('header without GS0', good.index(b'ttyGS0'), b'ttyXX0')
    damaged('DTB without GS0', good.index(b'console=ttyGS0', 4096 + dtb), b'console=ttyXX0')
    damaged('wrong memory map',
            good.index(bytes.fromhex('0000000080e00000'), 4096 + dtb), bytes(8))
    damaged('compressed kernel', 4096 + kernel, b'\x1f\x8b')
    damaged('missing ramdisk', 4096 + 88, bytes(8))
    try:
        quiet(check, good[:-4096])
    except SystemExit as e:
        print(f'image: truncated file rejected, {e}')
    else:
        raise AssertionError('truncated file was accepted')


if __name__ == '__main__':
    test_runner()
    test_lock()
    for image in sys.argv[1:]:
        test_image(image)
