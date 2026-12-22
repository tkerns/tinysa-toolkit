# Toolkit screens

The Toolkit is a set of task oriented screens on top of the unchanged tinySA firmware: you pick
what you want to measure, the firmware sets up the spectrum analyzer for it. The classic
interface stays complete and unchanged.

## Navigation

```
Classic main menu (level 0)          MODE screen
  ... MODE, TOOLKIT  ───────┐          ... Calibration Output, tinySA Toolkit ──┐
                            v                                                   v
                 Toolkit home (level 1, full screen)
                   tinySA Toolkit 0.8.7
                   Band Scan  >
                   Harmonic Check  >             -> Harmonic Check (below)
                   Spectral Purity >             -> Spectral Purity (below)
                   RF Calculator   >             -> RF Calculator (below)
                   Attenuator Profiles >         -> Attenuator Profiles (below)
                   Signal Hunt     >             -> Signal Hunt (below)
                   Receiver Test   >             -> Receiver Test (below)
                   Start with: Toolkit Home      -> cycles Toolkit Home, Classic analyzer,
                                                    Last tool (Startup & Session Memory, below)
                   < Classic analyzer            -> classic main menu
                            |
                 BANDS (receive only; also BAND in Signal Hunt BROAD)
                   HF bands  >   ->  HF bands: All HF, 160m .. 30m, 20m - 10m >
                   6m, 2m, 1.25m, 70cm, 23cm
                   Marine, WX, GMRS, Air  >
                   < BACK
                            |  select a band
                 Sweep, full screen. Touch or jog press opens the side menu:
                   <band name>
                   < BANDS        -> the band list it came from
                   TOOLKIT HOME   -> Toolkit home
```

- Touch and the jog switch work everywhere (the upstream menu code handles both).
- **TOOLKIT** is the last button of the classic main menu, **tinySA Toolkit** the last row of the
  MODE screen. Both are added at the end, so the numbers of the existing buttons, which the USB
  `menu` command uses (`menu 3` = FREQUENCY), do not change.
- From the signal generator (via MODE), entering the Toolkit switches to spectrum analyzer mode
  first, as MODE > Spectrum Analyzer does: the generator output and the calibration output go off.
- **Classic analyzer** is only on the Toolkit home; every tool leaves through TOOLKIT HOME. Leaving
  Harmonic Check, Spectral Purity, Signal Hunt or Receiver Test loads the defaults (as PRESET >
  LOAD DEFAULTS: normal spectrum analyzer, no harmonic bands, delta markers, zero span or generator
  mode) and clears EXTERNAL GAIN, so the classic interface starts clean. Calibration, presets and
  what the tools remember are kept. Band Scan is a normal sweep already: its band stays. Opening
  and closing the Toolkit home without a tool changes nothing in analyzer mode.
- Startup screen: Startup & Session Memory, below.

## Band Scan

Selecting a band:

1. Refuses a band above 800 MHz (23cm) when ULTRA mode is off, with the message
   "CONFIG > MORE > ENABLE ULTRA". Nothing is changed in that case.
2. Loads the defaults, as PRESET > LOAD DEFAULTS (`reset_settings(M_LOW)`): spectrum analyzer
   low input mode (generator muted), auto RBW, auto attenuation, auto reference level, traces,
   markers, averaging and limits reset, LO output off. Saved presets, the startup preset, the
   configuration and the calibration are not changed.
3. Switches the calibration output off (as LOAD DEFAULTS).
4. Sets EXTERNAL GAIN to 0 dB. Upstream's `reset_settings()` keeps the external gain (the reset is
   commented out in `sa_core.c`), so without this an attenuator correction entered for an earlier
   measurement would silently shift every level. Enter it again (LEVEL > EXTERNAL GAIN) when an
   attenuator is used.
5. Sets START and STOP to the band.

With ULTRA mode on, `reset_settings()` computes the frequency limit (`update_min_max_freq()`) for
ULTRA mode before the band is set, so the 23cm stop frequency of 1300 MHz is accepted. It sets
STOP to 800 MHz itself, which the band then replaces.

The ranges are receive scan ranges for the spectrum analyzer only. They are not a statement of
authorised transmit frequencies (privileges depend on licence class and segment), and the
Toolkit never uses them for the signal generator.

| Preset | Scan range | Basis (US) |
|---|---|---|
| All HF | 1.8 - 30 MHz | |
| 160m | 1.8 - 2.0 MHz | 47 CFR 97.301 |
| 80m | 3.5 - 4.0 MHz | 97.301 (80m and 75m) |
| 60m | 5.33 - 5.41 MHz | 97.301 lists 5.3515 - 5.3665 MHz (amended Jan 2026); the range also covers the older five channels 5.3305 - 5.4065 |
| 40m | 7.0 - 7.3 MHz | 97.301 |
| 30m | 10.1 - 10.15 MHz | 97.301 |
| 20m | 14.0 - 14.35 MHz | 97.301 |
| 17m | 18.068 - 18.168 MHz | 97.301 |
| 15m | 21.0 - 21.45 MHz | 97.301 |
| 12m | 24.89 - 24.99 MHz | 97.301 |
| 10m | 28.0 - 29.7 MHz | 97.301 |
| 6m | 50 - 54 MHz | 97.301(a) |
| 2m | 144 - 148 MHz | 97.301(a) |
| 1.25m | 222 - 225 MHz | 97.301(a); 219 - 220 MHz (point to point digital only) left out |
| 70cm | 420 - 450 MHz | 97.301(a) |
| 23cm | 1240 - 1300 MHz | 97.301(a); needs ULTRA mode |
| Marine VHF | 156.0 - 162.05 MHz | USCG NAVCEN channel table: 156.050 (ch 1A) to 162.025 (AIS 2) |
| NOAA Weather | 162.375 - 162.575 MHz | NWS: 7 channels 162.400 - 162.550, half a channel margin |
| GMRS | 462.5 - 467.75 MHz | 47 CFR 95.1763: 462.550 - 462.725 and 467.550 - 467.725 (repeater outputs and inputs) |
| Aviation (AM) | 118 - 137 MHz | FAA AC 90-50D: 118.000 - 136.975 MHz voice band |

Sources: https://www.law.cornell.edu/cfr/text/47/97.301 ,
https://www.ecfr.gov/current/title-47/chapter-I/subchapter-D/part-95/subpart-E/section-95.1763 ,
https://www.navcen.uscg.gov/us-vhf-channel-information , https://www.weather.gov/nwr ,
https://www.faa.gov/documentlibrary/media/advisory_circular/ac90-50d.pdf (checked 2026-12-19).

## Harmonic Check

Measures the 2nd to 8th harmonic of a transmitter relative to its fundamental, in dBc. For
transmitter testing on the bench: an unmodulated carrier into an attenuator, the attenuator into
the tinySA. It is a measurement aid, not a compliance test: there are no pass/fail indications.

### Screens and controls

The results page takes the 400 pixels left of a side menu:

```
+------------------------------------------+----------+
| HARMONIC CHECK                       RUN |HARMONICS |
| 146.5200 MHz            (large)          | HOLD     |  RUN while held, USE THIS to confirm,
| Fundamental at input: -27.4 dBm          | FUND FREQ|  STOP FIND while searching
| At the source: +12.6 dBm (EXT GAIN -40)  | AUTO FIND|
| H   Frequency    Level (dBc)             |DIST CHECK|
|                                          | EXT GAIN |  -40.0dB
| H2  293.041 MHz  -63.4 dBc  ======       | SPECTRUM |
| H3  439.562 MHz  ~-78.2 dBc ==           | TOOLKIT  |
| H4  586.083 MHz  N/D  (thr. -82 dBc)     | HOME     |
| H6  879.124 MHz  needs ULTRA             |          |
| RBW 3.0 kHz   bands +/-100 kHz   sweep 12|          |
| warning line, protection line            |          |
+------------------------------------------+----------+
```

1. **Entry** (Toolkit home > Harmonic Check) loads the defaults as Band Scan does and sets
   EXTERNAL GAIN to 0 dB, so no earlier attenuator correction applies unseen.
2. **Fundamental**, either:
   - **FUND FREQ**: typed on the standard frequency keypad; the measurement starts at once.
   - **AUTO FIND**: a wide sweep (1.5 - 800 MHz, 1.5 - 1350 MHz with ULTRA) takes the strongest
     signal, a second sweep of +/-2 MHz around it fixes its frequency (to about 1 kHz). The
     result is shown with its level and must be confirmed with **USE THIS** before anything is
     measured; AUTO FIND searches again, FUND FREQ takes a typed frequency instead. Signals
     below -60 dBm at the input are not taken. The first sweep of each step is not used (it may
     have started before the settings changed).
3. **Measurement**: as upstream's MEASURE > HARMONIC (below), one result per sweep.
   **HOLD** freezes the sweep and the results (header shows HOLD), **RUN** continues.
4. **EXT GAIN** opens the upstream EXTERNAL GAIN keypad. It is named as upstream names it, with
   its sign: a 40 dB attenuator is -40 dB. The dBc values do not depend on it; the source level
   does. Its value is always on the page.
5. **DIST CHECK** runs the analyzer distortion check (below). During it the first button is
   **CANCEL CHECK**, afterwards **LIVE** leaves the result and measures again.
6. **SPECTRUM** closes the side menu and shows the normal spectrum, with upstream's harmonic
   markers. A touch or a jog press opens the side menu, and with it the results page, again.
   Touching the results page (outside the side menu) or moving the jog past the last button
   also shows the spectrum, as everywhere in the upstream menus.
7. **TOOLKIT HOME** leaves Harmonic Check: a HOLD or a distortion check ends, the analyzer goes
   back to its defaults (no harmonic bands or markers). After a USB `menu` command the tool ends
   too, but the settings stay, since the command may have set them.

The setup and search screens show instructions only. The level lines ("Fundamental at input",
"At the source") are drawn from the CONFIRM screen on, when there is a frequency.

### Measurement

It reuses upstream's MEASURE > HARMONIC (`M_IMD`, set up in `ui.c` `menu_measure_acb()`):

- **Bands**: upstream's multi band sweep (`setting.bands[]`, `update_bands()`): band 0 is the
  fundamental +/-100 kHz, band n-1 the n-th harmonic +/-100 kHz. Bands above the analyzer's
  frequency limit are not swept and show "needs ULTRA" (ULTRA off) or "out of range".
- **Markers**: marker 0 follows the strongest signal; after every sweep upstream moves delta
  markers 1..7 to the peak nearest n times the fundamental (`sa_core.c`, `search_maximum()`),
  and switches off those that find no peak at least 5 dB (`setting.noise`) above its
  surroundings.
- **Differences to upstream**: no averaging (upstream averages 4 sweeps): a carrier that is
  switched off would fade out of an average over several sweeps, here it clears the results at
  the next sweep. And the checks below.

Checked every sweep:

- **Fundamental**: marker 0 must be in band 0 (beyond point 10, where upstream starts its
  harmonic search) and at least 20 dB above that band's noise floor. Otherwise the page shows
  "FUNDAMENTAL NOT FOUND: no harmonic results", the harmonic rows lose their levels, and the
  harmonic markers are switched off: no stale values. The first sweep after the setup is not
  used ("Measuring ...").
- **Centring**: the bands are centred on n times the set frequency. If the measured fundamental
  is so far off that the 8th harmonic would be more than 75 kHz from its band centre (9.4 kHz at
  the fundamental), the bands are set up again around it. Decided on an average over the sweeps, at
  least 4, so FM does not trigger it (0.8.7).
- **Noise floor** of each band: the median of its points (found by bisection, no buffer). A CW
  harmonic covers only a few of the about 56 points of a band, so it does not move the median.
- **Harmonic**: measured when upstream found its peak and it is at least 10 dB above the floor;
  6 to 10 dB above the floor it is shown as approximate, with "~". Otherwise it is **N/D**
  (not detected) with the estimated detection threshold, "thr.": the floor + 6 dB, relative to
  the fundamental. That is the level a harmonic would have needed to be seen in this sweep; it is
  an estimate, not a guaranteed upper limit of the harmonic.
- A level measured in the analyzer's LO harmonic mode (above `config.harmonic_start`, if set
  lower than the ULTRA limit) is marked "*": less sensitive and less accurate.

### Input level warnings

The page shows the measured fundamental at the input connector, and at the source when EXT GAIN
is set. That is the fundamental only: other signals, and anything outside the measured bands,
add to the total power at the input. Warnings, from the tinySA Ultra specification
(+6 dBm absolute maximum at 0 dB attenuation, 0 dBm suggested maximum, below -25 dBm for best
measurements), kept conservative:

| Fundamental at the input | Warning |
|---|---|
| +6 dBm or more | red: above the absolute maximum |
| 0 dBm or more | red: above the suggested maximum, add attenuation |
| -10 dBm or more | red: near the suggested maximum, add attenuation |
| -25 dBm or more | amber: the analyzer may add its own harmonics |

With a warning the page also says that the software cannot protect the input: it sees a level
only after it has reached the input.

### Limits

- **The analyzer's own harmonics.** A strong input makes harmonics in the tinySA itself. The
  specification gives no figure for them (70 dB spur free dynamic range at 30 kHz RBW, 1 dB
  compression at -1 dBm); readings below roughly -60 to -70 dBc may come from the analyzer. Keep
  the fundamental below -25 dBm at the input, and use DIST CHECK (below).
- **Unmodulated carrier.** With FM the n-th harmonic has n times the deviation and reads low in
  the few kHz RBW.
- **Frequency range.** Without ULTRA nothing above 800 MHz: 2 m gives H2 - H5, 70 cm none.
  With ULTRA up to the analyzer limit (23 cm: H2 - H4).
- **Accuracy.** dBc values depend on the analyzer's frequency response calibration over a wide
  range (GHz for UHF), and the ULTRA path above 800 MHz is less accurate. Check against a
  reference (IFR 1600) before relying on it.
- **Fundamental within about +/-60 kHz** of the set frequency: further off it is outside
  band 0 or too close to its edge, and the page says the fundamental is not found.
- **Sweep time** about one second per result (8 bands of 200 kHz at a few kHz RBW); not measured
  on the device yet.

### Analyzer distortion check (DIST CHECK)

Harmonics made in the analyzer's own front end depend on the level at its mixer; harmonics of
the transmitter do not. With 10 dB more input attenuation, an analyzer-made 2nd harmonic drops
about 10 dB relative to the fundamental (a 3rd about 20 dB), while a harmonic present at the
input keeps its dBc value (the analyzer corrects its levels for the attenuation).

Available while a measurement is running and its fundamental is valid:

1. Saves the attenuation (value, auto/manual, step switch), then fixes it at its current value
   (manual), so automatic attenuation cannot change it during the check.
2. Step: 10 dB, or what is left up to the 31.5 dB maximum. It never lowers the attenuation (that
   would put more signal into the mixer). Refused with less than 6 dB of range left ("add
   external attenuation"), and with the LNA on.
3. Baseline: 1 settling sweep, then 3 sweeps averaged. Test: attenuation + step, 2 settling
   sweeps, 3 sweeps averaged. Same bands and RBW; only the attenuation changes. About 9 sweeps.
4. Restores the attenuation, then shows the result (header CHECK RESULT) until **LIVE**.

Each harmonic, by its dBc change d (test minus baseline):

| Result | Rule | Meaning |
|---|---|---|
| **stable** | \|d\| <= 1.5 dB | consistent with a harmonic present at the input. Not proof: an attenuator, cables or an amplifier stage can make harmonics too |
| **SUSPECT** | d <= -0.3 x step (-3 dB for 10 dB) | suspected analyzer distortion, not proof |
| **inconclusive** | anything else, or not clearly measured (10 dB over its floor) in every sweep of both phases | no statement. A harmonic that drops below the detection threshold with the step is inconclusive, never "analyzer" |

The whole check is inconclusive when the corrected fundamental moves more than 1.5 dB within a
phase or between the phases, or the fundamental is lost in any sweep.

Restoring: through upstream's `set_attenuation()` with the saved value, which marks the settings
dirty, so the first point of the next sweep writes the attenuator (PE4302) and recalculates the
level correction; then the auto/manual flag is set back, and automatic attenuation continues
from the saved value. That happens on every way out: end of the check, CANCEL CHECK, a lost
fundamental, FUND FREQ, AUTO FIND, EXT GAIN, TOOLKIT HOME. The check notices an
attenuation changed elsewhere (a USB command, after each sweep): it then stops and keeps that
new setting ("not restored"). SPECTRUM is allowed during the check. The attenuation is not saved
in flash, so a power cycle also ends it.

Limits: 10 dB more attenuation raises the noise floor 10 dB, so a harmonic needs about 20 dB
over its floor to be compared; weaker ones come out inconclusive. Strong inputs that already use
more than 25.5 dB of attenuation cannot be checked (add external attenuation).

## Spectral Purity

The strongest unwanted signals close to a carrier: PLL reference spurs, hum and noise
sidebands, synthesizer products. It is the second mode of the Harmonic Check page and shares
its fundamental entry (FUND FREQ, AUTO FIND + USE THIS), level lines and warnings, HOLD/RUN,
EXT GAIN (cleared on entry), SPECTRUM and TOOLKIT HOME. The fifth button is
**SPAN** (200 kHz, 2 MHz, 20 MHz total, centred on the carrier) instead of DIST CHECK.

```
SPECTRAL PURITY                     RUN | PURITY   |
146.5200 MHz             (large)        | HOLD     |
Fundamental at input: -30.3 dBm         | FUND FREQ|
EXT GAIN 0 dB: no attenuator correction | AUTO FIND|
#  MHz        Offset      dBc    Seen   | SPAN 2MHz|
1  146.5450   +25.0 kHz   -58.2  5/5    | EXT GAIN |
2  146.4950   -25.0 kHz   -59.0  2/5    | SPECTRUM |
3  No additional peaks detected.        | TOOLKIT  |
Carrier excluded -35.6 kHz .. +35.6 kHz |          |
RBW 10.0 kHz   span 2 MHz   sweep 12
dBc: relative to the carrier. No pass/fail.
Includes the analyzer's own phase noise and spurs.
```

Measurement, every sweep (one plain sweep of 450 points, automatic RBW: about 1 kHz at 200 kHz,
10 kHz at 2 MHz, 100 kHz at 20 MHz):

1. **Carrier.** Right after a setup (USE THIS, FUND FREQ, SPAN) the strongest point within
   +/-10 % of the span around the given frequency. After that the carrier is *locked*: it is only
   searched within +/-3 points (at least one RBW) of where it was in the last valid sweep, so a
   slow drift is followed and a jump to a signal further away is not.
   What the lock does not catch: at the setup the strongest signal within +/-10 % of the span is
   taken (check the frequency shown); once locked, a different signal inside the +/-3 point
   window (for example the carrier switched off with a spur or another transmitter right next
   to it) is accepted as the carrier if it is 20 dB above the floor. The lock follows frequency
   only, not level or identity. It must be 20 dB above the noise
   floor (median of the sweep), else "CARRIER NOT FOUND: no results" and nothing is shown. A
   carrier more than 1/10 of the span off centre gets the sweep set up again around it (lock kept).
2. **Excluded zone.** The carrier +/-5 RBW (filter skirt), then further out on each side as long
   as the skirt keeps falling (a rise of more than 1 dB ends it: a peak on the skirt) and is above
   the detection level. That skirt follow is limited to 1/10 of the sweep per side; the line
   "Carrier excluded -a .. +b" gives the actual boundaries, amber with "(skirt limit hit)" when
   the limit was reached.
3. **Peaks.** The 6 strongest peaks outside that zone: a peak rises 5 dB above the last minimum
   and falls 5 dB again (upstream's default peak margin) and is at least 6 dB above the noise
   floor. Shown strongest first with frequency (100 Hz), signed offset and dBc. Fewer than 6:
   "No additional peaks detected." That is not a statement that everything else is below some
   level.
   **Seen** (since 0.6.0, peak persistence): in how many of the last 5 valid sweeps, this one
   included, a peak was found within 2 sweep points of the same frequency; a peak on the screen
   therefore shows 1/5 or more (1/5: new in this sweep). Seen in 3 or more: *recurring*, white.
   Fewer: *unconfirmed*, grey but still listed (an intermittent signal, or noise that just
   crossed the detection level). Up to 8 peaks are followed; a new one replaces the one seen
   least often, never one found in the same sweep (the first 0.6.0 build gave a new peak no
   entry once noise peaks had taken all 8, and showed it as 0/5). The count starts again with
   every setup (USE THIS, FUND FREQ, SPAN, re-centring); sweeps without a carrier are not counted.
4. **Limits of the span.** Near 1 MHz or the top of the frequency range the sweep is cut; the
   footer then shows the actual range in amber, "(cut)".

Limits:
- The analyzer's own phase noise and spurs are in the measurement and cannot be told apart from
  the transmitter's; spur removal stays at upstream's default.
- Unmodulated carrier: modulation sidebands show up as peaks.
- At 20 MHz the 100 kHz RBW raises the noise floor about 20 dB over the 2 MHz span.
- No regulatory pass/fail.
- The peak detector (`tk_peaks()`), the carrier lock (`tk_track()`) and peak persistence
  (`pp_*()`) in toolkit.c are shared with Signal Hunt.

## Signal Hunt

Finding a signal (a transmitter, an interfering carrier) or a noise source (power line,
switching supply) by its level: big digits, a strength bar, peak hold and the difference from
the peak, which is the number to watch while turning a directional antenna or walking around.
A third mode of the Harmonic Check page: same header, EXT GAIN profiles, SPECTRUM, HOLD/RUN,
warnings; it has its own side menu.

```
SIGNAL HUNT                         RUN | HUNT     |
146.5200 MHz                   tracking | HOLD     |
-47.3  dBm      (3x size, "at the input")| MODE NARROW / BROAD
[=============|=====---------------]    | FREQ / BAND
-120                                -20 |
From peak  -6.1 dB (2x)    Peak -41.2   | AUTO FIND / CUSTOM RANGE
Floor -112.0 dBm, signal +64.7 dB       | SPAN 200 kHz / ZERO
At the source: -7.3 dBm  (Bird 40dB -40.0 dB)| RESET PEAK
RBW 10.0 kHz  span 200 kHz  ATT 0.0 dB  sweep 12 | TONE
Level: strongest point at the signal, at input.  | EXT GAIN, SPECTRUM,
Auto attenuation and warnings do not protect it. | TOOLKIT HOME
```

**NARROW** (one signal): FREQ (keypad) or AUTO FIND (strongest signal, confirm with USE THIS).
- A 200 kHz sweep of 101 points around the signal (fewer points than the usual 450: faster
  updates); automatic RBW, which the footer shows (about 10 kHz).
- A detection is the strongest point near the reference frequency, 6 dB above the noise floor
  (median of the sweep): +/-10 % of the points while searching, +/-3 points (at least 1 RBW)
  once confirmed (`tk_track()`, Spectral Purity's carrier lock).
- **Confirmed** only after 3 detections in a row, each within 3 points of the one before. Noise
  peaks jump from sweep to sweep and do not get there; until then the page shows "NOT DETECTED"
  with the floor, and there is no level, no peak and no tone. One sweep without a detection
  ends the confirmation.
- The **reference frequency** is the one typed or found with AUTO FIND, and later the last
  confirmed one. Only a confirmed signal moves it: when the signal goes, the search stays where
  it was and finds the signal there when it comes back. (In the first 0.6.0 build every noise
  detection moved it: with the IFR off it wandered from 146.520 to 146.542 MHz and the returning
  signal was outside the search.) More than 50 kHz off centre, the sweep is set up again around
  the confirmed signal.
- The level is its peak point, at the input connector. Like Spectral Purity's lock it follows
  frequency, not identity: a stronger signal within the window is followed instead.
- **SPAN ZERO** (optional, for the fastest updates): one frequency, RBW set to 10 kHz (zero span's
  automatic RBW would be 600 kHz), the strongest of the 101 time samples of a sweep. No tracking
  and no noise floor reference, so no "not detected": the page says so.

**BROAD** (noise over a range): BAND (the band menus: All HF, 160m .. 10m, VHF/UHF bands,
services) or CUSTOM RANGE (start, then stop; 1 MHz up to the analyzer maximum).
- The reading is the median of the sweep points (450, automatic RBW), converted to dBm/Hz as
  upstream's noise marker does (plot.c): minus 10 log10(RBW in Hz), plus the RBW filter's noise
  correction. Labelled an **estimate of the median noise spectral density, not total noise power**.
- Stations on less than half of the points do not move the median; a busy band does (pick a
  quiet part of it, or a custom range). The analyzer's own noise floor is the lower limit of what
  can be read; more attenuation raises it.
- Peaks above the median (6 dB, `tk_peaks()`) are counted with peak persistence: the strongest
  recurring one (seen in 3 of the last 5 sweeps) is shown with its frequency and level, and
  "recurring/all peaks" of the sweep; unconfirmed ones are counted, not hidden.

**Peak hold and "from peak".** RESET PEAK clears it. It is also reset, with "Peak reset: ...
changed." in the footer, when the range (a new setup, re-centring), the RBW, EXT GAIN or the
attenuation (LNA included) changes: readings taken with different settings are not compared.
Near a strong transmitter auto attenuation can step and reset the peak; a fixed attenuation
(classic LEVEL menu) avoids that.

**Bar**: -120 to -20 dBm (NARROW), -170 to -70 dBm/Hz (BROAD), the peak as a white mark.

**TONE** (audio output): 300 Hz at the left end of the bar, 90 Hz higher per 13 pixels (about
3.4 dB), up to 2910 Hz; silent without a valid reading and on HOLD; it keeps sounding while the
spectrum is shown. It uses upstream's PWM beep output (`pwm_start()`): a hook in `sweep()`
(sa_core.c) keeps the audio in PWM mode while the tone is on, instead of switching it back to the
DAC every sweep; leaving the page or TONE off gives the audio back. LISTEN is not integrated.

**Warnings**: from the strongest point of the sweep at the input (not only the hunted signal),
the same limits as Harmonic Check. Auto attenuation and the warnings do not protect the input.

Not included (flash): the trend graph.

## Receiver Test

Receiver sensitivity tests as in the ham club handout (`tiny-sa-testing.pdf`): a known level into
the antenna connector, lowered until 12 dB SINAD (FM) or 10 dB S/N (SSB/CW), the squelch
threshold and the minimum discernible signal (MDS). The tinySA is the signal source: upstream's
low output generator (`M_GENLOW`, `set_level()`, its modulation). The fourth mode of the
Harmonic Check page, with its own side menu.

```
RECEIVER TEST                        RF ON | RX TEST     |
146.5200 MHz   FM 1 kHz +/-3 kHz           | RF ON  [x]  |
-118.0  dBm   (3x size, "nominal, at the radio") | LEVEL -1 dB |
0.28 uV across 50 ohm                      | LEVEL +1 dB |
Generator output -78.0 dBm, Bird 40dB -40.0 dB | STEP 1 dB |
Step 1 dB   range -155.0 .. -58.5 dBm at the radio | LEVEL TYPE
Nominal at the radio. meter: measured; ear, seen: judged | FREQ |
12 dB SINAD  -119.5 dBm  0.24 uV  meter    | MOD FM 3k   |
Sq. opens    -121.0 dBm  0.20 uV  seen     | MARK RESULT |
Sq. closes   --                            | EXT GAIN    |
MDS          --                            | TOOLKIT HOME
Never key the radio: TX power would hit the tinySA.
Leak check: cable off, the radio must not hear it.
Calculated levels, not a verified RF level.
```

- **Entry** (Toolkit home > Receiver Test): generator mode with **RF off**, EXTERNAL GAIN cleared
  (as the other pages), the last test frequency (first 146.520 MHz) and modulation, and -73 dBm
  (S9) at the radio to start from.
- **RF ON** is the only way the output goes on. RF goes off when the frequency, the modulation or
  EXT GAIN changes, here or over USB (checked on every pass of the sweep loop), when EXT GAIN or
  FREQ is pressed (before anything changes), and when the tool is left: TOOLKIT HOME
  also goes back to the analyzer. Left any other way (a USB mode or `menu` command), RF goes off
  and nothing else is touched.
- **Levels** are set and shown as the **nominal level at the radio**: generator output + EXT GAIN
  (an attenuator profile: a 40 dB attenuator is -40). LEVEL -/+ step by 1, 3 or 10 dB (STEP) and
  leave RF as it is; LEVEL TYPE uses upstream's output level keypad (at the radio, EXT GAIN taken
  off as upstream does). The volts are RMS across 50 ohm, as receiver data sheets give them
  (-113 dBm = 0.50 uV). The reachable range at the radio is the generator's own range
  (`level_min()` .. `level_max()`, with its output calibration) plus EXT GAIN; at either end the
  line says LIMIT. The tinySA alone goes down to about -115 dBm, so the usual sensitivity levels
  need an external attenuator, as in the handout.
- **MOD** cycles four presets: CW (10 dB S/N and MDS with SSB/CW receivers), FM 1 kHz tone with
  +/-3 kHz deviation (25 kHz channels), FM 1 kHz +/-1.5 kHz (12.5 kHz channels), AM 1 kHz 30 %.
  FM is upstream's adjustable FM (`MO_WFM`, deviation and tone frequency set); the deviation is
  nominal, check it with a deviation meter (the IFR 1600 has one).
- **MARK RESULT** stores the level now as a result, only with RF on: 12 dB SINAD (10 dB S/N with
  CW) read on a **meter**, or judged **by ear**; squelch opens and squelch closes (**seen** on the
  radio, two separate results, their difference is the squelch hysteresis); MDS (**by ear**).
  A result read on a meter is drawn in white as "meter"; thresholds judged by ear or seen on the
  radio stay grey ("by ear", "seen"), so a subjective threshold never looks like a measurement.
  CLEAR RESULTS empties the table. A change of frequency, modulation or EXT GAIN clears the
  results too ("Results cleared: setup changed."): they belong to one setup.

Limits:
- The levels are **calculated**, not measured: the generator's output calibration plus the
  attenuator value entered. A verified level needs a calibrated receiver or service monitor.
- Leakage: at these levels the signal can leak from the tinySA, its cables or reach an HT's case
  directly. With the cable unplugged (or the attenuator terminated) the radio must not hear it,
  otherwise the result is not valid. Shielding and good cables matter.
- Never key the radio while it is connected: its transmit power would go into the generator
  output. A warning only; software cannot prevent it.
- SINAD and S/N are read on an external meter or by ear; the tinySA does not measure the audio.
- Validation: compare results with the IFR 1600's generator on the same radio: `docs/receiver-sensitivity-validation.md`.

User guide: `docs/user-guide/test-a-receiver.md`. Listening examples: `docs/audio/`.

## RF Calculator

A mathematical utility for power, voltage and attenuator arithmetic at 50 ohm. It reads and
changes no analyzer setting: no frequency, level, attenuation or EXTERNAL GAIN, no RF output, no
calibration. Its values live in RAM only and are lost at power off.

```
RF CALCULATOR (math only, 50 ohm)
Power      0 dBm                     touch: enter dBm
  = power  1mW                       touch: enter W (keys m, u)
  = 50 ohm 223.6mV RMS               touch: enter V RMS (keys m, u)
Source     +40.0 dBm (10W)           touch: enter dBm
Atten loss 40.0 dB                   touch: enter dB, positive
= Est. input +0.0 dBm                result (teal)
Wanted input -30.0 dBm               touch: enter dBm
= Atten needed 70.0 dB               result (teal)
< BACK
```

- **Power converter** (first three rows): enter a power in dBm, W or V RMS; the other two follow.
  P = 10^(dBm/10) mW, U = sqrt(P x 50 ohm), the formulas of upstream's unit conversions
  (`plot.c`). Units are chosen automatically with upstream's SI formatting: W, mW, uW (drawn as
  micro), kW, and the same for V.
- **Attenuator arithmetic**: estimated analyzer input = source - attenuator loss; attenuation
  needed = source - wanted input ("none" when the source is already at or below it).
- **Loss is positive**: a 40 dB attenuator is entered as 40. The analyzer's EXTERNAL GAIN for the
  same attenuator is -40 (signed gain); the calculator does not set it.
- Touching a result shows "Calculated estimate, not a guarantee of input safety or attenuator
  rating": the estimate ignores cable loss, attenuator tolerance and the attenuator's own power
  rating, which has to be checked separately (10 W into a 40 dB attenuator needs a 10 W rated one).
- Entries outside -200 .. +200 (and powers or voltages of 0 or less) are ignored.
- The keypads use four new keypad modes (`KM_TK_DBM`, `KM_TK_WATT`, `KM_TK_VOLT`, `KM_TK_LOSS`,
  added at the end of upstream's list in `ui.c`). Upstream's `set_numeric_value()` has no case for
  them, so ENTER only stores the number.

## Attenuator Profiles

Eight named attenuators (name up to 11 characters, loss in dB), saved in flash, picked with
EXT GAIN on the Harmonic Check and Spectral Purity pages.

- **Toolkit home > Attenuator Profiles** lists the 8 slots ("1  Bird 40dB   loss 40.0 dB" or
  "(empty)"). A slot opens its edit screen: **Name** (text keypad), **Loss** (positive dB, 0-100),
  **Delete this profile**, **Save all profiles**, BACK. Edits stay in RAM ("not saved" in the
  title) until SAVE; they survive leaving the screen, not a power cycle.
- **EXT GAIN** on the Harmonic Check / Spectral Purity pages opens a list of the profiles
  ("Bird 40dB  EXT GAIN -40.0"), "Type an EXT GAIN value" (the keypad as before) and BACK.
  Picking a profile sets EXTERNAL GAIN = -loss; the level line then shows its name:
  "At the source: +12.6 dBm  (Bird 40dB -40.0 dB)".
- **The name is shown only while the gain is the one the profile set.** Any other EXTERNAL GAIN
  (typed, LEVEL menu, USB `ext_gain`, entering a Toolkit page, which clears it) removes the name
  for good, and so does editing or deleting that profile. The numeric gain is always shown.
- Loss is positive here; EXTERNAL GAIN is signed (a 40 dB attenuator is EXT GAIN -40).
- No power rating and no automatic warnings: deferred.

### Storage

- **Where:** the last 2 KB flash page, `0x0803F800`-`0x0803FFFF`. Checked against the linker
  script (`STM32F303xC.ld`: application `flash0` 0x08000000 + 240 KB, `flash7` 0x0803C000 +
  16 KB, where only the empty NOLOAD `.calsave` section is placed) and upstream's save area
  (`nanovna.h`: config 4 KB at 0x0803C000, 5 presets of 2 KB from 0x0803D000, ending at
  0x0803F800). Nothing in upstream reads or writes the page today.
- **Upstream operations:** `clearconfig` / clear all erases only upstream's 14 KB, the SD card
  firmware update never writes at or above 0x0803C000. A DFU update with tinySA-App writes the
  image pages; that profiles survive it is to be tested with the next milestone's update.
  `clearconfig` is not tested on the device: it erases the calibration.
- **A full chip erase (mass erase), for example with an ST-Link or a DFU tool set to erase
  everything, destroys the profiles** (as it destroys the calibration).
- **Format:** magic "TKP1", version 1, size, the 8 profiles (16 B each), upstream's `checksum()`;
  140 B in all. A page that fails any of these (erased, never written, written by something else)
  reads as "no profiles"; nothing is ever written because of that.
- **Writing:** only on **Save all profiles**, never at startup or automatically: unlock, erase that
  one page (a constant address), program 70 16-bit words, then read it back and compare.
  "Profiles saved / Written and read back OK", or "SAVE FAILED / Read back differs: not saved"
  (the edits stay in RAM).
- **Later upstream versions are not assumed compatible:** the build stops (`#error`) if
  upstream's save area grows into this page, if it is not page aligned or past the end of flash.
  Check this page against `nanovna.h` and the linker script with every upstream merge.
- First SAVE erases whatever the page held before; on this device that is unknown (it is not
  read from Tom's backups).

## How it is built

All Toolkit code is in `toolkit.c`, which `ui.c` `#include`s (as upstream does with
`vna_browser.c`), so it can use the menu system's static functions and variables. The changes to
upstream files are small:

| File | Change |
|---|---|
| `ui.c` | forward declarations of `menu_toolkit` and `menu_toolkit_acb`; a last row in `menu_mode` and `menu_top`; `#include "toolkit.c"` after `ui_mode_normal()`; `isFullScreenMode()` also true while the Harmonic Check results page is shown (so `draw_all()` and the sweep progress bar leave it alone). All inside `#ifdef TOOLKIT_VERSION`, so the original tinySA (F072) build is unchanged |
| `main.c` | the sweep thread loop calls `toolkit_process(completed)` before `draw_all()`: the Harmonic Check analysis after each complete sweep, and drawing of the results page |
| `Makefile` | `TOOLKIT_VERSION = 0.3.0` |

The screens are ordinary upstream menus (`menuitem_t` tables in flash). `MT_FORM` rows are drawn
as full width buttons, 32 pixels high, at most 10 rows on a screen including the title and BACK;
that is why the HF bands are split over two screens and the services have their own screen.

A new tool is added as a row in `menu_toolkit[]` with its own menu table or callback in
`toolkit.c`. The home screen holds 8 tools besides the title and the BACK row; beyond that, tools
go into group screens as the bands do. Harmonic Check is inserted before "Classic analyzer" (the
Toolkit's own menu, so no upstream `menu` command numbers move).

Harmonic Check runs entirely in the sweep thread, like the rest of the UI: `toolkit_process()`
is called by the thread's loop after `ui_process()`, so it never runs at the same time as a menu
callback or a sweep and needs no locking. The results page is shown while its side menu is open
(`ui_mode == UI_MENU` and the menu on top of the stack is `menu_toolkit_harm`); then
`isFullScreenMode()` returns true and upstream draws nothing left of the menu. When the page is
closed `toolkit_process()` requests a full redraw so the spectrum comes back. While the page is
shown `draw_all()` returns early and leaves `REDRAW_AREA` set; `toolkit_process()` takes that as
"redraw the page" (a keypad or message box was closed) and clears it, except in zero span: there
upstream sets it after nearly every sweep (`update_grid()`, sa_core.c), which cleared the whole
page each time, the flicker of the first 0.6.0 build. The keypads of the pages ask for the full
redraw themselves.

Between full redraws nothing is cleared first: every value is drawn over the old one and only the
rest of its line or column is cleared (`hc_put()`), big numbers are right-aligned so their units
stay in place (`hc_big()`), the bars are drawn in pieces so each pixel is written once, and a
re-centring setup does not ask for a full redraw (`hc_quiet()`). Clearing first and drawing then
showed each value empty for a moment: that was the flicker.

## Startup & Session Memory

The tinySA starts in Toolkit Home by default. The "Start with:" row on the home screen cycles
the startup screen: Toolkit Home, Classic analyzer (upstream's screen) or Last tool (the tool
last opened, with its settings). Each tool also keeps its settings while you go between tools:
Harmonic Check, Spectral Purity and Signal Hunt NARROW their own carrier frequency, Receiver Test
its frequency, modulation, step and generator level, Signal Hunt its mode, span and range,
Spectral Purity its span, Band Scan its band. A remembered frequency starts a fresh
measurement, never shows old results.

Storage: the RTC backup registers, a small battery-backed RAM in the STM32 (16 words; upstream's
SAVE SETTINGS uses 6, the Toolkit 8). No flash is written, so updating them every pass costs
nothing. A checksum and a magic number guard them; if they are lost (battery), the tinySA starts
in Toolkit Home with defaults.

RF at startup: `toolkit_startup()` (main.c hook, before the sweep thread starts) switches RF off
first, for every startup screen including Classic. Before that point nothing reaches the
hardware: the radio chips were put in receive mode by `setup_sa()` and only `sweep()` applies
the settings. Never restored: RF on, results, HOLD, a distortion check, EXT GAIN or a profile.

Limits and the bench checklist: `docs/roadmap.md`, section Startup & Session Memory.

How it works, for learning: the backup block is a C `union` of 8 `uint32_t` words and a `struct`
of the fields, so the same 32 bytes can be filled field by field and then copied word by word to
the registers (`TK_BK_REG[i]`, a `volatile` pointer: the compiler must really write each
register, not keep the value in a CPU register or drop "unused" writes). A `typedef char
tk_bk_assert[cond ? 1 : -1]` makes the build fail if the block is not 32 bytes or does not fit
after upstream's registers: an array of size -1 is a compile error, a cheap static assert.

## Visual style (0.8.1 Signal Hunt, 0.8.4 all Toolkit screens)

Charcoal background, off-white readings, blue-grey labels, teal header and level bar, flat slate
buttons. Amber and red appear only for input level warnings and for the note why a setup screen
came back (nothing found, out of range). HOLD is bright, the other states are subdued. No text of
a limitation or warning was changed.

How it works: every drawing call names a colour by its number (`LCD_BG_COLOR`, ...), and
`ili9341_set_foreground()` / `ili9341_set_background()` look it up in `config.lcd_palette`. A hook
there asks `toolkit_color()`, which answers from a second, constant table (`tk_palette`, in flash)
while a Toolkit screen is shown (`toolkit_themed()`), else from `config.lcd_palette`. So upstream's
own code draws the menus and keypads in the new colours, no colour of the user's configuration is
changed or saved, and the classic interface looks as before.

The level and the "From peak" value use the 16x22 digits of upstream's keypads (`sh_number()`),
enlarged 2x and 1x, instead of the 10x14 text font enlarged 3x and 2x: less blocky. "From peak" is
right-aligned and has no plus sign any more (it is never above 0). To pay for part of it, the five
characters of that font that are never drawn (infinity, dB, plus/minus, keypad symbol, p) are left
out of the Toolkit build, and the `KP_` numbers after them move up; the other 21 are unchanged.

Also fixed: the "From peak" label was partly covered by its value.

### All Toolkit screens (0.8.4)

- **In the Toolkit colours:** the pages of Harmonic Check, Spectral Purity, Signal Hunt and Receiver
  Test; the forms (home, bands, RF Calculator, Attenuator Profiles, EXT GAIN choice); the keypads and
  message boxes opened from them.
- **In the classic colours:** the classic interface, and every spectrum: Band Scan with its side menu,
  and SPECTRUM.
- **Warning colours:** HOLD and the distortion check are bright instead of yellow. RF ON is amber (the
  output is live). Range limits, notes and SUSPECT stay amber, level warnings amber or red.
- **Results** in the RF Calculator and an unsaved profile list are light teal instead of blue, which
  could not be read on slate.
- **Digits:** the frequency of Harmonic Check and Spectral Purity in the smooth digits at 1x (22 pixels
  high, was 28), the level of Receiver Test at 2x (44, was 42).
- **Message box:** in the Toolkit colours its text would be as light as its window, so
  `drawMessageBox()` has a hook for a dark window.
- **Leaving:** upstream repaints only parts of the screen when a menu closes; charcoal would stay
  between them. `toolkit_process()` therefore clears the screen once when no Toolkit screen is shown
  any more (`hc_give_back()`).

Flash +136 B (234,572 B in all, 10.9 KB free; 6,068 B above the 5 KiB reserve), RAM unchanged (heap
4,544 B), no new warnings.

## Harmonic Check on a modulated carrier (0.8.7)

On the bench Harmonic Check alternated between readings and "Measuring..." when the IFR's FM was on. Cause: with
FM the strongest point of a sweep lies up to the deviation above or below the carrier, a different side
each time, and one sweep more than 3.1 kHz off set all bands up again. Each restart centred on such a
peak, so the opposite one was then 10 kHz off and caused the next.

Now the average offset decides (`hc.drift`: each sweep moves it a quarter of the way). FM cancels out in it, a carrier that is
really elsewhere does not. The limit is 9.4 kHz instead of 3.1: H8 is then 75 kHz off its centre, inside its
+/-100 kHz band, and upstream searches each harmonic at n times the measured frequency, not at the band
centre. While the average is outside the limit the page says "Measuring ..." and shows no numbers, for 4 sweeps, then the
bands move to the average.

Checked with the compiled firmware in the PC emulator, 60 invented sweeps per case, **not on the device yet**:

| Case | Restarts 0.8.6 | 0.8.7 |
|---|---|---|
| unmodulated, right frequency | 0 | 0 |
| FM +/-5 kHz, two sequences | 17 and 23 | 0 |
| FM, bands centred on one of its peaks | 16 | 0 |
| unmodulated, typed 30 kHz off | 1 | 1, three sweeps later |
| FM, typed 30 kHz off | 17 | 1 |
| carrier off, back 20 kHz higher | 1 | 1, three sweeps later |

This makes the page steady, not the readings right: modulation spreads the energy, so harmonics of a modulated
carrier still read too low. The measurement needs an unmodulated carrier. FM much wider than +/-5 kHz
was not tried.

Flash +40 B (234,756 B in all, 10.7 KB free; 5,884 B above the 5 KiB reserve), RAM unchanged, no new warnings.

## Display fixes found with the screenshot generator (0.8.6)

`tools/screenshots/` runs the compiled drawing code on a PC. Its pictures showed three faults, fixed in 0.8.6
and checked in the same emulator, then passed on the device (2026-12-21). No measurement, RF or storage code changed.

1. **Notes in the warning colour.** The first footer note ("dBc: level relative to ...", in Signal Hunt "Level:
   strongest point ...") was amber although there was no warning: `hc_warning()` left amber in its colour
   result when it returned "no warning". Now it returns grey then. The warnings themselves were right.
2. **EXT GAIN texts cut off.** A button text holds 31 characters (`ui_button_t`, nanovna.h); the profile list
   behind EXT GAIN and the Loss row were longer and lost their end ("EXT GAIN -40.0 d"). Shortened, so
   the longest name and value fit.
3. **MARK over RX TEST.** Upstream does not clear the title row of a side menu. The Toolkit did so only when a
   page appeared, not when MARK RESULT or its BACK changed the menu. Now `toolkit_process()` draws the page
   in full once when the menu changes.

Flash +24 B (234,716 B in all, 10.8 KB free; 5,924 B above the 5 KiB reserve), RAM unchanged (heap 4,536 B),
no new warnings.

## Fixes after the 0.8.4 bench test (0.8.5)

The causes below come from the code and match what was seen. All four fixes passed on the device
(2026-12-21, `docs/roadmap.md`).

1. **Receiver Test did not come back as Last tool.** It did open, but its page was never drawn. A
   generator with modulation stays inside `sweep()` until the user does something, and the page is drawn
   after it, by `toolkit_process()`. From the home screen that worked, because the page is drawn in the
   same pass as the touch; at startup the endless sweep comes first and the home screen stays visible.
   Signal Hunt receives, so its sweeps end. Fix: `toolkit_startup()` leaves a request (`OP_LEVER`) that
   ends the first sweep.
2. **RF stayed on behind the FREQ keypad.** Confirmed in the code: `setting.mute = true` is only a
   request, carried out by the next `sweep()`. The keypad is modal: it runs in the same thread and
   returns when it is closed, so there was no next sweep. The audio stopped because the modulation is
   made in that sweep; the carrier stayed. Fix: `rx_off()` also calls `set_level()`, which stops the
   transmitter chip and the LO output at once through upstream's own code. Used for FREQ, MOD, EXT GAIN
   and changes over USB. LEVEL TYPE keeps RF on, as designed: the carrier stays at the old level, without
   modulation, while that keypad is open.
3. **DIST CHECK and 4. RESET PEAK looked disabled.** Their colour was chosen when the menu was drawn,
   before the first valid sweep, and the menu was not drawn again. Fix: `toolkit_process()` compares the
   state with the last pass and redraws that one button when it changed. No flicker expected: nothing is
   drawn while the state stays the same.

Flash +120 B (234,692 B in all, 10.8 KB free; 5,948 B above the 5 KiB reserve), RAM +8 B (heap 4,536 B),
no new warnings.

## Smooth digits (0.8.3)

The big readings of Signal Hunt have smooth edges, without a new font: `sh_number()` calculates them
from the 16x22 keypad digits. It first doubles the digit with the Scale2x method (steps of 1 pixel
instead of 2), then gives the pixels at the corners of the shape 1/4 of the other colour. "From peak"
(not enlarged) gets the second step only. A whole row of dots is handled at once as bits, so it is
fast. The idea comes from the anti-aliased fonts of NanoVNA-DipStick; no code or font was taken from
it. A real anti-aliased font for these digits alone would take about 2.1 KB.

Tried and left out: the same step on the normal text. Those fonts are not enlarged, and the
difference is hardly visible.

Flash +320 B (234,436 B in all, 11.1 KB free; 6,204 B above the 5 KiB reserve), RAM unchanged (heap
4,544 B), no new warnings. Stack: `sh_number()` uses 264 B (was 64 B).

## Left out of the official firmware (0.8.2)

Two official functions that only use the audio jack are switched off to make room (Tom's decision,
2026-12-21): **PULSE CAL** (corrects the reference clock from pulses of a known period) and **trigger
EXTERNAL** (a pulse starts each sweep). The switches are `__PULSE_CAL__` and `__EXT_TRIGGER__` in
`nanovna.h`, inside `#ifndef TOOLKIT_VERSION`: to get both back, remove that `#ifndef` and its `#endif`
and build.

- Manual frequency correction (FREQ CORR) and the other calibrations are unchanged, and so is the
  layout of the saved settings and presets.
- The last button of each menu takes the free place, so all other buttons keep their number for the
  USB `menu` command: AUTO SAVE is now 4 in TRIGGER (was 10), INTERNALS 7 in EXPERT CONFIG (was 12).
- A preset saved with trigger EXTERNAL sweeps as with AUTO. Without this, zero span would wait for a
  level (`IS_LEVEL_TRIGGER()` in `nanovna.h`).
- The console commands `trigger external` and `freq_corr pulse` are gone.

Flash -4,560 B (234,116 B in all, 11.4 KB free; 6,524 B above the 5 KiB reserve), RAM -96 B (heap
4,544 B), no new warnings.

## Resources (0.8.1 Signal Hunt style, against 0411398)

Flash +264 B (238,676 B in all, 6.9 KB still free; 1,964 B above the 5 KiB reserve): colour table
and hook 92 B (once for all tools), Signal Hunt layout 120 B (lines, bar scale, columns, HOLD),
keypad digits +288 B, unused characters -236 B. RAM unchanged (heap 4,448 B), no new warnings.
Upstream, all inside `#ifdef` / `#ifndef TOOLKIT_VERSION`: one hook in `ili9341.c`, the `KP_`
numbers in `ui.c`, the five characters in `numfont20x22.c`.

## Resources (0.8.0 display and navigation fixes, against 6a664e3)

Flash +8 B (238,412 B in all, 7.2 KB still free; 2,228 B above the 5 KiB reserve): the fixes were
paid for by the removed CLASSIC MENU buttons and callbacks. RAM and deepest stack path unchanged,
no upstream file changed, no new warnings. What was wrong and how it works now:

- The setup and search screens also drew the level lines (y 62 and 80), over their instructions
  (y 60 and 82): they now draw only the footer (`hc_draw_foot()`).
- Leaving a tool set the state to OFF, and `toolkit_process()` returned on OFF before asking for a
  redraw, so the page stayed on screen. Handing the screen back (`hc_give_back()`: clear once, draw
  the side menu, let upstream draw the rest) now comes before that, whatever ended the page.
- Leaving a tool kept its measurement setup: `hc_leave()` now loads the defaults.
- A full redraw is requested when the screen changes (`hc_set_state()` with another state), after a
  keypad or a message box; an automatic re-centring can no longer cancel one that is due.
- A distortion check that ends because the fundamental is lost redraws the page and its buttons.

## Resources (0.8.0 Startup & Session Memory, against 0.7.1)

Flash +1,096 B (238,404 B in all, 7.2 KB still free; 2,236 B above the 5 KiB reserve), a little
above the 1 KB target: `toolkit_startup()` 536 B (reading and checking the block, restoring the
settings, opening the tool), `tk_bk_save()` 276 B, the preference row 60 B plus texts, the band
name lookup for a restored BROAD range 56 B, the rest the entry changes. RAM +24 B (`tk_mem`,
preference, last tool; heap 4,448 B). Stack: `toolkit_startup()` runs on the main thread (main 48
+ toolkit_startup 56 + a tool entry and the menu drawing, about 450-550 B estimated, of 1,152 B);
`tk_bk_save()` 48 B inside `toolkit_process()` (216 B), sweep thread deepest path unchanged at
about 550 B of 1,224 B. Upstream: one hook in `main.c` before the sweep thread is created, inside
`#ifdef TOOLKIT_VERSION`. No new warnings.

## Resources (0.7.1 flash optimization, against 0.7.0)

No feature, warning, RF muting rule or measurement changed; the code is shared differently.
Flash 237,308 B (-764 B, 8.3 KB free), RAM unchanged (heap 4,472 B), deepest stack path about
550 B of 1,224 B (RF Calculator's label callback 80 B, was 40 B: one row of values on the stack).
Measured one by one (clean builds):

| Change | Saving |
|---|---|
| 1. `tk_f()`: one float per format converted to double in one place (27 call sites) | 256 B |
| 2. RF Calculator labels from a table, `tk_label()` for fixed button labels | 24 B |
| 3. Band table in kHz (32 bit), button range text made from it (`tk_mhz()`) | 452 B |
| 4. `hc_foot()` for the three footer lines | 32 B |
| 5. Shared 3-decimal MHz text and 100 Hz rounding | 0 B, not kept |

Tried and not kept: a shared big-number helper for Signal Hunt and Receiver Test (+64 B). The
button labels were already mostly table-driven, and at `-Og` with `-fno-inline-small-functions`
a helper only pays when it replaces argument conversions (1) or data (3). Band Scan buttons
now drop trailing zeros: "1.8 - 2 MHz", "7 - 7.3 MHz", "156 - 162.05 MHz", and NOAA WX gains
"MHz".

## Resources (0.7.0 Receiver Test, against 0.6.0)

Receiver Test: flash +3,416 B (238,072 B in all, 7.5 KB still free), above the 3 KB target by
about 340 B (accepted): texts were shortened and the button labels share one table; the rest is the page,
the change and exit checks, the MARK menu and the main side menu. RAM +56 B `.data` (the `rx`
state; heap 4,472 B). Stack: deepest path about 550 B of 1,224 B (Thread1 48 + toolkit_process
224 + dc_draw_footer 136 + plot_printf 24 + chvprintf 120). No upstream change, no new warnings.

## Resources (0.6.0 retest fixes, against 72f57ea)

Flicker-free drawing on all measurement pages, confirmed detection and a fixed reference in
Signal Hunt NARROW, persistence entries for every peak of a sweep: flash +736 B (234,656 B in all,
10.8 KB still free), about 560 B of it the drawing (`hc_put()`, `hc_big()`, the bar pieces). RAM
+8 B `.data` (heap 4,528 B). Stack: deepest path about 540 B of 1,224 B (Thread1 48 +
toolkit_process 208 + dc_draw_footer 136 + plot_printf 24 + chvprintf 120). No upstream change,
no new warnings.

## Resources (0.6.0, against 0.5.0)

Signal Hunt with peak persistence (also in Spectral Purity): flash +5,096 B (233,920 B in all,
11.6 KB still free), above the 3.5-4 KB target: the trend graph was left out, texts were
shortened, Spectral Purity and Signal Hunt share the carrier lock and the out-of-range message.
Measured parts: zero span 144 B, BROAD persistence about 120 B; the rest is the NARROW/BROAD
measurement, the page and the side menu. RAM: .data +80 B, .bss +80 B (heap 4,536 B).
Stack: deepest path about 500 B of the sweep thread's 1,224 B (Thread1 48 + toolkit_process 200
+ hc_draw_row 104 + plot_printf 24 + chvprintf 120). Upstream: one hook in sa_core.c `sweep()`
(audio mode), inside `#ifdef TOOLKIT_VERSION`. No new warnings.

## Resources (0.5.0 with Attenuator Profiles)

Attenuator Profiles, against the committed Spectral Purity (1c89d6c): flash +1,792 B (228,824 B
in all, 16.5 KB still free), RAM +144 B `.bss` (the 140 B RAM copy of the page and its state;
heap 4,696 B), stack 40 B for the edit callback (plus upstream's keypad, as any menu), no new
warnings.

## Resources (0.5.0 Spectral Purity, against 0.4.0)

Clean equivalent build (`make TOOLKIT_COMMIT=0000000`).

| | 0.4.0 | 0.5.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 224,224 B | 227,032 B | +2,808 B (18.3 KB still free) |
| `.text` (code) | 168,052 B | 170,348 B | +2,296 B |
| `.rodata` (menus, text) | 48,492 B | 48,940 B | +448 B |
| `.data` (RAM, initialized) | 3,792 B | 3,856 B | +64 B: Spectral Purity state (`sp`) |
| Free RAM (ChibiOS heap) | 4,904 B | 4,840 B | -64 B |
| Compiler warnings | 8 | 8 | 0 |

Stack: deepest path `Thread1` (48) -> `toolkit_process` (184, the purity analysis and drawing
inlined) -> `hc_draw_levels` (104) -> `plot_printf` (24) -> `chvprintf` (120), about 480 B of
1,224 B.

## Resources (0.4.0 with RF Calculator)

RF Calculator, against the committed distortion check (eee92cb): flash +1,364 B (224,224 B in all, 21.0 KB still free), RAM +16 B
(`rc`, the calculator values, in `.data`), stack 40 B for its menu callback, no new warnings.

## Resources (0.4.0 distortion check, against 0.3.0)

Clean equivalent build (`make TOOLKIT_COMMIT=0000000`).

| | 0.3.0 | 0.4.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 220,132 B | 222,860 B | +2,728 B (22.4 KB still free) |
| `.text` (code) | 165,272 B | 167,368 B | +2,096 B |
| `.rodata` (menus, text) | 47,204 B | 47,836 B | +632 B |
| `.bss` (RAM) | 30,496 B | 30,600 B | +104 B: the distortion check state (`dc`) |
| Free RAM (ChibiOS heap) | 5,024 B | 4,920 B | -104 B |
| Compiler warnings | 8 | 8 | 0 |

Stack: deepest new path `Thread1` (48) -> `toolkit_process` (136) -> `dc_draw_footer` (136) ->
`plot_printf` (24) -> `chvprintf` (120), about 470 B of 1,224 B, still below upstream's own
drawing path.

Display fix: upstream's side menu does not fill a title row (no border) and clears its column
only down to `NO_WATERFALL` (y 310); over the spectrum that is redrawn anyway, but on the
results page old spectrum labels stayed above and below the buttons. A full redraw of the page
now clears the whole column and draws the menu again.

## Resources (0.3.0, against 0.2.0)

Measured with a clean equivalent build (`make TOOLKIT_COMMIT=0000000`).

| | 0.2.0 | 0.3.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 214,716 B | 220,132 B | +5,416 B (25.0 KB still free) |
| `.text` (code) | 161,428 B | 165,272 B | +3,844 B |
| `.rodata` (menus, text) | 45,628 B | 47,204 B | +1,576 B |
| `.bss` (RAM) | 30,376 B | 30,496 B | +120 B: the Harmonic Check state (`hc`) |
| Free RAM (ChibiOS heap) | 5,144 B | 5,024 B | -120 B |
| Compiler warnings | 8 | 8 | 0 |

Stack (sweep thread, 1,224 B): the deepest new path is `Thread1` (48) -> `toolkit_process`
(120, with the inlined analysis and page drawing) -> `hc_draw_row` (104) -> `plot_printf` (24)
-> `chvprintf` (120) and its helpers, about 450 B. Upstream's own drawing path, `draw_all` (80)
-> `draw_all_cells` (208) -> cell and marker text drawing, is deeper. The keypads run the same
path as upstream's MEASURE keypads (`ui_mode_keypad`, then `reset_settings`). Check on the device
with the console command `threads`.

## Resources (0.2.0, against 0.1.0)

Clean builds (a `-dirty` build is 8 B larger: the longer version text).

| | 0.1.0 | 0.2.0 | Change |
|---|---|---|---|
| Firmware (`flash0`) | 212,532 B | 214,716 B | +2,184 B (30.3 KB still free) |
| `.text` (code) | 160,980 B | 161,428 B | +448 B |
| `.rodata` (menus, band table, text) | 43,892 B | 45,628 B | +1,736 B |
| `.data` + `.bss` (RAM) | 34,148 B | 34,148 B | 0 (the 1 byte `toolkit_band` fits in alignment padding) |
| Compiler warnings | 8 | 8 | 0 |

Stack: the largest new frame is `menu_toolkit_band_acb`, 24 bytes. A band selection runs
`menu_invoke` (24) -> `menu_toolkit_band_acb` (24) -> `reset_settings` (40) or `drawMessageBox` (80),
the same depth as upstream's own LOAD DEFAULTS button, in the same (sweep) thread.
