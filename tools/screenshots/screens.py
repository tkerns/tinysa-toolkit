"""The screens of the user guide and the example readings on them. EVERY READING HERE IS INVENTED.

Each function below makes one or more pictures: it presses the firmware's buttons, fills in readings as
if a measurement had just finished, and lets the firmware draw them. The example is the one of the guide:
a 5 W handheld on 146.52 MHz with 70 dB of attenuation in front of the tinySA.
"""
import random

CLOCK = (2026, 12, 21, 14, 30)            # date and time in the status column
PROFILES = (('Shack 70dB', 70.0), ('Bird 40dB', 40.0))
CARRIER = 146_520_000                     # Hz
INPUT = -33.1                             # dBm, the carrier at the tinySA

# Rows of the Toolkit home screen
BANDS, HARMONIC, PURITY, CALCULATOR, ATTENUATORS, HUNT, RECEIVER = range(1, 8)

SCREENS = []


def screen(function):
    SCREENS.append(function)
    return function


def hz(value):
    """A frequency as the firmware takes it: 64 bits in two registers."""
    return value & 0xFFFFFFFF, value >> 32


def pick_attenuator(fw, button, profile=1):
    """EXT GAIN, then a row of the profile list."""
    fw.press(button)
    fw.call('menu_invoke', profile - 1)   # this list has no title row
    fw.loop()


def spectrum(fw, signals, noise, seed=1):
    """A noise floor with signals as (Hz, dBm, width in Hz), as the sweep result."""
    rng = random.Random(seed)             # the same picture every time
    points = fw.get('setting._sweep_points')
    trace = []
    for i in range(points):
        f = fw.call('getFrequency', i)
        level = noise + rng.gauss(0, 1.6)
        for at, dbm, width in signals:
            level = max(level, dbm - 12 * ((f - at) / width) ** 2 + rng.gauss(0, 0.2))
        trace.append(level)
    fw.set({'measured[0][%d]' % i: v for i, v in enumerate(trace)})
    fw.call('set_marker_index', 0, trace.index(max(trace)))


# ---- Home and forms ----------------------------------------------------------------------------
@screen
def home(fw, shot):
    shot('home', 'The Toolkit home screen')


@screen
def bands(fw, shot):
    fw.press(BANDS)
    shot('bands', 'Band Scan: choosing a band')


@screen
def bands_hf(fw, shot):
    fw.press(BANDS, 1)
    shot('bands-hf', 'Band Scan: the HF bands')


@screen
def calculator(fw, shot):
    fw.press(CALCULATOR)
    fw.set({'rc.dbm': 37.0, 'rc.source': 37.0, 'rc.loss': 70.0, 'rc.target': -30.0})
    fw.call('ui_mode_menu')
    shot('calculator', 'RF Calculator')
    fw.press_waiting(6)
    shot('calculator-note', 'RF Calculator: the note on a calculated result')


@screen
def calculator_keypad(fw, shot):
    fw.press(CALCULATOR)
    fw.press_waiting(2)
    shot('calculator-keypad', 'RF Calculator: entering a power in watts')


@screen
def profiles(fw, shot):
    fw.press(ATTENUATORS)
    shot('profiles-list', 'Attenuator Profiles')
    fw.press(1)
    fw.set({'tkp_dirty': 1})
    fw.call('ui_mode_menu')
    shot('profile-edit', 'Attenuator Profiles: editing a profile')
    fw.press_waiting(1)
    shot('profile-name', 'Attenuator Profiles: typing the name')


# ---- Harmonic Check ----------------------------------------------------------------------------
# Harmonic: result, dB relative to the carrier, noise floor on the same scale
HARMONICS = (('HC_MEASURED', -51.4, -85.0), ('HC_MEASURED', -58.2, -84.0), ('HC_NOT_DETECTED', 0.0, -82.0),
             ('HC_APPROX', -73.1, -81.0))


def harmonic_result(fw, level=INPUT, profile=1):
    fw.press(HARMONIC)
    pick_attenuator(fw, 5, profile)
    fw.call('hc_measure', hz(CARRIER))
    values = {'hc.valid': 1, 'hc.sweeps': 12, 'hc.full': 1, 'hc.in0': level, 'actual_rbw_x10': 100}
    for k, (status, dbc, floor) in enumerate(HARMONICS):
        values.update({'hc.h[%d].status' % k: status, 'hc.h[%d].level' % k: level + dbc,
                       'hc.h[%d].floor' % k: level + floor})
    fw.set(values)
    fw.loop()


@screen
def harmonics_setup(fw, shot):
    fw.press(HARMONIC)
    shot('harmonics-setup', 'Harmonic Check: setup')
    fw.press_waiting(2)
    shot('frequency-keypad', 'Harmonic Check: typing the transmit frequency')


@screen
def ext_gain(fw, shot):
    fw.press(HARMONIC, 5)
    shot('ext-gain-list', 'EXT GAIN: choosing an attenuator')


@screen
def harmonics_confirm(fw, shot):
    fw.press(HARMONIC)
    pick_attenuator(fw, 5)
    fw.set({'hc.state': 'HC_CONFIRM', 'hc.f0': CARRIER, 'hc.f_meas': CARRIER, 'hc.in0': INPUT, 'hc.full': 1})
    fw.loop()
    shot('harmonics-confirm', 'Harmonic Check: AUTO FIND found a signal')


@screen
def harmonics_result(fw, shot):
    harmonic_result(fw)
    shot('harmonics-result', 'Harmonic Check: results')


@screen
def harmonics_distortion(fw, shot):
    harmonic_result(fw)
    values = {'dc.phase': 'DC_DONE', 'dc.ok': 0b11, 'dc.saved_x2': 12, 'dc.step_x2': 20, 'dc.restored': 1,
              'hc.full': 1}
    for k, (dbc, change, result) in enumerate(((-51.4, 0.3, 'DC_STABLE'), (-58.2, -0.4, 'DC_STABLE'),
                                               (0.0, 0.0, 'DC_INCONCLUSIVE'), (0.0, 0.0, 'DC_INCONCLUSIVE'))):
        values.update({'dc.sum[0][%d]' % k: 3 * dbc, 'dc.sum[1][%d]' % k: change, 'dc.result[%d]' % k: result})
    fw.set(values)                        # sum[0]: added over 3 sweeps, sum[1]: the change
    fw.loop()
    shot('harmonics-distortion-check', 'Harmonic Check: result of DIST CHECK')


@screen
def harmonics_overload(fw, shot):
    harmonic_result(fw, INPUT + 30, 2)    # the 30 dB attenuator is missing: only 40 dB
    shot('input-warning', 'Warning: the level at the input is too high')


# ---- Spectral Purity ---------------------------------------------------------------------------
@screen
def purity(fw, shot):
    fw.press(PURITY)
    pick_attenuator(fw, 5)
    fw.set({'sp.span': 0})
    fw.call('hc_measure', hz(CARRIER))
    points = fw.get('setting._sweep_points')
    index = lambda offset: round((offset + 100_000) * (points - 1) / 200_000)
    peaks = ((25_000, -62.4, 0b11111), (-25_000, -63.1, 0b11111), (60_000, -71.8, 0b01010))
    values = {'hc.valid': 1, 'hc.sweeps': 34, 'hc.in0': INPUT, 'hc.full': 1, 'actual_rbw_x10': 10,
              'sp.acquired': 1, 'sp.n': len(peaks), 'sp.ex_lo': index(-12_500), 'sp.ex_hi': index(12_500)}
    for k, (offset, dbc, seen) in enumerate(peaks):
        i = index(offset)
        values.update({'sp.idx[%d]' % k: i, 'sp.level[%d]' % k: INPUT + dbc, 'pp.seen[%d]' % k: seen,
                       'pp.f[%d]' % k: fw.call('getFrequency', i)})
    fw.set(values)
    fw.loop()
    shot('purity-result', 'Spectral Purity: results')
    fw.press(6)
    spectrum(fw, [(CARRIER, INPUT + 70, 1_500)] + [(CARRIER + o, INPUT + 70 + d, 1_500) for o, d, _ in peaks[:2]],
             INPUT + 70 - 78)
    fw.call('set_reflevel', 40.0)         # on the device automatic
    fw.loop(sweep=True)
    shot('purity-spectrum', 'Spectral Purity: SPECTRUM shows the normal spectrum')


# ---- Signal Hunt -------------------------------------------------------------------------------
@screen
def hunt_setup(fw, shot):
    fw.press(HUNT)
    shot('hunt-setup', 'Signal Hunt: setup')


@screen
def hunt_narrow(fw, shot):
    fw.press(HUNT)
    fw.set({'hc.f0': CARRIER})
    fw.call('sh_restart')
    fw.set({'hc.valid': 1, 'hc.sweeps': 57, 'hc.full': 1, 'actual_rbw_x10': 100, 'sh.level': -67.3,
            'sh.peak': -61.2, 'sh.peak_ok': 1, 'sh.floor': -112.0, 'sh.max': -67.3})
    fw.loop()
    shot('hunt-signal', 'Signal Hunt: following one signal')


@screen
def hunt_broad(fw, shot):
    fw.press(HUNT, 2)
    points = fw.get('setting._sweep_points')
    best = round((14_074_000 - 1_800_000) * (points - 1) / 28_200_000)
    fw.set({'hc.valid': 1, 'hc.sweeps': 41, 'hc.full': 1, 'actual_rbw_x10': 1000, 'sh.level': -128.6,
            'sh.peak': -121.9, 'sh.peak_ok': 1, 'sh.max': -78.0, 'sh.n': 8, 'sh.recur': 3, 'sh.best': best,
            'measured[0][%d]' % best: -78.0})
    fw.loop()
    shot('hunt-noise', 'Signal Hunt: noise over a band')


# ---- Receiver Test -----------------------------------------------------------------------------
def receiver(fw, level):
    fw.press(RECEIVER)
    pick_attenuator(fw, 9, 2)
    fw.call('set_level', level + 40.0)


@screen
def receiver_off(fw, shot):
    receiver(fw, -119.0)
    fw.set({'hc.full': 1})
    fw.loop()
    shot('receiver-off', 'Receiver Test: RF off')


@screen
def receiver_on(fw, shot):
    receiver(fw, -119.0)
    fw.press(1)                           # RF ON: in the emulator only
    fw.set({'rx.have': 0b0011, 'rx.meter': 1, 'rx.mark[0]': -119.0, 'rx.mark[1]': -121.0, 'hc.full': 1})
    fw.loop()
    shot('receiver-on', 'Receiver Test: RF on, two results marked')
    fw.press(8)
    shot('receiver-mark', 'Receiver Test: MARK RESULT')


def receiver_setup(fw, frequency, modulation, level):
    """As in the guide "Test a receiver": attenuator, frequency, MOD, level at the radio. RF stays off."""
    fw.press(RECEIVER)
    pick_attenuator(fw, 9, 2)
    fw.call('set_sweep_frequency', fw.p.debug.number('ST_CENTER'), 0, *hz(frequency))
    fw.loop()
    fw.press(*[7] * modulation)           # MOD: from FM 3k, each touch the next one
    fw.call('set_level', level + 40.0)


@screen
def receiver_marine(fw, shot):
    receiver_setup(fw, 156_625_000, 0, -93.0)
    fw.set({'hc.full': 1})
    fw.loop()
    shot('receiver-marine-ready', 'Receiver Test: marine channel 72, ready, RF off')
    fw.press(1)                           # RF ON: in the emulator only
    fw.set({'rx.have': 0b1111, 'rx.meter': 0, 'rx.mark[0]': -118.0, 'rx.mark[1]': -119.0, 'rx.mark[2]': -122.0,
            'rx.mark[3]': -124.0, 'hc.full': 1})
    fw.call('set_level', -124.0 + 40.0)
    fw.loop()
    shot('receiver-marine-results', 'Receiver Test: marine channel 72, four results by ear')


@screen
def receiver_level(fw, shot):
    receiver_setup(fw, 156_625_000, 0, -113.0)
    fw.press_waiting(5)
    shot('receiver-level-keypad', 'Receiver Test: typing the level at the radio')


@screen
def receiver_narrow(fw, shot):
    receiver_setup(fw, 446_000_000, 1, -93.0)
    fw.set({'hc.full': 1})
    fw.loop()
    shot('receiver-narrow-ready', 'Receiver Test: narrow FM on 446.000 MHz, ready, RF off')


# ---- Band Scan ---------------------------------------------------------------------------------
@screen
def band_scan(fw, shot):
    fw.press(BANDS)
    fw.call('menu_invoke', 3)             # 2m
    fw.call('update_rbw')
    spectrum(fw, ((144_390_000, -71.0, 30_000), (145_230_000, -84.0, 30_000), (146_520_000, -58.0, 30_000),
                  (146_940_000, -66.0, 30_000), (147_330_000, -79.0, 30_000)), -101.0)
    fw.loop(sweep=True)
    shot('band-scan', 'Band Scan: the 2 m band')
    fw.call('ui_mode_menu')
    fw.loop()
    shot('band-scan-menu', 'Band Scan: the side menu after a touch')
