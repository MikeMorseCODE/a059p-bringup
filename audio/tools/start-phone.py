#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Start postmarketOS with sound on an A059P: RAM boot, send the system, install the audio bundle, switch it on.

Nothing is written to the phone's storage: the kernel comes with `fastboot boot`, the rest lives in RAM and
is gone at the next restart. That is why this has to run at every start. Uses ram-boot.py of the repository.
Needs pyserial and fastboot.
"""
import argparse
import hashlib
import importlib.util
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading
import time

HOME = '/opt/a059p-audio'


def load(path):
    spec = importlib.util.spec_from_file_location('ram_boot', path)
    rb = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(rb)

    class FastTime:     # the 2 ms pause per block takes 15 ms on Windows; the phone checks the hash anyway
        monotonic, time = time.monotonic, time.time
        sleep = staticmethod(lambda t: None if t < .01 else time.sleep(t))
    rb.time = FastTime
    return rb


def pick_ports(ports):
    """(GS0, GS1) from [(vid, pid, device, instance)]; instance is a pyserial location or a Windows instance id."""
    found = {}
    for vid, pid, device, where in ports:
        m = re.search(r'(?:&MI_0|\.)([02])(?:\\|$)', where or '', re.I)
        if (vid, pid) == (0x18d1, 0xd003) and m:
            found[m[1]] = device
    return found.get('0'), found.get('2')


def find_ports():
    from serial.tools import list_ports
    ports = [(p.vid, p.pid, p.device, p.location) for p in list_ports.comports()]
    if sys.platform == 'win32' and any(p[:2] == (0x18d1, 0xd003) for p in ports):
        # pyserial does not know the interface of every port here
        out = subprocess.run(['powershell', '-NoProfile', '-Command',
                              'Get-PnpDevice -PresentOnly -Class Ports | ForEach-Object { $_.FriendlyName + "|" + $_.InstanceId }'],
                             capture_output=True, text=True, timeout=30).stdout
        ids = dict(m for m in re.findall(r'\((COM\d+)\)\|(\S+)', out))
        ports = [(v, p, d, ids.get(d, w)) for v, p, d, w in ports]
    return pick_ports(ports)


def wait_for(what, seconds, step=1):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        if r := what():
            return r
        time.sleep(step)


def android(tool, serial, *args):
    """Ask adb next to fastboot; '' if there is none, or the phone does not answer."""
    adb = Path(tool).with_name('adb' + Path(tool).suffix)
    try:
        return subprocess.run([adb, '-s', serial, *args], capture_output=True, text=True, timeout=20).stdout.strip()
    except (OSError, subprocess.TimeoutExpired):
        return ''


def put(rb, s, data, remote):
    """Copy bytes to a file over the root shell and compare the hash."""
    s.write(b'\n')
    time.sleep(.3)
    s.reset_input_buffer()
    s.write(f'stty raw -echo; echo BE"G"IN; head -c {len(data)} > {remote}; stty sane; sha256sum {remote}; echo EN"D"X\n'.encode())
    rb.rx_until(s, b'BEGIN')
    time.sleep(.1)
    for i in range(0, len(data), 4096):
        s.write(data[i:i + 4096])
    if hashlib.sha256(data).hexdigest().encode() not in rb.rx_until(s, b'ENDX', 20):
        raise RuntimeError(f'{remote} arrived damaged')


def sound(rb, s, bundle, volume):
    put(rb, s, bundle.read_bytes(), '/tmp/a059p-audio.tar.gz')
    # the debug messages of this kernel would slow the console down
    out = rb.command(s, 'echo N > /sys/module/printk/parameters/ignore_loglevel; dmesg -n 3; rm -rf /opt/a059p-audio; mkdir -p /opt && '
                     f'tar xzf /tmp/a059p-audio.tar.gz -C /opt && {HOME}/sound-on.sh {volume}; echo SOUND_RC="$?"', 150)
    if b'SOUND_RC=0' not in out:
        raise RuntimeError('the phone runs, but without sound; see above')


def main():
    here = Path(__file__).resolve().parent
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--dir', type=Path, default=here, help='folder with boot.img, ram-boot.py, rootfs.sqfs and the bundle')
    ap.add_argument('--image', type=Path)
    ap.add_argument('--rootfs', type=Path)
    ap.add_argument('--runner', type=Path, help='ram-boot.py')
    ap.add_argument('--bundle', type=Path, help='a059p-audio.tar.gz')
    ap.add_argument('--sha256', required=True, help='expected hash of boot.img')
    ap.add_argument('--serial', required=True, help='fastboot serial of the phone')
    ap.add_argument('--fastboot', default=shutil.which('fastboot') or 'fastboot')
    ap.add_argument('--volume', type=int, default=100, choices=range(0, 101), metavar='0-100')
    ap.add_argument('--yes', action='store_true', help='restart a running phone without asking')
    ap.add_argument('--sound-only', action='store_true', help='the phone runs already: only install and switch on the sound')
    a = ap.parse_args()
    image = a.image or a.dir / 'boot.img'
    rootfs = a.rootfs or a.dir / 'rootfs.sqfs'
    bundle = a.bundle or a.dir / 'a059p-audio.tar.gz'
    rb = load(a.runner or a.dir / 'ram-boot.py')
    import serial

    def devices():
        return [line.split() for line in rb.fastboot(a.fastboot, 'devices').splitlines()]

    def open_port(name):
        return serial.Serial(name, 115200, timeout=.25, write_timeout=10)

    if a.sound_only:
        gs0, _ = find_ports()
        if not gs0:
            raise SystemExit('the phone is not running postmarketOS')
        with open_port(gs0) as s:
            sound(rb, s, bundle, a.volume)
        rb.log('READY: the phone has sound')
        return

    if not bundle.is_file():
        raise SystemExit(f'{bundle} is missing')
    if rb.sha256(image) != a.sha256.lower():
        raise SystemExit('boot.img hash does not match')
    if rootfs.stat().st_size != rb.ROOTFS_SIZE or rb.sha256(rootfs) != rb.ROOTFS_SHA256:
        raise SystemExit('not the rootfs this image accepts')

    want = [[a.serial, 'fastboot']]
    if devices() != want:
        gs0, _ = find_ports()
        in_android = not gs0 and android(a.fastboot, a.serial, 'get-state') == 'device'
        if (gs0 or in_android) and not a.yes and \
                input('The phone is running. Restart it? Unsaved work on it is lost. [y/N] ').lower() != 'y':
            raise SystemExit('nothing done')
        if in_android:
            android(a.fastboot, a.serial, 'reboot', 'bootloader')
        elif gs0:
            with open_port(gs0) as s:
                # the second path is that of the initramfs, if the last start stopped half-way
                s.write(b'\nfor r in /usr/local/bin/return-bootloader /return-bootloader; do [ ! -x $r ] || $r; done\n')
                time.sleep(2)
        else:
            print('Put the phone into fastboot mode: switch it off, then hold power and volume down.')
        if not wait_for(lambda: devices() == want, 300):
            raise SystemExit(f'{a.serial} did not appear in fastboot')
    for key, value in (('product', 'pineapple'), ('unlocked', 'yes'), ('is-userspace', 'no')):
        out = rb.fastboot(a.fastboot, '-s', a.serial, 'getvar', key)
        if not re.search(rf'{key}:\s*{value}\b', out):
            raise SystemExit(f'unexpected {out}')
    rb.log(rb.fastboot(a.fastboot, '-s', a.serial, 'boot', str(image), timeout=100))
    ports = wait_for(lambda: p if all(p := find_ports()) else None, 70)
    if not ports:
        raise SystemExit('the phone did not come back on USB')
    rb.log('ports', *ports)
    time.sleep(1)
    with open_port(ports[0]) as s:
        threading.Thread(target=rb.klog, args=(serial.Serial(ports[1], 115200, timeout=.3), a.dir / 'klog.bin'),
                         daemon=True).start()
        rb.check_initramfs(s)
        rb.send_rootfs(s, rootfs)
        rb.check_system(s)
        sound(rb, s, bundle, a.volume)
    rb.log('READY: the phone runs with sound')


if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError, TimeoutError) as e:      # a lost serial port is an OSError
        sys.exit(f'\nFAILED: {e}\nNothing was written to the phone. If its screen stays black or white, hold the power button '
                 'until it\nrestarts (the boot splash sometimes keeps the display), then start this again.')
