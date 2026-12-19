#pragma once

struct MonophonicModule : Module
{
///////////////////////////////////////////////
// Public enums
///////////////////////////////////////////////

public:
	enum ParamId
	{
		ParamPriority,
		ParamDuo,
		ParamPBRange,		// pitch bend rang
		NumParams
	};
	enum InputId
	{
		InputVOct = 0,		// must match OutputVOct
		InputGate,
		InputVelocity,
		InputAftertouch,
		InputModulation,
		InputPitchBend,
		NumInputs
	};
	enum OutputId
	{
		OutputVOct = 0,
		OutputGate,
		OutputVelocity,
		OutputAftertouch,
		OutputModulation,
		OutputPitchBend,
		NumOutputs
	};
	enum LightId
	{
		LightDuo,
		NumLights
	};

///////////////////////////////////////////////
// Construction
///////////////////////////////////////////////

public:
	MonophonicModule();

///////////////////////////////////////////////
// Public API
///////////////////////////////////////////////

public:
	void process(const ProcessArgs& args) override;

///////////////////////////////////////////////
// Internal methods
///////////////////////////////////////////////

private:
	bool MapInput(int nInChannel, int nOutChannel, int nFrame);
	bool ReleaseInput(int nInChannel, int64_t nFrame);	// Mapping persists, but channel will be added to map of release outputs
	void UpdateNumOutputChannels(int nChannels, int64_t nFrame);
	void HandlePriority(bool bForce = false);
	void HandleDuo(int64_t nFrame, bool bForce = false);
	void HandlePBRange(bool bForce = false);
	void MapChannelsByPitch(int64_t nFrame);
	void MapChannelsByFrame(int64_t nFrame);

///////////////////////////////////////////////
// Data
///////////////////////////////////////////////

private:
	struct InputState
	{
		bool bGated = false;
		int nMappedOutChannel = -1;	// -1 => not mapped
		int64_t nFrame = -1;
	};

	struct OutputState
	{
		int nDevice = 0;				// mapped to A or B input
		int nMappedInChannel = -1;	// -1 => no input mapped, < NumCahnnels = A, >= NumCahnnels = B
	};


	static const int m_nMaxOut = 2;
	bool m_bInitialized = false;

	int m_nOutputChannels = 1;
	int m_nNewOutputChannels = 0;

	const bool m_bStartOnGatesAfterEnable = true; // const for now

	InputState m_Inputs[PORT_MAX_CHANNELS];
	OutputState m_Outputs[PORT_MAX_CHANNELS];
	// bool m_bOutConnected[OutputModulationM + 1 - OutputVOct] = { false, false, false, false, false, false, false, false, false, false };

	// map containing outputs with inactive gate, sorted by time of gate release (in frame counters)
	// begin() points to the output that didn't have gate set for the longest time.
	multimap<int64_t, int> m_mapReleasedOutputs;

	float m_fParamPriority = 0.0f;
	bool m_bPriorityLatest = false;
	bool m_bPriorityLowest = false;
	bool m_bPriorityHighest = false;
	bool m_bOutputWasReleased[PORT_MAX_CHANNELS] = {};
	bool m_bSkipOutput[PORT_MAX_CHANNELS] = {};

	bool m_bDuoParam = false;

	float m_fParamPBRange = 12.0f;
	float m_fPBInvRange = 1.0f / 12.0f;

	bool m_bGate[PORT_MAX_CHANNELS] = { false, false, false, false, false, false, false, false, false, false, false, false, false, false, false, false };

	float m_fFrozenPBReferenceHt = 0.0f; // half tones (pitch * 12), rounded
	int m_nPBReferenceChannel = -1;
	int m_nLastMappedChannel;


	simd::float_4 m_f4FrozenVHalftone[PORT_MAX_CHANNELS / 4];
};

struct MonophonicWidget : ModuleWidget
{
public:
	explicit MonophonicWidget(MonophonicModule* pModule);
};

extern Model* the_pMonophonicModel;
