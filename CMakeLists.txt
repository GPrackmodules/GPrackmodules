#
# CMakeLists.txt
#
# This file and the included RackSDK.cmake file can be used for the development of this VCV Rack2 plugin.
# There is a target build_plugin_quick_install which copies the plugin directly into the Rack plugin
# folders for testing and debugging.
#
# This CMakeLists.txt works nicely with CLion and allows you to have CMake profiles for Debug (with
# symbols, nothing 'optimized away') and Release (full optimization) builds.
#
# This CMakeLists.txt file has been tested with CLion under Windows and Linux. Mac support is included
# as originally provided at the link below, but I have no way of testing it.
#
# Unlike with the Makefile no .vcvplugin archive gets created. Use the Makefile and 'make dist' or
# 'make install' to create official pluyin archives.
#
# The CMakeLists.txt and RackSDK.cmake files are based on the VCV Plugin CMake Example
# here: https://github.com/qno/vcv-plugin-cmake-example. See LICENSE-dist for license information.
#

cmake_minimum_required(VERSION 3.16)

# default to release build if no build type given
if (NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE "Release" CACHE STRING "" FORCE)
endif()
set(CMAKE_VERBOSE_MAKEFILE ON CACHE BOOL "ON")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.9" CACHE STRING "Minimum OS X deployment version")

project(GPrackmodules)

# PLUGIN_SLUG must match SLUG from plugin.json

set(PLUGIN_SLUG GP)
set(ADDITIONAL_PLUGIN_DISTRIBUTABLES
	LICENSE
	LICENSE-dist
)
include(RackSDK.cmake)

include_directories(
	${CMAKE_SOURCE_DIR}/src
	${CMAKE_SOURCE_DIR}/src/common
	${CMAKE_SOURCE_DIR}/src/AB
	${CMAKE_SOURCE_DIR}/src/ChainMixer
	${CMAKE_SOURCE_DIR}/src/StereoChorus
	${CMAKE_SOURCE_DIR}/src/Rotary
	${CMAKE_SOURCE_DIR}/src/Clamp
	${CMAKE_SOURCE_DIR}/src/MultiControl
	${CMAKE_SOURCE_DIR}/src/PhraseSelect
	${CMAKE_SOURCE_DIR}/src/Monophonic
)

target_sources(${RACK_PLUGIN_LIB} PRIVATE
	src/common/Faders.cpp
	src/common/Knobs.cpp
	src/common/Fade.cpp
	src/common/Fade2.cpp
	src/common/MultiParamChange.cpp
	src/common/Switches.cpp
	src/common/Lights.cpp
	src/AB/ABDisplay.cpp
	src/AB/AB4.cpp
	src/AB/AB8.cpp
	src/plugin.cpp
	src/ChainMixer/MuteSoloButton.cpp
	src/ChainMixer/MenuSlider.cpp
	src/ChainMixer/ChainMixerModule.cpp
	src/ChainMixer/ChainMixerChannelBase.cpp
	src/ChainMixer/ChainMixerChannel.cpp
	src/ChainMixer/ChainMixerExtChannel.cpp
	src/ChainMixer/ChainMixerMain.cpp
	src/ChainMixer/ChainMixerAux.cpp
	src/StereoChorus/StereoChorus.cpp
	src/StereoChorus/ChorusDelayLine.cpp
	src/Rotary/Rotary.cpp
	src/Rotary/MilliSampleDelayLine.cpp
	src/Rotary/Crossover.cpp
	src/Rotary/Rotor4.cpp
	src/Clamp/Clamp.cpp
	src/PhraseSelect/PhraseSelect.cpp
	src/Monophonic/Monophonic.cpp
)
