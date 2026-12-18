# Justex

The input limiter and converter of a Fostex FR-2 field recorder as a plug-in, by **Ben Minto** and **Samuel Justice**. Everything it does was measured from a real unit. VST3 and AU on macOS, VST3 on Windows, and AAX for Pro Tools on both. It is free.

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins. The manual is at [sammyjplugins.com/justex](https://sammyjplugins.com/justex/).

<img src="docs/screenshot.jpg" alt="The Justex panel: an amber display showing the gain reduction, a LEVEL knob, and rows of small switches and knobs on a black plate" width="1040">

## Building

From this folder, with JUCE 8.0.8 at `SDK/JUCE` in the root of the repository:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j

- `-DSAMMYJ_AAX=ON` adds the AAX (it needs PACE signing before Pro Tools will load it).
- `-DJUSTEX_TESTS=ON` builds the tests; run them with `ctest --test-dir build`. They open nothing on screen.
- `-DJUSTEX_TOOLS=ON` builds `fr2_run` (the engine on its own, on raw float files) and `justex_snapshot` (draws the panel to a PNG without a host).

The sound is in `Source/fr2/`: `Fr2Limiter.h` is the unit, with the measured figures in `Fr2Fit.inc`, and `DeCrackle.h` is the spike remover. The panel is rendered pictures in `Resources/Panel/`, with `manifest.json` saying where each control sits. The manual page is `manual/index.html`.

Your own presets are kept in `~/Library/Audio/Presets/SammyJs/Justex` (macOS) or `%APPDATA%\SammyJs\Justex\Presets` (Windows).

## Version history

See [CHANGELOG.md](CHANGELOG.md).

## Licence

MIT, see [LICENSE](LICENSE). JUCE is used under the JUCE licence. The typefaces are under the SIL Open Font License (`Resources/Fonts`). Fostex and FR-2 are names of their owner, used here to say which unit was measured; Justex is not made or endorsed by them.
