#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Rack-free DSP for Tri Voice Drums (design SS8-9).
// Faithful C++ transcription of the Music Software Modular (Virak)
// Swift TriVoice1Drum / TriVoice2Snare / TriVoice3FMHat processing
// (AudioProcessor+Modules.swift), plus the DigiDream Drums master
// saturation/compressor stage (frozen copy of processMaster).

static inline float tvdClampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float tvdSanitize(float v) { return std::isfinite(v) ? v : 0.f; }
static inline float tvdWrapPhase(float p) { float w = p - std::floor(p); return std::isfinite(w) ? w : 0.f; }

static inline float tvdNoiseLcg(uint32_t& state) {
	state = state * 1664525u + 1013904223u;
	float v = (float)(state >> 9) / (float)(1 << 23);
	return v * 2.f - 1.f;
}

// Waveforms: 0 Sine, 1 Triangle, 2 Saw, 3 Square, 4 Noise.
static inline float tvdWaveform(int type, float phase, uint32_t& noiseState) {
	float p = phase - std::floor(phase);
	if (!std::isfinite(p))
		p = 0.f;
	switch (type) {
		case 0: return std::sin(p * 6.283185307179586f);
		case 1: return 4.f * std::fabs(p - 0.5f) - 1.f;
		case 2: return 2.f * p - 1.f;
		case 3: return p < 0.5f ? 1.f : -1.f;
		case 4: return tvdNoiseLcg(noiseState);
		default: return std::sin(p * 6.283185307179586f);
	}
}

struct TvdSVF {
	float low = 0.f;
	float band = 0.f;
	// type: 0 Low Pass, 1 High Pass, 2 Band Pass
	float process(float in, float f, float q, int type) {
		low += f * band;
		float high = in - low - q * band;
		band += f * high;
		float out = (type == 1) ? high : (type == 2 ? band : low);
		low = tvdSanitize(low);
		band = tvdSanitize(band);
		return tvdSanitize(out);
	}
};

static inline void tvdSVFCoeffs(float cutoffMod, float resonance, float dt, float& f, float& q) {
	float cutoffHz = 20.f * std::pow(1000.f, tvdClampf(cutoffMod, 0.f, 1.f));
	float sr = dt > 0.f ? 1.f / dt : 48000.f;
	f = std::min(0.99f, 2.f * std::sin(3.141592653589793f * std::min(0.45f, cutoffHz / sr)));
	q = std::max(0.05f, 1.f - tvdClampf(resonance, 0.f, 0.95f));
}

// DistortionDSP.process (Distortion.swift)
static inline float tvdDrive(float x, float amount) {
	float d = tvdClampf(tvdSanitize(amount), 0.f, 1.f);
	float driveGain = 1.f + d * 20.f;
	float shaped = std::tanh(tvdSanitize(x) * driveGain) * (1.f / (1.f + d * 0.5f));
	return tvdClampf(shaped, -1.f, 1.f);
}

struct TvdSampleRateHold {
	float holdValue = 0.f;
	int counter = 0;
	static int holdSamples(float amount) {
		float a = tvdClampf(tvdSanitize(amount), 0.f, 1.f);
		return (int)(1.f + a * 64.f);
	}
	float process(float x, float amount) {
		int hold = holdSamples(amount);
		if (counter <= 0) {
			holdValue = tvdSanitize(x);
			counter = hold;
		} else {
			counter -= 1;
		}
		return holdValue;
	}
};

// DigiDream Drums processMaster (frozen copy, stateless).
static inline float tvdProcessMaster(float x, float satIn, float compIn) {
	float y = tvdSanitize(x);
	float sat = tvdClampf(tvdSanitize(satIn), 0.f, 1.f);
	if (sat > 0.0001f) {
		float drive = 1.f + sat * 10.f;
		float wet = std::tanh(y * drive);
		float norm = std::tanh(drive);
		if (norm > 0.0001f)
			wet /= norm;
		float wetMix = 0.4f + sat * 0.6f;
		y = y * (1.f - wetMix) + wet * wetMix;
	}
	float comp = tvdClampf(tvdSanitize(compIn), 0.f, 1.f);
	if (comp > 0.0001f) {
		float thresh = 1.2f - comp * 0.9f;
		float ratio = 1.f + comp * 10.f;
		float ax = std::fabs(y);
		if (ax <= thresh) {
			y = y * (1.f + comp * 0.8f);
		} else {
			float over = ax - thresh;
			float compressed = thresh + over / ratio;
			float makeup = 1.f + comp * 1.2f;
			y = (y < 0.f ? -1.f : 1.f) * compressed * makeup;
		}
	}
	return tvdClampf(tvdSanitize(y), -10.f, 10.f);
}

static inline float tvdVelocity(float accentCv) {
	float accent = tvdClampf(tvdSanitize(accentCv) / 10.f, 0.f, 1.f);
	return accent > 0.f ? (0.3f + 0.7f * accent) : 1.f;
}

struct TvdDrumParams {
	int mainWave = 0;
	float pitch = 36.f;
	float pitchEnvAmt = 24.f;
	float pitchDecay = 0.12f;
	int fmMode = 0; // 0 FM, 1 Mix
	float fmAmount = 0.f;
	float fmRatio = 2.f;
	int fmWave = 0;
	float ampDecay = 0.35f;
	float clickAmount = 0.2f;
	float clickDecay = 0.01f;
	int filterType = 0;
	float cutoff = 0.8f;
	float resonance = 0.1f;
	float drive = 0.1f;
	float srReduction = 0.f;
	float outputLevel = 0.8f;
};

struct TvdDrumState {
	float mainPhase = 0.f;
	float fmPhase = 0.f;
	float clickPhase = 0.f;
	float clickEnv = 0.f;
	float ampEnv = 0.f;
	float pitchEnv = 0.f;
	int ampStage = 0;
	int pitchStage = 0;
	bool lastTriggerHigh = false;
	uint32_t noiseState = 2463534242u;
	TvdSVF svf;
	TvdSampleRateHold srHold;
	void reset() { *this = TvdDrumState(); }
};

static inline float tvdProcessDrum(TvdDrumState& st, const TvdDrumParams& prm,
		float trigger, float accentCv, float pitchCv, float fmCv,
		float cutoffCv, float driveCv, float srCv, float dt) {
	float sr = dt > 0.f ? 1.f / dt : 48000.f;
	bool trigHigh = tvdSanitize(trigger) > 0.5f;
	bool trigRise = trigHigh && !st.lastTriggerHigh;
	st.lastTriggerHigh = trigHigh;
	float velocity = tvdVelocity(accentCv);
	if (trigRise) {
		st.ampEnv = 1.f;
		st.ampStage = 1;
		st.pitchEnv = 1.f;
		st.pitchStage = 1;
		st.clickEnv = 1.f;
		st.clickPhase = 0.f;
	}
	float ampDecay = std::max(0.001f, tvdSanitize(prm.ampDecay));
	float pitchDecay = std::max(0.001f, tvdSanitize(prm.pitchDecay));
	float clickDecay = std::max(0.001f, tvdSanitize(prm.clickDecay));
	if (st.ampStage == 1) {
		st.ampEnv -= dt / ampDecay;
		if (st.ampEnv <= 0.f) { st.ampEnv = 0.f; st.ampStage = 0; }
	}
	if (st.pitchStage == 1) {
		st.pitchEnv -= dt / pitchDecay;
		if (st.pitchEnv <= 0.f) { st.pitchEnv = 0.f; st.pitchStage = 0; }
	}
	if (st.clickEnv > 0.f) {
		st.clickEnv -= dt / clickDecay;
		if (st.clickEnv < 0.f)
			st.clickEnv = 0.f;
	}
	float pitchSemitones = tvdSanitize(prm.pitch) + tvdSanitize(pitchCv) * 12.f + st.pitchEnv * tvdSanitize(prm.pitchEnvAmt);
	float freq = 440.f * std::pow(2.f, (pitchSemitones - 69.f) / 12.f);
	float safeFreq = tvdClampf(freq, 1.f, sr * 0.45f);

	float fmAmount = tvdClampf(tvdSanitize(prm.fmAmount) + tvdSanitize(fmCv) / 10.f, 0.f, 1.f);
	float fmRatio = std::max(0.1f, tvdSanitize(prm.fmRatio));
	st.fmPhase = tvdWrapPhase(st.fmPhase + safeFreq * fmRatio * dt);
	float fmSig = tvdWaveform(prm.fmWave, st.fmPhase, st.noiseState);

	float phaseInc = safeFreq * dt;
	float sig;
	if (prm.fmMode == 0) {
		float modulatedPhase = st.mainPhase + fmSig * fmAmount * 0.5f;
		sig = tvdWaveform(prm.mainWave, modulatedPhase, st.noiseState);
	} else {
		float mainSig = tvdWaveform(prm.mainWave, st.mainPhase, st.noiseState);
		sig = mainSig * (1.f - fmAmount * 0.5f) + fmSig * (fmAmount * 0.5f);
	}
	st.mainPhase = tvdWrapPhase(st.mainPhase + phaseInc);

	float clickFreq = std::max(200.f, safeFreq * 8.f);
	st.clickPhase = tvdWrapPhase(st.clickPhase + clickFreq * dt);
	sig += std::sin(st.clickPhase * 6.283185307179586f) * st.clickEnv * tvdClampf(prm.clickAmount, 0.f, 1.f);

	float cutoffMod = tvdClampf(tvdSanitize(prm.cutoff) + tvdSanitize(cutoffCv) / 10.f, 0.f, 1.f);
	float f, q;
	tvdSVFCoeffs(cutoffMod, prm.resonance, dt, f, q);
	sig = st.svf.process(sig, f, q, prm.filterType);

	float drive = tvdClampf(tvdSanitize(prm.drive) + tvdSanitize(driveCv) / 10.f, 0.f, 1.f);
	sig = tvdDrive(sig, drive);

	float srAmount = tvdClampf(tvdSanitize(prm.srReduction) + tvdSanitize(srCv) / 10.f, 0.f, 1.f);
	sig = st.srHold.process(sig, srAmount);

	float amp = st.ampEnv * velocity * tvdClampf(prm.outputLevel, 0.f, 1.f);
	return tvdClampf(tvdSanitize(sig * amp), -1.f, 1.f);
}

struct TvdSnareParams {
	int toneWave = 0;
	float pitch = 52.f;
	float pitchEnvAmt = 12.f;
	float pitchDecay = 0.08f;
	float toneLevel = 0.5f;
	float noiseLevel = 0.7f;
	float ampDecay = 0.25f;
	float noiseDecay = 0.18f;
	int filterMode = 0; // 0 Noise Only, 1 Mix, 2 Tonal+Noise
	int filterType = 0;
	float cutoff = 0.6f;
	float resonance = 0.2f;
	float clickAmount = 0.15f;
	float clickDecay = 0.008f;
	float drive = 0.15f;
	float srReduction = 0.f;
	float outputLevel = 0.8f;
};

struct TvdSnareState {
	float tonePhase = 0.f;
	float clickPhase = 0.f;
	float ampEnv = 0.f;
	float noiseEnv = 0.f;
	float pitchEnv = 0.f;
	float clickEnv = 0.f;
	bool lastTriggerHigh = false;
	uint32_t noiseState = 0x9E3779B9u;
	TvdSVF svf;
	TvdSampleRateHold srHold;
	void reset() { *this = TvdSnareState(); }
};

static inline float tvdProcessSnare(TvdSnareState& st, const TvdSnareParams& prm,
		float trigger, float accentCv, float pitchCv, float toneCv,
		float noiseCv, float cutoffCv, float driveCv, float srCv, float dt) {
	float sr = dt > 0.f ? 1.f / dt : 48000.f;
	bool trigHigh = tvdSanitize(trigger) > 0.5f;
	bool trigRise = trigHigh && !st.lastTriggerHigh;
	st.lastTriggerHigh = trigHigh;
	float velocity = tvdVelocity(accentCv);
	if (trigRise) {
		st.ampEnv = 1.f;
		st.noiseEnv = 1.f;
		st.pitchEnv = 1.f;
		st.clickEnv = 1.f;
		st.clickPhase = 0.f;
	}
	st.ampEnv = std::max(0.f, st.ampEnv - dt / std::max(0.001f, tvdSanitize(prm.ampDecay)));
	st.noiseEnv = std::max(0.f, st.noiseEnv - dt / std::max(0.001f, tvdSanitize(prm.noiseDecay)));
	st.pitchEnv = std::max(0.f, st.pitchEnv - dt / std::max(0.001f, tvdSanitize(prm.pitchDecay)));
	st.clickEnv = std::max(0.f, st.clickEnv - dt / std::max(0.001f, tvdSanitize(prm.clickDecay)));

	float toneLevel = tvdClampf(tvdSanitize(prm.toneLevel) + tvdSanitize(toneCv) / 10.f, 0.f, 1.f);
	float noiseLevel = tvdClampf(tvdSanitize(prm.noiseLevel) + tvdSanitize(noiseCv) / 10.f, 0.f, 1.f);

	float pitchSemitones = tvdSanitize(prm.pitch) + tvdSanitize(pitchCv) * 12.f + st.pitchEnv * tvdSanitize(prm.pitchEnvAmt);
	float freq = 440.f * std::pow(2.f, (pitchSemitones - 69.f) / 12.f);
	float safeFreq = tvdClampf(freq, 20.f, sr * 0.45f);

	st.tonePhase = tvdWrapPhase(st.tonePhase + safeFreq * dt);
	float tone = tvdWaveform(prm.toneWave, st.tonePhase, st.noiseState) * st.ampEnv * toneLevel;
	float noise = tvdNoiseLcg(st.noiseState) * st.noiseEnv * noiseLevel;

	float cutoffMod = tvdClampf(tvdSanitize(prm.cutoff) + tvdSanitize(cutoffCv) / 10.f, 0.f, 1.f);
	float f, q;
	tvdSVFCoeffs(cutoffMod, prm.resonance, dt, f, q);

	float sig;
	if (prm.filterMode == 0) {
		sig = tone + st.svf.process(noise, f, q, prm.filterType);
	} else if (prm.filterMode == 1) {
		sig = st.svf.process(tone * 0.5f + noise, f, q, prm.filterType) + tone * 0.5f;
	} else {
		sig = st.svf.process(tone + noise, f, q, prm.filterType);
	}

	float clickFreq = std::max(400.f, safeFreq * 6.f);
	st.clickPhase = tvdWrapPhase(st.clickPhase + clickFreq * dt);
	sig += std::sin(st.clickPhase * 6.283185307179586f) * st.clickEnv * tvdClampf(prm.clickAmount, 0.f, 1.f);

	float drive = tvdClampf(tvdSanitize(prm.drive) + tvdSanitize(driveCv) / 10.f, 0.f, 1.f);
	sig = tvdDrive(sig, drive);

	float srAmount = tvdClampf(tvdSanitize(prm.srReduction) + tvdSanitize(srCv) / 10.f, 0.f, 1.f);
	sig = st.srHold.process(sig, srAmount);

	float amp = velocity * tvdClampf(prm.outputLevel, 0.f, 1.f);
	return tvdClampf(tvdSanitize(sig * amp), -1.f, 1.f);
}

struct TvdHatParams {
	float pitch = 60.f;
	float decay = 0.15f;
	float ratioA = 1.4f;
	float ratioB = 2.3f;
	float amtA = 0.6f;
	float amtB = 0.4f;
	float tone = 0.6f;
	int filterType = 1;
	float cutoff = 0.8f;
	float resonance = 0.1f;
	float drive = 0.1f;
	float srReduction = 0.f;
	float outputLevel = 0.8f;
};

struct TvdHatState {
	float carrierPhase = 0.f;
	float modAPhase = 0.f;
	float modBPhase = 0.f;
	float ampEnv = 0.f;
	bool lastTriggerHigh = false;
	bool lastChokeHigh = false;
	float hpPrevIn = 0.f;
	float hpPrevOut = 0.f;
	TvdSVF svf;
	TvdSampleRateHold srHold;
	void reset() { *this = TvdHatState(); }
};

// Restored one-pole highpass tone stage (earliest TriVoice3 version).
static inline float tvdHatToneHP(TvdHatState& st, float sig, float tone) {
	float t = tvdClampf(tvdSanitize(tone), 0.f, 1.f);
	float hpCoeff = tvdClampf(0.90f + t * 0.09f, 0.90f, 0.999f);
	float hpOut = hpCoeff * (st.hpPrevOut + sig - st.hpPrevIn);
	st.hpPrevIn = sig;
	st.hpPrevOut = hpOut;
	return tvdSanitize(hpOut);
}

static inline float tvdProcessHat(TvdHatState& st, const TvdHatParams& prm,
		float trigger, float choke, float accentCv, float pitchCv,
		float decayCv, float fmCv, float driveCv, float srCv, float dt) {
	float sr = dt > 0.f ? 1.f / dt : 48000.f;
	bool trigHigh = tvdSanitize(trigger) > 0.5f;
	bool trigRise = trigHigh && !st.lastTriggerHigh;
	st.lastTriggerHigh = trigHigh;
	bool chokeHigh = tvdSanitize(choke) > 0.5f;
	bool chokeRise = chokeHigh && !st.lastChokeHigh;
	st.lastChokeHigh = chokeHigh;
	float velocity = tvdVelocity(accentCv);

	if (trigRise)
		st.ampEnv = 1.f;
	if (chokeRise || chokeHigh) {
		st.ampEnv = std::min(st.ampEnv, st.ampEnv * 0.85f);
		st.ampEnv -= dt / 0.01f;
		if (st.ampEnv < 0.f)
			st.ampEnv = 0.f;
	}

	float decayCvNorm = tvdSanitize(decayCv) / 10.f;
	float decay = std::max(0.005f, tvdSanitize(prm.decay) * (1.f + std::max(0.f, decayCvNorm)));
	st.ampEnv = std::max(0.f, st.ampEnv - dt / decay);

	float pitchSemitones = tvdSanitize(prm.pitch) + tvdSanitize(pitchCv) * 12.f;
	float freq = 440.f * std::pow(2.f, (pitchSemitones - 69.f) / 12.f);
	float safeFreq = tvdClampf(freq, 20.f, sr * 0.45f);

	float fmAmtCv = std::max(0.f, tvdSanitize(fmCv) / 10.f);
	float amtA = std::max(0.f, tvdSanitize(prm.amtA) * (1.f + fmAmtCv));
	float amtB = std::max(0.f, tvdSanitize(prm.amtB) * (1.f + fmAmtCv));
	float ratioA = std::max(0.1f, tvdSanitize(prm.ratioA));
	float ratioB = std::max(0.1f, tvdSanitize(prm.ratioB));

	st.modAPhase = tvdWrapPhase(st.modAPhase + (safeFreq * ratioA) * dt);
	st.modBPhase = tvdWrapPhase(st.modBPhase + (safeFreq * ratioB) * dt);
	st.carrierPhase = tvdWrapPhase(st.carrierPhase + safeFreq * dt);

	float mod = std::sin(st.modAPhase * 6.283185307179586f) * amtA
		+ std::sin(st.modBPhase * 6.283185307179586f) * amtB;
	float sig = std::sin((st.carrierPhase + mod) * 6.283185307179586f);

	sig = tvdHatToneHP(st, sig, prm.tone);

	float f, q;
	tvdSVFCoeffs(prm.cutoff, prm.resonance, dt, f, q);
	sig = st.svf.process(sig, f, q, prm.filterType);

	float drive = tvdClampf(tvdSanitize(prm.drive) + tvdSanitize(driveCv) / 10.f, 0.f, 1.f);
	sig = tvdDrive(sig, drive);

	float srAmount = tvdClampf(tvdSanitize(prm.srReduction) + tvdSanitize(srCv) / 10.f, 0.f, 1.f);
	sig = st.srHold.process(sig, srAmount);

	float amp = st.ampEnv * velocity * tvdClampf(prm.outputLevel, 0.f, 1.f);
	return tvdClampf(tvdSanitize(sig * amp), -1.f, 1.f);
}
