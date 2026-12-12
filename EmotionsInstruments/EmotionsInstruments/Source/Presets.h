#pragma once

#include <utility>
#include <vector>

namespace Emotions
{
// Each instrument is a list of overrides. Anything not listed falls back to the
// parameter's default, so presets stay short and never leak settings into each other.
// Waveforms: 0 = sine, 1 = saw, 2 = square, 3 = triangle.
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets =
    {
        { "Rage Lead",
          { { "osc1Wave", 1 }, { "osc2Wave", 1 }, { "osc2Detune", 14 },
            { "osc1Level", 0.8f }, { "osc2Level", 0.7f },
            { "ampA", 0.002f }, { "ampD", 0.35f }, { "ampS", 0.7f }, { "ampR", 0.18f },
            { "cutoff", 6500 }, { "res", 0.25f }, { "fltEnv", 1.5f }, { "fltD", 0.25f }, { "fltS", 0.4f },
            { "drive", 0.35f }, { "vibRate", 6 }, { "vibDepth", 8 },
            { "delayMix", 0.1f }, { "reverbMix", 0.12f } } },

        { "808 Sorrow",
          { { "osc1Level", 0 }, { "osc2Level", 0 }, { "subLevel", 1.0f }, { "subOct", 0 },
            { "ampA", 0.002f }, { "ampD", 2.0f }, { "ampS", 0.7f }, { "ampR", 0.3f },
            { "cutoff", 2500 }, { "res", 0.1f },
            { "pitchEnv", 14 }, { "pitchDecay", 0.045f }, { "glide", 0.09f },
            { "drive", 0.45f }, { "reverbMix", 0 } } },

        { "Glass Heart",
          { { "osc1Wave", 0 }, { "osc2Wave", 0 }, { "osc2Semi", 19 }, { "osc2Detune", 2 },
            { "osc1Level", 0.8f }, { "osc2Level", 0.35f },
            { "ampA", 0.001f }, { "ampD", 1.6f }, { "ampS", 0 }, { "ampR", 1.4f },
            { "cutoff", 10000 }, { "res", 0.1f },
            { "delayMix", 0.22f }, { "delayTime", 0.33f }, { "delayFb", 0.4f },
            { "reverbMix", 0.45f }, { "reverbSize", 0.7f } } },

        { "Dark Choir",
          { { "osc1Wave", 1 }, { "osc2Wave", 3 }, { "osc2Semi", 12 }, { "osc2Detune", -7 },
            { "osc1Level", 0.7f }, { "osc2Level", 0.6f }, { "subLevel", 0.3f }, { "subOct", -1 },
            { "ampA", 0.7f }, { "ampD", 0.8f }, { "ampS", 0.8f }, { "ampR", 2.0f },
            { "cutoff", 1600 }, { "res", 0.2f }, { "fltEnv", 1.2f }, { "fltA", 0.9f }, { "fltD", 1.5f }, { "fltS", 0.5f },
            { "vibRate", 4.5f }, { "vibDepth", 12 }, { "drive", 0.1f },
            { "reverbMix", 0.55f }, { "reverbSize", 0.85f } } },

        { "Warped Vox",
          { { "osc1Wave", 1 }, { "osc2Wave", 2 }, { "osc2Detune", 18 },
            { "osc1Level", 0.7f }, { "osc2Level", 0.45f },
            { "ampA", 0.012f }, { "ampD", 0.4f }, { "ampS", 0.85f }, { "ampR", 0.3f },
            { "cutoff", 2200 }, { "res", 0.6f }, { "fltEnv", 2.0f }, { "fltD", 0.12f }, { "fltS", 0.3f },
            { "glide", 0.06f }, { "pitchEnv", -2 }, { "pitchDecay", 0.08f },
            { "vibRate", 7 }, { "vibDepth", 40 }, { "drive", 0.25f }, { "crush", 0.35f },
            { "delayMix", 0.3f }, { "delayTime", 0.25f }, { "delayFb", 0.4f }, { "reverbMix", 0.2f } } },

        { "Plugg Pluck",
          { { "osc1Wave", 1 }, { "osc2Wave", 2 }, { "osc2Semi", 12 },
            { "osc1Level", 0.8f }, { "osc2Level", 0.3f },
            { "ampA", 0.001f }, { "ampD", 0.22f }, { "ampS", 0 }, { "ampR", 0.22f },
            { "cutoff", 1500 }, { "res", 0.3f }, { "fltEnv", 3.0f }, { "fltD", 0.15f }, { "fltS", 0 },
            { "delayMix", 0.2f }, { "delayTime", 0.28f }, { "delayFb", 0.4f }, { "reverbMix", 0.3f } } },

        { "Soft Heart",
          { { "osc1Wave", 0 }, { "osc2Wave", 3 }, { "osc2Semi", 12 }, { "osc2Detune", 4 },
            { "osc1Level", 0.8f }, { "osc2Level", 0.35f },
            { "ampA", 0.005f }, { "ampD", 1.2f }, { "ampS", 0.35f }, { "ampR", 0.6f },
            { "cutoff", 5000 }, { "fltEnv", 0.5f }, { "fltD", 0.8f }, { "fltS", 0.2f },
            { "vibRate", 4.8f }, { "vibDepth", 6 }, { "drive", 0.05f },
            { "reverbMix", 0.35f }, { "reverbSize", 0.6f } } },

        { "Chaos",
          { { "osc1Wave", 2 }, { "osc2Wave", 1 }, { "osc2Semi", 7 }, { "osc2Detune", 35 },
            { "osc1Level", 0.7f }, { "osc2Level", 0.6f }, { "noiseLevel", 0.15f },
            { "ampA", 0.003f }, { "ampD", 0.5f }, { "ampS", 0.6f }, { "ampR", 0.25f },
            { "cutoff", 9000 }, { "res", 0.5f }, { "fltEnv", -3.0f }, { "fltD", 0.4f }, { "fltS", 0.1f },
            { "pitchEnv", -12 }, { "pitchDecay", 0.3f }, { "vibRate", 9 }, { "vibDepth", 50 },
            { "drive", 0.7f }, { "crush", 0.6f },
            { "delayMix", 0.35f }, { "delayTime", 0.19f }, { "delayFb", 0.55f }, { "reverbMix", 0.3f } } },
    };

    return presets;
}

} // namespace Emotions
