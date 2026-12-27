#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace slab
{

namespace ParamIDs
{
    inline constexpr auto bypass        = "bypass";
    inline constexpr auto dryWet        = "dryWet";
    inline constexpr auto masterGain    = "masterGain";
    inline constexpr auto crossfader    = "crossfader";
    inline constexpr auto xfCurve       = "xfCurve";
    inline constexpr auto chopA         = "chopA";
    inline constexpr auto chopB         = "chopB";
    inline constexpr auto masterStop    = "masterStop";
    inline constexpr auto masterStart   = "masterStart";
    inline constexpr auto brakeTime     = "brakeTime";
    inline constexpr auto liveMode      = "liveMode";
    inline constexpr auto stagger       = "stagger";
    inline constexpr auto xyX           = "xyX";
    inline constexpr auto xyY           = "xyY";
    inline constexpr auto xyMode        = "xyMode";
    inline constexpr auto xyHold        = "xyHold";
    inline constexpr auto latchPads     = "latchPads";

    inline constexpr auto pitchA        = "pitchA";
    inline constexpr auto pitchB        = "pitchB";
    inline constexpr auto screwA        = "screwA";
    inline constexpr auto screwB        = "screwB";
    inline constexpr auto warmthA       = "warmthA";
    inline constexpr auto warmthB       = "warmthB";
    inline constexpr auto gainA         = "gainA";
    inline constexpr auto gainB         = "gainB";
    inline constexpr auto eqLowA        = "eqLowA";
    inline constexpr auto eqLowB        = "eqLowB";
    inline constexpr auto eqMidA        = "eqMidA";
    inline constexpr auto eqMidB        = "eqMidB";
    inline constexpr auto eqHighA       = "eqHighA";
    inline constexpr auto eqHighB       = "eqHighB";
    inline constexpr auto filterA       = "filterA";
    inline constexpr auto filterB       = "filterB";
    inline constexpr auto volumeA       = "volumeA";
    inline constexpr auto volumeB       = "volumeB";
    inline constexpr auto playA         = "playA";
    inline constexpr auto playB         = "playB";
    inline constexpr auto reverseA      = "reverseA";
    inline constexpr auto reverseB      = "reverseB";
    inline constexpr auto stopA         = "stopA";
    inline constexpr auto stopB         = "stopB";
    inline constexpr auto startA        = "startA";
    inline constexpr auto startB        = "startB";
    inline constexpr auto syncA         = "syncA";
    inline constexpr auto syncB         = "syncB";
    inline constexpr auto hostSyncA     = "hostSyncA";
    inline constexpr auto hostSyncB     = "hostSyncB";
    inline constexpr auto hostHalfA     = "hostHalfA";
    inline constexpr auto hostHalfB     = "hostHalfB";
    inline constexpr auto fileModeA     = "fileModeA";
    inline constexpr auto fileModeB     = "fileModeB";

    inline constexpr auto reverbMix     = "reverbMix";
    inline constexpr auto reverbDecay   = "reverbDecay";
    inline constexpr auto reverbTone    = "reverbTone";
    inline constexpr auto reverbOn      = "reverbOn";
    inline constexpr auto delayMix      = "delayMix";
    inline constexpr auto delayFeedback = "delayFeedback";
    inline constexpr auto delayFilter   = "delayFilter";
    inline constexpr auto delayTime     = "delayTime";
    inline constexpr auto delayOn       = "delayOn";

    inline constexpr auto chop18        = "chop18";
    inline constexpr auto chop14        = "chop14";
    inline constexpr auto chop12        = "chop12";
    inline constexpr auto chopBar       = "chopBar";
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

struct Preset
{
    const char* name;
    float pitchA, pitchB;
    bool screwA, screwB;
    float warmth;
    float crossfader;
    int xfCurve;
    float reverbMix, reverbDecay, delayMix, delayFeedback;
    bool reverbOn, delayOn;
    float brakeTime;
};

const Preset* factoryPresets (int& count);
void applyPreset (juce::AudioProcessorValueTreeState& apvts, int index);

} // namespace slab
