#include "plugin.h"

#include "ChainMixer/ChainMixerSeparator.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// MODULE
//////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <int NUM_HP>
ChainMixerSeparatorModule<NUM_HP>::ChainMixerSeparatorModule() :
	ChainMixerModule(ChainMixerModule::ModuleType::Separator)
{
	config(0, 0, 0, 0);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// WIDGET
//////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <int NUM_HP>
ChainMixerSeparatorWidget<NUM_HP>::ChainMixerSeparatorWidget(Module* pModule)
{
	setModule(pModule);

	if (NUM_HP == 1)
	{
		setPanel(createPanel(asset::plugin(the_pPluginInstance, "res/ChainMixerSeparator.svg"), asset::plugin(the_pPluginInstance, "res/ChainMixerSeparator-dark.svg")));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
	}
	else if (NUM_HP == 2)
	{
		setPanel(createPanel(asset::plugin(the_pPluginInstance, "res/ChainMixerSeparator2HP.svg"), asset::plugin(the_pPluginInstance, "res/ChainMixerSeparator2HP-dark.svg")));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(0, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
	}
	else
		assert(false);
}

