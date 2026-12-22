# SINAD listening examples

What does a 1 kHz tone sound like at 10, 12 and 14 dB SINAD? These files go with
[Test a receiver](../user-guide/test-a-receiver.md).

> **These are computer-made sounds, not recordings of a receiver.** They train your ear. They do not turn
> listening into a measurement.

| Listen | SINAD | Length |
|---|---|---|
| [SINAD-10dB.wav](SINAD-10dB.wav) | 10 dB: clearly noisy | 6 s |
| [SINAD-12dB.wav](SINAD-12dB.wav) | 12 dB: the usual level for FM sensitivity | 6 s |
| [SINAD-14dB.wav](SINAD-14dB.wav) | 14 dB: a little cleaner | 6 s |
| [SINAD-10-12-14dB-comparison.wav](SINAD-10-12-14dB-comparison.wav) | 10, then 12, then 14 dB, with 1 s of silence in between | 20 s |

GitHub does not play WAV files on the page: open the link, then use the download button. Before a trip,
save the files on your phone.

## What SINAD means

SINAD compares everything you hear (signal, noise and distortion) with the noise and distortion alone. At
12 dB, noise and distortion are a quarter of the total voltage, or 6 % of the power. An audio meter measures
it by filtering out the tone. An ear cannot.

## What is in the files

Measured on 2026-12-22: mono, 24,000 samples a second, 16 bits, not clipped. SINAD was calculated from the
samples by taking a fitted 1 kHz sine away from the signal.

| File | Calculated SINAD | SHA-256 |
|---|---|---|
| SINAD-10-12-14dB-comparison.wav | 10.03, 12.03, 14.03 dB | `988211ef15f0df25546bd084fde0f5b652d60f6548c02595a8a597810865c470` |
| SINAD-10dB.wav | 10.03 dB | `12f1030c003bf83d1823d5c7f0b10d824965c85a1daeb6f12d3ce33d4e3239fd` |
| SINAD-12dB.wav | 12.03 dB | `c4648cd4b4e34b0a751b2df981a44050f9fed34441660b6b31fa65dcc583f416` |
| SINAD-14dB.wav | 14.03 dB | `2da964b6608213695eb40855d8430db4f6e26dad09b255683aa280fdc037be06` |

## Why a real receiver sounds different

- The noise here is steady and equally strong from about 300 to 3,000 Hz. An FM receiver usually makes high noise
  weaker (de-emphasis), and close to its limit the noise crackles.
- All files are equally loud. In a receiver the loudness changes with the signal.
- There is no hum, no distortion of the tone and no loudspeaker coloring.
- The three levels use the same piece of noise, which makes them easier to tell apart than on a radio.

Recordings of real receivers at measured levels are planned:
[validation plan](../receiver-sensitivity-validation.md).
