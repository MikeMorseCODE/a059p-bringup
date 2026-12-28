#!/usr/bin/env python3
"""Boot boot.img from RAM on one A059P, test it over USB and start postmarketOS.

Uses `fastboot boot` only. Nothing is flashed and all UFS disks stay read-only.
By default the phone goes back to the bootloader at the end. --stay-booted
leaves postmarketOS running. Needs pyserial and fastboot.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import threading
import time

ROOTFS_SIZE = 931393536
ROOTFS_SHA256 = '967761df1d9f31368a6151102f98e89aa61fdd3766f78d764bbac9c3217b29ec'
RETURN = b'/usr/local/bin/return-bootloader\n'
T0 = time.monotonic()


def log(*args):
    print(round(time.monotonic() - T0, 1), *args, flush=True)


def fastboot(tool, *args, timeout=10):
    verb = args[2] if args[0] == '-s' else args[0]
    if verb not in ('devices', 'getvar', 'boot'):
        raise ValueError(f'fastboot {verb} is not allowed')
    r = subprocess.run([tool, *args], capture_output=True, timeout=timeout, text=True)
    out = (r.stdout + r.stderr).strip()
    if r.returncode:
        raise RuntimeError(out)
    return out


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def split_ports(ports):
    """USB interface 0 is GS0, interface 2 is GS1."""
    found = {}
    for port in ports:
        if (port.vid, port.pid) == (0x18d1, 0xd003):
            found[(port.location or '')[-2:]] = port.device
    return found.get('.0'), found.get('.2')


def rx_until(port, match, seconds=8):
    data, end = b'', time.monotonic() + seconds
    while time.monotonic() < end:
        data += port.read(port.in_waiting or 1)
        if match in data:
            return data
    raise TimeoutError((match, data[-350:]))


def command(port, cmd, seconds=10):
    port.write((cmd + '; echo __A05"9P"END__\n').encode())
    data = rx_until(port, b'__A059PEND__', seconds)
    log(data.decode('ascii', 'replace').replace('\r', '')[-2600:])
    return data


def klog(port, path):
    try:
        with port, open(path, 'wb') as f:
            while True:
                f.write(port.read(8192))
                f.flush()
    except Exception as e:
        log('GS1 log ended:', repr(e))


def check_initramfs(s):
    s.reset_input_buffer()
    s.write(b'ping\n')
    rx_until(s, b'GS0 PONG')
    s.write(b'shell\n')
    rx_until(s, b'GS0 SHELL')
    state = command(s, 'uname -a; sleep 5; cat /tmp/ram-report', 16)
    config = command(s, 'zcat /proc/config.gz | grep -E "^CONFIG_(U_SERIAL_CONSOLE|'
                     'TYPEC_QCOM_PMIC|QCOM_SPMI_ADC_TM5_GEN3|BATTERY_QCOM_BATTMGR|'
                     'SCSI_UFS_QCOM|PHY_QCOM_QMP_UFS)="')
    if b'A059P RAM CHECK locked' not in state or config.count(b'=y') < 6:
        raise RuntimeError('UFS is not locked or the kernel config is wrong')
    blob = bytes(range(256)) * 1024
    s.write(b'stty raw -echo; echo BE"G"IN; head -c 262144 <&3 | sha256sum\n')
    rx_until(s, b'BEGIN')
    for i in range(0, len(blob), 4096):
        s.write(blob[i:i + 4096])
    rx_until(s, hashlib.sha256(blob).hexdigest().encode(), 15)
    s.write(b'exit\n')
    rx_until(s, b'GS0 HEADER')
    log('GS0 verified, UFS locked')


def send_rootfs(s, rootfs):
    s.write(f'{ROOTFS_SIZE} {int(time.time())}\n'.encode())
    sent = 0
    with open(rootfs, 'rb') as f:
        while block := f.read(16384):
            s.write(block)
            sent += len(block)
            if sent % (128 << 20) == 0:
                log('rootfs MiB', sent >> 20)
            time.sleep(.002)
    log('rootfs sent', sent)
    # Stay quiet until the hash check is over: input would reach the getty.
    time.sleep(14)
    end = time.monotonic() + 120
    while time.monotonic() < end:
        try:
            out = command(s, 'uname -r; head -4 /etc/os-release; '
                          '[ ! -e /return-bootloader ] || echo EARLY"_"SHELL', 6)
        except TimeoutError:
            continue
        if b'EARLY_SHELL' in out:
            raise RuntimeError('fell back to the initramfs shell')
        if b'NAME=' in out:
            return
    raise TimeoutError('no postmarketOS shell')


def check_system(s):
    out = command(s, 'echo RO=$(cat /sys/block/sd*/ro | tr -d "\\n")=')
    if not re.search(rb'RO=1{6,}=', out):
        raise RuntimeError('a UFS disk is writable')
    command(s, 'cat /proc/fb /proc/consoles /proc/uptime; ls /sys/class/typec; '
            'cat /proc/asound/cards; for r in /sys/class/remoteproc/*; do '
            'echo "$(cat $r/name) $(cat $r/state)"; done', 20)
    command(s, 'dmesg | grep -iE "battmgr|pmic.glink|adc.tm|typec|ufs-qcom|'
            'crashed|oops:|panic" | tail -40')


def finish(s, stay_booted):
    if stay_booted:
        log('left running. To go back, run on GS0:', RETURN.decode().strip())
        return
    log('returning to bootloader')
    s.write(RETURN)
    time.sleep(2)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('image', type=Path)
    ap.add_argument('rootfs', type=Path, help='rootfs.sqfs from the v0.1 release')
    ap.add_argument('--sha256', required=True, help='expected hash of boot.img')
    ap.add_argument('--serial', required=True, help='fastboot serial of the phone')
    ap.add_argument('--stay-booted', action='store_true',
                    help='leave postmarketOS running instead of returning to the bootloader')
    ap.add_argument('--fastboot', default='fastboot')
    ap.add_argument('--gs0', help='shell port, if it cannot be detected')
    ap.add_argument('--gs1', help='kernel log port, if it cannot be detected')
    ap.add_argument('--klog', type=Path, default=Path('klog.bin'))
    a = ap.parse_args()
    import serial
    from serial.tools import list_ports

    if sha256(a.image) != a.sha256.lower():
        raise SystemExit('boot.img hash does not match')
    if a.rootfs.stat().st_size != ROOTFS_SIZE or sha256(a.rootfs) != ROOTFS_SHA256:
        raise SystemExit('not the rootfs this image accepts')
    devices = [line.split() for line in fastboot(a.fastboot, 'devices').splitlines()]
    if devices != [[a.serial, 'fastboot']]:
        raise SystemExit(f'expected only {a.serial} in fastboot, found {devices}')
    if any(split_ports(list_ports.comports())):
        raise SystemExit('a RAM boot is already running')
    for key, value in (('product', 'pineapple'), ('unlocked', 'yes'), ('is-userspace', 'no')):
        out = fastboot(a.fastboot, '-s', a.serial, 'getvar', key)
        if not re.search(rf'{key}:\s*{value}\b', out):
            raise SystemExit(f'unexpected {out}')
    log(fastboot(a.fastboot, '-s', a.serial, 'boot', str(a.image), timeout=100))

    end = time.monotonic() + 70
    gs0 = gs1 = None
    while time.monotonic() < end:
        names = {p.device for p in list_ports.comports()}
        gs0, gs1 = split_ports(list_ports.comports())
        gs0, gs1 = a.gs0 or gs0, a.gs1 or gs1
        if gs0 in names and gs1 in names:
            break
        time.sleep(.3)
    else:
        raise SystemExit('GS0 and GS1 did not appear')
    log('GS0', gs0, 'GS1', gs1)
    with serial.Serial(gs0, 115200, timeout=.25, write_timeout=10) as s:
        log_port = serial.Serial(gs1, 115200, timeout=.3)
        threading.Thread(target=klog, args=(log_port, a.klog), daemon=True).start()
        check_initramfs(s)
        send_rootfs(s, a.rootfs)
        check_system(s)
        finish(s, a.stay_booted)


if __name__ == '__main__':
    main()
