//
// Switch classes for GPaudio modules
// =================================
// Collection of SVG knobs:
// * TwoWayVerticalSwitch
// * ThreeWayVerticalSwitch
//

#pragma once

#include "plugin.h"
#include "../../../../../sdks/Rack-SDK/include/componentlibrary.hpp"

//
// Switch base classes
//

class TwoWayVerticalSwitch : public app::SvgSwitch
{
protected:
	explicit TwoWayVerticalSwitch(int nMillimeter);

	// Nothing else here, since FilledKnob (unlike PointyKnob) doesn't have different SVGs for light and dark mode
};

class TwoWayHorizontalSwitch : public app::SvgSwitch
{
protected:
	explicit TwoWayHorizontalSwitch(int nMillimeter);

	// Nothing else here, since FilledKnob (unlike PointyKnob) doesn't have different SVGs for light and dark mode
};

class ThreeWayVerticalSwitch : public app::SvgSwitch
{
protected:
	explicit ThreeWayVerticalSwitch(int nMillimeter);

	// Nothing else here, since FilledKnob (unlike PointyKnob) doesn't have different SVGs for light and dark mode
};

//
// Different types and sizes of switches
//

class TwoWayVerticalSwitch8mm : public TwoWayVerticalSwitch
{
public:
	TwoWayVerticalSwitch8mm() : TwoWayVerticalSwitch(8) {};
};

class TwoWayHorizontalSwitch8mm : public TwoWayHorizontalSwitch
{
public:
	TwoWayHorizontalSwitch8mm() : TwoWayHorizontalSwitch(8) {};
};


class ThreeWayVerticalSwitch11mm : public ThreeWayVerticalSwitch
{
public:
	ThreeWayVerticalSwitch11mm() : ThreeWayVerticalSwitch(11) {};
};


