# HP SoftPaq sp122454 notes (subsystem 103C:827D, codec 14F1:2008)

| Item | Finding |
|---|---|
| Mute LED | `chdrt.inf`: `Settings\OEM, EnableGPIO0MuteSignal = 1`. Codec GPIO0. |
| Linux cross-check | `patch conexant`: `CXT_FIXUP_MUTE_LED_GPIO`, mute 0x01, mic mute 0x02, used for several HP models (827D itself is not listed). |
| EC | No EC code found for the LED. Driver imports show no port I/O, ACPI or WMI method calls. This was not a full disassembly. |
| Speakers | HP's datasheet lists 4 speakers. No second speaker pin, woofer port or external amp setting was found for 827D, so no pin was added. |
| Amp | `PASettings.ini` [103C827D]: 01C3A00B 01C64F01 01B30504 01C6A20C 01C6A20F |

## HP speaker EQ preset (not ported)
Read from `PASettings.ini`; units are inferred from the raw values.
Linear gain +6 dB with DRC (threshold -6 dB). Cuts: 500 Hz -6 dB, 1.3 kHz -6 dB,
3.7 kHz -5 dB, 6 kHz -2 dB. Bands 1-3 (125 and 62 Hz) and 10 (20 kHz) use filter types
that were not decoded. You can try the cuts by hand in a system-wide equaliser.
