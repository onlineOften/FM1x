# FM1x manual

*A ten-voice virtual analog synth for the M-VAVE FM-1, by drip-133. For version 0.6.*

<p><img src="docs/img/splash.png" width="230" alt="The start screen"> <img src="docs/img/play.png" width="230" alt="The play page"> <img src="docs/img/step.png" width="230" alt="The step page"></p>

FM1x turns the FM-1 into a polyphonic analog-style synth. It follows the published architecture of the Yamaha AN1x of 1997: two oscillators a voice, a many-sided filter, and two versions of every sound that you can blend while you play. If you read only one chapter, read "Your first five minutes".

**Contents:** [Install](#1-install) · [Your first five minutes](#2-your-first-five-minutes) · [Buttons and knobs](#3-buttons-and-knobs) · [The screen](#4-the-screen) · [Shaping a sound](#5-shaping-a-sound) · [Movement](#6-movement-arpeggio-sequencer-free-eg) · [Saving and naming](#7-saving-and-naming) · [Setup](#8-setup-the-glo-pages) · [MIDI and USB](#9-midi-and-usb) · [Problems and fixes](#10-problems-and-fixes) · [Factory sounds](#11-factory-sounds)

## 1. Install

Custom firmware is at your own risk. Your FM-1 should already run M-VAVE's V15 or another custom firmware.

**Before you start:** back up your sounds and projects. FM1x keeps its data where other custom firmwares keep theirs, so saving can overwrite their sounds, and it cannot read their projects. Charge the FM-1, connect it straight to the computer with a USB data cable, and close every other music or MIDI program and browser tab.

1. Install **Python 3.12** from [python.org](https://www.python.org/downloads/). Newer versions may lack a part the installer needs.
2. Download `FM1x_install.zip` from the [release folder](release) and unzip it.
3. Open a terminal in the unzipped folder and run these lines one at a time.

On Windows:

```
py -3.12 -m pip install mido python-rtmidi
py -3.12 fm1_install.py --info
py -3.12 fm1_install.py fm1x-0.6.fwsc
```

On a Mac:

```
python3.12 -m pip install mido python-rtmidi
python3.12 fm1_install.py --info
python3.12 fm1_install.py fm1x-0.6.fwsc
```

The `--info` line only reads. Go on when it names your FM-1. The last line asks before it writes. **Keep the FM-1 connected and switched on until it has restarted.**

**Updating:** run the last line with the new file. Your saved sounds should stay.

**Going back:** open [thefirmwarehub.com](https://thefirmwarehub.com) in Chrome or Edge and choose the official firmware or any other.

## 2. Your first five minutes

1. **Play.** Switch on and hold a chord. You hear FADED REEL, a tape pad.
2. **Open it up.** Turn **KNOB 4** (MORPH). The sound moves to its second version: brighter, with more wobble. A mod wheel over MIDI does the same.
3. **Move the filter.** Turn **KNOB 1** for the cutoff and **KNOB 2** for the resonance.
4. **Try the others.** Turn **PRESETS** through the 32 sounds: pads in A1, basses in A2, leads in A3, arpeggios in A4.
5. **Start an arpeggio.** Go to A41 CAROUSEL and hold a chord. Press **GLO** until the screen says GLOBAL and turn **KNOB 3** down to a TEMPO of about 90.
6. **Keep one.** Press **SAVE**, type a name on the keys, and press **SAVE** again.

## 3. Buttons and knobs

| Control | What it does |
| --- | --- |
| Keys | Play, up to ten notes, and light with what sounds. On the naming screen they type |
| **OCT-** / **OCT+** | Octave down / up, two each way |
| **HOME** | The PLAY page. Held for 5 seconds: the QR code, which any button or knob closes |
| **EDIT** | VCO 1, sync, FM, VCO 2, mixer, VCA, VCF, VCF 2 |
| **ENV** | Filter, amp and pitch envelopes |
| **LFO** | LFO 1, what it moves, LFO 2 |
| **FX** | Variation, delay, reverb, EQ |
| **ARP** / **SEQ** | The arpeggiator / the step sequencer |
| **SEL** | The Free EG |
| **GLO** | Voice and global setup |
| **PLAY** | Starts and stops the clock |
| **REC** | On the STEP page: write steps with the keys. On a Free EG page: get ready to draw. Elsewhere: tap the tempo |
| **SAVE** | Name and save the sound |
| **SELECT** knob | SCENE1, SCENE2 or MORPH |
| **ALGORITHM** knob | Walks through all the pages |
| **KNOB 1 to 4** | The four knobs on the screen. Fast turns take bigger steps |
| **PRESETS** knob | Sounds: A11 to A48 are fixed, U11 to U88 are yours |
| **MASTER** knob | Volume |

A page button opens the first page of its group. Press it again for the next one.

## 4. The screen

- **Top line:** the name of the page.
- **The green display:** the sound's number and name, then the scene, how the voices are layered, ARP or SEQ when one is on, and the tempo. A star after the number means that you changed the sound since loading it.
- **The picture:** what the page is about, such as an envelope or the steps. On the other pages it is the sound itself, live. The filter picture is a sketch, not a measurement.
- **The knobs:** the four values under your hand. The one you turned last is amber.

## 5. Shaping a sound

Two oscillators (VCO 1 and 2) make the tone, the mixer blends them, the filter (VCF) darkens it and the amplifier (VCA) shapes the loudness. Effects come last.

### Scenes: two sounds in one

Every sound holds two complete settings, SCENE1 and SCENE2. The **SELECT** knob picks one, or MORPH, which blends them with the MORPH knob or the mod wheel. The knobs always change the scene you hear. While morphing they change the nearer one: below 64 the first, from 64 the second. Switches such as a waveform cannot blend. They change over in the middle.

### VCO 1: the first oscillator (button EDIT)

<img src="docs/img/vco1.png" width="230" alt="VCO 1 page">

| Knob | Control | What it does |
| --- | --- | --- |
| 1 | WAVE | SAW, PULSE, SAW2 (two saws), MIX (saw and pulse) or SINE |
| 2 | WIDTH | The pulse width, or how far apart the two saws of SAW2 are |
| 3 | EDGE | Rounds the wave off. 127 is the full, bright wave |
| 4 | PITCH | In semitones |

VCO 2 has the same page, further along the EDIT button.

### SYNC: a harder edge (EDIT again)

<img src="docs/img/sync.png" width="230" alt="Sync page">

| Knob | Control | What it does |
| --- | --- | --- |
| 1 | SYNC | Restarts VCO 1 in time with a hidden master at the played pitch |
| 2 | RATIO | How far VCO 1 runs above that master, in semitones |
| 3 | MODSRC | What sweeps it: nothing, the pitch or filter envelope, LFO 1 or LFO 2 |
| 4 | AMOUNT | How far it sweeps, up or down |

### FM: bells and grit (EDIT again)

<img src="docs/img/fm.png" width="230" alt="FM page">

| Knob | Control | What it does |
| --- | --- | --- |
| 1 | FM DEP | How strongly VCO 1 is bent |
| 2 | FM SRC | By what: VCO 2, a sine at VCO 2's pitch, a sub oscillator, or noise |
| 3 | FINE | VCO 1 fine tuning, up to half a semitone |
| 4 | FINE | VCO 2 fine tuning. A few steps between the two make a sound wide |

### MIXER and VCA (EDIT again)

<img src="docs/img/mix.png" width="230" alt="Mixer page">

| Page | Control | What it does |
| --- | --- | --- |
| MIXER | VCO 1, VCO 2 | Their levels |
| MIXER | RING | The two multiplied: metal and bells |
| MIXER | NOISE | A little is breath, a lot is wind |
| VCA | FEEDBK | Feeds the filter's output back in: thicker, then rough |
| VCA | LEVEL, VEL | The sound's volume, and how much velocity changes it |
| VCA | PORTA | How long a slide between notes takes |

### VCF: the filter (EDIT again)

<img src="docs/img/vcf.png" width="230" alt="Filter page">

| Knob | Control | What it does |
| --- | --- | --- |
| 1 | TYPE | Low pass with 24, 18 or 12 dB, band pass, high pass, or band reject (BEF) |
| 2 | CUTOFF | Low is dark, high is bright |
| 3 | RESO | Emphasis at the cutoff |
| 4 | FEG | How far the filter envelope opens or closes it |

VCF 2 adds a high pass in front (HPF), key tracking (KEYTRK), and velocity to the filter envelope (VEL). The panel's keys have one velocity, so VEL matters with a MIDI keyboard.

### Envelopes: the shape of a note (button ENV)

<img src="docs/img/aeg.png" width="230" alt="Amp envelope page">

| Page | Control | What it does |
| --- | --- | --- |
| FILTER EG | ATTACK, DECAY, SUST, REL | How the filter moves through a note |
| AMP EG | The same four | How the loudness does. From about 1 ms to some seconds |
| PITCH EG | DECAY, DEPTH | A pitch sweep at the start of each note |
| PITCH EG | TARGET | Which oscillators it moves |

### LFOs: slow movement (button LFO)

<img src="docs/img/lfo1.png" width="230" alt="LFO 1 page">

| Page | Control | What it does |
| --- | --- | --- |
| LFO 1 | WAVE, SPEED | Ten shapes, from one cycle in 25 seconds to 40 a second |
| LFO 1 | DELAY | It waits, then fades in after each note |
| LFO 1 | PITCH | Vibrato, up or down |
| LFO 1 TO | FILTER, AMP, PWM | What else it moves |
| LFO 2 | SPEED, PWM, PITCH | A second, plain triangle |

**Try it, a worn tape:** set WAVE to S&H SM (a smoothed random), SPEED to about 65 and PITCH to about +9. All notes drift together, as on a tape machine that needs service. Most of the factory sounds are built on this.

### Effects (button FX)

<img src="docs/img/fx.png" width="230" alt="Variation page">

| Page | What it offers |
| --- | --- |
| VARIATION | Chorus, ensemble, flanger, phaser, rotary, drive, distortion, wah |
| DELAY | Stereo, crossed, tape, or in time with the tempo (T.1/16, T.1/8, T.1/8D, T.1/4) |
| REVERB | Room, plate, hall, basin |
| EQ | Low, mid, high |

## 6. Movement: arpeggio, sequencer, Free EG

### The arpeggiator (button ARP)

<img src="docs/img/arp.png" width="230" alt="Arpeggio page">

| Knob | Control | What it does |
| --- | --- | --- |
| 1 | ARP | On or off |
| 2 | PATT | Ten patterns: up, down, both ways, random, the order you played, whole chords and more |
| 3 | RATE | Note values from 1/4 to 1/32 |
| 4 | OCTAVE | Spreads it over one to four octaves |

ARP FEEL has GATE (note length), SWING, and HOLD, which plays on after you let go. The first key starts the clock and the last one stops it, unless you started it with PLAY.

### The step sequencer (button SEQ)

<img src="docs/img/step.png" width="230" alt="Step page">

Each sound holds one pattern of up to 16 steps. It follows the key you hold: a step's NOTE is counted from that key.

| Page | Control | What it does |
| --- | --- | --- |
| STEP | STEP | Which step the other knobs change |
| STEP | NOTE, VELOC, GATE | Its pitch, loudness (0 is a rest) and length |
| STEP CTRL | CTRL, TO CUT | A filter move for each step, and how much all of them count |
| SEQUENCER | SEQ, LENGTH, LOOP, RATE | On or off, how many steps, the direction, the note value |

**Write with the keys:** on the STEP page press **REC**. Each key you play fills a step and moves on. C4 is the held key's own pitch. Press REC again to stop. When both are on, the sequencer plays and the arpeggiator waits.

### The Free EG (button SEL)

<img src="docs/img/freeeg.png" width="230" alt="Free EG page">

Four tracks of movement that you draw by turning the knobs. They play back with your notes.

1. On a Free EG page, press **REC**. If no track has a target yet, they get cutoff, resonance, FM depth and pulse width.
2. Play a key. The line starts to run.
3. Turn **KNOB 1 to 4** while it runs. Each draws its own track.
4. Press **REC** again to keep it.

FREE EG TO picks what each track moves. FREE EG SET has the length, from one beat to eight bars, and the loop: forward, reverse, alternating, or once.

## 7. Saving and naming

Press **SAVE**. The naming screen opens.

<p><img src="docs/img/name.png" width="230" alt="Naming page"></p>

| Control | What it does |
| --- | --- |
| Keys | A to Z from the left; the last key is a space. They are silent here |
| **OCT+** | Numbers and signs, and back to letters |
| **OCT-** | Delete |
| **KNOB 1** | Move the cursor |
| **KNOB 2** | Change the letter at the cursor |
| **PRESETS** | The slot, U11 to U88. The screen shows what is in it |
| **SAVE** | Save the sound under this name |
| **HOME** | Leave without saving |

A name has up to 12 characters. The first letter you type replaces the old name. To correct the old name instead, start with KNOB 1 or OCT-.

Saving replaces what was in the slot, and the sound stops for a moment. A sound keeps its scenes, effects, arpeggio, steps and Free EG. **Changes you do not save are lost when you load another sound or switch off.** An empty slot loads a plain sound, a good place to start your own.

## 8. Setup: the GLO pages

<p><img src="docs/img/voice.png" width="230" alt="Voice page"> <img src="docs/img/global.png" width="230" alt="Global page"></p>

| VOICE | Kept with the sound |
| --- | --- |
| MODE | POLY, MONO, or LEGATO (overlapping notes keep the envelope running) |
| LAYER | SINGLE; UNISON (two voices a key, five in MONO and LEGATO); DUAL (both scenes at once); SPLIT (SCENE1 below middle C, SCENE2 from there up) |
| DETUNE | How far the unison voices spread |
| SCENE | The same as the SELECT knob |

| GLOBAL | Kept for the whole FM-1 |
| --- | --- |
| CHAN | OMNI hears every channel, or choose 1 to 16 |
| SYNC | AUTO follows a MIDI clock when one comes in. INTERN always uses the own tempo |
| TEMPO | 40 to 240 beats a minute |
| TUNE | Up to a semitone up or down |

## 9. MIDI and USB

- **Over USB**, the FM-1 appears as "FM1x (FM-1)". It receives and sends MIDI, and a computer can record its sound over the same cable.
- **MIDI in** also works on the TRS jack. Pitch bend moves two semitones.
- **The keys** send notes. The notes of the arpeggiator and the sequencer are not sent.
- **A program change** picks a sound: 0 to 31 are A11 to A48, 32 to 95 are U11 to U88.
- **Clock, start and stop** that come in run the arpeggiator and the sequencer, with SYNC on AUTO.

| Controller | Moves | Controller | Moves |
| --- | --- | --- | --- |
| 1 | Morph, or vibrato in SCENE1 and SCENE2 | 27 to 30 | Filter envelope A, D, S, R |
| 5 | Portamento | 64 | Sustain pedal |
| 7 | Volume | 71 / 74 | Resonance / cutoff |
| 16 / 17 | VCO 1 width / edge | 72 / 73 | Amp release / attack |
| 18 / 19 | Sync ratio / FM depth | 75 / 79 | Amp decay / sustain |
| 20 / 21 | VCO 1 / VCO 2 level | 76 / 77 / 78 | LFO 1 speed / pitch / delay |
| 22 / 23 | Ring / noise | 91 | Reverb |
| 24 / 25 | Feedback / high pass | 93 / 94 | Variation / delay |
| 26 | Filter envelope depth | 95 | Morph |

## 10. Problems and fixes

| Problem | Try this |
| --- | --- |
| It won't start, or an install was cut off | Hold **OCT-** while switching on. The screen says USB RESCUE. Install again, or go back to the official firmware on [thefirmwarehub.com](https://thefirmwarehub.com) |
| The installer doesn't find the FM-1 | Close other MIDI programs and browser tabs, use a data cable, avoid USB hubs, and switch the FM-1 off and on |
| No sound from the keys | Turn up MASTER. On VCF, raise CUTOFF. Or load a factory sound |
| Notes drop out of big chords | The chip is busy: FM1x lets a voice go before the sound breaks up. Use SINGLE instead of UNISON or DUAL, or shorter releases. Please report which sound it was |
| A knob seems to do nothing | You may be turning the other scene: check SELECT. WIDTH needs a PULSE or SAW2 wave. RATIO needs SYNC on |
| The arpeggio stands still | SYNC is on AUTO and another device sends a clock but no start, or it stopped: set SYNC to INTERN |
| My sound is gone after switching off | It was not saved. A star after its number says so |
| A red screen with numbers | Take a photo and open an issue |

## 11. Factory sounds

| Tape pads | Basses | Airy leads | Arpeggios |
| --- | --- | --- | --- |
| A11 FADED REEL | A21 SUB & SAW | A31 PAPER FLUTE | A41 CAROUSEL |
| A12 SCHOOLROOM | A22 RUBBER BAND | A32 KITE STRING | A42 PLAYGROUND |
| A13 OLD NEWSREEL | A23 PULSE FLOOR | A33 BREATH GLASS | A43 CUT GRASS |
| A14 PINE VALLEY | A24 DUSTY SUB | A34 THIN LIGHT | A44 BEAD CURTAIN |
| A15 WARPED SPOOL | A25 TIN SQUELCH | A35 TAPE WHISTLE | A45 WIND-UP TOY |
| A16 LAKE MIST | A26 SLOW WOBBLE | A36 CLOUD PIPE | A46 SCIENCE HOUR |
| A17 SUMMER '74 | A27 LONG GLIDE | A37 SEA GLASS | A47 TEST CARD |
| A18 SLIDESHOW | A28 CLAY THUMP | A38 FAR VOICES | A48 LONG DRIVE |

The arpeggios play when you hold a chord, SCIENCE HOUR and TEST CARD with one key. A tempo of 80 to 100 suits them.

---

FM1x is free software under GPL-3.0. Its source and credits are in the repository. Yamaha and AN1x are trademarks of Yamaha Corporation, M-VAVE and FM-1 belong to their owners, and none of them has anything to do with this project.
