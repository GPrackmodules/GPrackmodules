//
// Light classes used in GPaudio plugins
//

#pragma once

class RGBLight : public GrayModuleLightWidget
{
public:
	RGBLight();

public:
	void Color(const NVGcolor& colRGB);
};

