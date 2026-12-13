# Tri Voice Drums Design — Three-Part Drum Synthesis Voice with Master Saturation and Compression

Build-ready design for one VCV Rack module containing three drum synthesis parts — Drum, Snare, and FM Hat — ported from the owner's Music Software Modular (Virak) Swift modules `TriVoice1Drum`, `TriVoice2Snare`, and `TriVoice3FMHat`, plus the master saturation/compression stage proven in DigiDream Drums. All owner decisions were locked on 2026-12-11. Items labelled **clone decision** are deliberate choices where the design space was open; implement as written. Items labelled **proposal** are recommendations included for owner review of this document.

## 1. Identity and packaging

- Module spoken name, plugin name, and Module ID: **Tri Voice Drums**. Slug `TriVoiceDrums`, test build `TriVoiceDrums-mac-arm64.vcvplugin`, brand Warrior Audio Labs (all owner-confirmed 2026-12-11).
- Package lives in its own project folder (`/Users/studiomac/Documents/open code projects/Tri Voice Drums/`). Test-build location (owner-provided 2026-12-11): `/Users/studiomac/Desktop/test builds/mac/vcv rack plugins/Tri Voice Drums`.
- Description field subtitle (proposal): "Three-part drum synthesis — drum, snare and FM hi-hat voices with master saturation and compression, accessible for RackAccess."
- Licence: GPL-3.0-or-later (the Swift source project is GPL-3.0; the DigiDream master stage is the author's own prior module). `LICENSE` (GPL-3 text) and `NOTICE` (source provenance: TriVoice Swift sources in Music Software Modular/Virak; master stage frozen copy from DigiDream Drums) ship in the package.
- Source references (read-only; do not modify that session): `Sources/MusicSoftwareModularCore/TriVoice1Drum.swift`, `TriVoice2Snare.swift`, `TriVoice3FMHat.swift` (ports/params/state); `AudioProcessor+Modules.swift` lines 3081 (Drum), 3386 (Snare), 3538 (Hat) (DSP); `Distortion.swift:5` (drive); `SampleRateReducer.swift:5` (sample hold). Master stage: `Digital Percussion Synth/src/DigiDreamDrums.cpp:258` (knobs/switch) and `:812` (`processMaster`).

## 2. Panel

- Size: **60HP wide (900 px) × standard Rack height (380 px)** (owner-decided 2026-12-11: compact panel).
- Four contiguous sections, left to right in signal order: **DRUM** (x 0–240), **SNARE** (x 240–480), **FM HAT** (x 480–720), **MASTER** (x 720–900). Section titles on the SVG at y≈38.
- Per-part parameter grid: 5 columns (section-relative centres x = 30, 78, 126, 174, 222) × 4 rows (y = 64, 116, 168, 220), filled in tab order (§5). Hat uses the same aligned grid (13 params occupy rows 1–3); whitespace in its fourth row is panel space, not missing controls.
- Jack grid per part: 2 rows (y = 272, 324), same 5 column centres. Inputs fill row-major; the part's audio output is the first jack of the second row in each part section.
- Master column: parameters in a 2×2 grid (centres x = 765, 855; rows y = 64, 116): Master saturation, Master compressor, Master mix level, Part outputs mode. Master jacks: Saturation CV input and Compressor CV input on row y = 272 (x = 765, 855); Mix audio output on row y = 324 (x = 765).
- Screws: standard four corners. SVG (`res/TriVoiceDrums.svg`, 900×380): title "Tri Voice Drums", section titles DRUM / SNARE / FM HAT / MASTER, and a short label above every knob, switch, and jack. All text inside panel; artwork secondary.
- Widget creation order is the §4 tab order, independent of coordinates.

## 3. Architecture summary

Three independent mono drum voices, each a faithful port of its Swift original (§8), each with its own trigger, accent, pitch and modulation CV inputs and its own audio output. A global master section follows them: the three dry part signals sum to the **Mix output**, which always passes through the DigiDream saturation/compression stage. A single global switch, **Part outputs mode**, chooses whether the three separate part outputs are tapped pre-master (dry) or run individually through the same stage (post), so the parts keep the stage when sent out separately to a mixer. **No gate-length triggering, sequencer, or arpeggiator functions exist** — one-shot voices fired by trigger/gate edges, driven by external Rack sequencers. No pan controls (originals are mono; the Mix output is a mono sum). No per-CV attenuverters (originals use fixed-depth additive CV; external utilities attenuate).

## 4. Tab order (creation order, exact)

Drum parameters (17), Drum inputs (7), Drum audio output, Snare parameters (17), Snare inputs (8), Snare audio output, Hat parameters (13), Hat inputs (8), Hat audio output, Master parameters (4), Saturation/Compressor CV inputs (2), Mix audio output.

Totals: **51 parameters, 25 inputs, 4 outputs** (80 tab stops).

## 5. Parameters (IDs are build contract)

IDs are assigned in tab order. Widgets: enum selectors with 3+ options are snap knobs with custom quantities speaking their labels; 2-option selectors are `CKSS` switches. Decay knobs are log-mapped (stored normalised 0–1, mapped exponentially between the listed min/max seconds, spoken in ms/s — **clone decision**, defaults unchanged). Filter cutoff knobs store the original 0–1 value and speak the resulting Hz (20 × 1000^value). Pitch knobs store semitones and speak the nearest note name and octave followed by the semitone value (MIDI convention, C4 = 60; e.g. "C2, 36 semitones") (owner-decided 2026-12-11). Level/ratio knobs speak % or × as listed.

### 5a. Drum parameters 0–16 (TriVoice1Drum)

| ID | Name | Widget / range | Default | Randomize |
|---|---|---|---|---|
| 0 | Drum main waveform | Snap, Sine/Triangle/Saw/Square/Noise | Sine | Off |
| 1 | Drum pitch | Knob 0–96 st (note display) | 36 (C2) | **Off** |
| 2 | Drum pitch envelope amount | Knob 0–96 st | 24 | On |
| 3 | Drum pitch decay | Log knob 0.001–2 s | 0.12 s | On |
| 4 | Drum FM mode | Switch FM / Mix | FM | Off |
| 5 | Drum FM amount | Knob 0–1 | 0 | On |
| 6 | Drum FM ratio | Knob 0.1–16 x | 2 | On |
| 7 | Drum FM waveform | Snap, as ID 0 | Sine | Off |
| 8 | Drum amp decay | Log knob 0.001–5 s | 0.35 s | On |
| 9 | Drum click amount | Knob 0–1 | 0.2 | On |
| 10 | Drum click decay | Log knob 0.001–0.2 s | 0.01 s | On |
| 11 | Drum filter type | Snap Low Pass/High Pass/Band Pass | Low Pass | Off |
| 12 | Drum filter cutoff | Knob 0–1 (Hz display) | 0.8 | On |
| 13 | Drum filter resonance | Knob 0–0.95 | 0.1 | On |
| 14 | Drum drive | Knob 0–1 | 0.1 | On |
| 15 | Drum sample rate reduction | Knob 0–1 | 0 | On |
| 16 | Drum output level | Knob 0–1 | 0.8 | On |

### 5b. Snare parameters 17–33 (TriVoice2Snare)

| ID | Name | Widget / range | Default | Randomize |
|---|---|---|---|---|
| 17 | Snare tone waveform | Snap Sine/Triangle/Saw/Square | Sine | Off |
| 18 | Snare pitch | Knob 24–96 st (note display) | 52 (E3) | **Off** |
| 19 | Snare pitch envelope amount | Knob 0–48 st | 12 | On |
| 20 | Snare pitch decay | Log knob 0.001–1 s | 0.08 s | On |
| 21 | Snare tone level | Knob 0–1 | 0.5 | On |
| 22 | Snare noise level | Knob 0–1 | 0.7 | On |
| 23 | Snare amp decay | Log knob 0.001–3 s | 0.25 s | On |
| 24 | Snare noise decay | Log knob 0.001–3 s | 0.18 s | On |
| 25 | Snare filter mode | Snap Noise Only/Mix/Tonal + Noise | Noise Only | Off |
| 26 | Snare filter type | Snap Low Pass/High Pass/Band Pass | Low Pass | Off |
| 27 | Snare filter cutoff | Knob 0–1 (Hz display) | 0.6 | On |
| 28 | Snare filter resonance | Knob 0–0.95 | 0.2 | On |
| 29 | Snare click amount | Knob 0–1 | 0.15 | On |
| 30 | Snare click decay | Log knob 0.001–0.1 s | 0.008 s | On |
| 31 | Snare drive | Knob 0–1 | 0.15 | On |
| 32 | Snare sample rate reduction | Knob 0–1 | 0 | On |
| 33 | Snare output level | Knob 0–1 | 0.8 | On |

### 5c. Hat parameters 34–46 (TriVoice3FMHat)

| ID | Name | Widget / range | Default | Randomize |
|---|---|---|---|---|
| 34 | Hat pitch | Knob 24–96 st (note display) | 60 (C4) | **Off** |
| 35 | Hat decay | Log knob 0.005–2 s | 0.15 s | On |
| 36 | Hat FM ratio A | Knob 0.1–16 x | 1.4 | On |
| 37 | Hat FM ratio B | Knob 0.1–16 x | 2.3 | On |
| 38 | Hat FM amount A | Knob 0–2 (display %) | 0.6 | On |
| 39 | Hat FM amount B | Knob 0–2 (display %) | 0.4 | On |
| 40 | Hat tone | Knob 0–1 | 0.6 | On |
| 41 | Hat filter type | Snap Low Pass/High Pass/Band Pass | High Pass | Off |
| 42 | Hat filter cutoff | Knob 0–1 (Hz display) | 0.8 | On |
| 43 | Hat filter resonance | Knob 0–0.95 | 0.1 | On |
| 44 | Hat drive | Knob 0–1 | 0.1 | On |
| 45 | Hat sample rate reduction | Knob 0–1 | 0 | On |
| 46 | Hat output level | Knob 0–1 | 0.8 | On |

### 5d. Master parameters 47–50 (DigiDream stage, owner-added)

| ID | Name | Widget / range | Default | Randomize |
|---|---|---|---|---|
| 47 | Master saturation | Knob 0–1 | 0 | On |
| 48 | Master compressor | Knob 0–1 | 0 | On |
| 49 | Master mix level | Knob 0–2 (display %) | 1 (100%) | On |
| 50 | Part outputs mode | Switch Pre master (dry) / Post saturation and compressor | Pre master (dry) | Off |

`PARAMS_LEN = 51`. All names above are exact spoken names (part prefixes are required so RackAccess can distinguish three controls called "Pitch"/"Drive" in the originals).

## 6. Ports (IDs are build contract)

Inputs 0–6 Drum: "Drum trigger input", "Drum accent CV input", "Drum pitch CV input", "Drum FM amount CV input", "Drum filter cutoff CV input", "Drum drive CV input", "Drum sample rate CV input". Output 0: "Drum audio output".

Inputs 7–14 Snare: "Snare trigger input", "Snare accent CV input", "Snare pitch CV input", "Snare tone level CV input", "Snare noise level CV input", "Snare filter cutoff CV input", "Snare drive CV input", "Snare sample rate CV input". Output 1: "Snare audio output".

Inputs 15–22 Hat: "Hat trigger input", "Hat choke input", "Hat accent CV input", "Hat pitch CV input", "Hat decay CV input", "Hat FM amount CV input", "Hat drive CV input", "Hat sample rate CV input". Output 2: "Hat audio output".

Inputs 23–24 Master: "Saturation CV input", "Compressor CV input". Output 3: "Mix audio output".

`INPUTS_LEN = 25`, `OUTPUTS_LEN = 4`. All ports are mono: a polyphonic cable on any input uses channel 1 only, and every output is a mono signal. Trigger/choke inputs respond to rising edges above 0.5 V (choke also acts while held, §8).

## 7. CV behaviour (preserved from the Swift originals unless noted)

All voltages sanitised (`isfinite`) and clamped. Additive CVs use the originals' fixed depth: effective = clamp(base + CV/10, range) for FM amount, tone/noise levels, filter cutoff, drive, and sample rate reduction. Master saturation/compressor effective amounts: clamp(knob + CV/10, 0, 1) (**clone decision**: DigiDream reaches these via its CV matrix; dedicated inputs at TriVoice's /10 depth match this module's style).

- **Accent CV** (all parts): accent = clamp(CV/10, 0, 1); velocity = accent > 0 ? 0.3 + 0.7·accent : 1. (Unpatched or 0 V accent = full velocity, as original.)
- **Pitch CV** (all parts): 1 V/octave added in semitones (CV × 12) to the pitch knob.
- **Hat decay CV**: decay = max(0.005, decayBase × (1 + max(0, CV/10))) — negative CV has no effect, as original.
- **Hat FM amount CV**: both FM amounts × (1 + max(0, CV/10)), as original.

## 8. DSP (faithful port; deviations listed in §15)

Rack-free engine in `src/TriVoiceDSP.hpp`. Per-sample processing at engine sample rate. All internal audio is in the originals' ±1 domain; Rack output scaling happens once at the end (§9).

**Shared pieces (exact transcriptions):**
- Waveforms: sine sin(2πp); triangle 4|p−0.5|−1; saw 2p−1; square p<0.5 ? 1 : −1; noise LCG `state = state·1664525 + 1013904223`, value ((state≫9)/2²³)·2−1. Naive (aliasing) waveforms are preserved deliberately (**clone decision**: no PolyBLEP upgrade — this is a sound-faithful port, not a redesign).
- Multimode SVF (Chamberlin): cutoffHz = 20·1000^cutoffMod; f = min(0.99, 2·sin(π·min(0.45, cutoffHz/sr))); q = max(0.05, 1−resonance); low += f·band; high = in − low − q·band; band += f·high; output selects low/high/band by filter type.
- Drive (`DistortionDSP`): g = 1 + d·20; out = clamp(tanh(x·g)/(1 + d·0.5), −1, 1).
- Sample rate reduction (`SampleRateReducerDSP`): holdSamples = int(1 + amount·64) (1–65, truncation as Swift `Int()`); sample-and-hold counter exactly as original (counter ≤ 0 reloads from input and sets counter = holdSamples, else decrements). Counter is in samples at any engine rate, as original.
- Envelopes: linear decrement 1/(decay·sr) per sample (implemented as sampleTime/decay), clamped at 0. Trigger rising edge sets amp/pitch/click (and noise) envelopes to 1 and resets click phase where the original does.

**Drum** (per sample, order preserved — noise-state advance order matters): accent/velocity; envelope updates; pitchSemitones = pitch + pitchCV·12 + pitchEnv·pitchEnvAmt; freq = 440·2^((semi−69)/12), safeFreq clamped 1…0.45·sr; FM amount with CV; fmPhase advances by safeFreq·ratio/sr and FM waveform is read (first noise advance if Noise); mode FM: main = waveform(mainPhase + fmSig·fmAmount·0.5), mode Mix: main = mainWave·(1−fmAmount·0.5) + fmSig·(fmAmount·0.5); mainPhase advances; click (sine at max(200, safeFreq·8) × clickEnv·clickAmount) added; SVF at CV-modulated cutoff; drive; sample-rate hold; amp = ampEnv·velocity·outputLevel; clamp ±1. (The Swift code duplicates filter/drive/SRR in both mode branches with identical results; the port uses one shared path after oscillator selection — behaviour-preserving.)

**Snare:** tonePhase advances, tone = waveform·ampEnv·toneLevel(CV); noise advances every sample, noise·noiseEnv·noiseLevel(CV); SVF routing by filter mode — Noise Only: tone + SVF(noise); Mix: SVF(0.5·tone + noise) + 0.5·tone; Tonal + Noise: SVF(tone + noise); click (sine at max(400, safeFreq·6) × clickEnv·clickAmount) added **after** the filter; drive; hold; × velocity·outputLevel; clamp ±1. Pitch clamp minimum is 20 Hz here (Drum uses 1 Hz — preserved per part).

**Hat:** amp envelope with choke (while choke is high or rising: env = min(env, env·0.85), then env −= 1/(0.01·sr), clamp ≥ 0 — exact original); decay with CV (§7); pitch (no pitch envelope); modA/modB/carrier phases advance by safeFreq·ratioA, ·ratioB, safeFreq; mod = sinA·amtA + sinB·amtB (amounts with CV); carrier = sin(carrierPhase + mod); **Tone stage (restored, owner-locked)**: one-pole highpass hpCoeff = clamp(0.90 + tone·0.09, 0.90, 0.999) computed from the Hat tone knob per sample; hpOut = hpCoeff·(hpPrevOut + sig − hpPrevIn); hpPrevIn = sig; hpPrevOut = hpOut; sig = hpOut. Then SVF (no cutoff CV on this part, as original), drive, hold, × ampEnv·velocity·outputLevel, clamp ±1.

State per part mirrors the Swift structs (phases, envelopes, filter low/band, sample-hold, noise state with original seeds: Drum 2463534242, Snare 0x9E3779B9, Hat none for noise). Swift `Codable` state persistence has no Rack equivalent and is not carried over; Rack persists all parameter values in patch/preset JSON.

## 9. Master stage and routing (owner-added, DigiDream-exact)

`processMaster(x)` is a frozen copy of DigiDream's stage (`DigiDreamDrums.cpp:812`), stateless:

- Saturation (if sat > 0.0001): drive = 1 + sat·10; wet = tanh(x·drive)/tanh(drive); wetMix = 0.4 + sat·0.6; x = x·(1−wetMix) + wet·wetMix.
- Compressor (if comp > 0.0001): thresh = 1.2 − comp·0.9; ratio = 1 + comp·10; if |x| ≤ thresh: x ×= (1 + comp·0.8); else x = sign(x)·(thresh + (|x|−thresh)/ratio)·(1 + comp·1.2).
- Return clamp(x, −10, 10) in the ±1 domain (safety only).

Effective sat/comp amounts include their CV inputs (§7). Routing per sample, in the ±1 domain:

- partDry[i] = clamp(part_i · amp_i, −1, 1) (see §8; the originals' final ×0.5 is dropped — **clone decision**: Rack outputs peak around ±5 V).
- **Mix output**: processMaster(partDry[0] + partDry[1] + partDry[2]) × mixLevel, ×5, clamp ±10 V. Always post-stage.
- **Part outputs**: if Part outputs mode = Pre master (dry): partDry[i] ×5, clamp ±10 V. If Post: processMaster(partDry[i]) × mixLevel ×5, clamp ±10 V (DigiDream scales post parts by mix level too — preserved).

Defaults (sat 0, comp 0, mix level 1, Pre) make a new module behave exactly like the three originals on their separate outputs, with a clean summed mix.

## 10. Defaults, Reset, Randomize (locked)

- New module: every parameter at its §5 default (the Swift defaults verbatim, plus master defaults in §5d).
- `onReset`: Rack restores parameter defaults; the module additionally zeroes all DSP state (phases, envelopes, filters, holds, noise states reseeded, edge detectors cleared).
- Randomize: Off for all enum selectors/switches and the three pitch knobs; On for all other knobs (§5 tables).

## 11. Presets (locked system)

- **Factory presets** under `presets/TriVoiceDrums/`, generated at build time by `tools/generate_presets.py` from the §5 defaults table; the generator asserts its 51-value list matches the `configParam` order/defaults parsed from `src/TriVoiceDrums.cpp`.
- Required: **Default Kit** (all §5 defaults — the three original modules' default sounds in one module). **Saturated Kit** (owner-decided 2026-12-11): defaults except Master saturation 0.4, Master compressor 0.3, Part outputs mode Post, demonstrating the added stage.
- Patch persistence: Rack stores all 51 parameter values in patch JSON; no custom module JSON is needed (no stored DSP state, no custom scale-like data).

## 12. Package file structure and verification (build contract)

```
Tri Voice Drums/
  README.md
  docs/TriVoiceDrums-Design.md   (this document)
  Makefile
  plugin.json               (slug/name/brand per §1, GPL-3.0-or-later)
  LICENSE                   (GPL-3.0 text)
  NOTICE                    (provenance: Virak Swift sources; DigiDream master stage frozen copy)
  src/plugin.cpp, src/plugin.hpp
  src/TriVoiceDrums.cpp     (module + widget per §§2–11)
  src/TriVoiceDSP.hpp       (Rack-free part/master DSP per §§8–9)
  res/TriVoiceDrums.svg     (900×380 panel per §2)
  presets/TriVoiceDrums/*.vcvpreset
  tools/generate_presets.py (preset generator + defaults assertion, build-time only)
```

Verification (standalone harness against `TriVoiceDSP.hpp`, plus static checks):

1. Waveforms at known phases (sine/triangle/saw/square endpoints); LCG noise first values match the Swift formula; noise-advance order preserved when Drum main and FM are both Noise.
2. Envelopes: amp envelope reaches 0 after decay seconds (±1 sample at 48 kHz); retrigger resets to 1; accent velocity mapping (0 V → 1.0, 10 V → 1.0 via 0.3+0.7·1, 5 V → 0.65).
3. SVF: finite output for cutoff 0 and 1, resonance 0 and 0.95, all types; LP/HP/BP selection correct at DC and Nyquist-ish inputs.
4. Drive: amount 0 gives tanh(x)/(1) curve values; amount 1 clamps to ±1. SRR: amount 0 holds 1 sample, amount 1 holds 65.
5. Hat tone: coefficient 0.90/0.99 at Tone 0/1; impulse response decays with the one-pole highpass shape; choke forces envelope to 0 within ~10 ms while held.
6. Master stage: sat = comp = 0 is identity; saturation endpoints match hand-computed tanh values; compressor below/above threshold match hand-computed curve values; extreme inputs (±100) stay finite and bounded.
7. Integration (per part, triggered): output is silence before trigger, bursts after, returns to silence; all outputs finite and within ±10 V for a parameter fuzz sweep (randomised knobs within ranges, all waveform/filter combos).
8. Static: 51 params / 25 inputs / 4 outputs once each in §4 order; no duplicate names; widgets inside 900×380; preset generator assertion passes.
9. Compile clean + `-Wall -Wextra` syntax clean. Owner VoiceOver/ear test at build-cycle end, including a direct sound comparison against the Virak originals.

## 13. Clone decisions and deviations summary

Deviations from the Swift originals (all deliberate, owner-reviewable):

- C++ Rack rewrite; Swift Codable state dropped (Rack persists parameters instead).
- Output scaling: originals' final ×0.5 replaced by ×5 to Rack levels (§9); internal ±1 maths otherwise identical.
- Decay knobs log-mapped with real-second displays; filter cutoff speaks Hz; pitch speaks note name plus semitones (§5).
- Part-prefixed spoken names throughout (§§5–6); Snare filter-mode label "Tonal+Noise" respaced to "Tonal + Noise".
- **Hat Tone repaired**: the current Swift code reads Tone but never uses it (the one-pole highpass stage was dropped when the SVF was added, leaving dead state fields). The port restores the original earliest-version stage exactly (§8), per owner instruction. Note its direction: higher Tone raises the coefficient (0.90→0.99), lowering the highpass corner (~760 Hz → ~76 Hz), so the hat gets fuller as Tone rises and thinner/more metallic as it falls.
- **Master stage added** (owner request): DigiDream saturation/compression, master mix level, global Pre/Post part-outputs switch, Mix output, and Saturation/Compressor CV inputs — none of which exist in the Swift originals. Frozen copy of DigiDream's `processMaster`; later DigiDream fixes must be applied per package.
- Mono channel-1 handling for poly cables; naive waveforms and per-part frequency clamps preserved; no pan, no attenuverters, no sequencer.

## 14. Acceptance criteria

Complete when implemented exactly as above, checklist gates pass (including §12 DSP harness and preset-generator assertion), packaging/installation is hash-verified in the owner-confirmed test-build location on go-ahead, and the plain-English completion report is delivered with owner runtime testing pending at build-cycle end.

## 15. Owner-review decisions (2026-12-11)

Decided by the owner during document review: compact 60HP panel (§2); pitch knobs speak note name plus semitone number (§5); dry/post-processed outputs peak around ±5 V at output level 1 (§9). The Saturated Kit factory preset is included (§11). No proposals remain open.
