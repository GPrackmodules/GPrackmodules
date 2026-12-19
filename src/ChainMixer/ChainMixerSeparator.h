#pragma once

#include "ChainMixerModule.h"

/////////////////////////////////////////////////////
/// Module
/////////////////////////////////////////////////////

// The module doesn't really need a template para,eter, but otherwise
// I'd need a separate file for it to stop linker erros (mutiple definition)

template <int NUM_HP>
class ChainMixerSeparatorModule : public ChainMixerModule
{
public:
	ChainMixerSeparatorModule();

public:
	bool Disabled() const override { return false; }

protected:

private:
};

/////////////////////////////////////////////////////
/// Widget
/////////////////////////////////////////////////////

template <int NUM_HP>
struct ChainMixerSeparatorWidget : ModuleWidget
{
public:
	explicit ChainMixerSeparatorWidget(Module* pModule);

private:
};

extern Model* the_pChainMixerSeparatorModel1HP;
extern Model* the_pChainMixerSeparatorModel2HP;

#include "ChainMixer/ChainMixerSeparator.ipp"
