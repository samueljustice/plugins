# SammyJs Reversinator

A real-time reverser by **Samuel Justice**: it plays the sound coming in backwards, snippet by snippet, as it arrives. Use it for reverse reverbs, backwards transitions, slowly breathing ambiences and echoes that alternate direction.

Reversinator recreates **Backwards Machine** (The Sound Guy, 2007), a plugin that "reverses continuous audio in real time". Its three effects, Reverse Playback, Forward Backwards and Reverse Repeat, were rebuilt from a study of the original's signal flow, so they behave and sound like it. They run inside a new interface that shows the reverser at work.

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

## Start here

1. Put it on a track and play. The road in the display fills with the sound as it comes in.
2. Choose an effect with one of the three MODE keys. Reverse Playback, the default, gives a continuous backwards stream.
3. Set the length of each backwards snippet with the hourglass, TIME. The default of 2 seconds tends to sound best.
4. Press the big REVERSER key to switch between the effect and the forwards sound.
5. Set the levels under VOLUME: WET MIX for the effect, DRY MIX to hear the original with it. FEEDBACK DEPTH, beside the hourglass, turns the effect into cascading echoes.

### Starting points

- **Reverse reverb.** Put Reversinator before a reverb, then print and reverse the result, or simply use Reverse Playback on a reverb return.
- **Transitions.** Automate REVERSER to flip a phrase backwards and return cleanly on the downbeat.
- **Ambience.** Forward Backwards with a long TIME and some DRY MIX turns a loop into a slowly breathing palindrome.
- **Cascades.** Reverse Playback with 40–75% feedback builds layered, alternating-direction echoes.
- **Matching the tempo.** The effect often sounds just as interesting out of time, but to get close use `TIME = N × 60 / BPM` with N = 1, 2, 4 and so on. For example, at 120 BPM, N = 4 gives 2 seconds, which is one bar of 4/4.
  - At 44.1 and 48 kHz this is close but not exact: as on the original, over a long passage the effect slowly drifts off the grid. At 120 BPM with TIME at 2 s, that is about 40 ms per minute. At 88.2 kHz and above it stays on the grid.

## How it is laid out

The window follows the original's layout, built like hardware: the snippet display along the top, then three coloured mode keys, the big REVERSER key, an hourglass TIME control, a feedback loop and the VOLUME faders.

<img src="docs/screenshot.png" width="820" alt="The Reversinator window: the snippet display along the top, with the road running back from NOW; under it the MODE panel with its three keys, the REVERSER panel with the big square key, the TIME hourglass and the FEEDBACK DEPTH loop, and the VOLUME panel with the WET MIX and DRY MIX faders; the ? button at the top right and the resize grip in the bottom-right corner">

- **1** [Snippet display](#snippet-display)
- **2** [MODE](#mode)
- **3** [REVERSER](#reverser)
- **4** [TIME](#time)
- **5** [FEEDBACK DEPTH](#feedback-depth)
- **6** [VOLUME](#volume)
- **7** [About and updates](#about-and-updates)
- **8** [The window size](#the-window-size)

### The window size

Drag the grip in the bottom-right corner to resize the window, from 75% to 200% of its normal size. The proportions stay the same, and the size is saved with your session.

## Using the controls

Nothing clicks: you can switch and sweep every control while audio plays.

| To | Do this |
|---|---|
| Set TIME, FEEDBACK DEPTH, WET MIX or DRY MIX | Drag the control up or down. A click on it jumps straight to that point. |
| Nudge one of them | Scroll the mouse wheel over it. |
| Reset one of them to its default | Double-click it, or Alt-click it (Option-click on a Mac). |
| Type a value | Click the value above the control (see below). |
| Choose an effect | Click its key. |
| Switch REVERSER | Click the big square key. |
| See what a control does | Rest the mouse on it. |

### Typing a value

Clicking a value opens it for typing with the text selected, so you can type straight over it. The unit is optional: `1.5` and `1.5 s` both work. A value outside the range is set to the nearest end of it.

<img src="docs/guide/typing.png" width="344" alt="TIME's value box open for typing, its text selected"> <img src="docs/guide/edit-menu.png" width="344" alt="The right-click menu of a value box: Cut, Copy, Paste, Delete, Select All, Undo, Redo">

Press Return to set the value, Tab to set it and move on to the next one, or Escape to leave it unchanged. Right-click while typing for Cut, Copy, Paste, Delete, Select All, Undo and Redo.

### Tooltips

Rest the mouse on any control for a moment and a tooltip says what it does.

<img src="docs/guide/tooltip.png" width="560" alt="The tooltip for TIME, shown with the mouse resting on the hourglass">

### Keyboard

When the host passes keystrokes to the plugin window, Tab and Shift-Tab move the keyboard focus through the mode keys, REVERSER, the four value boxes and **?**. A blue ring shows which key has it, and Return presses that one. A value box opens for typing as soon as Tab reaches it.

<img src="docs/guide/focus.png" width="248" alt="The MODE panel with Reverse Playback lit and the blue keyboard focus ring on Forward Backwards">

The ring appears only once you press Tab, and a click hides it again. Above, Reverse Playback is playing and the ring is on Forward Backwards.

## Snippet display

The display shows what the reverser is doing: the last few seconds of input as a road, and where the effect is reading from it.

The road is seen in perspective. **NOW** is the near edge at the bottom, and the past runs away to the horizon, with a line across for every second.

- The road is the input's level: the louder the input was at a moment, the wider the road is there.
- The amber line along the near edge is where new audio comes in.
- Each gate of light across the road, with a post at each side, is a **read head**: the point in the input being played back. A head starts at NOW and sweeps back to 2 × TIME ago, playing what it passes backwards at normal speed. It brightens as its snippet fades in and dims as it fades out.
- Stars stream out of the horizon while the effect is reversing.
- Top left is the effect's name. Top right is **REVERSING** or **FORWARDS** (see [REVERSER](#reverser)) and the TIME setting.

The road always shows enough history for every head, a little over twice TIME (two and a half times in Reverse Repeat). Seconds near the horizon are drawn closer together. Each effect at TIME 2.00 s:

<img src="docs/guide/display-reverse-playback.png" width="804" alt="The snippet display in Reverse Playback: two gates on the road, one and three seconds back, both half bright">

**Reverse Playback**: two heads, TIME apart. As one fades out the other fades in, so the backwards stream never stops.

<img src="docs/guide/display-forward-backwards.png" width="804" alt="The snippet display in Forward Backwards: one gate one second back, and one at NOW">

**Forward Backwards**: one backwards head, plus a gate that stays at NOW for the forwards sound. As one brightens the other fades, so the sound turns smoothly from forwards to backwards and back, once per TIME period.

<img src="docs/guide/display-reverse-repeat.png" width="804" alt="The snippet display in Reverse Repeat: the read head one second back and its repeat four seconds back">

**Reverse Repeat**: the backwards head and its repeat. The repeat plays again, TIME/2 later and with a slight vibrato, what the first head played.

<img src="docs/guide/display-forwards.png" width="804" alt="The snippet display with REVERSER set to forwards: grey gates and stars, and FORWARDS at the top right">

**REVERSER set to forwards**: the scene turns grey and the stars drift back slowly, but the heads keep moving. The effect keeps running, so switching back to reverse lands in it at once.

## MODE

MODE chooses one of three effects: a continuous backwards stream, forwards turning into backwards, or each snippet backwards twice.

<img src="docs/guide/mode.png" width="248" alt="The MODE panel with the Reverse Playback key lit">

Click a key to choose one of the three effects; the default is Reverse Playback. Each key has its own colour. The one playing stays pushed in and lit, and each key sums up its effect in a line.

Every effect plays snippets of the input backwards at normal speed: each TIME period plays the previous TIME seconds of audio in reverse. Each snippet fades in and out, so there are no clicks where one snippet meets the next.

| Effect | What you hear |
|---|---|
| **Reverse Playback** | Two backwards snippets overlap, one fading in as the other fades out. You hear a continuous, overlapping backwards stream. |
| **Forward Backwards** | The backwards sound and the forwards input take turns, each fading in as the other fades out. The sound smoothly alternates between playing forwards and backwards, once per TIME period. |
| **Reverse Repeat** | Each backwards snippet is played again half a TIME period later, with a slight vibrato. Each snippet is heard backwards twice. |

Switching effects never clicks, and the new one is in full flow straight away, because every effect reads the same input history. The [snippet display](#snippet-display) shows each effect's read heads.

## REVERSER

The big square key switches between the effect and the forwards sound. Automate it to flip a phrase backwards and back on the beat.

<img src="docs/guide/reverser-on.png" width="160" alt="The REVERSER key reversing: lit blue with a left arrow"> <img src="docs/guide/reverser-off.png" width="160" alt="The REVERSER key set to forwards: dark with a right arrow">

- **Lit blue, arrow left** (the default): you hear the effect, and the display reads REVERSING.
- **Dark, arrow right**: you hear the input forwards at the WET MIX level, with DRY MIX added, and the display reads FORWARDS.

The switch never clicks, and the effect keeps running underneath, so switching back lands in a live effect. The label under the key reads REVƎRSƎЯ, partly backwards, as on Backwards Machine.

## TIME

The hourglass sets the length of each snippet that is played backwards, from 0.5 to 4 seconds. The default of 2 seconds tends to sound best.

<img src="docs/guide/time-feedback-min.png" width="344" alt="The hourglass empty at 0.50 s, and the feedback loop dark at 0%"> <img src="docs/guide/time-feedback-max.png" width="344" alt="The hourglass full at 4.00 s, and the feedback loop lit at 75%">

*TIME and FEEDBACK DEPTH at their minimum (left) and maximum (right).*

Sand fills the hourglass from the bottom as TIME gets longer. Short times get more of the control's travel: halfway up is about 1.4 s.

You can sweep TIME while audio plays: it never clicks. The snippet display shows more or less of the past to match. To set TIME to the tempo, see [Starting points](#starting-points).

## FEEDBACK DEPTH

The loop, beside the hourglass, feeds the effect back into itself for repeating, cascading reverses, from 0 to 75%.

Each pass through the loop is reversed again, so feedback builds cascades of echoes that alternate direction. It is usually not needed, so the default is 0%. Even at 75% the feedback dies away rather than building up.

The loop lights up from the bottom as you raise it, and its arrowhead lights fully at the maximum.

## VOLUME

VOLUME sets how much you hear of the effect and of the original input.

<img src="docs/guide/volume.png" width="200" alt="The VOLUME panel: WET MIX at 100% and DRY MIX at 25%">

- **WET MIX** (0 to 100%): the level of the effect, and of the forwards input when REVERSER is set to forwards. The default is 100%.
- **DRY MIX** (0 to 100%): mixes in the original input. Usually 0% (the default), but useful for hearing forwards and backwards together.

Both follow the original's curve, so 50% is -12 dB. The ticks mark every 25%.

## About and updates

**?** at the top right opens the About panel: the version and build date, links to the website and email, and the licence. Close it with **×** or by clicking outside it. While it is open, Tab moves only between its own controls.

<img src="docs/guide/about.png" width="464" alt="The About panel: version, build date, links, CHECK FOR UPDATES and the licence">

**CHECK FOR UPDATES** looks online for the latest Reversinator release and tells you whether you have it ("You have the latest version" or "Version x.y.z is available"), or why it could not check. New versions are on the [releases page](https://github.com/samueljustice/plugins/releases).

When you open the window and a newer release has been published, a small window offers **Download** (the Sammy J's Plugins page), **Later** or **Skip this version**. It looks at most once a day, and says nothing when you are offline.

## Compared with Backwards Machine

The sound is the original's: run through the same audio, Reversinator's three effects match the original's own renders closely. It deliberately differs only where Backwards Machine glitched:

- **Moving TIME** never glitches. The original glitched, more or less depending on the host's buffer size.
- **Switching effects** goes straight into the new effect, already in full flow. The original went silent while it filled up again.
- **Long TIME settings** work across the whole range. In Reverse Playback and Reverse Repeat, the original played the wrong audio at the end of each snippet above about 3 s (at 44.1 kHz).
- **REVERSER** always switches smoothly. The original's switch got shorter when the host's buffer was small.
- **Tuning at high sample rates.** At 88.2 kHz and above, the reversed audio is exactly in tune and each snippet lasts exactly TIME.
  - At 44.1 and 48 kHz, the original plays parts of each snippet a few cents sharp or flat (up to about a quarter of a semitone at some TIME settings), and there Reversinator keeps that, sample for sample.
  - At higher rates the original's error grows: half a semitone at 96 kHz, and a whole semitone at 192 kHz.

## In the host

There is no latency. It runs mono or stereo at any sample rate.

Hosts list the controls for automation as Effect Mode, Reverser, Time, Feedback Depth, Wet Mix and Dry Mix. Host bypass never clicks, and the effect keeps running underneath, so un-bypassing lands in a live effect.

The full reference manual, with every control in depth, is a PDF: [Reversinator reference manual](docs/Reversinator-Reference-Manual.pdf).

## System requirements

- macOS 11 or later: VST3, AU and AAX (Pro Tools)
- Windows: VST3 and AAX (Pro Tools)

## Upgrading from 1.x

Version 2 rebuilds the effect to match Backwards Machine, so some settings changed:

- **Envelope** and **Crossfade** are gone. The original's windows are fixed, and the new engine uses them.
- **TIME** is now 0.5–4 s (was 30 ms–5 s), and **FEEDBACK DEPTH** is now 0–75% (was 0–100%), as on the original.
- **WET MIX** and **DRY MIX** now use the original's squared law, so settings below 100% are quieter than in 1.x. For example, 50% was -6 dB and is now -12 dB, so a 1.x mix may need rebalancing.
- **REVERSER** now defaults to on. Set to forwards, it now plays the input at the WET MIX level with DRY MIX added on top, as on the original, where 1.x passed the input through unchanged. So forward passages in 1.x sessions change level unless WET MIX is 100% and DRY MIX 0%. For example, WET 50% is now -12 dB, and WET 100% with DRY 100% is +6 dB.
- **Saved settings:** sessions saved with 1.x still open. TIME and FEEDBACK values outside the new ranges are clamped, and the removed controls are ignored.
- **Automation:** hosts that identify parameters by ID store automation as positions along each control's range, so TIME and FEEDBACK DEPTH lanes recorded in 1.x replay rescaled onto the new ranges. For example, a 1.x TIME point at 2.00 s now plays at about 1.89 s, and FEEDBACK at 50% plays at 37.5%.
- **Automation in Logic Pro and GarageBand:** these identify Audio Unit parameters by their position in the list, and removing Envelope and Crossfade moved them. Only the Mode and TIME lanes carry over (TIME rescaled as above). The 1.x Envelope, Dry Mix, Wet Mix and Crossfade lanes now drive DRY MIX, WET MIX, REVERSER and FEEDBACK DEPTH, and the 1.x Reverser and Feedback lanes are lost. Delete those lanes and redraw them.

## Building

### Prerequisites

- CMake 3.22 or higher
- macOS: Xcode or the Command Line Tools. Windows: Visual Studio 2022.
- JUCE 8.0.8 in `../SDK/JUCE`, relative to this folder

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugins are written to `build/Reversinator_artefacts/Release/VST3/` and `.../AU/`. To install, copy them to `~/Library/Audio/Plug-Ins/VST3/` and `~/Library/Audio/Plug-Ins/Components/`.

Options:

- `-DREVERSINATOR_FORMATS="AU;VST3;Standalone"` also builds a standalone app.
- `-DREVERSINATOR_BUILD_TESTS=ON` builds `ReversinatorTests`, an offline test runner:
  - `ReversinatorTests selftest` checks stability across sample rates, layouts and block sizes, block-size independence, click-free automation and mode switching, and state save/restore.
  - `ReversinatorTests render in.wav out.wav --mode 1 --time 1.5` renders a file through the effect.
  - `ReversinatorTests screenshot out.png` renders the editor to an image.
  - `ReversinatorTests hostcheck "build/.../SammyJs Reversinator.vst3"` loads and exercises the built plugin.

## Developer

Created by Samuel Justice
Website: [www.sweetjusticesound.com](https://www.sweetjusticesound.com)
Email: sam@sweetjusticesound.com

Backwards Machine is a trademark of The Sound Guy, Inc. Reversinator is an independent recreation and is not affiliated with or endorsed by them.

## License

See [LICENSE](LICENSE). The plugin uses the JUCE framework; see JUCE's license for its terms.

## Version History

- **v2.1.0**: A new look. The display is an OpenGL scene: a road running from now into the past, with each read head a gate of light sweeping back along it. The controls are built like hardware, with coloured mode keys, a square REVERSER key, ridged fader caps and lit readouts. Apple silicon builds now produce the same output as Intel and Windows builds. The parameters and saved sessions are unchanged.
- **v2.0.4**: It tells you when a new version is out: when you open it and a newer release has been published, a small window offers Download (the release page), Later or Skip this version. It checks in the background at most once a day, and says nothing when you're offline. The sound, the parameters and saved sessions are unchanged from 2.0.3.
- **v2.0.3**: Hosts list it under **Sammy J**, alongside the other plug-ins. The sound, parameters and saved sessions are unchanged.
- **v2.0.2**: The About panel's licence text and the plugin's copyright string show the year the plugin was built. The README gains a tour of the window, with screenshots. The sound and parameters are unchanged.
- **v2.0.1**: The interface takes on Subbertone's look: menus, value-box editing, links, keyboard focus rings, tooltips, the scrollbar and the resize grip, with nothing left in JUCE's default style. Fixes the licence text's "fi" ligature, the display's arrow sizes, and Tab reaching the controls behind the About panel. The sound and parameters are unchanged.
- **v2.0.0**: Rebuilt to match Backwards Machine: the original's three effects, ranges, tapers, defaults and gain staging. New interface with a live snippet display. Click-free TIME, mode, REVERSER and host bypass changes. Fixes the macOS minimum-version problem, the Windows dependency on the Visual C++ runtime, a crash risk in the update check, and the build break.
- **v1.0.0**: Initial release with a grain-based overlap-add engine, three reverse modes and a resizable UI.
