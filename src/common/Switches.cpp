//
// Switch classes for GPaudio modules
// =================================
// Collection of SVG knobs:
// * TwoWayVerticalSwitch
// * ThreeWayVerticalSwitch
//

#include "plugin.h"
#include "Switches.h"

TwoWayVerticalSwitch::TwoWayVerticalSwitch(int nMillimeter)
{
	std::stringstream ssSvg;
	ssSvg << "res/TwoWayVerticalSwitch-" << nMillimeter << "mm";
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-1.svg")));
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-2.svg")));
	shadow->opacity = 0.0f;
}

TwoWayHorizontalSwitch::TwoWayHorizontalSwitch(int nMillimeter)
{
	std::stringstream ssSvg;
	ssSvg << "res/TwoWayHorizontalSwitch-" << nMillimeter << "mm";
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-1.svg")));
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-2.svg")));
	shadow->opacity = 0.0f;
}

ThreeWayVerticalSwitch::ThreeWayVerticalSwitch(int nMillimeter)
{
	std::stringstream ssSvg;
	ssSvg << "res/ThreeWayVerticalSwitch-" << nMillimeter << "mm";
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-1.svg")));
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-2.svg")));
	addFrame(Svg::load(asset::plugin(the_pPluginInstance , ssSvg.str() + "-3.svg")));
	shadow->opacity = 0.0f;
}

