# FM1x

**A ten-voice virtual analog synth for the M-VAVE FM-1, modelled on the architecture of the Yamaha AN1x of 1997. By [drip-133](https://li.sten.to/drip-133).**

![The start screen, the play page and the step page](docs/img/hero.png)

- **Two oscillators a voice** with sync, FM, ring modulation and noise, into six kinds of filter
- **Two scenes in every sound:** blend them with a knob or the mod wheel
- **Movement you draw:** a four-track Free EG, an arpeggiator and a 16-step sequencer
- **32 warm, worn factory sounds:** tape pads, sub basses, airy leads and arpeggios, all synthesized
- **64 sounds of your own**, which you name on the FM-1's keys
- **MIDI and sound over one USB cable**

## Get it

**[Download FM1x_install.zip](release/FM1x_install.zip)** (version 0.6), then follow [Install](MANUAL.md#1-install) in the manual. You need Python 3.12 and a USB data cable.

**The manual:** [read it here](MANUAL.md) or [as a PDF](docs/FM1x_manual.pdf).

> **Custom firmware is at your own risk.** This is an early version. It has not been confirmed on a real FM-1 yet: so far it was tested on a computer. Back up first: saving can overwrite the sounds of other custom firmwares. If something goes wrong, see [Problems and fixes](MANUAL.md#10-problems-and-fixes).

It runs on both FM-1 flash chips (`0x856014` and `0xB36014`) and carries Felucca's update loader, so you can install another firmware later.

## How it compares with the original

| | AN1x | FM1x |
| --- | --- | --- |
| Voices | 10 | Up to 10, fewer when the chip is busy |
| Oscillators | 2, with sync, FM, ring modulation, noise, feedback | The same set |
| Filter | Low pass 24 / 18 / 12 dB, band pass, high pass, band reject, plus a high pass | The same set |
| Scenes | 2, with morphing, dual and split | The same, the split fixed at middle C |
| Free EG | 4 tracks, up to 16 seconds | 4 tracks, 1 beat to 8 bars |
| LFO 1 | 21 shapes | 10 shapes |
| Arpeggiator | 30 patterns | 10 patterns over 1 to 4 octaves |
| Sequencer | 16 steps, 128 user patterns | 16 steps, one pattern in each sound |
| Effects | 14 variations, 5 delays, 8 reverbs, EQ | 8 variations, 7 delays, 4 reverbs, EQ |
| User sounds | 128 | 64 |
| Keyboard | 61 keys, aftertouch, ribbon | The FM-1's 27, with octave buttons |

It follows published specifications and was not measured against a real unit, so expect the character, not an exact clone. It has no Yamaha code, samples or presets and does not load AN1x sounds.

## Build it yourself

You need Linux x86-64 (or macOS or Windows with Docker or WSL), Python 3, JieLi's compiler and JieLi's SDK:

```sh
pip3 install Pillow numpy
sh tools/get_toolchain.sh
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
sh build.sh --release 0.6     # makes build/fm1x-0.6.fwsc
sh tests/run_tests.sh
```

GitHub can build it too: each push runs [the build workflow](.github/workflows/release.yml), and the file is under **Actions > the run > Artifacts**.

| Where | What |
| --- | --- |
| `firmware/src/fm1x.c` | The app: buttons, knobs, storage, MIDI |
| `firmware/src/fm1x_engine.h` | The voices, scenes, Free EG, arpeggiator and sequencer |
| `firmware/src/fm1x_fx.h` | The effects |
| `firmware/src/fm1x_patches.h` | The factory sounds |
| `firmware/src/fm1x_ui.h` | The screen |
| `tests/run_host.sh` | Runs the firmware on a computer: sound as WAV, screens as images |
| `docs/API.md`, `docs/RULES.md` | How the platform works, and the chip's rules |

What changed in each version is in the [changelog](CHANGELOG.md).

## Licence and credits

FM1x is free software under the [GNU GPL, version 3](LICENSE). If you share a firmware built from it, share its source too.

It is built on [Dinghy](https://github.com/zvenson/dinghy) 0.6.1 by zvenson, on the platform of [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments), as [SLOOP](https://github.com/isod89/sloop-fm1) by isod89 carries it. The full list is in [LICENSING.md](LICENSING.md).

Yamaha and AN1x are trademarks of Yamaha Corporation. M-VAVE and FM-1 belong to their owners. None of them made or endorses this project.
