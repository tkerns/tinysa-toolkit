"""Runs the compiled FM calculation (toolkit_fm.c) in a CPU emulator on the archived bench traces.

Compiled with the firmware's compiler and options, run on an emulated Cortex-M4 (Unicorn). Nothing here
talks to a tinySA. Usage: see README.md. Ends with an error if a check fails.
"""
import math
import os
import random
import statistics as st
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'screenshots'))
from emulator import tool                                                       # noqa: E402
from unicorn import UC_ARCH_ARM, UC_HOOK_CODE, UC_MODE_MCLASS, UC_MODE_THUMB, Uc  # noqa: E402
from unicorn.arm_const import (UC_ARM_REG_FPEXC, UC_ARM_REG_LR, UC_ARM_REG_R0,    # noqa: E402
                               UC_ARM_REG_R1, UC_ARM_REG_SP, UC_CPU_ARM_CORTEX_M4)

# As USE_OPT and the F303 options in the Makefile
FLAGS = ('-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Og -fno-inline-small-functions '
         '-ggdb -fomit-frame-pointer -falign-functions=16 --specs=nano.specs -fstack-usage '
         '-fsingle-precision-constant -std=c11 -Wall -Wextra -Wundef -Wstrict-prototypes -Wdouble-promotion').split()
STATUS = ('OK', 'NO_CALIBRATION', 'NO_DATA', 'OUT_OF_RANGE', 'LEVEL_CHANGED', 'CARRIER_MOVED', 'SIDES_DIFFER',
          'NOT_A_TONE')
ABOVE, BELOW = 0, 1
DB = 256
DATA = os.path.join(ROOT, 'docs', 'bench-results')
NEW, OLD = '0.8.7/traces/', '0.8.5-0.8.6/'


class Chip:
    """The calculation on an emulated processor."""

    def __init__(self, folder):
        elf = os.path.join(folder, 'fm.elf')
        out = subprocess.run([tool('gcc'), *FLAGS, os.path.join(HERE, 'fm_test.c'), '-o', elf, '-nostartfiles',
                              '-Wl,-Ttext=0x08000000,-Tdata=0x20000000,-Tbss=0x20001000,-e,test_result', '-lm'],
                             capture_output=True, text=True, cwd=folder)
        self.warnings = out.stderr.strip()
        if out.returncode:
            raise SystemExit(self.warnings)
        self.stack = {}
        for name in os.listdir(folder):
            if name.endswith('.su'):
                for line in open(os.path.join(folder, name)):
                    where, size, _ = line.split('\t')
                    self.stack[where.split(':')[-1]] = int(size)
        self.at, self.size = {}, {}
        for line in subprocess.run([tool('nm'), '-S', elf], capture_output=True, text=True).stdout.splitlines():
            p = line.split()
            self.at[p[-1]] = int(p[0], 16) & (~1 if p[-2] in 'tT' else ~0)
            if len(p) == 4:
                self.size[p[-1]] = int(p[1], 16)
        data = open(elf, 'rb').read()
        self.u = u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
        u.mem_map(0x08000000, 0x20000)
        u.mem_map(0x20000000, 0x10000)
        u.mem_map(0xE000E000, 0x1000)
        start, = struct.unpack_from('<I', data, 28)
        for i in range(struct.unpack_from('<H', data, 44)[0]):
            kind, off, addr, _, size = struct.unpack_from('<5I', data, start + 32 * i)
            if kind == 1 and size and addr >= 0x08000000:
                u.mem_write(addr, data[off:off + size])
        u.mem_write(0xE000ED88, struct.pack('<I', 0xF << 20))                   # the FPU on
        u.reg_write(UC_ARM_REG_FPEXC, 0x40000000)
        self.steps = 0

    def call(self, name, a=0, b=0, count=False):
        u = self.u
        u.reg_write(UC_ARM_REG_SP, 0x2000FFF0)
        u.reg_write(UC_ARM_REG_LR, 0x0801FFF1)
        u.reg_write(UC_ARM_REG_R0, a & 0xFFFFFFFF)
        u.reg_write(UC_ARM_REG_R1, b & 0xFFFFFFFF)
        hook = None
        if count:
            u.ctl_flush_tb()                                  # else blocks already translated are not counted
            self.steps = 0

            def step(*_):
                self.steps += 1
            hook = u.hook_add(UC_HOOK_CODE, step)
        u.emu_start(self.at[name] | 1, 0x0801FFF0)
        if hook:
            u.hook_del(hook)
        r = u.reg_read(UC_ARM_REG_R0)
        return r - (1 << 32) if r >> 31 else r

    def sweep(self, dbm):
        assert len(dbm) == 450
        self.u.mem_write(self.at['test_sweep'], struct.pack('<450f', *dbm))

    def ints(self, name, n):
        return struct.unpack('<%di' % n, self.u.mem_read(self.at[name], 4 * n))

    def calibrate(self, dbm, span=100000):
        self.sweep(dbm)
        return STATUS[self.call('test_calibrate', span)]

    def carrier(self):
        return struct.unpack('<i', self.u.mem_read(self.at['test_cal'] + 84, 4))[0]

    def slope(self):
        v = struct.unpack('<42h', self.u.mem_read(self.at['test_cal'], 84))
        return [x / DB for x in v[:21]], [x / DB for x in v[21:]]

    def fill(self, above, below):
        self.call('test_clear')
        for side, sweeps in ((ABOVE, above), (BELOW, below)):
            for s in sweeps:
                self.sweep(s)
                self.call('test_add', side)

    def value(self):
        return dict(zip(('peak', 'up', 'down', 'rms', 'offset'), (x / 1000 for x in self.ints('test_value', 5))))

    def one_side(self, side, sweep, change):
        self.fill(*(([sweep], []) if side == ABOVE else ([], [sweep])))
        return STATUS[self.call('test_one_side', side, round(change * DB))], self.value()

    def result(self, above, below):
        self.fill(above, below)
        status = STATUS[self.call('test_result')]
        return status, dict(self.value(), change=self.ints('test_change', 1)[0] / DB)


def trace(name):
    return [float(line.split(',')[1]) for line in open(os.path.join(DATA, name)) if line.strip()]


failed = 0


def check(text, ok):
    global failed
    failed += not ok
    print('  %-4s %s' % ('ok' if ok else 'FAIL', text))


class Table:
    """The same method written again in Python, without rounding: finds errors in the C code."""

    def __init__(self, dbm):
        top = dbm.index(max(dbm))
        cross = []
        for d in (-1, 1):
            i = top
            while dbm[i + d] > dbm[top] - 10:
                i += d
            cross.append(i + d * (dbm[i] - dbm[top] + 10) / (dbm[i] - dbm[i + d]))
        mid, step = sum(cross) / 2, 100 / 449
        self.t = [[st.mean(v for i, v in enumerate(dbm) if abs((i - mid) * step * s - k) <= 1.5)
                   for k in range(20, 41)] for s in (1, -1)]

    def level(self, side, distance):
        t, k = self.t[side], min(int(distance) - 20, 19)
        return t[k] + (t[k + 1] - t[k]) * (distance - 20 - k)

    def frequency(self, side, level):
        t = self.t[side]
        k = next(i for i in range(20) if t[i] >= level >= t[i + 1])
        d = 20 + k + (t[k] - level) / (t[k] - t[k + 1])
        return 30 - d if side == ABOVE else d - 30

    def values(self, side, dbm, change):
        f = [self.frequency(side, v - change) for v in dbm[:-1]]
        return (max(f) - min(f)) / 2, (2 * st.pvariance(f)) ** .5, st.mean(f)


def simulate(tab, side, dev, tone, offset=0., level=0., noise=0., am=0., jitter=0., q=0.):
    """One zero span sweep: steps of 0.5 dB, the last reading late, as on the tinySA. q: where the steps are."""
    a, p = random.random() * 6.283, random.random() * 6.283
    out = []
    for i in range(450):
        t = (i if i < 449 else 600) / 34850 + random.gauss(0, jitter)
        f = offset + dev * math.sin(6.28318 * tone * t + a)
        v = tab.level(side, 30 - f if side == ABOVE else 30 + f) + level + random.gauss(0, noise)
        v += 20 * math.log10(1 + am * math.sin(6.28318 * tone * t + p))
        out.append(round((v - q) * 2) / 2 + q)
    return out


def both(tab, *a, **k):
    """Four sweeps above and four below. The steps stay in the same place on one side, as in the real traces."""
    out = []
    for side in (ABOVE, BELOW):
        q = random.random() * .5
        out.append([simulate(tab, side, *a, q=q, **k) for _ in range(4)])
    return out


def modulated_calibration(cal, dev):
    """The calibration sweep as it would look with FM on: every reading at another moment of the tone."""
    out = []
    for i in range(450):
        x = min(max(i + dev * math.sin(random.random() * 6.283) * 4.49, 0), 448.999)
        k = int(x)
        out.append(round((cal[k] + (cal[k + 1] - cal[k]) * (x - k)) * 2) / 2 - .125)
    return out


def main():
    random.seed(87)
    folder = tempfile.mkdtemp(prefix='fm-test-')
    chip = Chip(folder)
    check('compiles without warnings ' + chip.warnings, not chip.warnings)

    print('\n1. Calibration on the archived sweeps')
    # carrier: where the IFR was set, from the middle of the sweep
    for name, wanted in ((NEW + '01_CW_CAL.csv', 'NO_CALIBRATION'), (NEW + '01_CW_CAL_NEW.csv', 'OK'),
                         (NEW + '01_CW_CAL_NEW_2.csv', 'OK'), (OLD + '14652_CW_30DBM_BASELINE.csv', 'OK'),
                         (OLD + '146520_CW_REPEAT.csv', 'OK'), (OLD + '446000_CW.csv', 'OK')):
        s = chip.calibrate(trace(name))
        text = '%-40s %s' % (name, s)
        if s == 'OK':
            text += ', carrier %+.2f kHz' % (chip.carrier() / 1000)
        check(text, s == wanted and (s != 'OK' or abs(chip.carrier()) < 250))
    print('     (01_CW_CAL.csv has the carrier 30 kHz off: must be refused)')

    print('\n2. Archived FM traces, one side, level change given (kHz)')
    print('     The report and verify.py use a fitted curve, the C code a table: a small difference is expected.')
    cal = trace(NEW + '01_CW_CAL_NEW_2.csv')
    tab = Table(cal)
    chip.calibrate(cal)
    step = st.mean(trace(NEW + '07_FM25_M50.csv')[:-1]) - st.mean(trace(NEW + '02_FM25.csv')[:-1])
    for name, wanted, change, peak, rms in (('02_FM25', 2.5, 0, 2.41, 2.39), ('03_FM25_REP', 2.5, 0, 2.41, 2.38),
                                            ('04_FM50', 5., 0, 5.08, 4.88), ('06_FM25_3K', 2.5, 0, 2.41, 2.27),
                                            ('07_FM25_M50', 2.5, step, 2.69, 2.55)):
        d = trace(NEW + name + '.csv')
        s, v = chip.one_side(ABOVE, d, change)
        p = tab.values(ABOVE, d, change)
        near = max(abs(v['peak'] - p[0]), abs(v['rms'] - p[1]), abs(v['offset'] - p[2]))
        check('%-12s set %.1f: peak %.2f rms %.2f average %+.2f | verify.py %.2f %.2f | Python check differs %.3f'
              % (name, wanted, v['peak'], v['rms'], v['offset'], peak, rms, near),
              s == 'OK' and near < .003 and abs(v['peak'] - peak) <= .1 and abs(v['rms'] - rms) <= .1)

    print('\n3. Both sides, archived traces without modulation (0.8.5)')
    chip.calibrate(trace(OLD + '14652_CW_30DBM_BASELINE.csv'))
    s, v = chip.result([trace(OLD + '15655_NOISE_M30.csv')] * 4, [trace(OLD + 'SLOPE_MINUS30.csv')] * 4)
    check('%s: peak %.2f rms %.2f offset %+.2f level %+.2f dB' % (s, v['peak'], v['rms'], v['offset'], v['change']),
          s == 'OK' and v['peak'] < .3 and abs(v['offset']) < .15)

    chip.calibrate(cal)

    def run(repeat=20, **k):
        res = []
        for _ in range(repeat):
            res.append(chip.result(*both(tab, **k)))
        mean = {n: st.mean(v[n] for _, v in res) for n in res[0][1]}
        worst = max(abs(v['peak'] - k['dev']) for _, v in res)
        states = {s: sum(r[0] == s for r in res) for s in STATUS}
        return {s: n for s, n in states.items() if n}, mean, worst

    print('\n4. Simulated sweeps on both sides, 20 results each (kHz, dB). Not bench data.')
    tests = [
        ('1.0 kHz', dict(dev=1., tone=1000), .15), ('2.5 kHz', dict(dev=2.5, tone=1000), .15),
        ('5.0 kHz', dict(dev=5., tone=1000), .15), ('2.5 kHz, 3 kHz tone', dict(dev=2.5, tone=3000), .15),
        ('carrier +1 kHz', dict(dev=2.5, tone=1000, offset=1.), .15),
        ('carrier -1.5 kHz', dict(dev=2.5, tone=1000, offset=-1.5), .2),
        ('level -2 dB', dict(dev=2.5, tone=1000, level=-2.), .15),
        ('level +2 dB, carrier +1 kHz', dict(dev=2.5, tone=1000, level=2., offset=1.), .15),
        ('timing jitter 11 us', dict(dev=5., tone=1000, jitter=11e-6), .2),
        ('noise 0.15 dB (about -70 dBm)', dict(dev=2.5, tone=1000, noise=.15), .5)]
    for name, k, limit in tests:
        states, m, worst = run(**k)
        ok = (abs(m['rms'] - k['dev']) < limit and abs(m['peak'] - k['dev']) < limit
              and abs(m['offset'] - k.get('offset', 0)) < .1 and abs(m['change'] - k.get('level', 0)) < .15
              and (states == {'OK': 20} or k.get('noise') and set(states) <= {'OK', 'NOT_A_TONE'}))
        check('%-30s peak %.2f (worst %.2f off) rms %.2f up %.2f down %.2f offset %+.2f level %+.2f %s'
              % (name, m['peak'], worst, m['rms'], m['up'], m['down'], m['offset'], m['change'], states), ok)

    print('\n5. Must not give a number')
    for name, k, wanted in (
            ('level -6 dB', dict(dev=1., tone=1000, level=-6.), 'LEVEL_CHANGED'),
            ('carrier +3 kHz', dict(dev=1., tone=1000, offset=3.), 'CARRIER_MOVED'),
            ('deviation 12 kHz', dict(dev=9.9, tone=1000, offset=1.), 'OUT_OF_RANGE')):
        states, m, _ = run(repeat=10, **k)
        check('%-20s %s' % (name.replace('12', '9.9') + (' + 1 off' if 'dev' in name else ''), states),
              states == {wanted: 10})
    good = both(tab, 2.5, 1000)
    check('three sweeps         ' + chip.result(good[0][:3], good[1])[0], chip.result(good[0][:3], good[1])[0] == 'NO_DATA')
    s = chip.result(good[0], both(tab, 1., 1000)[1])[0]
    check('sides 2.5 and 1.0    ' + s, s == 'SIDES_DIFFER')
    s = chip.result([[-140.] * 450] * 4, [[-140.] * 450] * 4)[0]
    check('no signal            ' + s, s == 'OUT_OF_RANGE')
    spike = [x[:] for x in good[0]]
    spike[1][200] += 3
    s, v = chip.result(spike, good[1])
    check('one bad reading in one sweep: %s peak %.2f' % (s, v['peak']), s == 'OK' and abs(v['peak'] - 2.5) < .3)
    late = [x[:-1] + [x[-1] - 6] for x in good[0]]
    check('the late last reading changes nothing', chip.result(late, good[1]) == chip.result(*good))
    check('calibrate on nothing', chip.calibrate([-100.] * 450) == 'NO_CALIBRATION')
    noise = [-100 + random.gauss(0, 2) for _ in range(450)]
    check('calibrate on noise', chip.calibrate(noise) == 'NO_CALIBRATION')
    print('     Calibrating while the carrier is modulated, 20 tries:')
    for dev in (.5, 1., 2.5, 5.):
        first = second = 0
        for _ in range(20):
            if chip.calibrate(modulated_calibration(cal, dev)) != 'OK':
                first += 1
                continue
            chip.fill(*both(tab, dev, 1000))
            second += STATUS[chip.call('test_confirm')] == 'NO_CALIBRATION'
        check('  FM %.1f kHz: refused by the calibration %d, by the check after it %d' % (dev, first, second),
              first + second == 20 or dev < 1)              # 0.5 kHz is close to one level step
    chip.calibrate(cal)
    for noise in (0., .05, .15):
        accepted = 0
        for _ in range(20):
            chip.fill(*both(tab, 0., 1000, noise=noise))
            accepted += STATUS[chip.call('test_confirm')] == 'OK'
        check('  no FM, noise %.2f dB: accepted %d' % (noise, accepted), accepted >= 18)
    chip.calibrate(cal)

    print('\n6. AM alone, no FM: what it shows (known weakness, not a check)')
    for am in (.02, .05, .1):
        states, m, _ = run(dev=0., tone=1000, am=am)
        print('       AM %2d %%: peak %.2f rms %.2f %s' % (am * 100, m['peak'], m['rms'], states))

    print('\n7. A level change while the sweeps are taken (known limitation of the C code, not a check of it)')
    print('     Order of the sweeps, A above and B below. Spread: average levels of the sweeps of one side.')
    for order in ('AAAABBBB', 'ABABABAB', 'ABBABAAB'):
        for name, level in (('steady', lambda i, n: 0.), ('2 dB step in the middle', lambda i, n: 2. * (i >= 4)),
                            ('1 dB step any time', lambda i, n: 1. * (i >= n)), ('2 dB drift', lambda i, n: 2. * i / 7)):
            offset, spread, passed = [], [], 0
            for _ in range(20):
                q, sides, n = (random.random() * .5, random.random() * .5), ([], []), random.randint(1, 7)
                for i, c in enumerate(order):
                    side = 'AB'.index(c)
                    sides[side].append(simulate(tab, side, 2.5, 1000, level=level(i, n), q=q[side]))
                s, v = chip.result(*sides)
                mean = [[st.mean(x[:-1]) for x in y] for y in sides]
                spread.append(max(max(y) - min(y) for y in mean))
                offset.append(abs(v['offset']))
                passed += s == 'OK'
            print('       %s %-24s false offset up to %.2f kHz, status OK %2d of 20, spread %.2f to %.2f dB'
                  % (order, name, max(offset), passed, min(spread), max(spread)))
            if order == 'ABBABAAB':
                check('  the proposed check (0.5 dB) would %s it' % ('accept' if name == 'steady' else 'refuse'),
                      max(spread) < .5 if name == 'steady' else min(spread) > .5)

    print('\n8. Size')
    own = {n: s for n, s in chip.size.items() if n.startswith('fm_')}
    print('       code %d bytes: %s' % (sum(own.values()), ', '.join('%s %d' % x for x in sorted(own.items()))))
    print('       stack of each function:', ', '.join('%s %d' % x for x in chip.stack.items() if x[0].startswith('fm_')))
    print('       memory: calibration %d, both sides %d bytes' % (chip.size['test_cal'], chip.size['test_side']))
    chip.fill(*good)
    chip.call('test_result', count=True)
    print('       one result: %d instructions' % chip.steps)

    print('\n%s' % ('%d CHECKS FAILED' % failed if failed else 'All checks passed.'))
    return failed != 0


if __name__ == '__main__':
    sys.exit(main())
