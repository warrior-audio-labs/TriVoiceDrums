#include "plugin.hpp"
#include "TriVoiceDSP.hpp"
#include <algorithm>
#include <cmath>

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float sanitizef(float v) { return std::isfinite(v) ? v : 0.f; }
static inline float clamp01f(float v) { return clampf(sanitizef(v), 0.f, 1.f); }

static const char* NOTE_NAMES_TVD[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

struct TriVoiceDrums : Module {
	enum ParamId {
		DRUM_WAVE, DRUM_PITCH, DRUM_PITCH_ENV_AMT, DRUM_PITCH_DECAY, DRUM_FM_MODE,
		DRUM_FM_AMT, DRUM_FM_RATIO, DRUM_FM_WAVE, DRUM_AMP_DECAY, DRUM_CLICK_AMT,
		DRUM_CLICK_DECAY, DRUM_FILT_TYPE, DRUM_FILT_CUT, DRUM_FILT_RES, DRUM_DRIVE,
		DRUM_SRRED, DRUM_OUT,
		SNARE_TONE_WAVE, SNARE_PITCH, SNARE_PITCH_ENV_AMT, SNARE_PITCH_DECAY,
		SNARE_TONE_LVL, SNARE_NOISE_LVL, SNARE_AMP_DECAY, SNARE_NOISE_DECAY,
		SNARE_FILT_MODE, SNARE_FILT_TYPE, SNARE_FILT_CUT, SNARE_FILT_RES,
		SNARE_CLICK_AMT, SNARE_CLICK_DECAY, SNARE_DRIVE, SNARE_SRRED, SNARE_OUT,
		HAT_PITCH, HAT_DECAY, HAT_FM_RATIO_A, HAT_FM_RATIO_B, HAT_FM_AMT_A,
		HAT_FM_AMT_B, HAT_TONE, HAT_FILT_TYPE, HAT_FILT_CUT, HAT_FILT_RES,
		HAT_DRIVE, HAT_SRRED, HAT_OUT,
		MASTER_SAT, MASTER_COMP, MASTER_MIXLVL, PART_MODE,
		PARAMS_LEN
	};
	enum InputId {
		DRUM_TRIG_IN, DRUM_ACCENT_IN, DRUM_PITCH_IN, DRUM_FM_IN, DRUM_CUT_IN,
		DRUM_DRIVE_IN, DRUM_SR_IN,
		SNARE_TRIG_IN, SNARE_ACCENT_IN, SNARE_PITCH_IN, SNARE_TONE_IN, SNARE_NOISE_IN,
		SNARE_CUT_IN, SNARE_DRIVE_IN, SNARE_SR_IN,
		HAT_TRIG_IN, HAT_CHOKE_IN, HAT_ACCENT_IN, HAT_PITCH_IN, HAT_DECAY_IN,
		HAT_FM_IN, HAT_DRIVE_IN, HAT_SR_IN,
		SAT_CV_IN, COMP_CV_IN,
		INPUTS_LEN
	};
	enum OutputId { DRUM_OUT_PORT, SNARE_OUT_PORT, HAT_OUT_PORT, MIX_OUT_PORT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	TvdDrumState drumState;
	TvdSnareState snareState;
	TvdHatState hatState;

	float pv(int id, float lo, float hi) {
		return clampf(sanitizef(params[id].getValue()), lo, hi);
	}
	int pi(int id, int lo, int hi) {
		return clamp((int)std::round(sanitizef(params[id].getValue())), lo, hi);
	}
	float decaySec(int id, float minSec, float maxSec) {
		float v = clamp01f(params[id].getValue());
		return minSec * std::pow(maxSec / minSec, v);
	}
	float in1(int id) {
		return sanitizef(inputs[id].getVoltage(0));
	}

	struct PitchQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			float v = sanitizef(getValue());
			int r = (int)std::round(v);
			int pc = ((r % 12) + 12) % 12;
			int oct = (int)std::floor(r / 12.f) - 1;
			if (std::fabs(v - (float)r) < 0.05f)
				return string::f("%s%d, %d semitones", NOTE_NAMES_TVD[pc], oct, r);
			return string::f("%s%d, %.1f semitones", NOTE_NAMES_TVD[pc], oct, (double)v);
		}
	};
	struct LogDecayQuantity : ParamQuantity {
		float minSec = 0.001f;
		float maxSec = 1.f;
		float seconds() {
			float v = clamp01f(getValue());
			return minSec * std::pow(maxSec / minSec, v);
		}
		std::string getDisplayValueString() override {
			float s = seconds();
			if (s < 1.f)
				return string::f("%.0f ms", (double)(s * 1000.f));
			return string::f("%.3g s", (double)s);
		}
		float getDisplayValue() override { return seconds(); }
		void setDisplayValue(float sec) override {
			float s = clampf(sanitizef(sec), minSec, maxSec);
			setValue(clampf(std::log(s / minSec) / std::log(maxSec / minSec), 0.f, 1.f));
		}
	};
	struct CutoffQuantity : ParamQuantity {
		float hz() { return 20.f * std::pow(1000.f, clamp01f(getValue())); }
		std::string getDisplayValueString() override {
			float h = hz();
			if (h < 1000.f)
				return string::f("%.0f Hz", (double)h);
			return string::f("%.3g kHz", (double)(h / 1000.f));
		}
		float getDisplayValue() override { return hz(); }
		void setDisplayValue(float hIn) override {
			float h = clampf(sanitizef(hIn), 20.f, 20000.f);
			setValue(clampf(std::log(h / 20.f) / std::log(1000.f), 0.f, 1.f));
		}
	};
	struct Wave5Quantity : ParamQuantity {
		std::string getDisplayValueString() override {
			static const char* labels[5] = {"Sine", "Triangle", "Saw", "Square", "Noise"};
			return labels[clamp((int)std::round(sanitizef(getValue())), 0, 4)];
		}
	};
	struct Wave4Quantity : ParamQuantity {
		std::string getDisplayValueString() override {
			static const char* labels[4] = {"Sine", "Triangle", "Saw", "Square"};
			return labels[clamp((int)std::round(sanitizef(getValue())), 0, 3)];
		}
	};
	struct FilterTypeQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			static const char* labels[3] = {"Low Pass", "High Pass", "Band Pass"};
			return labels[clamp((int)std::round(sanitizef(getValue())), 0, 2)];
		}
	};
	struct SnareFilterModeQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			static const char* labels[3] = {"Noise Only", "Mix", "Tonal + Noise"};
			return labels[clamp((int)std::round(sanitizef(getValue())), 0, 2)];
		}
	};

	void configLogDecay(int id, float minSec, float maxSec, float defSec, const std::string& name) {
		float norm = clampf(std::log(defSec / minSec) / std::log(maxSec / minSec), 0.f, 1.f);
		configParam<LogDecayQuantity>(id, 0.f, 1.f, norm, name);
		if (auto* pq = dynamic_cast<LogDecayQuantity*>(getParamQuantity(id))) {
			pq->minSec = minSec;
			pq->maxSec = maxSec;
		}
	}

	TriVoiceDrums() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam<Wave5Quantity>(DRUM_WAVE, 0.f, 4.f, 0.f, "Drum main waveform");
		configParam<PitchQuantity>(DRUM_PITCH, 0.f, 96.f, 36.f, "Drum pitch");
		configParam(DRUM_PITCH_ENV_AMT, 0.f, 96.f, 24.f, "Drum pitch envelope amount", " semitones");
		configLogDecay(DRUM_PITCH_DECAY, 0.001f, 2.f, 0.12f, "Drum pitch decay");
		configSwitch(DRUM_FM_MODE, 0.f, 1.f, 0.f, "Drum FM mode", {"FM", "Mix"});
		configParam(DRUM_FM_AMT, 0.f, 1.f, 0.f, "Drum FM amount", "%", 0.f, 100.f);
		configParam(DRUM_FM_RATIO, 0.1f, 16.f, 2.f, "Drum FM ratio", "x");
		configParam<Wave5Quantity>(DRUM_FM_WAVE, 0.f, 4.f, 0.f, "Drum FM waveform");
		configLogDecay(DRUM_AMP_DECAY, 0.001f, 5.f, 0.35f, "Drum amp decay");
		configParam(DRUM_CLICK_AMT, 0.f, 1.f, 0.2f, "Drum click amount", "%", 0.f, 100.f);
		configLogDecay(DRUM_CLICK_DECAY, 0.001f, 0.2f, 0.01f, "Drum click decay");
		configParam<FilterTypeQuantity>(DRUM_FILT_TYPE, 0.f, 2.f, 0.f, "Drum filter type");
		configParam<CutoffQuantity>(DRUM_FILT_CUT, 0.f, 1.f, 0.8f, "Drum filter cutoff");
		configParam(DRUM_FILT_RES, 0.f, 0.95f, 0.1f, "Drum filter resonance");
		configParam(DRUM_DRIVE, 0.f, 1.f, 0.1f, "Drum drive", "%", 0.f, 100.f);
		configParam(DRUM_SRRED, 0.f, 1.f, 0.f, "Drum sample rate reduction", "%", 0.f, 100.f);
		configParam(DRUM_OUT, 0.f, 1.f, 0.8f, "Drum output level", "%", 0.f, 100.f);

		configParam<Wave4Quantity>(SNARE_TONE_WAVE, 0.f, 3.f, 0.f, "Snare tone waveform");
		configParam<PitchQuantity>(SNARE_PITCH, 24.f, 96.f, 52.f, "Snare pitch");
		configParam(SNARE_PITCH_ENV_AMT, 0.f, 48.f, 12.f, "Snare pitch envelope amount", " semitones");
		configLogDecay(SNARE_PITCH_DECAY, 0.001f, 1.f, 0.08f, "Snare pitch decay");
		configParam(SNARE_TONE_LVL, 0.f, 1.f, 0.5f, "Snare tone level", "%", 0.f, 100.f);
		configParam(SNARE_NOISE_LVL, 0.f, 1.f, 0.7f, "Snare noise level", "%", 0.f, 100.f);
		configLogDecay(SNARE_AMP_DECAY, 0.001f, 3.f, 0.25f, "Snare amp decay");
		configLogDecay(SNARE_NOISE_DECAY, 0.001f, 3.f, 0.18f, "Snare noise decay");
		configParam<SnareFilterModeQuantity>(SNARE_FILT_MODE, 0.f, 2.f, 0.f, "Snare filter mode");
		configParam<FilterTypeQuantity>(SNARE_FILT_TYPE, 0.f, 2.f, 0.f, "Snare filter type");
		configParam<CutoffQuantity>(SNARE_FILT_CUT, 0.f, 1.f, 0.6f, "Snare filter cutoff");
		configParam(SNARE_FILT_RES, 0.f, 0.95f, 0.2f, "Snare filter resonance");
		configParam(SNARE_CLICK_AMT, 0.f, 1.f, 0.15f, "Snare click amount", "%", 0.f, 100.f);
		configLogDecay(SNARE_CLICK_DECAY, 0.001f, 0.1f, 0.008f, "Snare click decay");
		configParam(SNARE_DRIVE, 0.f, 1.f, 0.15f, "Snare drive", "%", 0.f, 100.f);
		configParam(SNARE_SRRED, 0.f, 1.f, 0.f, "Snare sample rate reduction", "%", 0.f, 100.f);
		configParam(SNARE_OUT, 0.f, 1.f, 0.8f, "Snare output level", "%", 0.f, 100.f);

		configParam<PitchQuantity>(HAT_PITCH, 24.f, 96.f, 60.f, "Hat pitch");
		configLogDecay(HAT_DECAY, 0.005f, 2.f, 0.15f, "Hat decay");
		configParam(HAT_FM_RATIO_A, 0.1f, 16.f, 1.4f, "Hat FM ratio A", "x");
		configParam(HAT_FM_RATIO_B, 0.1f, 16.f, 2.3f, "Hat FM ratio B", "x");
		configParam(HAT_FM_AMT_A, 0.f, 2.f, 0.6f, "Hat FM amount A", "%", 0.f, 100.f);
		configParam(HAT_FM_AMT_B, 0.f, 2.f, 0.4f, "Hat FM amount B", "%", 0.f, 100.f);
		configParam(HAT_TONE, 0.f, 1.f, 0.6f, "Hat tone", "%", 0.f, 100.f);
		configParam<FilterTypeQuantity>(HAT_FILT_TYPE, 0.f, 2.f, 1.f, "Hat filter type");
		configParam<CutoffQuantity>(HAT_FILT_CUT, 0.f, 1.f, 0.8f, "Hat filter cutoff");
		configParam(HAT_FILT_RES, 0.f, 0.95f, 0.1f, "Hat filter resonance");
		configParam(HAT_DRIVE, 0.f, 1.f, 0.1f, "Hat drive", "%", 0.f, 100.f);
		configParam(HAT_SRRED, 0.f, 1.f, 0.f, "Hat sample rate reduction", "%", 0.f, 100.f);
		configParam(HAT_OUT, 0.f, 1.f, 0.8f, "Hat output level", "%", 0.f, 100.f);

		configParam(MASTER_SAT, 0.f, 1.f, 0.f, "Master saturation", "%", 0.f, 100.f);
		configParam(MASTER_COMP, 0.f, 1.f, 0.f, "Master compressor", "%", 0.f, 100.f);
		configParam(MASTER_MIXLVL, 0.f, 2.f, 1.f, "Master mix level", "%", 0.f, 100.f);
		configSwitch(PART_MODE, 0.f, 1.f, 0.f, "Part outputs mode", {"Pre master (dry)", "Post saturation and compressor"});

		const int snapIds[] = {DRUM_WAVE, DRUM_FM_WAVE, DRUM_FILT_TYPE, SNARE_TONE_WAVE,
			SNARE_FILT_MODE, SNARE_FILT_TYPE, HAT_FILT_TYPE};
		for (int id : snapIds)
			getParamQuantity(id)->snapEnabled = true;
		const int noRandom[] = {DRUM_WAVE, DRUM_PITCH, DRUM_FM_MODE, DRUM_FM_WAVE, DRUM_FILT_TYPE,
			SNARE_TONE_WAVE, SNARE_PITCH, SNARE_FILT_MODE, SNARE_FILT_TYPE,
			HAT_PITCH, HAT_FILT_TYPE, PART_MODE};
		for (int id : noRandom)
			paramQuantities[id]->randomizeEnabled = false;

		configInput(DRUM_TRIG_IN, "Drum trigger input");
		configInput(DRUM_ACCENT_IN, "Drum accent CV input");
		configInput(DRUM_PITCH_IN, "Drum pitch CV input");
		configInput(DRUM_FM_IN, "Drum FM amount CV input");
		configInput(DRUM_CUT_IN, "Drum filter cutoff CV input");
		configInput(DRUM_DRIVE_IN, "Drum drive CV input");
		configInput(DRUM_SR_IN, "Drum sample rate CV input");
		configOutput(DRUM_OUT_PORT, "Drum audio output");

		configInput(SNARE_TRIG_IN, "Snare trigger input");
		configInput(SNARE_ACCENT_IN, "Snare accent CV input");
		configInput(SNARE_PITCH_IN, "Snare pitch CV input");
		configInput(SNARE_TONE_IN, "Snare tone level CV input");
		configInput(SNARE_NOISE_IN, "Snare noise level CV input");
		configInput(SNARE_CUT_IN, "Snare filter cutoff CV input");
		configInput(SNARE_DRIVE_IN, "Snare drive CV input");
		configInput(SNARE_SR_IN, "Snare sample rate CV input");
		configOutput(SNARE_OUT_PORT, "Snare audio output");

		configInput(HAT_TRIG_IN, "Hat trigger input");
		configInput(HAT_CHOKE_IN, "Hat choke input");
		configInput(HAT_ACCENT_IN, "Hat accent CV input");
		configInput(HAT_PITCH_IN, "Hat pitch CV input");
		configInput(HAT_DECAY_IN, "Hat decay CV input");
		configInput(HAT_FM_IN, "Hat FM amount CV input");
		configInput(HAT_DRIVE_IN, "Hat drive CV input");
		configInput(HAT_SR_IN, "Hat sample rate CV input");
		configOutput(HAT_OUT_PORT, "Hat audio output");

		configInput(SAT_CV_IN, "Saturation CV input");
		configInput(COMP_CV_IN, "Compressor CV input");
		configOutput(MIX_OUT_PORT, "Mix audio output");
	}

	void onReset(const Module::ResetEvent& e) override {
		Module::onReset(e);
		drumState.reset();
		snareState.reset();
		hatState.reset();
	}

	void process(const ProcessArgs& args) override {
		float dt = sanitizef(args.sampleTime);
		if (!(dt > 0.f))
			dt = 1.f / 48000.f;

		TvdDrumParams dp;
		dp.mainWave = pi(DRUM_WAVE, 0, 4);
		dp.pitch = pv(DRUM_PITCH, 0.f, 96.f);
		dp.pitchEnvAmt = pv(DRUM_PITCH_ENV_AMT, 0.f, 96.f);
		dp.pitchDecay = decaySec(DRUM_PITCH_DECAY, 0.001f, 2.f);
		dp.fmMode = pi(DRUM_FM_MODE, 0, 1);
		dp.fmAmount = pv(DRUM_FM_AMT, 0.f, 1.f);
		dp.fmRatio = pv(DRUM_FM_RATIO, 0.1f, 16.f);
		dp.fmWave = pi(DRUM_FM_WAVE, 0, 4);
		dp.ampDecay = decaySec(DRUM_AMP_DECAY, 0.001f, 5.f);
		dp.clickAmount = pv(DRUM_CLICK_AMT, 0.f, 1.f);
		dp.clickDecay = decaySec(DRUM_CLICK_DECAY, 0.001f, 0.2f);
		dp.filterType = pi(DRUM_FILT_TYPE, 0, 2);
		dp.cutoff = pv(DRUM_FILT_CUT, 0.f, 1.f);
		dp.resonance = pv(DRUM_FILT_RES, 0.f, 0.95f);
		dp.drive = pv(DRUM_DRIVE, 0.f, 1.f);
		dp.srReduction = pv(DRUM_SRRED, 0.f, 1.f);
		dp.outputLevel = pv(DRUM_OUT, 0.f, 1.f);
		float partDry0 = tvdProcessDrum(drumState, dp,
			in1(DRUM_TRIG_IN), in1(DRUM_ACCENT_IN), in1(DRUM_PITCH_IN), in1(DRUM_FM_IN),
			in1(DRUM_CUT_IN), in1(DRUM_DRIVE_IN), in1(DRUM_SR_IN), dt);

		TvdSnareParams sp;
		sp.toneWave = pi(SNARE_TONE_WAVE, 0, 3);
		sp.pitch = pv(SNARE_PITCH, 24.f, 96.f);
		sp.pitchEnvAmt = pv(SNARE_PITCH_ENV_AMT, 0.f, 48.f);
		sp.pitchDecay = decaySec(SNARE_PITCH_DECAY, 0.001f, 1.f);
		sp.toneLevel = pv(SNARE_TONE_LVL, 0.f, 1.f);
		sp.noiseLevel = pv(SNARE_NOISE_LVL, 0.f, 1.f);
		sp.ampDecay = decaySec(SNARE_AMP_DECAY, 0.001f, 3.f);
		sp.noiseDecay = decaySec(SNARE_NOISE_DECAY, 0.001f, 3.f);
		sp.filterMode = pi(SNARE_FILT_MODE, 0, 2);
		sp.filterType = pi(SNARE_FILT_TYPE, 0, 2);
		sp.cutoff = pv(SNARE_FILT_CUT, 0.f, 1.f);
		sp.resonance = pv(SNARE_FILT_RES, 0.f, 0.95f);
		sp.clickAmount = pv(SNARE_CLICK_AMT, 0.f, 1.f);
		sp.clickDecay = decaySec(SNARE_CLICK_DECAY, 0.001f, 0.1f);
		sp.drive = pv(SNARE_DRIVE, 0.f, 1.f);
		sp.srReduction = pv(SNARE_SRRED, 0.f, 1.f);
		sp.outputLevel = pv(SNARE_OUT, 0.f, 1.f);
		float partDry1 = tvdProcessSnare(snareState, sp,
			in1(SNARE_TRIG_IN), in1(SNARE_ACCENT_IN), in1(SNARE_PITCH_IN), in1(SNARE_TONE_IN),
			in1(SNARE_NOISE_IN), in1(SNARE_CUT_IN), in1(SNARE_DRIVE_IN), in1(SNARE_SR_IN), dt);

		TvdHatParams hp;
		hp.pitch = pv(HAT_PITCH, 24.f, 96.f);
		hp.decay = decaySec(HAT_DECAY, 0.005f, 2.f);
		hp.ratioA = pv(HAT_FM_RATIO_A, 0.1f, 16.f);
		hp.ratioB = pv(HAT_FM_RATIO_B, 0.1f, 16.f);
		hp.amtA = pv(HAT_FM_AMT_A, 0.f, 2.f);
		hp.amtB = pv(HAT_FM_AMT_B, 0.f, 2.f);
		hp.tone = pv(HAT_TONE, 0.f, 1.f);
		hp.filterType = pi(HAT_FILT_TYPE, 0, 2);
		hp.cutoff = pv(HAT_FILT_CUT, 0.f, 1.f);
		hp.resonance = pv(HAT_FILT_RES, 0.f, 0.95f);
		hp.drive = pv(HAT_DRIVE, 0.f, 1.f);
		hp.srReduction = pv(HAT_SRRED, 0.f, 1.f);
		hp.outputLevel = pv(HAT_OUT, 0.f, 1.f);
		float partDry2 = tvdProcessHat(hatState, hp,
			in1(HAT_TRIG_IN), in1(HAT_CHOKE_IN), in1(HAT_ACCENT_IN), in1(HAT_PITCH_IN),
			in1(HAT_DECAY_IN), in1(HAT_FM_IN), in1(HAT_DRIVE_IN), in1(HAT_SR_IN), dt);

		float satEff = clampf(pv(MASTER_SAT, 0.f, 1.f) + in1(SAT_CV_IN) / 10.f, 0.f, 1.f);
		float compEff = clampf(pv(MASTER_COMP, 0.f, 1.f) + in1(COMP_CV_IN) / 10.f, 0.f, 1.f);
		float mixLevel = pv(MASTER_MIXLVL, 0.f, 2.f);
		bool postMaster = sanitizef(params[PART_MODE].getValue()) > 0.5f;

		float parts[3] = {partDry0, partDry1, partDry2};
		int outIds[3] = {DRUM_OUT_PORT, SNARE_OUT_PORT, HAT_OUT_PORT};
		for (int i = 0; i < 3; i++) {
			float v = postMaster
				? clampf(tvdProcessMaster(parts[i], satEff, compEff) * mixLevel * 5.f, -10.f, 10.f)
				: clampf(parts[i] * 5.f, -10.f, 10.f);
			outputs[outIds[i]].setChannels(1);
			outputs[outIds[i]].setVoltage(sanitizef(v));
		}

		float mixDry = parts[0] + parts[1] + parts[2];
		float mixV = clampf(tvdProcessMaster(mixDry, satEff, compEff) * mixLevel * 5.f, -10.f, 10.f);
		outputs[MIX_OUT_PORT].setChannels(1);
		outputs[MIX_OUT_PORT].setVoltage(sanitizef(mixV));
	}
};

struct TriVoiceDrumsWidget : ModuleWidget {
	TriVoiceDrumsWidget(TriVoiceDrums* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TriVoiceDrums.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));

		// Panel redesign (2026-12-12, Chunk 6): parts restacked vertically
		// (Master band first, then Drum, Snare, Hat) so panel order completes
		// each part before the next begins. Panel 900x380 -> 460x600.
		auto addPartParams = [&](int firstId, int count, float row1Y) {
			for (int i = 0; i < count; i++) {
				int id = firstId + i;
				Vec pos(30.f + 48.f * (float)(i % 9), i < 9 ? row1Y : row1Y + 48.f);
				if (id == TriVoiceDrums::DRUM_FM_MODE) {
					addParam(createParamCentered<CKSS>(pos, module, id));
				} else if (id == TriVoiceDrums::DRUM_WAVE || id == TriVoiceDrums::DRUM_FM_WAVE
					|| id == TriVoiceDrums::DRUM_FILT_TYPE || id == TriVoiceDrums::SNARE_TONE_WAVE
					|| id == TriVoiceDrums::SNARE_FILT_MODE || id == TriVoiceDrums::SNARE_FILT_TYPE
					|| id == TriVoiceDrums::HAT_FILT_TYPE) {
					addParam(createParamCentered<RoundBlackSnapKnob>(pos, module, id));
				} else {
					addParam(createParamCentered<RoundBlackKnob>(pos, module, id));
				}
			}
		};
		auto addPartJacks = [&](int firstInput, int inputCount, int outputId, float jackY) {
			for (int i = 0; i < inputCount; i++) {
				addInput(createInputCentered<PJ301MPort>(Vec(30.f + 48.f * (float)i, jackY), module, firstInput + i));
			}
			addOutput(createOutputCentered<PJ301MPort>(Vec(30.f + 48.f * (float)inputCount, jackY), module, outputId));
		};

		// Master section (first band: saturation, compressor, mix level, part mode, CVs, mix out).
		addParam(createParamCentered<RoundBlackKnob>(Vec(30.f, 52.f), module, TriVoiceDrums::MASTER_SAT));
		addParam(createParamCentered<RoundBlackKnob>(Vec(78.f, 52.f), module, TriVoiceDrums::MASTER_COMP));
		addParam(createParamCentered<RoundBlackKnob>(Vec(126.f, 52.f), module, TriVoiceDrums::MASTER_MIXLVL));
		addParam(createParamCentered<CKSS>(Vec(174.f, 52.f), module, TriVoiceDrums::PART_MODE));
		addInput(createInputCentered<PJ301MPort>(Vec(30.f, 100.f), module, TriVoiceDrums::SAT_CV_IN));
		addInput(createInputCentered<PJ301MPort>(Vec(78.f, 100.f), module, TriVoiceDrums::COMP_CV_IN));
		addOutput(createOutputCentered<PJ301MPort>(Vec(126.f, 100.f), module, TriVoiceDrums::MIX_OUT_PORT));

		// Drum section (tab order: params, inputs, output).
		addPartParams(TriVoiceDrums::DRUM_WAVE, 17, 164.f);
		addPartJacks(TriVoiceDrums::DRUM_TRIG_IN, 7, TriVoiceDrums::DRUM_OUT_PORT, 264.f);

		// Snare section.
		addPartParams(TriVoiceDrums::SNARE_TONE_WAVE, 17, 320.f);
		addPartJacks(TriVoiceDrums::SNARE_TRIG_IN, 8, TriVoiceDrums::SNARE_OUT_PORT, 420.f);

		// Hat section.
		addPartParams(TriVoiceDrums::HAT_PITCH, 13, 476.f);
		addPartJacks(TriVoiceDrums::HAT_TRIG_IN, 8, TriVoiceDrums::HAT_OUT_PORT, 576.f);
	}
};

Model* modelTriVoiceDrums = createModel<TriVoiceDrums, TriVoiceDrumsWidget>("TriVoiceDrums");
