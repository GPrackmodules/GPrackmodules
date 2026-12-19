#include "plugin.h"
#include "common/Knobs.h"
#include "Monophonic.h"

#include "common/Switches.h"

static constexpr float s_fMinRange = 0.0f;
static constexpr float s_fMaxRange = 96.0f;
static constexpr float s_fDefRange = 12.0f;

static constexpr float s_fMinPriority = 0.0f;
static constexpr float s_fMaxPriority = 2.0f;
static constexpr float s_fDefPriority = 0.0f;

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// Pitch Bend
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct PitchBendQuantity : ParamQuantity
{
	PitchBendQuantity()
	{
		snapEnabled = true;
	}

	std::string getDisplayValueString() override
	{
		if (getValue() == 0.0f)
			return "Forward Pitchbend Input to Output";
		return ParamQuantity::getDisplayValueString() + " half-tones";
	}
};

struct PriorityQuantity : ParamQuantity
{
	PriorityQuantity()
	{
		snapEnabled = true;
	}

	std::string getDisplayValueString() override
	{
		float fValue = getValue();
		if (fValue == 0.0f)
			return "Last Note";
		if (fValue == 1.0f)
			return "Lowest Note";
		return "Highest Note";
	}
};

struct DuoQuantity : ParamQuantity
{
	DuoQuantity()
	{
		snapEnabled = true;
	}

	std::string getDisplayValueString() override
	{
		float fValue = getValue();
		if (fValue == 0.0f)
			return "Monophonic";
		return "Duophonic";
	}
};


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// MODULE
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static constexpr float s_fDeviceBy12 = 1.0f/ 12.0f;
static simd::float_4 s_f4DivideBy12 = 1.0f/ 12.0f;

MonophonicModule::MonophonicModule()
{
	config(NumParams, NumInputs, NumOutputs, NumLights);
	
	configParam<PriorityQuantity>(ParamPriority, s_fMinPriority, s_fMaxPriority, s_fDefPriority, "Note Priority");
	configParam<DuoQuantity>(ParamDuo, 0.0f, 1.0f, 0.0f, "Mode");
	configParam<PitchBendQuantity>(ParamPBRange, s_fMinRange, s_fMaxRange, s_fDefRange, "Device Pitchbend Range");

	configInput(InputVOct, "V/Oct");
	configInput(InputGate, "Gate");
	configInput(InputVelocity, "Velocity");
	configInput(InputAftertouch, "Aftertouch");
	configInput(InputModulation, "Modulation");
	configInput(InputPitchBend, "Pitch bend");

	configOutput(OutputVOct, "V/Oct");
	configOutput(OutputGate, "Gate");
	configOutput(OutputVelocity, "Velocity");
	configOutput(OutputAftertouch, "Aftertouch");
	configOutput(OutputModulation, "Modulation");
	configOutput(OutputPitchBend, "Pitch bend");
}

void MonophonicModule::process(const ProcessArgs& args) /*override*/
{
	if (!m_bInitialized)
	{
		m_bInitialized = true;
		outputs[OutputAftertouch].setChannels(1);
		outputs[OutputModulation].setChannels(1);
		outputs[OutputPitchBend].setChannels(1);

		m_mapReleasedOutputs.insert(std::make_pair(-1, 0)); // the -1 makes sure, channel 0 is used first

		HandleDuo(args.frame, true);
		HandlePriority(true);
		return;
	}
	HandleDuo(args.frame, false);
	HandlePriority(false);

	// Handle Gate inputs to define mapping of channels
	memset(m_bOutputWasReleased, 0, sizeof(m_bSkipOutput));
	memset(m_bSkipOutput, 0, sizeof(m_bSkipOutput));
	if (m_bPriorityHighest || m_bPriorityLowest)
		MapChannelsByPitch(args.frame);
	else if (m_bPriorityLatest)
		MapChannelsByFrame(args.frame);


	//
	// Pitch bend
	//
	float fPBRefHT = 0.0f;
	if (m_nLastMappedChannel < 0)
	{
		if (m_nPBReferenceChannel >= 0)
		{
			fPBRefHT = inputs[InputVOct].getVoltage(m_nPBReferenceChannel) * 12.0f;
			if (fabsf(fPBRefHT - m_fFrozenPBReferenceHt) > m_fParamPBRange +0.00001) // Range exceeded, reassess pitchbend
				m_fFrozenPBReferenceHt = round(fPBRefHT);
		}
	}
	else
	{
		fPBRefHT = inputs[InputVOct].getVoltage(m_nLastMappedChannel) * 12.0f;
		m_fFrozenPBReferenceHt = round(fPBRefHT);
		m_nPBReferenceChannel = m_nLastMappedChannel;
		m_nLastMappedChannel = -1;
	}

	// go through outputs and forward voltages from associated inputs or set to zero if not mapped
	// forward input voltages to associated output channel
	int nMinPort = OutputGate;
	if (m_fParamPBRange == 0.0f || m_nPBReferenceChannel < 0)
	{
		// if we do pitch bend, these will be set below
		nMinPort = OutputVOct;
	}
	for (int nOutChn = 0; nOutChn < m_nOutputChannels; nOutChn++)
	{
		if (m_bSkipOutput[nOutChn])
		{
			outputs[OutputGate].setVoltage(0.0f, nOutChn); // set gate to zero, note will come on on next frame
			continue;
		}
		const OutputState& stOut = m_Outputs[nOutChn];
		if (stOut.nMappedInChannel < 0)
		{
			outputs[OutputGate].setVoltage(0.0f, nOutChn); // set gate to zero, note will come on on next frame
			continue;
		}
		for (int nOutPort = nMinPort; nOutPort <= OutputModulation; ++nOutPort)
		{
			if (!outputs[nOutPort].isConnected())
				continue;
			Input& input = inputs[nOutPort];
			float fVoltage;
			if (input.getChannels() <= 1)
				fVoltage = input.getVoltage(0);
			else
				fVoltage = input.getVoltage(stOut.nMappedInChannel);
			outputs[nOutPort].setVoltage(fVoltage, nOutChn);
		}
	}
	if (m_fParamPBRange == 0.0f || m_nPBReferenceChannel < 0)
	{
		outputs[OutputPitchBend].setVoltage(0.0f, 0);
		return;
	}

	float fPitchBendHT = 0.0f;
	if (m_nPBReferenceChannel >= 0)
		fPitchBendHT = fPBRefHT - m_fFrozenPBReferenceHt;
	outputs[OutputPitchBend].setVoltage(fPitchBendHT * 5.0f * m_fPBInvRange, 0);

	for (int o = 0; o < m_nOutputChannels; o++)
	{
		if (m_Outputs[o].nMappedInChannel < 0)
			continue;
		float fVOctHT = inputs[InputVOct].getVoltage(m_Outputs[o].nMappedInChannel) * 12.0f;
		outputs[OutputVOct].setVoltage(round(fVOctHT - fPitchBendHT) * s_fDeviceBy12, o);
	}
}

bool MonophonicModule::MapInput(int nInChannel, int nOutChannel, int nFrame)
{
	if (m_bOutputWasReleased[nOutChannel])
		m_bSkipOutput[nOutChannel] = true; // send a 1 sample 0 Gate and resume forwarding on next samplke
	for (int o = 0; o < m_nOutputChannels; o++)
	{
		if (m_Outputs[o].nMappedInChannel == nInChannel) // remove input from other channels
		{
			outputs[OutputGate].setVoltage(0.0f, o);
			outputs[OutputAftertouch].setVoltage(0.0f, o);
			m_Outputs[o].nMappedInChannel = -1;
		}
	}
	m_Outputs[nOutChannel].nMappedInChannel = nInChannel;
	m_Inputs[nInChannel].nMappedOutChannel = nOutChannel;
	m_Inputs[nInChannel].nFrame = nFrame;
	for (auto it = m_mapReleasedOutputs.begin(); it != m_mapReleasedOutputs.end(); ++it)
	{
		if (it->second == nOutChannel)
		{
			it = m_mapReleasedOutputs.erase(it);
			break;
		}
	}
	m_nLastMappedChannel = nInChannel;
	return true;
}

bool MonophonicModule::ReleaseInput(int nInChannel, int64_t nFrame)
{
	InputState& inState = m_Inputs[nInChannel];
	if (inState.nMappedOutChannel == -1)
		return false;
	for (auto it = m_mapReleasedOutputs.begin(); it != m_mapReleasedOutputs.end(); /*nothing here*/)
	{
		if (it->second == inState.nMappedOutChannel) // remove any other references to this output channel
			it = m_mapReleasedOutputs.erase(it);
		else
			++it;
	}
	m_bOutputWasReleased[inState.nMappedOutChannel] = true;
	m_mapReleasedOutputs.insert(pair<int64_t, int>(nFrame, inState.nMappedOutChannel));
	outputs[OutputGate].setVoltage(0.0f, inState.nMappedOutChannel);
	m_Outputs[inState.nMappedOutChannel].nMappedInChannel = -1;
	inState.nMappedOutChannel = -1;
	if (m_nPBReferenceChannel == nInChannel)
		m_nPBReferenceChannel = -1;
	return true;
}

void MonophonicModule::UpdateNumOutputChannels(int nChannels, int64_t nFrame)
{
	if (nChannels == m_nOutputChannels)
		return;
	if (nChannels > m_nOutputChannels)
	{
		for (int c = m_nOutputChannels; c < nChannels; c++)
			m_mapReleasedOutputs.insert(pair<int64_t, int>(nFrame, c));
	}
	else
	{
		for (int c = nChannels; c < m_nOutputChannels; ++c)
		{
			m_Outputs[c].nMappedInChannel = -1;
			// !!!!!! for (int o = OutputVOct; o <= OutputCV2; ++o)
			// 	outputs[o].setVoltage(0.0f, c);
			for (int i = 0; i < PORT_MAX_CHANNELS; ++i)
			{
				InputState& inState = m_Inputs[i];
				if (inState.nMappedOutChannel >= nChannels)
					inState.nMappedOutChannel = -1;
			}
		}
		for (auto it = m_mapReleasedOutputs.begin(); it != m_mapReleasedOutputs.end(); /*nothing here*/)
		{
			if (it->second >= nChannels)
				it = m_mapReleasedOutputs.erase(it);
			else
				++it;
		}
	}
	m_nOutputChannels = nChannels;
	outputs[OutputVOct].setChannels(m_nOutputChannels);
	outputs[OutputGate].setChannels(m_nOutputChannels);
	outputs[OutputVelocity].setChannels(m_nOutputChannels);
}

void MonophonicModule::HandlePriority(bool bForce)
{
	float fValue = params[ParamPriority].getValue();
	if (fValue != m_fParamPriority || bForce)
	{
		m_fParamPriority = fValue;
		m_bPriorityLatest = fValue <= 0.5f;
		m_bPriorityLowest = fValue > 0.5f && fValue <= 1.5f;;
		m_bPriorityHighest = fValue > 1.5f;
	}
}

void MonophonicModule::HandleDuo(int64_t nFrame, bool bForce /*= false*/)
{
	bool bDuoParam = params[ParamDuo].getValue() > 0.5f;
	if (bDuoParam != m_bDuoParam || bForce)
	{
		m_bDuoParam = bDuoParam;
		lights[LightDuo].setBrightness(bDuoParam ? 1.0f : 0.1f);
		UpdateNumOutputChannels(bDuoParam ? 2 : 1, nFrame);
	}
}

void MonophonicModule::HandlePBRange(bool bForce /*= false*/)
{
	float fPBRange = params[ParamPBRange].getValue();
	if (fPBRange != m_fParamPBRange || bForce)
	{
		m_fParamPBRange = fPBRange;
		if (fPBRange != 0.0f)
			m_fPBInvRange = 1.0f / fPBRange;
	}
}

void MonophonicModule::MapChannelsByPitch(int64_t nFrame)
{
	//
	// Priority Lowest or Highest
	//
	Input& inGate = inputs[InputGate];
	int nInChannels = inGate.getChannels();
	multimap<float, int> mapAssignedByPitch;
	multimap<float, int> mapUnassignedByPitch;
	multimap<float, int> mapNewByPitch;
	float fPitch[PORT_MAX_CHANNELS];
	for (int nInChannel = 0; nInChannel < nInChannels; nInChannel++)
	{
		fPitch[nInChannel] = inputs[InputVOct].getVoltage(nInChannel);
		bool bGate = inGate.getVoltage(nInChannel) > 1.0f;
		if (bGate != m_Inputs[nInChannel].bGated)
		{
			m_Inputs[nInChannel].bGated = bGate;
			if (bGate)
				mapNewByPitch.insert(make_pair(fPitch[nInChannel], nInChannel));
			else
			{
				// Gate released
				if (m_Inputs[nInChannel].nMappedOutChannel >= 0)
					ReleaseInput(nInChannel, nFrame);
			}
		}
		else if (bGate)
		{
			if (m_Inputs[nInChannel].nMappedOutChannel >= 0)
				mapAssignedByPitch.insert(make_pair(fPitch[nInChannel], nInChannel));
			else
				mapUnassignedByPitch.insert(make_pair(fPitch[nInChannel], nInChannel));
		}
	}
	// assign inputs to unused outputs
	while (!m_mapReleasedOutputs.empty())
	{
		bool bNew = false;
		int nBestInput = -1;
		if (!mapNewByPitch.empty())
		{
			if (m_bPriorityHighest)
			{
				if (!mapUnassignedByPitch.empty())
				{
					bNew = mapNewByPitch.rbegin()->first > mapUnassignedByPitch.rbegin()->first;
					if (bNew)
						nBestInput = mapNewByPitch.rbegin()->second;
					else
						nBestInput = mapUnassignedByPitch.rbegin()->second;
				}
				else
				{
					bNew = true;
					nBestInput = mapNewByPitch.rbegin()->second;
				}
			} // if (m_bPriorityHighest)
			else
			{
				if (!mapUnassignedByPitch.empty())
				{
					bNew = mapNewByPitch.begin()->first < mapUnassignedByPitch.begin()->first;
					if (bNew)
						nBestInput = mapNewByPitch.begin()->second;
					else
						nBestInput = mapUnassignedByPitch.begin()->second;
				}
				else
				{
					bNew = true;
					nBestInput = mapNewByPitch.begin()->second;
				}

			} // if (m_bPriorityHighest) .... else
		} // if (!mapNewByPitch.empty())
		else
		{
			if (!mapUnassignedByPitch.empty())
			{
				if (m_bPriorityHighest)
					nBestInput = mapUnassignedByPitch.rbegin()->second;
				else
					nBestInput = mapUnassignedByPitch.begin()->second;
			}
			else
				break;
		}
		if (nBestInput == -1)
			break;
		MapInput(nBestInput, m_mapReleasedOutputs.begin()->second, nFrame);
		if (m_bPriorityHighest)
		{
			if (bNew)
				mapNewByPitch.erase(std::prev(mapNewByPitch.end()));
			else
				mapUnassignedByPitch.erase(std::prev(mapUnassignedByPitch.end()));
		}
		else
		{
			if (bNew)
				mapNewByPitch.erase(mapNewByPitch.begin());
			else
				mapUnassignedByPitch.erase(mapUnassignedByPitch.begin());
		}
	}
	while (!mapNewByPitch.empty() && !mapAssignedByPitch.empty())
	{
		// unassigned new notes left, see if they override assigned existing notes

		auto itNewBest = m_bPriorityHighest ? std::prev(mapNewByPitch.end()) : mapNewByPitch.begin();
		auto itOldWorst = m_bPriorityHighest ? mapAssignedByPitch.begin() : std::prev(mapAssignedByPitch.end());

		if (m_bPriorityHighest)
		{
			if (itNewBest->first <= itOldWorst->first)
				break; // best new channel is not better than worst active channel, we're dpne here
		}
		else
		{
			if (itNewBest->first >= itOldWorst->first)
				break; // best new channel is not better than worst active channel, we're dpne here
		}
		int nLosingChannel = itOldWorst->second;
		int nOutChannel = m_Inputs[nLosingChannel].nMappedOutChannel;
		assert(nOutChannel >= 0);
		ReleaseInput(nLosingChannel, nFrame);
		MapInput(itNewBest->second, nOutChannel, nFrame);
		mapAssignedByPitch.erase(itOldWorst);
		mapNewByPitch.erase(itNewBest);
	}
}

void MonophonicModule::MapChannelsByFrame(int64_t nFrame)
{
	//
	// Priority Latest.
	// A little simpler, because new notes always have priority
	//
	Input& inGate = inputs[InputGate];
	int nInChannels = inGate.getChannels();
	multimap<int64_t, int> mapAssignedByFrame;
	multimap<int64_t, int> mapUnassignedByFrame;
	multimap<int64_t, int> mapNewByFrame;
	for (int nInChannel = 0; nInChannel < nInChannels; nInChannel++)
	{
		bool bGate = inGate.getVoltage(nInChannel) > 1.0f;
		if (bGate != m_Inputs[nInChannel].bGated)
		{
			m_Inputs[nInChannel].bGated = bGate;
			if (bGate)
			{
				// New Gate
				mapNewByFrame.insert(make_pair(nFrame, nInChannel));
				m_Inputs[nInChannel].nFrame = nFrame;
			}
			 else
			 {
			 	// Gate released
			 	if (m_Inputs[nInChannel].nMappedOutChannel >= 0)
			 		ReleaseInput(nInChannel, nFrame);
			 }
		}
		else if (bGate)
		{
			// Gated, but unchanged
			if (m_Inputs[nInChannel].nMappedOutChannel >= 0)
				mapAssignedByFrame.insert(make_pair(m_Inputs[nInChannel].nFrame, nInChannel));
			else
				mapUnassignedByFrame.insert(make_pair(m_Inputs[nInChannel].nFrame, nInChannel));
		}
	}
	// assign inputs to unused outputs
	while (!m_mapReleasedOutputs.empty())
	{
		bool bNew = false;
		int nBestInput = -1;
		if (!mapNewByFrame.empty())
		{
			// new = latest = no need to check any previuos unassigned notes
			bNew = true;
			nBestInput = mapNewByFrame.rbegin()->second;
		} // if (!mapNewByPitch.empty())
		else
		{
			if (!mapUnassignedByFrame.empty())
				nBestInput = mapUnassignedByFrame.rbegin()->second;
			else
				break;
		}
		if (nBestInput == -1)
			break;
		MapInput(nBestInput, m_mapReleasedOutputs.begin()->second, nFrame);
		if (bNew)
			mapNewByFrame.erase(std::prev(mapNewByFrame.end()));
		else
			mapUnassignedByFrame.erase(std::prev(mapUnassignedByFrame.end()));
	}
	while (!mapNewByFrame.empty() && !mapAssignedByFrame.empty())
	{
		// unassigned new notes left, see if they override assigned existing notes
		int nLosingChannel = mapAssignedByFrame.begin()->second;
		int nOutChannel = m_Inputs[nLosingChannel].nMappedOutChannel;
		assert(nOutChannel >= 0);
		ReleaseInput(nLosingChannel, nFrame);
		MapInput(mapNewByFrame.rbegin()->second, nOutChannel, nFrame);
		mapNewByFrame.erase(std::prev(mapNewByFrame.end()));
		mapAssignedByFrame.erase(mapAssignedByFrame.begin());
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// WIDGET
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// All coordinates are mm

// X coordinates

static constexpr float TOTAL_HPS = 6.0f;	// total horizontal grid units
static constexpr float TOTAL_WIDTH = TOTAL_HPS * RACK_GRID_WIDTH_MM;
static constexpr float HALF_WIDTH = TOTAL_WIDTH / 2.0f;

static constexpr float SOCKET_X1 = 5.5f;
static constexpr float SOCKET_X2 = TOTAL_WIDTH - SOCKET_X1;
static constexpr float SOCKET_BOTTOM_Y = RACK_GRID_HEIGHT_MM - 14.0f;
static constexpr float SOCKET_DY = 10.16f;

static constexpr float PRIORITY_X = 6.5f;
static constexpr float PRIORITY_Y = 22.5f;
static constexpr float DUO_X = 24.0f;
static constexpr float DUO_Y = 20.5f;
static constexpr float RANGE_Y = 43.5f;


static constexpr float MODE_Y =	33.0f;
static constexpr float UPPER_Y = 53.0f;
static constexpr float LOWER_Y = 75.0f;
static constexpr float LIGHT_Y = 81.5f;

MonophonicWidget::MonophonicWidget(MonophonicModule* pModule)
{
	setModule(pModule);
	setPanel(createPanel(asset::plugin(the_pPluginInstance, "res/Monophonic.svg"), asset::plugin(the_pPluginInstance, "res/Monophonic-dark.svg")));

	addChild(createWidget<ThemedScrew>(Vec(0, 0)));
	addChild(createWidget<ThemedScrew>(Vec(box.size.x - RACK_GRID_WIDTH, 0)));
	addChild(createWidget<ThemedScrew>(Vec(0, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
	addChild(createWidget<ThemedScrew>(Vec(box.size.x - RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

	addParam(createParamCentered<ThreeWayVerticalSwitch11mm>(mm2px(Vec(PRIORITY_X, PRIORITY_Y)), pModule, MonophonicModule::ParamPriority));

	addParam(createParamCentered<VCVLatch>(mm2px(Vec(DUO_X, DUO_Y)), pModule, MonophonicModule::ParamDuo));
	addChild(createLightCentered<MediumLight<BlueLight>>(mm2px(Vec(DUO_X, DUO_Y)), pModule, MonophonicModule::LightDuo));

	addParam(createParamCentered<PointyKnob12mm>(mm2px(Vec(HALF_WIDTH, RANGE_Y)), pModule, MonophonicModule::ParamPBRange));

	float fY = SOCKET_BOTTOM_Y - 5 * SOCKET_DY;
	for (int nInput = MonophonicModule::InputVOct, nOutput = MonophonicModule::OutputVOct; nInput <= MonophonicModule::InputPitchBend; ++nInput, ++nOutput)
	{
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(SOCKET_X1, fY)), pModule, nInput));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(SOCKET_X2, fY)), pModule, nOutput));
		fY += SOCKET_DY;
	}
}

Model* the_pMonophonicModel = createModel<MonophonicModule, MonophonicWidget>("Monophonic");
