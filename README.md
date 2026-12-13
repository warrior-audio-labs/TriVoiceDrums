# Tri Voice Drums

This is Tri Voice Drums, a plugin for VCV rack. It is essentially three modules that make up a complete digital drum machine. These modules also have compression and saturation, distortion and sample rate reduction. I wanted access to digital drum synthesis for a long time, so with the advent of rack access, this felt like the perfect time to see if I could get it. This plugin was vibe-coded with AI, OpenCode specifically. I am not a software developer and I do not claim to be. If you are a user then feel free to enjoy this plugin. And if you are a developer and feel that you can make a meaningful contribution to the development of this plugin, then please feel free to submit your contributions for review.

A three-part drum synthesis module for VCV Rack with RackAccess-first design:
a drum voice (oscillator with FM/mix, pitch envelope, click, filter, drive,
sample rate reduction), a snare voice (tone plus noise through a multimode
filter), and an FM hi-hat voice with choke — ported from the owner’s Music
Software Modular (Virak) Swift modules — plus a master saturation and
compression stage (from DigiDream Drums) with a summed Mix output and a global
Pre/Post switch for the individual part outputs. Panel 60HP; outputs peak
around ±5 V.

## Using Tri Voice Drums with VoiceOver and RackAccess

Tab order groups by voice, then the master section. Every voice has the same
shape: trigger input, accent CV, pitch CV, sound-shaping knobs, and its audio
output. Pitch knobs speak note name plus semitone offset; decay knobs speak
log-scale real times; percentages speak percent, following CV.

**Drum voice:** Drum main waveform (5 waveforms spoken by name), Drum pitch,
Drum pitch envelope amount (semitones), Drum amp decay, Drum FM mode (FM/Mix)
with FM amount, FM ratio (×), and FM waveform, Drum click amount, filter type
with cutoff (spoken in Hz) and resonance, drive, sample rate reduction, and
output level. CVs: accent, pitch, FM amount, filter cutoff, drive, sample
rate.

**Snare voice:** Snare tone waveform, Snare pitch, pitch envelope amount,
tone decay and noise decay, Tone level and Noise level, filter mode (spoken),
filter type with cutoff and resonance, click amount, drive, sample rate
reduction, and output level. CVs: accent, pitch, tone level, noise level,
filter cutoff, drive, sample rate.

**FM Hat voice:** Hat pitch, amp decay, FM ratios A and B (×), FM amounts A
and B (percent, 0–100% mapped across their range), Hat tone, filter type with
cutoff and resonance, drive, sample rate reduction, and output level.
Inputs: trigger, choke (a gate that closes the hat), accent, pitch, decay, FM
amount, drive, sample rate.

**Master section:** Master saturation and Master compressor (percent, each
with its own CV input adding ±50% at ±5 V), Master mix level, and **Part
outputs mode** — Pre master (dry) or Post saturation and compressor — which
switches whether the three part outputs tap the signal before or after the
master stage. The summed **Mix audio output** always passes through the master
stage.

Presets: **Default Kit** and **Saturated Kit**.

## Controls reference

Representative ranges (each voice mirrors the pattern):

| Control group | Range | Spoken value |
|---|---|---|
| Pitch (per voice) | note range per voice | note name plus semitones |
| Pitch envelope amount | semitones | semitones |
| Decays | log 1 ms–10 s class | real time |
| FM ratio | ×0.1–×16 | ratio multiplier |
| Filter cutoff | 20 Hz–20 kHz class | Hz |
| Drive / Sample rate reduction | 0–100% | percent |
| Output levels | 0–100% | percent |
| Master mix level | 0–200% scale | percent |

## Ports

| Port | Type | Notes |
|---|---|---|
| Drum Trigger / Accent CV / Pitch CV / FM Amount CV / Filter Cutoff CV / Drive CV / Sample Rate CV inputs | CV in | drum voice control |
| Drum Audio Output | audio out | mono, peaks around ±5 V |
| Snare Trigger / Accent CV / Pitch CV / Tone Level CV / Noise Level CV / Filter Cutoff CV / Drive CV / Sample Rate CV inputs | CV in | snare voice control |
| Snare Audio Output | audio out | mono |
| Hat Trigger / Choke / Accent CV / Pitch CV / Decay CV / FM Amount CV / Drive CV / Sample Rate CV inputs | CV in | hat voice control |
| Hat Audio Output | audio out | mono |
| Saturation CV / Compressor CV inputs | CV in | master stage modulation |
| Mix Audio Output | audio out | summed parts through saturation/compression |

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/TriVoiceDrums-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

Design documentation lives in `docs/TriVoiceDrums-Design.md`.

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

Tri Voice Drums is free software under the **GNU General Public License v3.0
or later** (see `LICENSE` and `NOTICE`). The drum, snare, and FM hat synthesis
is a C++ port of the author’s TriVoice1Drum / TriVoice2Snare / TriVoice3FMHat
Swift modules from the Music Software Modular (Virak) project (GPL-3.0),
including the shared drive and sample-rate-reduction helpers. The master
saturation/compression stage is a frozen copy of the processMaster stage from
DigiDream Drums (Warrior Audio Labs).
