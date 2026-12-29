#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Run stage.sh (b, c) and mic-rec.sh against a fake /sys, /proc and /run: the speaker gate opens for
the one tone only, and the recorder refuses whenever an amplifier might play.

usage: test_tools.py [SHELL...]   default: dash. "busybox" also takes awk, od etc. from BusyBox, which
is what the phone has. The scripts are copied with their absolute paths rewritten; there is no test
switch in the scripts themselves."""
import os
import pathlib
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor

AUDIO = pathlib.Path(__file__).resolve().parent.parent
GATE = 'sys/module/snd_soc_a059p_tfa9873/parameters/allow_start'
MAXMS = 'sys/module/snd_soc_a059p_tfa9873/parameters/max_on_ms'
PA = 'etc/pulse/default.pa.d/a059p-audio.pa'
AMP = 'sys/bus/i2c/drivers/a059p-tfa9873/9-00%s/status'
PLAY = 'proc/asound/card1/pcm0p/sub0/status'
APPLETS = 'awk od sed grep timeout mktemp cut head tail tr wc cat rm cp ls sleep tee touch mkdir'.split()

STUBS = {
    'id': 'echo 0',
    'uname': 'echo 7.2.0-test',
    'modinfo': 'echo 7.2.0-test SMP',
    'sha256sum': 'exit 0',
    'dmesg': 'exit 0',
    'pidof': 'exit 1',
    'modprobe': 'echo "modprobe $*" >> $R/calls',
    'insmod': 'echo "insmod $*" >> $R/calls',
    'rmmod': 'echo "rmmod $*" >> $R/calls',
    'amixer': 'echo "amixer $*" >> $R/calls; [ ! -e $R/amixer-fails ]',
    # the real driver updates its status file; so does this one, if the gate is open
    'aplay': r'''echo "aplay gate=$(cat $R/%s) max=$(cat $R/%s) $*" >> $R/calls
[ ! -e $R/aplay-hangs ] || sleep 3
if [ "$(cat $R/%s)" = Y ]; then for a in 34 35; do
  sed -i 's/^polls .*/polls 12/' $R/%s; done; fi
[ ! -e $R/aplay-fails ]''' % (GATE, MAXMS, GATE, AMP % '$a'),
    'su': 'echo "su $*" >> $R/calls; [ ! -e $R/su-fails ] || exit 1; [ -e $R/no-sink ] || echo "1 a059p_speakers a059p_mic"',
    'udevadm': 'exit 0',
    'arecord': r'''echo "arecord $*" >> $R/calls
[ ! -e $R/arecord-fails ] || exit 1
[ ! -e $R/gate-opens ] || echo Y > $R/%s
for f; do :; done
python3 -c 'import sys,struct; sys.stdout.buffer.write(bytes(44) + struct.pack("<4h", 300, 7, -300, 7) * 120000)' > "$f"
''' % GATE,
}


class Phone:
    def __init__(self, shell):
        self.r = pathlib.Path(tempfile.mkdtemp(prefix='a059p-test-'))
        self.shell = [shell, 'sh'] if shell == 'busybox' else [shell]
        w = self.write
        for a in ('34', '35'):
            self.amp(a)
        w(GATE, 'N\n')
        w(MAXMS, '1500\n')
        w('sys/module/snd_soc_wcd9378/parameters/detect_only', 'N\n')
        for m in ('snd_soc_sc8280xp', 'snd_soc_wcd_common', 'q6apm_dai', 'q6apm_lpass_dais'):
            (self.r / 'sys/module' / m).mkdir(parents=True)
        w('sys/bus/platform/drivers/q6apm-dai/x/spkprot', 'adsp_gain_q13 4095\nframes 0\nmax_out_ppm_fs 1580\n')
        for d in ('2:0:0217:0110:00:4', '3:0:0217:0110:00:3'):
            w(f'sys/bus/soundwire/devices/sdw:{d}/status', 'Attached\n')
        w('sys/class/remoteproc/remoteproc0/state', 'running\n')
        (self.r / 'sys/bus/i2c/devices/i2c-9').mkdir(parents=True)
        (self.r / 'dt/i2c@898000').mkdir(parents=True)
        (self.r / 'sys/bus/i2c/devices/i2c-9/of_node').symlink_to(self.r / 'dt/i2c@898000')
        (self.r / 'proc/device-tree/sound/wcd-capture-dai-link').mkdir(parents=True)
        w('proc/asound/cards', ' 1 [NothingPhone3aP]: milos - Nothing-Phone-3a-Pro\n'
                               '                      Nothing-Phone-3a-Pro\n')
        w(PLAY, 'closed\n')
        w('proc/asound/card1/pcm2c/sub0/status', 'closed\n')
        w('run/a059p-speakers.b2-ok', '')
        (self.r / 'tmp').mkdir()
        (self.r / 'etc/pulse/default.pa.d').mkdir(parents=True)
        bin_ = self.r / 'bin'
        bin_.mkdir()
        if shell == 'busybox':
            for a in APPLETS:
                (bin_ / a).symlink_to(shutil.which('busybox'))
        for n, body in STUBS.items():
            w(f'bin/{n}', f'#!/bin/sh\nR={self.r}\n{body}\n')
            (bin_ / n).chmod(0o755)
        for f in ('speakers/tools/stage.sh', 'speakers/tools/app-audio.sh', 'mic/tools/mic-rec.sh'):
            s = (AUDIO / f).read_text()
            s = re.sub(r'(?<![\w.$}])/(sys|proc|run|tmp|lib/firmware|etc/pulse)/', rf'{self.r}/\1/', s)
            # functions, because the BusyBox shell prefers its own applets to the stubs in PATH
            fn = ''.join(f'{n}() {{ {self.r}/bin/{n} "$@"; }}\n' for n in STUBS)
            w('art/' + pathlib.Path(f).name, s.replace('\n', '\n' + fn, 1))

    def write(self, p, t):
        p = self.r / p
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(t)

    def amp(self, a, **kw):
        v = {'allow_start': 0, 'state': 'reset', 'fault': 0, 'fault_bits': '0000', 'polls': 0,
             'max_temp_c': 31, 'max_vddp_mv': 3800, 'last_off': 'stream stopped'} | kw
        self.write(AMP % a, ''.join(f'{k} {x}\n' for k, x in v.items()))

    def start(self, script, *args):
        env = os.environ | {'PATH': f'{self.r}/bin:{os.environ["PATH"]}'}
        return subprocess.Popen([*self.shell, str(self.r / 'art' / script), *args], env=env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    def run(self, script, *args):
        p = self.start(script, *args)
        self.out = p.communicate(timeout=60)[0]
        return p.returncode

    def calls(self, what=''):
        f = self.r / 'calls'
        return [c for c in f.read_text().splitlines() if c.startswith(what)] if f.exists() else []

    def gate(self):
        return (self.r / GATE).read_text().strip()


cases = []      # (name, prepare, test); test gets a prepared Phone and returns whether it passed


def case(name, test, prepare=lambda p: None):
    cases.append((name, prepare, test))


def run(shell, name, prepare, test):
    p = Phone(shell)
    try:
        p.out = ''
        prepare(p)
        ok = test(p)
        text = f'{"ok  " if ok else "FAIL"} {shell}: {name}'
        return ok, text if ok else f'{text}\n    calls: {p.calls()}\n    output: {p.out}'
    finally:
        shutil.rmtree(p.r, ignore_errors=True)


TONE = 'c', 'left', '--user-approved-this-tone'
LAST = 'name=TX0 SEQUENCER Switch 0'    # what mic-rec.sh 1 1 switches off last


def flag(f):
    return lambda p: p.write(f, '')


def tone_started(p):
    p.write('aplay-hangs', '')
    q = p.start('stage.sh', *TONE)
    end = time.time() + 30
    while not p.calls('aplay') and time.time() < end:
        time.sleep(0.05)
    return q


# stage b on the loaded card
case('stage b passes on a loaded card',
     lambda p: p.run('stage.sh', 'b') == 0 and not p.calls('aplay') and not p.calls('insmod'))
for name, prep in {
    'the gate is open': lambda p: p.write(GATE, 'Y\n'),
    'an amplifier has a fault': lambda p: p.amp('35', fault=1),
    'the codec is not attached': lambda p: p.write(
        'sys/bus/soundwire/devices/sdw:3:0:0217:0110:00:3/status', 'UNATTACHED\n'),
    'the card was removed before': flag('run/a059p-speakers.unloaded'),
    'a speaker-only card is there': lambda p: (
        p.r / 'proc/device-tree/sound/wcd-capture-dai-link').rmdir(),
}.items():
    case('stage b stops if ' + name, lambda p: p.run('stage.sh', 'b') != 0 and 'STOP' in p.out, prep)


# stage c: the gate
def tone(p):
    ok = p.run('stage.sh', *TONE) == 0
    a = p.calls('aplay')
    return (ok and len(a) == 1 and 'gate=Y' in a[0] and 'tone-left.wav' in a[0] and p.gate() == 'N' and
            not p.calls('rmmod') and not p.calls('insmod'))


case('stage c opens the gate for the tone, closes it, and keeps the card', tone)
LOUD = 'd', 'left', '--user-approved-this-louder-tone'
case('stage d plays the louder tone once', lambda p: p.run('stage.sh', *LOUD) == 0 and p.gate() == 'N' and
     len(p.calls('aplay')) == 1 and 'tone2-left.wav' in p.calls('aplay')[0])
MELODY = 'e', '--user-approved-this-melody'
case('stage e plays the melody once with a longer limit, then restores it', lambda p:
     p.run('stage.sh', *MELODY) == 0 and p.gate() == 'N' and len(p.calls('aplay')) == 1 and
     'max=6000 ' in p.calls('aplay')[0] and 'melody.wav' in p.calls('aplay')[0] and
     (p.r / MAXMS).read_text().strip() == '1500')
case('stage e does not pass if one amplifier ended early', lambda p: p.run('stage.sh', *MELODY) != 0 and
     'ended early' in p.out and p.gate() == 'N',
     lambda p: p.amp('35', last_off='no temperature or supply reading'))
case('stage e plays nothing with the approval of another stage', lambda p:
     p.run('stage.sh', 'e', LOUD[2]) != 0 and not p.calls('aplay'))
case('the approval of stage c is none for stage d', lambda p: p.run('stage.sh', 'd', *TONE[1:]) != 0 and
     p.gate() == 'N' and not p.calls('aplay'))
case('stage c does not pass if the level is that of stage d', lambda p: p.run('stage.sh', *TONE) != 0 and
     'level above the plan' in p.out, lambda p: p.write(
         'sys/bus/platform/drivers/q6apm-dai/x/spkprot', 'adsp_gain_q13 4095\nframes 0\nmax_out_ppm_fs 9990\n'))
case('stage c does not pass without a temperature', lambda p: p.run('stage.sh', *TONE) != 0 and
     'does not measure' in p.out and p.gate() == 'N', lambda p: p.amp('34', max_temp_c=0))
case('stage c does not pass without a supply voltage', lambda p: p.run('stage.sh', *TONE) != 0 and
     'does not measure' in p.out and p.gate() == 'N', lambda p: p.amp('34', max_vddp_mv=0))
case('stage c accepts the idle amplifier without readings', tone,
     lambda p: p.amp('35', max_temp_c=-256, max_vddp_mv=0))
case('stage c closes the gate if aplay fails', lambda p: p.run('stage.sh', *TONE) != 0 and
     p.gate() == 'N' and len(p.calls('aplay')) == 1, flag('aplay-fails'))
case('stage c closes the gate if the mixer fails', lambda p: p.run('stage.sh', *TONE) != 0 and
     p.gate() == 'N' and not p.calls('aplay'), flag('amixer-fails'))


def killed(sig):
    def test(p):
        q = tone_started(p)
        was = p.gate()
        q.send_signal(sig)
        q.wait(30)
        q.stdout.close()
        return was == 'Y' and q.returncode != 0 and p.gate() == 'N'
    return test


for sig in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
    case(f'stage c closes the gate on {sig.name}', killed(sig))
for name, args, prep in (
    ('without the approval', TONE[:2], lambda p: None),
    ('without stage b2', TONE, lambda p: (p.r / 'run/a059p-speakers.b2-ok').unlink()),
    ('while a fault is set', TONE, lambda p: p.amp('34', fault=1)),
):
    case('stage c plays nothing ' + name, lambda p, args=args: p.run('stage.sh', *args) != 0 and
         p.gate() == 'N' and not p.calls('aplay'), prep)

# microphones
case('mic-rec records, prints the level, switches off, deletes the file',
     lambda p: p.run('mic-rec.sh', '1', '1') == 0 and 'peak 300  rms 300.0  dc 0.0' in p.out and
     '-D hw:1,2 ' in p.calls('arecord')[0] and p.calls()[-1].endswith(LAST) and
     not list((p.r / 'tmp').iterdir()))
case('mic-rec keeps the file if asked',
     lambda p: p.run('mic-rec.sh', '2', '3', str(p.r / 'keep.wav')) == 0 and
     (p.r / 'keep.wav').stat().st_size == 960044 and any('SWR_MIC4' in x for x in p.calls('amixer')))
for name, prep in {
    'the gate is open': lambda p: p.write(GATE, 'Y\n'),
    'the amplifier driver is not loaded': lambda p: (p.r / GATE).unlink(),
    'an amplifier is on': lambda p: p.amp('34', state='on'),
    'an amplifier is configured': lambda p: p.amp('35', state='configured'),
    'an amplifier has a fault': lambda p: p.amp('35', fault=1),
    'an amplifier is missing': lambda p: (p.r / (AMP % '35')).unlink(),
    'a status file is empty': lambda p: p.write(AMP % '34', ''),
    'something plays': lambda p: p.write(PLAY, 'state: RUNNING\n'),
    'there is no card': lambda p: p.write('proc/asound/cards', '--- no soundcards ---\n'),
}.items():
    case('mic-rec refuses if ' + name, lambda p: p.run('mic-rec.sh', '1', '1') != 0 and not p.calls(), prep)
case('mic-rec refuses a pair the codec cannot run',
     lambda p: p.run('mic-rec.sh', '1', '3') == 2 and not p.calls())
for name, f in (('if arecord fails', 'arecord-fails'), ('if the gate opens meanwhile', 'gate-opens')):
    case(f'mic-rec switches off and deletes the file {name}',
         lambda p: p.run('mic-rec.sh', '1', '1') != 0 and 'peak' not in p.out and
         p.calls()[-1].endswith(LAST) and not list((p.r / 'tmp').iterdir()), flag(f))


def both(p):
    return p.gate(), (p.r / MAXMS).read_text().strip()


def pa(p):
    return (p.r / PA).read_text()


case('app-audio opens the gate without a time limit and makes the sink the default', lambda p:
     p.run('app-audio.sh', 'on') == 0 and both(p) == ('Y', '0') and 'set-default-sink a059p_speakers' in pa(p) and
     any('set-sink-volume a059p_speakers 60%' in x for x in p.calls('su')))
case('app-audio takes a volume up to 100', lambda p: p.run('app-audio.sh', 'on', '101') != 0 and not p.calls() and
     p.run('app-audio.sh', 'on', '100') == 0 and any('a059p_speakers 100%' in x for x in p.calls('su')))
case('app-audio gives applications the two microphones of the phone', lambda p:
     p.run('app-audio.sh', 'on') == 0 and 'device=hw:1,2 source_name=a059p_mic' in pa(p) and
     any('CH1_AMIC1' in x for x in p.calls('amixer')) and any('CH2_AMIC3' in x for x in p.calls('amixer')))
case('app-audio off closes the gate', lambda p: p.run('app-audio.sh', 'on') == 0 and
     p.run('app-audio.sh', 'off') == 0 and both(p) == ('N', '1500') and not (p.r / PA).exists())
case('app-audio closes the gate if PulseAudio fails', lambda p: p.run('app-audio.sh', 'on') != 0 and
     both(p) == ('N', '1500'), flag('su-fails'))
case('app-audio closes the gate if the sink does not appear', lambda p: p.run('app-audio.sh', 'on') != 0 and
     both(p) == ('N', '1500'), flag('no-sink'))
for name, prep in {
    'stage b2 has not passed': lambda p: (p.r / 'run/a059p-speakers.b2-ok').unlink(),
    'an amplifier has a fault': lambda p: p.amp('35', fault=1),
    'the protection is missing': lambda p: p.write('sys/bus/platform/drivers/q6apm-dai/x/spkprot', ''),
}.items():
    case('app-audio refuses if ' + name, lambda p: p.run('app-audio.sh', 'on') != 0 and
         both(p) == ('N', '1500') and not p.calls('su'), prep)


def excluded(p):
    q = tone_started(p)
    ok = p.run('mic-rec.sh', '1', '1') != 0 and 'running already' in p.out
    q.communicate(timeout=30)
    return ok


case('stage c and mic-rec exclude each other', excluded)

jobs = [(sh, *c) for sh in sys.argv[1:] or ['dash'] for c in cases]
with ThreadPoolExecutor(os.cpu_count()) as pool:
    results = list(pool.map(lambda j: run(*j), jobs))
print('\n'.join(text for _, text in results))
failed = sum(not ok for ok, _ in results)
sys.exit(f'{failed} of {len(jobs)} failed' if failed else print(f'{len(jobs)} passed'))
