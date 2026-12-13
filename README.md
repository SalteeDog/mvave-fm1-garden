# Aspen Breeze for the M-VAVE FM-1

Aspen Breeze turns the M-VAVE FM-1 into a generative ambient machine, inspired by Brian Eno's
*Music for Airports*. It plays itself from the moment it's switched on: breathing voices, soft
bells on tape loops of unequal length, a gliding bass and quiet Euclidean percussion, all through
a tape echo, a long tape loop and a plate reverb. You don't perform it, you tend it: pick a piece
and a scale, take notes out, put them back, and let it grow. The bells have five instruments, and the
optional Drone page adds an evolving low bed and a choice of pink-noise surf, wind,
or wind with bird whistles that follow the chord.

Aspen Breeze is the new name for **AMB-1**, the generative ambient instrument created by
**Charles Vestal**. The repository and Pages URL still say `fm1-amb`.

![Aspen Breeze's startup screen](docs/img/screen-splash.png) ![The garden](docs/img/screen-garden.png) ![Layer Generator Settings 2's Space bank](docs/img/screen-live2-space.png) ![The piece Voices](docs/img/screen-voices.png)

- **Try it in your browser** (no FM-1 needed): <https://charlesvestal.github.io/fm1-amb/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://charlesvestal.github.io/fm1-amb/install/>
- **Read the manual**: <https://charlesvestal.github.io/fm1-amb/manual/> (source: [docs/MANUAL.md](docs/MANUAL.md))
- **Download the firmware file**: [releases](https://github.com/charlesvestal/fm1-amb/releases)

Installing it is at your own risk, though it's hard to get stuck: the web installer can put
M-VAVE's own firmware back, and an FM-1 that fails to start twice comes up in a safe mode the
installer can reach.

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Grow / rest · freeze · the next chord |
| HOME · ENV · ARP · LFO · SEQ · FX · GLO | The pages: Garden, Drone, Pad, Bells, Bass, Pulse, Space, Setup, Event Tones; KNOB 1–4 set their values (a layer's level on the seven sound pages) |
| SELECT | The previous or next page (wraps); with HOME held, the tempo or the organism on Layer Generator Settings/Layer Generator Settings 2/Matrix; with SEL held, a page menu |
| ALGORITHM · PRESETS | The mode (route on Layer Generator Settings) · the piece (or organism on Layer Generator Settings/Layer Generator Settings 2/Matrix) |
| SEL | Opens the Layer Generator Settings pages from a sound page (except Drone); on Layer Generator Settings 2, Drone and Bells switches knob banks; on Matrix/Clock toggles the field |
| OCT− / OCT+ | The bells' octave |
| SAVE | Saves; held, puts the piece back to its recipe |

Hold any button for a second and a card says what it does.

Aspen Breeze also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen
shows, over USB: the page and its knobs, a knob's value as it turns, the piece, the chord as it moves,
and what each button did.

The [manual](https://charlesvestal.github.io/fm1-amb/manual/) has the rest.

## Building and testing

Aspen Breeze is an app on [fm1-base](https://github.com/charlesvestal/fm1-base) (`base/`, a git submodule); clone with
`--recursive`. The toolchain and prerequisites are in [BUILDING.md](BUILDING.md):

```
sh tests/run_tests.sh                                  # the instrument, the app in a simulator, the web builds
./build.sh                                             # app/build/aspen.fwsc
python3 base/tools/fm1_install.py app/build/aspen.fwsc   # install it over USB
```

`app/build/host/aspen_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.amb`), with audio and screenshots coming out. `./build.sh --web` builds the same code for the
browser (the emulator); `web/app/build.sh` builds the engine alone into a web app for phone and desktop.

## Credits

- **AMB-1**, the instrument Aspen Breeze grew from, was created by **Charles Vestal**. Aspen Breeze
  is developed by Charles Vestal and Kieran Walsh.
- The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
  length, and the echo chain of *Discreet Music*. The reverb is Jon Dattorro's plate ("Effect Design,
  Part 1", JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the Euclidean
  rhythms are Godfried Toussaint's reading of Bjorklund's algorithm. Aspen Breeze is built on
  [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
  from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The idea of running
  FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/). MPL-2.0 (0.9 and earlier:
  GPL-3.0-only); see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their owners. Aspen Breeze is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
