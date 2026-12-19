//
// Light classes used in GPaudio plugins
//

#include "plugin.h"
#include "Lights.h"

RGBLight::RGBLight()
{
	addBaseColor(SCHEME_WHITE);
}

void RGBLight::Color(const NVGcolor& colRGB)
{
	assert(baseColors.size() > 0);
	baseColors[0] = colRGB;
}

