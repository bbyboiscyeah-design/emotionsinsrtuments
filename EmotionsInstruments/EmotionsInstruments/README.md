# EMOTIONS Instruments (VST3)

An 8-sound synth instrument pack inspired by the mood of Nine Vicious's *EMOTIONS*
(2026): rage-style leads, sliding 808s, glassy bells, dark pads, warped vox and chaos.

**Unofficial fan project.** Everything is 100% original synthesis. No samples, stems or
audio from the album are used, and it is not affiliated with or endorsed by the artist or label.

## Instruments
| # | Name         | What it is                                                         |
|---|--------------|--------------------------------------------------------------------|
| 1 | Rage Lead    | Detuned, driven saw stack with a filter-envelope stab             |
| 2 | 808 Sorrow   | Sine sub with pitch-punch, glide for slides, saturation           |
| 3 | Glass Heart  | Bell-like sine pair, long decay, delay + reverb                   |
| 4 | Dark Choir   | Slow-attack saw/tri pad with sub and wide reverb                  |
| 5 | Warped Vox   | Resonant formant-ish lead, deep vibrato, bit/rate "warp" + glide  |
| 6 | Plugg Pluck  | Short bright pluck with a fast filter snap                        |
| 7 | Soft Heart   | Mellow electric-piano style keys                                  |
| 8 | Chaos        | Noisy, downward pitch-swept, crushed and driven                   |

Picking an instrument loads its sound onto the knobs, so you can tweak from there.
All parameters are automatable and saved with your DAW project.

## Get the plugin (no coding needed)
1. Create a free GitHub repo and upload this folder's contents.
2. Open the **Actions** tab > **Build EMOTIONS Instruments** > wait for green.
3. Download the artifact for your OS and copy the `.vst3` folder to:
   - **Windows:** `C:\Program Files\Common Files\VST3`
   - **macOS:**   `~/Library/Audio/Plug-Ins/VST3` (unsigned: right-click > Open, or run
     `xattr -dr com.apple.quarantine <file>.vst3`)
   - **Linux:**   `~/.vst3`
4. Rescan plugins in your DAW.

## Build locally
Requires CMake 3.22+, a C++17 compiler, and (Linux) the JUCE dependencies listed in the workflow.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel

Output: `build/EmotionsInstruments_artefacts/Release/VST3/` (plus a Standalone app with an
on-screen keyboard for quick testing). JUCE is fetched automatically.

## Licensing note
JUCE is dual-licensed (AGPLv3 / commercial). Fine for personal and open-source use;
if you plan to sell or distribute closed-source builds, review JUCE's licensing terms.

## Make it yours
- Add or edit sounds in `Source/Presets.h` (just a list of parameter overrides).
- Add parameters in `createLayout()` in `Source/PluginProcessor.cpp`.
- The sound engine lives in `Source/SynthEngine.h`.
