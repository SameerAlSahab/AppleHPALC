# AppleALC for HP EliteBook x360 1030 G2

AppleALC cut down to one codec (Conexant CX8200, 14F1:2008) and one layout (3).
Base: acidanthera/AppleALC ff01db2. The pin config is unchanged from layout 3.

## Changes
- Only CX8200 layout 3, its pin config and Intel controller patches are kept.
- +5 dB `DspGainStage` on the internal speakers only (method from maddog860's Latitude 7490 fork).
  There is no limiter, so loud material can clip. To remove it, delete `SignalProcessing`
  under `IntSpeaker` in `Resources/CX8200/layout3.xml`.
- `hp-mute-led` helper for the amber mute light.

## Build
Push to GitHub, then Actions > Build. Download the artifact.

## Install
1. Replace `AppleALC.kext` in `EFI/OC/Kexts` (Lilu is still required).
2. Use `layout-id` 3 (or `alcid=3`) and add the boot-arg `alcverbs=1`. Reboot.
3. Test the lights: `./hp-mute-led --test 1` (speaker LED on), `--test 0` (off).
4. `sudo ./install.sh`. If the light is reversed, add `--invert` to the plist arguments.

`alcverbs=1` lets any local process send commands to the codec.

## Optional: HP speaker amp settings
`hp-mute-led --hp-amp` sends the five amp verbs from HP's preset (described there as 2.8 W
class D). Their audible effect on macOS is unknown. Start at low volume, and stop if you hear
distortion. It is not run automatically. A full shutdown should clear it.

See `docs/driver-notes.md` for what was found in the HP driver.
