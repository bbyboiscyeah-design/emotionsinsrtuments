#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>

namespace Emotions
{
//==============================================================================
// Raw pointers into the APVTS. Member names double as parameter IDs.
struct SynthParams
{
    std::atomic<float> *osc1Wave = nullptr, *osc2Wave = nullptr, *osc2Semi = nullptr, *osc2Detune = nullptr,
                       *osc1Level = nullptr, *osc2Level = nullptr, *subLevel = nullptr, *subOct = nullptr,
                       *noiseLevel = nullptr,
                       *ampA = nullptr, *ampD = nullptr, *ampS = nullptr, *ampR = nullptr,
                       *cutoff = nullptr, *res = nullptr, *fltEnv = nullptr,
                       *fltA = nullptr, *fltD = nullptr, *fltS = nullptr,
                       *pitchEnv = nullptr, *pitchDecay = nullptr, *glide = nullptr,
                       *vibRate = nullptr, *vibDepth = nullptr,
                       *drive = nullptr, *crush = nullptr;

    float lastFreq = 0.0f; // shared glide state (audio thread only)

    void bind (juce::AudioProcessorValueTreeState& apvts)
    {
       #define EMO_BIND(x) x = apvts.getRawParameterValue (#x)
        EMO_BIND (osc1Wave);  EMO_BIND (osc2Wave);  EMO_BIND (osc2Semi);  EMO_BIND (osc2Detune);
        EMO_BIND (osc1Level); EMO_BIND (osc2Level); EMO_BIND (subLevel);  EMO_BIND (subOct);
        EMO_BIND (noiseLevel);
        EMO_BIND (ampA); EMO_BIND (ampD); EMO_BIND (ampS); EMO_BIND (ampR);
        EMO_BIND (cutoff); EMO_BIND (res); EMO_BIND (fltEnv);
        EMO_BIND (fltA); EMO_BIND (fltD); EMO_BIND (fltS);
        EMO_BIND (pitchEnv); EMO_BIND (pitchDecay); EMO_BIND (glide);
        EMO_BIND (vibRate); EMO_BIND (vibDepth);
        EMO_BIND (drive); EMO_BIND (crush);
       #undef EMO_BIND
    }
};

//==============================================================================
class EmotionSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
class EmotionVoice : public juce::SynthesiserVoice
{
public:
    explicit EmotionVoice (SynthParams& sp) : p (sp) {}

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<EmotionSound*> (s) != nullptr;
    }

    void setCurrentPlaybackSampleRate (double newRate) override
    {
        juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);

        if (newRate > 0.0)
        {
            juce::dsp::ProcessSpec spec { newRate, 512, 1 };
            filter.prepare (spec);
            filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
            ampEnv.setSampleRate (newRate);
            fltEnv.setSampleRate (newRate);
        }
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        targetFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);

        const bool glides = p.glide->load() > 0.0f && p.lastFreq > 0.0f;
        currentFreq = glides ? p.lastFreq : targetFreq;
        p.lastFreq  = targetFreq;

        noteLevel     = 0.25f + 0.75f * velocity;
        phase1        = 0.0f;
        phase2        = 0.0f;
        phaseSub      = 0.0f;
        lfoPhase      = 0.0f;
        pitchEnvValue = 1.0f;
        heldSample    = 0.0f;
        holdCounter   = 0;

        filter.reset();
        updateEnvelopes();
        ampEnv.noteOn();
        fltEnv.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            updateEnvelopes();
            ampEnv.noteOff();
            fltEnv.noteOff();
        }
        else
        {
            ampEnv.reset();
            fltEnv.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples) override
    {
        if (getCurrentlyPlayingNote() < 0)
            return;

        const float sr = (float) getSampleRate();

        // ---- per-block parameter reads -------------------------------------
        const int   wave1     = (int) p.osc1Wave->load();
        const int   wave2     = (int) p.osc2Wave->load();
        const float ratio2    = std::exp2 (p.osc2Semi->load() / 12.0f + p.osc2Detune->load() / 1200.0f);
        const float subRatio  = std::exp2 (p.subOct->load());
        const float lvl1      = p.osc1Level->load();
        const float lvl2      = p.osc2Level->load();
        const float lvlSub    = p.subLevel->load();
        const float lvlNoise  = p.noiseLevel->load();

        const float cutoffBase = p.cutoff->load();
        const float envOctaves = p.fltEnv->load();
        filter.setResonance (0.7f + p.res->load() * 8.0f);

        const float pitchEnvSemis = p.pitchEnv->load();
        const float pitchCoeff    = std::exp (-1.0f / (juce::jmax (0.002f, p.pitchDecay->load()) * sr));

        const float glideTime  = p.glide->load();
        const float glideCoeff = glideTime > 0.0f ? 1.0f - std::exp (-1.0f / (glideTime * sr)) : 1.0f;

        const float vibInc   = p.vibRate->load() / sr;
        const float vibCents = p.vibDepth->load();

        const float drive     = p.drive->load();
        const float driveGain = 1.0f + drive * 14.0f;

        const float crush     = p.crush->load();
        const int   holdLen   = 1 + (int) (crush * crush * 30.0f);
        const float bitSteps  = std::pow (2.0f, 16.0f - crush * 11.0f);

        const int numChans = output.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            const float amp = ampEnv.getNextSample();
            const float flt = fltEnv.getNextSample();

            if (! ampEnv.isActive())
            {
                clearCurrentNote();
                break;
            }

            // ---- pitch: glide + pitch envelope + vibrato ----------------------
            currentFreq   += (targetFreq - currentFreq) * glideCoeff;
            pitchEnvValue *= pitchCoeff;

            lfoPhase += vibInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
            const float vib = vibCents * std::sin (juce::MathConstants<float>::twoPi * lfoPhase);

            const float f = currentFreq * std::exp2 ((pitchEnvSemis * pitchEnvValue) / 12.0f + vib / 1200.0f);

            const float inc1   = juce::jmin (0.45f, f / sr);
            const float inc2   = juce::jmin (0.45f, f * ratio2 / sr);
            const float incSub = juce::jmin (0.45f, f * subRatio / sr);

            // ---- oscillators --------------------------------------------------
            float s = lvl1 * oscillator (wave1, phase1, inc1)
                    + lvl2 * oscillator (wave2, phase2, inc2);

            if (lvlSub > 0.0f)
            {
                s += lvlSub * std::sin (juce::MathConstants<float>::twoPi * phaseSub);
                phaseSub += incSub;
                if (phaseSub >= 1.0f) phaseSub -= 1.0f;
            }

            if (lvlNoise > 0.0f)
                s += lvlNoise * (random.nextFloat() * 2.0f - 1.0f);

            s *= 0.45f;

            // ---- filter (control-rate cutoff update) -------------------------
            if ((i & 15) == 0)
            {
                const float cf = cutoffBase * std::exp2 (envOctaves * flt);
                filter.setCutoffFrequency (juce::jlimit (20.0f, 0.45f * sr, cf));
            }
            s = filter.processSample (0, s);

            // ---- drive --------------------------------------------------------
            if (drive > 0.0f)
                s = std::tanh (s * driveGain) * 0.8f;

            // ---- crush (sample-rate + bit-depth reduction) ---------------------
            if (crush > 0.0f)
            {
                if (++holdCounter >= holdLen)
                {
                    holdCounter = 0;
                    heldSample  = std::round (s * bitSteps) / bitSteps;
                }
                s = heldSample;
            }

            s *= amp * noteLevel;

            for (int ch = 0; ch < numChans; ++ch)
                output.addSample (ch, startSample + i, s);
        }
    }

private:
    //==========================================================================
    static float polyBlep (float t, float dt)
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }

    // 0 = sine, 1 = saw, 2 = square, 3 = triangle
    static float oscillator (int wave, float& phase, float inc)
    {
        float v = 0.0f;

        switch (wave)
        {
            case 0:  v = std::sin (juce::MathConstants<float>::twoPi * phase); break;
            case 1:  v = 2.0f * phase - 1.0f;
                     v -= polyBlep (phase, inc);
                     break;
            case 2:  v = phase < 0.5f ? 1.0f : -1.0f;
                     v += polyBlep (phase, inc);
                     v -= polyBlep (std::fmod (phase + 0.5f, 1.0f), inc);
                     break;
            default: v = 4.0f * std::abs (phase - 0.5f) - 1.0f; break;
        }

        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        return v;
    }

    void updateEnvelopes()
    {
        ampEnv.setParameters ({ p.ampA->load(), p.ampD->load(), p.ampS->load(), p.ampR->load() });
        fltEnv.setParameters ({ p.fltA->load(), p.fltD->load(), p.fltS->load(), p.ampR->load() });
    }

    //==========================================================================
    SynthParams& p;

    juce::ADSR ampEnv, fltEnv;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Random random;

    float targetFreq = 440.0f, currentFreq = 440.0f;
    float noteLevel = 1.0f;
    float phase1 = 0.0f, phase2 = 0.0f, phaseSub = 0.0f, lfoPhase = 0.0f;
    float pitchEnvValue = 1.0f;
    float heldSample = 0.0f;
    int   holdCounter = 0;
};

} // namespace Emotions
