# Battery options

Which battery powers the door sensor. The sensor must be small, so it runs on a coin cell. That rules out AA and CR123A sizes.

**Status: deferred.** We pick the cell once we've measured power use on a prototype. Prototypes run from a bench supply or power profiler.

## Coin cell options

| Battery | Capacity | Size (diameter x thickness) | Notes |
| --- | --- | --- | --- |
| CR2032 | ~220 mAh | 20 x 3.2 mm | Most common; used by most commercial sensors |
| CR2450 | ~600 mAh | 24.5 x 5.0 mm | About 3x the capacity for a slightly bigger case |
| CR2477 | ~1000 mAh | 24.5 x 7.7 mm | About 4.5x the capacity; thicker |

## Things to design around

- **High internal resistance.** Transmit bursts make the voltage sag, especially when cold or near end of life. A capacitor of 100 µF or more across the cell smooths that out.
- **Usable capacity** is about 80% of the rated figure.
- **Self-discharge** is about 1% per year for lithium coin cells. Past about 10 years, shelf life rather than our power draw becomes the limit.
- **Battery voltage at rest is a poor fuel gauge.** A coin cell's resting voltage stays flat until it's nearly empty, so the health report should measure voltage under load (during transmit).

For how the cell's capacity turns into years of battery life, see [Back-of-envelope estimate](../README.md#back-of-envelope-estimate) in the README.

## Open questions

- [ ] Which coin cell: CR2032 for the smallest case, or CR2450 or CR2477 for 3x to 4.5x the battery life? (Deferred until prototype measurements.)
- [ ] Indoor only, or also unheated or outdoor spaces? Cold reduces coin cell capacity and worsens voltage sag.
