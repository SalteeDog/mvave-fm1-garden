# Aspen Breeze

Aspen Breeze turns your M-VAVE FM-1 into a generative ambient instrument, inspired by Brian Eno's
*Music for Airports*. At its heart are four independent musical organisms — Pad, Bells, Bass and
Pulse — each with its own character, behaviour and evolving musical habits. They generate their own
material, but they can also listen to one another and respond through a Matrix of musical
relationships: imitating, complementing, avoiding, competing or synchronising with events from their
neighbours. These interactions create new musical events, voiced in the character of the organism
responding. An additional Event Engine gives those events a shared voice, while the original sound
layers, drone and spacious tape-inspired effects provide the landscape in which they unfold. You
don't perform the music so much as tend it: shape the organisms, adjust their relationships, choose a
piece and a scale, and see what grows.

![A drawing of the FM-1 running Aspen Breeze, each control labeled with what it does. The Controls section below says the same in words](img/fm1-panel.svg "The FM-1 (a drawing), running Aspen Breeze, each control labeled")

---

## Contents

1. Install
2. What's new in Aspen Breeze
3. Getting started
4. Controls
5. The screen
6. The garden
7. The pieces
8. The pages
9. MIDI
10. Saving
11. Troubleshooting
12. Parameters
13. Credits

---

## 1. Install

To try Aspen Breeze first, open the [Aspen Breeze emulator](https://salteedog.github.io/mvave-fm1-garden/emu/). It runs
the same code in your browser, with sound, and you can play it with a mouse, a touch screen or the
keyboard.

To install it, open the [web installer](https://salteedog.github.io/mvave-fm1-garden/install/) in Chrome
or Edge. Connect the FM-1 with a USB data cable and press Install. Don't unplug it while it's
writing. When it's done, the FM-1 restarts into Aspen Breeze.

To go back to M-VAVE's firmware, use "Back to the stock firmware" at the bottom of the same page.
Download the FM-1 V15 file from the link there, choose it and press the button. M-VAVE's own
updater, M-UPGRADE, works too.

> Installing other firmware is at your own risk. If the FM-1 ever won't start, see
> [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

<details><summary>Install from the command line</summary>

Download the firmware file (for example `aspen-0.9.12.fwsc`) from the
[releases page](https://github.com/SalteeDog/mvave-fm1-garden/releases), get the Aspen Breeze source from GitHub
(`git clone --recursive --branch generative-instrument https://github.com/SalteeDog/mvave-fm1-garden`), install Python 3 with
`pip3 install mido python-rtmidi`, and run:

```
python3 base/tools/fm1_install.py aspen-0.9.12.fwsc
```

</details>

---

## 2. What's new in Aspen Breeze

### 0.9.12

- **Compose: build your own piece.** The new **Compose** page turns a few simple choices into a
  complete piece. **KNOB 1** selects one of twelve fields and **KNOB 2** sets its value; **SELECT**
  moves between pages as usual. The fields are:
  - **Mood** (Uplifted, Calm, Warm, Reflective, Melancholy or Mysterious) and an optional **Second**
    mood, which averages brightness and tempo while the primary keeps the mode and register.
  - **Speed**, which sets the tempo within the mood's range and scales note density and chord change.
  - **Root** (a key or Auto), **Drone** on/off, **Drone dial** and **Texture** (Wind, Surf or Birds).
  - **Pad**, **Bass**, **Beat** and **Bells** layers, with **Bells** choosing Off, Bell, Glass, Wood,
    Pluck or Vibes. At least one layer (or the drone) must be on.
  - **Silence** on/off.
- **Create and replay.** On the last field (Silence), tap or hold **SEL** to **Create**. The piece
  replaces the current piece, keeps its name, is saved with everything else, and replays identically
  from its seed. The composer inputs themselves are not stored; opening Compose again starts fresh.
- **Silences.** When a piece has **Silence** on, the mix fades out over ten seconds, holds for ten and
  fades back in, at random intervals of three to six minutes (never more than once in three minutes).
  If the **Drone** is on, it is not silenced: it gradually drops to **50% volume** for the hold and
  returns to its setting at the end.
- **Web emulator composer.** The browser emulator has the same Compose panel, Bell voice choice and
  drone-during-silence behavior, and its standalone web app has the same composer.
- **Projects save as format 14.** Older saved projects load with **Silence** off in every piece;
  existing pieces, seeds and settings are preserved.

### Earlier additions

Aspen Breeze starts from AMB-1's four layers, pieces, scale, effects and screen reader. It adds:

- **Layer Engine pages.** Each of the four organisms (Pad, Bells, Bass and Pulse) has **Activity**,
  **Probability**, **Density** and **Motion**. Layer Engine 2 adds **Ev Send**, **Evolution**,
  **Route** and **Seed**, and its Space bank adds **Spread**, **Wander**, **USB ch** and an
  event-clock **Division**. Reach them with SEL from a sound page, or turn SELECT past Setup.
- **A shared event engine.** Organisms can send events to an additive layer with its own **Event
  Tones** page: **Level**, **Timbre**, **Shape** and **Tone**. Each organism's **Ev Send** sets how
  much it contributes, and its **Route** chooses the legacy layer, the event engine, USB, or any
  combination.
- **Organism interactions.** The **Matrix** page lets each organism listen to the other three, with
  **Strength** and **Timing**. The modes are Imitate, Complement, Avoid, Reinforce, Compete,
  Synchronize and Respond. Replies can also return over USB on the listening organism's channel.
- **The Drone layer.** A fifth, sustained layer follows the chord, with **Texture**, **Movement** and
  **Tone**, and a choice of **Surf**, **Wind** or **Birds**. It feeds the same echo and reverb as the
  rest of the instrument.
- **Five bell instruments.** The Bells Voice bank adds **Bell**, **Glass**, **Wood**, **Pluck** and
  **Vibes**, with **Strike**, **Air** and **Body**, saved with the piece. The factory pieces each choose their
  own voice.
- **Seeds and stereo placement.** Each organism can be made reproducible with a **Seed**;
  **Spread** and **Wander** place it in the stereo field.
- **The Clock page.** It sets each organism's event-engine **Division** and **Transport** together.
- **A master filter.** The **Filter** page shapes the whole sound with a resonant low-pass: **Cutoff**,
  **Resonance**, and a slow **Sweep** with **Depth**. At its defaults it is off, and the sound passes
  untouched.
- **A wider pad and richer chords.** The Pad page's Voice bank (**SEL**) spreads the voices' **Width**
  into a wide unison; the **Chord** page leans the harmony into 9ths and 11ths (**Harmony**) and moves
  the pad's **Voicing** up or down in semitones.
- **New pieces and the Landscape page.** The Garden page is now **Landscape**, and the eight factory
  pieces are new: Immortality, Nostalgia, Identity, Mirror, Stalker, Coast, Slowness and 50 Miles,
  ranging from dark to soothing to uplifting.
- **Everything is saved.** A save includes the organisms' behaviour, routing, channels, clocks, seeds
  and stereo places, the interaction matrix and the new layers, as well as the original knobs and
  scale.

---

## 3. Getting started

Aspen Breeze starts playing as soon as you switch it on. Try this:

1. **Listen.** The first piece, Immortality, is playing in D Dorian, with the pad, bells, bass and a
   soft pulse. Turn MASTER to set the volume.
2. **Try another piece.** Turn PRESETS. Each of the eight pieces has its own key, tempo, sounds
   and amount of movement.
3. **Change the scale.** Press a key whose note is lit to take that note out of the scale, so
   nothing plays it. Press it again to bring it back. Press a key that isn't lit to add its note.
4. **Move on.** Press EDIT, and the pad moves to the next chord at the start of the next bar.
5. **Freeze.** Press REC to hold the chord and let the reverb ring on forever, while the bells and
   pulse go on above it. Press REC again to let it go.
6. **Shape a layer.** Each layer has its own button: ENV for the pad, ARP for the bells, LFO for
   the bass and SEQ for the pulse. FX opens the space, HOME the garden as a whole, and GLO the
   setup. Turn KNOB 1–4 to set the four values at the bottom of the screen. KNOB 1 is the
   layer's level (the Drone's Sound bank selects its texture on KNOB 1). The garden's four
   organisms have their own pages after Setup: press SEL from a sound page other than Drone
   to jump to Layer Engine, or keep turning SELECT.
7. **Rest.** Press PLAY, and the garden stops growing while its sounds slowly fade out. Press PLAY
   again and it grows back.

Each piece keeps what you change. Aspen Breeze saves by itself while it rests, or you can press SAVE.

To find out what a button does, hold it for a second to see a card. Let go and nothing happens.

---

## 4. Controls

The drawing at the top shows every control. Here they are in more detail.

| Control | What it does |
|---|---|
| Keys | The keys are the scale, and they light up for the notes in it. Press a key to add its note or take it out. Every octave of a note is the same key. The root always stays, and the scale keeps at least three notes. |
| PLAY | Grows or rests the garden. Aspen Breeze starts growing by itself when you switch it on. When it rests, the sounds slowly fade out and the reverb rings away. PLAY is lit green while it grows. |
| REC | Freezes the chord. The reverb rings on forever, while the bells and pulse go on dry above it. Press REC again to thaw. It's lit while frozen. |
| EDIT | Moves to the next chord at the start of the next bar, or right away while resting. |
| HOME | Opens the Landscape page, for the whole garden. |
| ENV · ARP · LFO · SEQ | Open the layers' pages: Pad, Bells, Bass and Pulse. |
| FX · GLO | Open the Space and Setup pages. The lit button shows which page you're on. |
| SELECT | Turns to the previous or next page; the ends wrap. Hold HOME and turn SELECT for the tempo, or on Layer Engine, Layer Engine 2 and Matrix for the selected organism. With SEL held, SELECT is a page menu: turn to any page and let go. |
| ALGORITHM | Picks the mode: Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, or pentatonic major or minor. On Layer Engine it cycles the selected organism's routing. |
| PRESETS | Picks the piece (see [The pieces](#s7)); on Layer Engine, Layer Engine 2 and Matrix it picks the selected organism instead. |
| SEL | On a sound page other than Drone, opens the Layer Engine pages. On Layer Engine 2, Drone and Bells it switches the knob bank; on Matrix and Clock it changes the page's field. |
| KNOB 1–4 | Set the four values on the screen. A few clicks always move one step at a time, and a quick turn speeds up, so half a turn sweeps the whole range. |
| OCT− / OCT+ | Move the bells down or up an octave, up to two either way, from any page. |
| MASTER | Sets the volume. |
| SAVE | Saves all eight pieces. Hold it for 1.5 s to put the piece back to its recipe. |

To find out what a button does, hold it for a second (any button but PLAY), and a card explains it.
A key, a knob or another button puts the card away, and letting go does nothing else.

![SAVE's card over the Pad page: SAVES ALL EIGHT PIECES. KEEP HOLDING: THE PIECE BACK TO ITS RECIPE](img/screen-help.png "SAVE's card")

---

## 5. The screen

![The startup screen: Aspen Breeze over the aspen trees](img/screen-splash.png "The startup screen")
![The Landscape page at dusk: Immortality, D Dorian, tempo 72; the chord Dm7 in the middle of the flock, the five level bars on the left and the pulse rings on the right; TEMPO 72, EVOLVE 35, MOTION 50, DRIFT 39s](img/screen-garden.png "The Landscape page (HOME)")
![The Pad page of the piece Identity: F Lydian, tempo 84, the chord FM7; LEVEL 85, SWELL 65, BRIGHT 60, COLOUR Voices](img/screen-voices.png "Identity, a piece with the sung pad")

- The top line shows the piece, its root and its mode. On the right are a slow beat light (a play
  triangle while resting), the tempo (EXT when it follows MIDI clock), a dot when there are unsaved
  changes, and the battery. Messages such as "ADDED F#" and "NEXT CHORD" show here for a moment.
- The battery shows three bars when it's full, and fewer as it runs down. At one bar or none it
  turns red, and it's time to charge. When it's plugged into a computer, it shows a lightning bolt
  instead. While it charges from a wall charger, the bars read high.
- At the top right of the garden, a thin bar fills up on the way to the next chord. While frozen,
  it says "held".
- The chord's name is in the middle of the garden's flock, a drift of small marks that gathers
  and spreads with the music.
- On the left are the five layers' levels as they sound: pad, bells, bass, pulse and drone.
- On the right are the three pulse rings: the thump (16 steps), the closed hat (12) and the open
  hat (7). The hits fade while the pulse sits a few bars out.
- At the bottom are the page's name and sixteen dots, one for each page, then its four values, one
  for each knob. Each value has a dial (or, for a switch, its positions). The one you're turning
  lights up.

![The Space page with ECHO TIME lit as it turns, set to 2 bars; ECHO 40, REVERB 75, SIZE 82](img/screen-turning.png "Turning Echo time on the Space page")

---

## 6. The garden

Aspen Breeze grows four organisms from one scale and one chord, with the drone as an optional fifth layer.

- The **pad** is four breathing voices. Each one swells in, hangs and fades on its own cycle. The
  cycles have different lengths, around 11 to 19 seconds at first, like the tape loops of "2/1".
  Each voice takes its note of the chord as it starts, so the chord forms and dissolves instead of
  sitting still. The pad can be a filtered Rhodes that blooms brighter as it swells, or sung voices.
  Every so often (set by **Drift**), the chord moves to another one in the scale. Voices on notes
  the new chord shares hold to the end of their breath. The others fade out and breathe in again on
  their new notes.
- The **bells** are FM bells, struck softly like a piano slowed to half speed. Four tape loops play
  them, 13, 17, 23 and 29 beats long. Each loop holds a few notes, so the loops slide against each
  other and the melody never quite repeats. Each loop has its own shade of bell, and now and then a
  note rings with its octave.
- The **bass** plays the chord's root, low, soft and gliding, and sometimes leans on the fifth.
- The **pulse** is a soft thump tuned to the chord's root, a closed hi-hat and an open one. Each
  plays its own Euclidean pattern, over 16, 12 and 7 sixteenths, so they make polyrhythms. The
  patterns slowly turn, and gain or lose a hit.

Then comes the space, after Eno's chain for *Discreet Music*: a short tape echo, a long tape loop
and a plate reverb. The tape loop is up to 5.6 seconds long and has two heads, and each repeat
comes back darker and thinner. The space is most of what you hear. The echo is stereo, and it
changes as it goes. With **Motion** up, its two heads wander across the stereo field and the
repeats fall in changing patterns. Now and then the second head slides to another part of the
loop, bending the repeats a little as it goes.

Two things move over it all:

- A slow tide takes a few minutes to swing between sparse and full. Sparse means fewer bells, a
  darker pad, a quieter pulse and more reverb. **Motion** sets how far it swings, and how far the
  smaller things wander: pitch, pan, the vowel and the echo's heads.
- With **Evolve** up, the layers take rests. The pulse sits out two to four bars, the bass skips
  a chord, or a bell loop goes quiet for one time round.

---

## 7. The pieces

Turn PRESETS to choose one of eight pieces. Each piece is a recipe for the whole garden: the
layers, the sounds, the tempo, key and mode, how busy it is and how far it moves. Each one
remembers how you left it. To put the piece you're on back to its recipe, hold SAVE for 1.5 s.
Tune, MIDI out and Lights are shared by all the pieces. The set ranges from dark to soothing to
uplifting, and several pieces bring in the Drone and Event Tones layers.

| Piece | What it is |
|---|---|
| **Immortality** | D Dorian, 72: bright and hopeful. A warm Rhodes, Bell voices and a light pulse. |
| **Nostalgia** | Bb Aeolian, 56: sad and distant. Wood bells, long echoes, a Wind drone and dark Event Tones. |
| **Identity** | F Lydian, 84: Glass bells, the sung Voices, a busy pulse and a bright event layer. |
| **Mirror** | G Mixolydian, 100: Glass bells an octave up and a shimmering event layer. |
| **Stalker** | F# Phrygian, 64: dark and tense. Wood bells, a low bass, a slow Wind drone and dark Event Tones. |
| **Coast** | A pentatonic major, 68: soothing. Vibes bells, a Surf drone, long echoes and sparse bells. |
| **Slowness** | Eb pentatonic minor, 44: very slow. Pluck bells, long swells and bird whistles in the drone. |
| **50 Miles** | E Ionian, 112: uplifting. Vibes bells, a forward pulse and a lively event layer. |

---

## 8. The pages

Each of the four organisms has its own page and its own button, with four values on KNOB 1–4. On the
layer pages KNOB 1 is the layer's level (the Drone's Sound bank puts its Sound selector there). Turn
SELECT to step through the pages in this order: Landscape, Drone, Pad, Bells, Bass, Pulse, Space, Setup,
then the garden's Layer Engine, Layer Engine 2, Matrix, Clock, Event Tones, Filter, Chord and Compose
pages.
Drone, Event Tones and the last seven have no button of their own: press SEL from a sound page other than
Drone to jump to Layer Engine, or keep turning SELECT. SEL + SELECT opens a page menu for any page if
you'd rather jump than step.

### HOME: Landscape

![The Landscape page: TEMPO 72, EVOLVE 35, MOTION 50, DRIFT 39s](img/screen-garden.png "The Landscape page")

- **Tempo** goes from 30 to 120. You can also hold HOME and turn SELECT from any page.
- **Evolve** sets how restless the garden is. At 0, the loops repeat exactly. Turn it up, and now
  and then a bell note changes or moves as its loop comes round, the pulse patterns turn and gain
  or lose a hit, and the layers take rests.
- **Motion** sets how far the tide swings, and how much the pitch, pan, vowel and echo wander. At
  0, the echo stays put, with one head left and one right.
- **Drift** sets how long a chord lasts before the pad moves on, from 20 seconds to 5 minutes,
  each time a little more or less. Press EDIT to move on now.

### Drone: the evolving bed

![The Drone page: DRONE 35, TEXTURE 45, MOVEMENT 40, TONE 50](img/screen-drone.png "The Drone page")

The drone is a sustained chord layer that follows the pad. At **Drone 0** it is silent. Raise it to
bring in a low bed. The page has two banks; SEL switches them. The **Drone** bank has its level,
**Texture**, **Movement** and **Tone**. The **Sound** bank puts **Sound** on KNOB 1, choosing **Surf**,
**Wind** or **Birds**, followed by the same Texture, Movement and Tone controls. Texture detunes its second
partial and thickens the bed; Movement sets how slowly it drifts and how quickly the surf or gusts
rise and fall; Tone darkens or brightens its low-pass. Surf is a pink-noise swell; Wind is a higher, rustling wind-through-leaves texture;
Birds is a band-passed wind with short, high whistles drawn from the chord. It is internal only and feeds the same echo and reverb as the rest.

---

### ENV: Pad

![The Pad page: LEVEL 60, SWELL 68, BRIGHT 55, COLOUR Rhodes](img/screen-pad.png "The Pad page")

- **Level** sets the pad's volume.
- **Swell** sets how long the voices breathe, from a few seconds to about half a minute.
- **Bright** opens the pad's filter and brightens the Rhodes. With Voices, it also moves the vowel
  from "oo" to "eh".
- **Colour** picks Rhodes or Voices. Each piece keeps its own.

Press SEL for the Pad's second bank (as with Bells and Drone): **Width** spreads the four voices'
detune from a single narrow voice to a wide unison — for Rhodes and Voices alike. At 0 the pad is as
it always was. It is saved with the piece.

![The Pad page's Voice bank: WIDTH 0](img/screen-pad-voice.png "The Pad page, Voice bank")

### ARP: Bells

![The Bells page: LEVEL 70, DENSITY 45, TONE 65, OCTAVE 0](img/screen-bells.png "The Bells page")

- **Level** sets the bells' volume.
- **Density** sets how many notes each loop holds, from none at 0 to five at the top. You'll hear
  the change as each loop comes round.
- **Tone** goes from round and softly struck to a long metallic clang.
- **Octave** moves the bells up to two octaves down or up. OCT− and OCT+ do the same.

Press SEL for the Bells' second bank, its instrument: **Voice** picks Bell, Glass, Wood, Pluck or
Vibes; **Strike** goes from a hard strike to a soft one; **Air** adds a short noise transient; and
**Body** sets how much of the metallic side is heard. The Voice bank is saved with the piece.

![The Bells page's Voice bank: VOICE Glass, STRIKE 50, AIR 0, BODY 50](img/screen-bells-voice.png "The Bells page, Voice bank")

### LFO: Bass

![The Bass page: LEVEL 45, OCTAVE 0, GLIDE 20, FIFTH 35](img/screen-bass.png "The Bass page")

- **Level** sets the bass's volume.
- **Octave** puts the bass one octave down, at home, or one octave up.
- **Glide** sets how slowly the bass slides to its next note, from a quick step to over a second.
- **Fifth** sets how often the bass leans on the fifth, halfway through a chord.

### SEQ: Pulse

![The Pulse page: LEVEL 35, HITS 30, SWING 50%, HATS 45](img/screen-pulse.png "The Pulse page")

- **Level** sets the pulse's volume.
- **Hits** sets how many beats the three rings play. At 0, there's no pulse.
- **Swing** pushes the off sixteenths later, from straight (50%) to a heavy lilt (75%).
- **Hats** goes from dark and long to bright and crisp.

### FX: Space

![The Space page: ECHO 40, ECHO TIME 1 bar, REVERB 75, SIZE 82](img/screen-space.png "The Space page")

- **Echo** sets how much goes to the echoes.
- **Echo time** sets the tape loop's length: a dotted quarter, a half, a dotted half, or 1, 2 or 4
  bars. At slow tempos, it's shortened to fit the loop's 5.6 seconds. The second head repeats at
  three quarters of that. With Motion up, it moves between two thirds, five eighths, a half and
  three eighths.
- **Reverb** sets how much goes to the plate.
- **Size** sets how long the plate rings, from a room to a long hall, and how many times the echo
  comes back.

### GLO: Setup

![The Setup page: ROOT D, TUNE 0, MIDI OUT On, LIGHTS On](img/screen-setup.png "The Setup page")

- **Root** sets the key's root note, and the scale moves with it.
- **Tune** fine-tunes Aspen Breeze by up to 50 cents either way.
- **MIDI out** turns MIDI out on or off.
- **Lights** has three settings. With On, the keys light the scale, and the unlit buttons glow
  dimly so you can find them on the black FM-1. With Keys, only the keys light. Off turns the
  lights off.

The top right of this page shows how much of the FM-1's time the sound takes (CPU).

### Layer Engine: the organisms

![The Layer Engine page: Pad active and routed to the legacy layer, the event engine and USB; ACTIVITY 100, PROBABILITY 100, DENSITY 100, MOTION 100](img/screen-live.png "Layer Engine: the organisms")

Press SEL from a sound page other than Drone, or turn SELECT past Setup. The header shows the selected
organism, whether it is active, and its routing. PRESETS picks the organism (on this page and Layer Engine 2 and
Matrix); holding HOME and turning SELECT does the same.

- **Activity** rests the organism at 0 and wakes it at 100. A resting organism still hears the
  others, but makes nothing of its own.
- **Probability** sets how likely it is to act at each decision.
- **Density** sets how busy or sparse it is.
- **Motion** sets how far its pitch and time wander, and how much the pad's vowel and pan move.

### Layer Engine 2: the organism and its space

Layer Engine 2 has two banks; SEL switches them. The header still shows the selected organism.

![Layer Engine 2's Organism bank: EV SEND 100, EVOLUTION 100, ROUTE L+E+U C1, SEED off](img/screen-live2.png "Layer Engine 2: the Organism bank")

**Organism** (the first bank):

- **Ev Send** sets how much this organism contributes to the shared event layer (0–100). The layer's
  master **Level** is on the Event Tones page. Each organism's Route decides whether it goes there at
  all.
- **Evolution** sets how quickly the organism's habits change.
- **Route** cycles the organism's destinations: the legacy layer, the event engine, USB, or any
  combination. The knob shows the mask and the USB channel.
- **Seed** makes the organism reproducible. Turn it to browse deterministic variations (0 clears);
  the header shows the seed's last four hex digits (`S-` means the shared stream).

![Layer Engine 2's Space bank: SPREAD 100, WANDER 40, USB CH 1, DIVISION 1x](img/screen-live2-space.png "Layer Engine 2: the Space bank")

**Space** (SEL again):

- **Spread** sets how wide the organism sits in the stereo field.
- **Wander** sets how far it slowly crosses the field; Evolution sets how quickly its destination
  changes.
- **USB ch** sets its MIDI channel, 1–16.
- **Division** sets its event-engine clock: 1x, 1/2, 1/4 or 1/8. The Clock page sets all four
  organisms at once, with transport too.

### Matrix: how the organisms listen

![The Matrix page: Pad as the listener row, with the four sources' modes and strengths; FIELD Mode](img/screen-matrix.png "The Matrix page")

The selected organism is the listener row; KNOB 1–4 are the four source organisms. SEL toggles
Mode, Strength and Timing. The grid shows the field you are editing and highlights the selected
row. The drone is a layer rather than an event organism, so it appears below the 4 x 4 grid with its
current level; it does not take part in the pair relationships. The modes are None, Imitate, Complement, Avoid, Reinforce, Compete, Synchronize and Respond.
Timing is the grid that Synchronize and Respond use.

### Clock: the event engine's time

![The Clock page: the four organisms on 1x and Global](img/screen-clock.png "The Clock page")

KNOB 1–4 are the four organisms. SEL toggles Division (1x, 1/2, 1/4, 1/8) and Transport (follow the
global transport, always run, or only while playing). These apply to the event engine; the legacy
layers keep the global transport.

### Event Tones: the shared event layer

![The Event Tones page: LEVEL 50, TIMBRE 0, SHAPE 0, TONE 100](img/screen-event-tones.png "Event Tones")

The event engine is a shared layer for notes routed to it from any organism. **Level** is its output;
**Timbre** moves the pure sine toward hollow and glassy harmonics; **Shape** goes from a quick strike to
a slow swell and longer decay; **Tone** is a low-pass from dark to open. At the defaults — Timbre 0,
Shape 0, Tone 100 — it is the original sine sound. Event Level is also the first knob on Layer Engine 2.

Matrix replies are also sent to USB on the **listening** Organism’s channel when its Route includes `U`; they follow with a short note-off.

### Filter: the master filter

![The Filter page: CUTOFF 100, RESONANCE 0, SWEEP 0, DEPTH 0](img/screen-filter.png "The Filter page")

A resonant low-pass across the whole sound, after the echo and reverb and before the output.
**Cutoff** closes it from open (100) down to a dark low-pass; with the others at their defaults —
Resonance 0, Sweep 0, Depth 0 — it is off and the sound passes untouched. **Resonance** adds a peak
at the cutoff, from a gentle lift to a sharp ring. **Sweep** is a slow LFO that moves the cutoff;
**Depth** sets how far it travels, up to about an octave and a half. A slow sweep with high Resonance
is the classic "breathing" filter movement; all four are in the piece.

### Chord: the harmony's colour and register

![The Chord page: HARMONY 0, VOICING 0s](img/screen-chord.png "The Chord page")

**Harmony** leans the chord into colour tones: at 0 the chords are as they always were (plain triads,
or 7ths in the bigger scales); rising, the fourth voice trades the 7th for the 9th, then the 11th.
**Voicing** moves the pad's register in semitones, down to −12 and up to +12 from its usual place:
lower makes the pad heavier, higher airier. Both are in the piece.

### Compose: build a piece

The **Compose** page is a small wizard for a user-defined ambient piece. **KNOB 1** selects one of
its twelve fields, **KNOB 2** sets that field's value, and **SELECT** moves between pages as usual.
The page lists all the fields:

- **Mood** (Uplifted, Calm, Warm, Reflective, Melancholy or Mysterious) sets the mode, brightness and
  register; **Second** adds a second mood, averaging brightness and tempo while the primary keeps the
  mode and register. Choose None for a single mood.
- **Speed** sets the tempo within the mood's range and scales note density and chord change.
- **Root** picks the key, or Auto for a seed-chosen root.
- **Drone** turns the drone layer on, **Drone dial** sets its level and texture depth, and **Texture**
  chooses Wind, Surf or Birds.
- **Pad**, **Bass** and **Beat** switch those layers on or off; **Bells** chooses Off, Bell, Glass,
  Wood, Pluck or Vibes. At least one of the layers (or the drone) must be on.
- **Silence** (Off or On) makes the mix fade out for ten seconds, hold for ten, and fade back in, at
  random intervals of three to six minutes, never more than once in three minutes. If the drone is on,
  it is not silenced: its level halves during the silence and returns to its setting afterwards.

On the last field (Silence), tap SEL (or hold it) to **Create**. The generated piece replaces the contents of the
current piece, is saved, and keeps the current piece's name. It replays identically from its seed; the
composer's inputs themselves are not stored, so opening Compose again starts fresh.

## 9. MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB.

- A note on channel 1 adds its note to the scale or takes it out, like a key.
- When MIDI clock comes in, Aspen Breeze follows its beat, and start and stop start and stop the garden.
  The screen shows EXT for the tempo.
- MIDI out is on by default. The pad plays on channel 1, the bells on 2, the bass on 3 and the
  pulse on 10, and each organism's channel can be changed on Layer Engine 2's Space bank. When Aspen Breeze runs on its own
  tempo, it also sends clock, start and stop. Turning MIDI out off sends all notes off.
- Each organism's Route decides whether its events go to the legacy layer, the additive event
  engine, USB, or a combination. The Clock page's division and transport apply only to the event
  engine.

### Screen reader

Aspen Breeze can tell a screen reader what its screen shows. Connect the FM-1 by USB, open
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click
Connect. It reads out the page you're on and its knobs, a knob's value as you turn it, the piece
and its key, the notes you add or take out, help cards, every message, and the chord each time
the garden moves on. It says them in words, such as "E flat pentatonic minor" rather than
"Eb Pent min".

The page can speak with its own voice, or pass everything to your own screen reader (VoiceOver,
NVDA, JAWS or TalkBack). Press W to hear the whole screen again: the page, the piece, the battery,
the chord and the scale. The FM-1 stays quiet until the page connects, so a DAW on the same cable
never sees it.

---

## 10. Saving

Aspen Breeze keeps all eight pieces in the FM-1's memory, each as you left it: the knobs, the scale,
the tempo, the organisms' behaviour, routing, USB channels, clocks, seeds and stereo places, the
interaction matrix, the pad's sound, the bells' octave and the composer's Silence setting, plus
Tune, MIDI out and Lights.

- Aspen Breeze saves by itself a few seconds after a change, but only while it rests. Writing to the
  memory interrupts the sound for a moment, so it never saves while the garden grows. A dot at the
  top of the screen means there are unsaved changes.
- Press SAVE to save now, whether it's playing or not.
- Hold SAVE for 1.5 s to put the piece back to its recipe. That isn't saved until the next save,
  so if you switch off before then, your version comes back.

---

## 11. Troubleshooting

To put the FM-1 in update mode, hold REC while you switch it on. If you installed m-bootloader
with the web installer, the installer can reach the FM-1 from there, and holding PLAY instead
opens m-bootloader's recovery menu. Without m-bootloader, REC starts the chip's own update mode,
which only the rescue below can reach.

If a button or knob does the wrong thing, calibrate the panel. Hold OCT− and OCT+ while you switch
the FM-1 on, and the screen asks you to press each button and turn each knob in turn.

If Aspen Breeze crashes, it shows a red CRASH screen and restarts by itself a few seconds later. The next
start shows RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the
problem, include that address and what you were doing.

If Aspen Breeze crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound,
but USB works, so the web installer can reach it. Reinstall Aspen Breeze, or put the stock firmware back
from the same page. Press PLAY to try starting Aspen Breeze normally again. If even safe mode fails twice,
the FM-1 drops into the chip's own update mode, and only the rescue below can reach it.

### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the web installer nor
M-VAVE's updater can see it. A script can put M-VAVE's firmware back, on a Mac, with the USB cable
you already have.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window asks to install the command line developer tools, click Install. When it has
   finished, paste the line again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. If it starts normally instead,
   switch it off, then hold REC while you switch it back on. The script catches it, checks the chip,
   saves a backup of the FM-1's memory in the `fm1-rescue` folder in your home folder, and asks
   before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1.
   The FM-1 then starts into its original firmware, and you can install Aspen Breeze again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them
against known fingerprints. It writes only the firmware area of the memory, never the bootloader or
the FM-1's own settings, and checks everything it writes. Running it again is always safe. If it
fails, copy everything in the Terminal window and
[open an issue](https://github.com/SalteeDog/mvave-fm1-garden/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) (a small RP2040 board
wired to the USB lines) can still reach it.

---

## 12. Parameters

The defaults are Immortality's; each piece has its own.

| Page | Value | Range | Immortality |
|---|---|---|---|
| Landscape | Tempo | 30–120 | 72 |
| Landscape | Evolve | 0–100 | 35 |
| Landscape | Motion | 0–100 | 50 |
| Landscape | Drift | 20 s – 5:00 | 25 (about 40 s) |
| Pad | Level | 0–100 | 60 |
| Pad | Swell | 0–100 | 68 |
| Pad | Bright | 0–100 | 55 |
| Pad | Colour | Rhodes, Voices | Rhodes |
| Pad | Width | 0–100 | 0 |
| Bells | Level | 0–100 | 70 |
| Bells | Density | 0–100 (0 to 5 notes a loop) | 45 |
| Bells | Tone | 0–100 | 65 |
| Bells | Octave | −2 – +2 | 0 |
| Bass | Level | 0–100 | 45 |
| Bass | Octave | −1 – +1 | 0 |
| Bass | Glide | 0–100 (20 ms – 1.2 s) | 20 |
| Bass | Fifth | 0–100 | 35 |
| Pulse | Level | 0–100 | 35 |
| Pulse | Hits | 0–100 | 30 |
| Pulse | Swing | 50%–75% | 50% |
| Pulse | Hats | 0–100 | 45 |
| Space | Echo | 0–100 | 40 |
| Space | Echo time | 1/4., 1/2, 1/2., 1 bar, 2 bars, 4 bars | 1 bar |
| Space | Reverb | 0–100 | 75 |
| Space | Size | 0–100 | 82 |
| Setup | Root | C – B | D |
| Setup | Tune | −50 – +50 cents | 0 |
| Setup | MIDI out | Off, On | On |
| Setup | Lights | Off, On, Keys | On |
| Layer Engine | Activity | 0–100 | 100 |
| Layer Engine | Probability | 0–100 | 100 |
| Layer Engine | Density | 0–100 | 100 |
| Layer Engine | Motion | 0–100 | 100 |
| Layer Engine 2 | Ev Send | 0–100 | 100 |
| Layer Engine 2 | Evolution | 0–100 | 100 |
| Layer Engine 2 | Route | Legacy, event, USB, or any union | Pad/Bells: all; Bass/Pulse: legacy + USB |
| Layer Engine 2 | Seed | 0 clears; 1–100 variations | clear |
| Layer Engine 2 Space | Spread | 0–100 | Pad 100, Bells 85, Bass 30, Pulse 70 |
| Layer Engine 2 Space | Wander | 0–100 | Pad 40, Bells 60, Bass 25, Pulse 50 |
| Layer Engine 2 Space | USB ch | 1–16 | Pad 1, Bells 2, Bass 3, Pulse 10 |
| Layer Engine 2 Space | Division | 1x, 1/2, 1/4, 1/8 | 1x |
| Matrix | Mode | None, Imitate, Complement, Avoid, Reinforce, Compete, Synchronize, Respond | as the old fixed relationships |
| Matrix | Strength | 0–100 | 25, 20, 15, 20 on those pairs |
| Matrix | Timing | 1x, 1/2, 1/4, 1/8 | 1x |
| Clock | Division | 1x, 1/2, 1/4, 1/8 | 1x |
| Clock | Transport | Global, Always, Playing | Global |
| Bells Voice | Voice | Bell, Glass, Wood, Pluck, Vibes | Bell |
| Bells Voice | Strike | 0–100 | 50 |
| Bells Voice | Air | 0–100 | 0 |
| Bells Voice | Body | 0–100 | 50 |
| Drone | Drone | 0–100 | 0 |
| Drone | Texture | 0–100 | 45 |
| Drone | Movement | 0–100 | 40 |
| Drone | Tone | 0–100 | 50 |
| Drone | Sound | Surf, Wind, Birds | Surf |
| Event Tones | Level | 0–100 | 50 |
| Event Tones | Timbre | 0–100 | 0 |
| Event Tones | Shape | 0–100 | 0 |
| Event Tones | Tone | 0–100 | 100 |
| Filter | Cutoff | 0–100 | 100 |
| Filter | Resonance | 0–100 | 0 |
| Filter | Sweep | 0–100 | 0 |
| Filter | Depth | 0–100 | 0 |
| Chord | Harmony | 0–100 | 0 |
| Chord | Voicing | −12 – +12 semitones | 0 |
| ALGORITHM | Mode | 8 modes, or Custom | Dorian |
| Compose | Silence | Off, On | Off |

Drone Texture: 0 is a clean bed; 100 is strong detune plus the selected noise texture (Surf, Wind or Birds).

---

## 13. Credits

- **AMB-1**, the instrument Aspen Breeze grew from, was created by **Charles Vestal**. Aspen Breeze
  is developed by **Kieran Walsh**.
- Aspen Breeze is free software under the Mozilla Public License 2.0. If you share a changed version,
  share the source of the files you changed too.
- The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
  length, and the echo and tape-delay chain of *Discreet Music*.
- The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997), by way of
  [FoMni-1](https://charlesvestal.github.io/fm1-fomni/).
- The Euclidean rhythms are Godfried Toussaint's reading of Bjorklund's algorithm.
- The platform (hardware layer, USB, update loader, installer and storage) is
  [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
  from **Felucca** by Leo Kuroshita, Hügelton Instruments.
- The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners. Aspen Breeze is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
