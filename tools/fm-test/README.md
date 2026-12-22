# Test of the FM deviation calculation

`toolkit_fm.c` turns zero span sweeps into a deviation. It is **not part of the firmware yet**. This test compiles
it with the firmware's compiler and options, runs the result on an emulated processor
([Unicorn](https://www.unicorn-engine.org/)) and feeds it the archived bench traces in `docs/bench-results/`.
It never talks to a tinySA.

Set up the Python environment as in [../screenshots/README.md](../screenshots/README.md), then:

```
build/venv/Scripts/python tools/fm-test/test.py
```

It takes about 5 seconds and ends with an error if a check fails.

| Part | Data |
|---|---|
| 1 Calibration | real sweeps, one of them with the carrier in the wrong place |
| 2 One side with FM | real traces, compared with `docs/bench-results/0.8.7/verify.py` and a second program in Python |
| 3 Both sides without FM | real traces of 0.8.5 |
| 4 Both sides with FM | **simulated**: no such traces exist yet |
| 5 Cases that must not give a number | simulated |
| 6 AM without FM | simulated, shows a known weakness |
| 7 Level change between the sweeps | simulated, shows a known limitation and tries the proposed remedy, which is not in the C code yet |

The simulated sweeps have 0.5 dB steps and a late last reading, as the real ones. They use the same slope as the
calibration, so they show that the calculation is right, not how accurate the tinySA is.

| File | Contents |
|---|---|
| `fm_test.c` | Makes the functions of `toolkit_fm.c` callable |
| `test.py` | Compiles, runs and checks |
