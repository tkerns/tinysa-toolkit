# Connect a transmitter safely

> **Never connect a transmitter directly to the tinySA.** Its input can take +6 dBm (4 mW) at most. A 5 W
> radio is more than 1,000 times stronger. The software can warn you, but only after the power has
> arrived.

## What you need

- One or more attenuators, 50 ohm. The first one must be rated for the transmitter's full power.
- Suitable cables and adapters.
- The transmitter's highest possible power, not only the setting you plan to use.

![Transmitter, two attenuators, and tinySA with the level after each step](images/connection.svg)

## 1. Work out the attenuation

Aim for about **-30 dBm** at the tinySA. Below -25 dBm it measures best.

Open **RF Calculator** on the home screen:

![RF Calculator with a 5 W source and 70 dB of attenuation](images/calculator.png)

1. Know the power in watts? Touch **= power**, type it, and press **×1**. The dBm value appears above it.
2. Touch **Source** and enter that dBm value. 5 W is 37 dBm.
3. Touch **Wanted input** and enter -30. **Atten needed** shows the attenuation you need, here 67 dB.
4. Touch **Atten loss** and enter the attenuators you will use, added together: 40 + 30 = 70.
5. Check **Est. input**. Here it is -33 dBm, which is fine.

The calculator only does the math. It does not check the power rating of your attenuators.

## 2. Store your attenuators

You do this once. The tinySA can then show the level at the transmitter instead of at its own input.

1. Open **Attenuator Profiles** and touch an empty row.
2. Set a **Name**, up to 11 characters, and the **Loss** as a positive number.

   ![Editing an attenuator profile](images/profile-edit.png)

3. Touch **SAVE all profiles**. Without this they are lost at power-off. The list then shows your
   attenuators:

   ![The list of attenuator profiles](images/profiles-list.png)

## 3. Connect in this order

1. Transmitter off.
2. Connect the attenuators to the transmitter, the high-power one first.
3. Check every connector.
4. Connect the last attenuator to the tinySA's RF input.
5. Set the transmitter to its lowest power for the first try, then transmit briefly.

## 4. Watch for warnings

This is what a red warning looks like. Here the 30 dB attenuator was forgotten:

![A red warning at the bottom of Harmonic Check](images/input-warning.png)

*Simulated readings.*

| Level at the input | On the screen | What to do |
|---|---|---|
| Below -25 dBm | No warning | Carry on |
| -25 dBm or more | Amber | Add attenuation for a reliable result |
| -10 dBm or more | Red | Stop transmitting and add attenuation |
| 0 dBm or more | Red | Stop at once: above the suggested maximum |
| +6 dBm or more | Red | Stop at once: the input may be damaged |

The warning looks at the strongest signal only. Other signals add to the total.

Next: [Check harmonics](check-harmonics.md)
