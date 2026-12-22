# SammyJs Subbertone

A subharmonic generator by **Samuel Justice**, made mostly for cars and other engines. Subbertone tracks the pitch of an engine or exhaust, makes a clean sub one octave below it, and lets you build its harmonics bar by bar, so a thin recording gets weight that follows the revs.

It also works on voices, creature sounds, drones and bass, from a pure sub reinforcement, to the small-speaker "hear the bass on a phone" trick, to a growling, talking octave-down bass. See [Known limitations](#known-limitations) for what it does not do well yet.

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

## Start here

1. Put Subbertone on an engine, bass or voice track and play. A clean sub one octave below follows the pitch it hears.
2. Pick a preset from the name at the top, or step with < and >. For an engine, start from the Engines preset closest to the vehicle.
3. Set how much of the sub you hear with Mix. Turn Drive up to blend the clean sub into its saturated harmonics.
4. Draw harmonics in the HARMONICS strip and raise OVERTONES Amount to hear them, so the bass carries on phones and laptops.
5. If the sub wobbles, raise Glide. If it still loses the line, loop the passage, press LEARN and play it once.

### Starting points

- **Clean sub reinforcement:** "Clean Sub", or Drive 0%, Mix around 30–50%.
- **Bass that survives laptops and phones:** "Small Speaker" or "Laptop Lift". For the extreme version, PATTERN → "Sub off" leaves only the harmonics.
- **Warm octave-down bass:** Valve or Rectifier, Drive 40–60%, Cutoff around 800 Hz.
- **Talking growl:** Tape or Console, Drive 70%+, Filter Bandpass, Reso 50–70%, Env +2 to +3 oct, Release 100–200 ms.
- **Engines:** the Engines preset closest to the vehicle. For more weight underneath, raise S2. To thicken the engine and its sub together, switch WELD on, or start from "Rumble Weld" or "Run-Up Weld".
- **Voices:** "Vocal Giant", or "Voice Weld" for the same idea with WELD (WARM) thickening the voice and its sub together.

## How it is laid out

LEARN and the presets are along the top, with the visualiser under them and the HARMONICS strip below it. The sections run in processing order: DETECT → DRIVE → FILTER → OVERTONES → OUTPUT → MASTER. WELD is the strip along the bottom; it works between OUTPUT and MASTER.

<img src="docs/screenshot.jpg" alt="The whole Subbertone window: LEARN in the middle of the top bar, the preset name with its arrows, SAVE and the ? button on the right; the visualiser with the INPUT, HARMONICS and SUB OUT traces; the HARMONICS strip with PHASE ALIGN and its eighteen bars, S3, S2 and H1 to H16; then the DETECT, DRIVE, FILTER, OVERTONES, OUTPUT and MASTER sections, and the WELD strip along the bottom" width="772">

- **1** [LEARN](#learn)
- **2** [Presets](#presets)
- **3** [About and updates](#about-and-updates)
- **4** [Visualiser](#visualiser)
- **5** [Harmonics](#harmonics)
- **6** [Detect](#detect)
- **7** [Drive](#drive)
- **8** [Filter](#filter)
- **9** [Overtones](#overtones)
- **10** [Output](#output)
- **11** [Master](#master)
- **12** [WELD](#weld)

### The window size

The window scales from 55% to 140% by dragging its corner, and each instance remembers its size.

## Using the controls

Hover over any control to see what it does.

- **Drag** a knob up or down, or use the mouse wheel. Hold **Shift** for fine steps.
- **Double-click** or **Alt-click** a knob to reset it.
- **Click the value** under a knob to type one in. Units are understood: 2.5k is 2500 Hz, 1.2 s is 1200 ms.

## Learn

LEARN is for the passages live tracking struggles with. Loop a passage, press LEARN and play it once. Subbertone works out the pitch of the whole pass with hindsight, and from then on the sub follows what it learned there: no lag, short gaps bridged, every note starting on its own pitch.

Live tracking works well on most bass lines and 808s. Engines, drones and other sounds with noisy gaps or fast sweeps are harder: the sub can lose the line, jump an octave or trail behind.

### Learn a passage

1. Loop the passage on your host's timeline (1 to 60 seconds). Use the timeline's loop or cycle range, not a clip launcher.
2. Click **LEARN**. The prompt beside it reads PLAY THE LOOP ONCE.
3. Play the loop through once. LEARN pulses while it listens and then works the pitch out, with a bar showing how far it has got.
4. LEARN lights up, and the sub follows what it learned.

<img src="docs/learn-states.png" alt="LEARN and its prompt in each step: PLEASE PRESS LEARN, PLAY THE LOOP ONCE, LISTENING with its bar at 50%, WORKING IT OUT at 36%, then lit once the passage is learned" width="428">

You can also learn without a loop: click LEARN, play the passage and stop. The longest stretch that played without a jump is learned, if it lasted a second or more.

Learning a passage again replaces only the part it overlaps. One instance holds up to 10 minutes of learned passages; past that, the oldest are forgotten first.

### Learn a sound, without a timeline

A sound library's plug-in rack, Pro Tools' AudioSuite and the standalone app have no timeline, so there LEARN learns a sound instead.

1. Click **LEARN**. The prompt reads PLAY THE SOUND ONCE (in AudioSuite, PREVIEW THE SELECTION ONCE).
2. Play the sound once from its start and let it play through. In AudioSuite, press Preview.
3. LEARN lights up when the sound plays again, and the sub follows what it learned. In AudioSuite, press Render.

Listening ends when the sound goes quiet for 2 seconds, when playback stops, when the sound comes round again, or at 60 seconds. A sound shorter than a second isn't learned.

Subbertone then recognises the sound wherever it hears it, from any point in it and at any level. Transfers from a sound library and AudioSuite renders follow it from its first moments.

In a sound library's rack, a learned sound is saved with the rack's session and the host's presets. In AudioSuite it stays available while Pro Tools is open, and a plug-in preset saved from the AudioSuite window keeps it.

Learning the same sound again replaces it. One instance holds up to 64 sounds and 10 minutes in all.

### What LEARN shows

| LEARN | Prompt beside it | Meaning |
|---|---|---|
| Red outline, breathing | PLEASE PRESS LEARN | Nothing learned yet. |
| Teal outline, breathing | PLAY THE LOOP ONCE, or PLAY THE SOUND ONCE | Waiting for playback. |
| Pulsing, with a bar | LISTENING, then WORKING IT OUT | Listening, then working out the pitch. |
| Lit | | The sub follows what was learned here. |
| Half lit | | Something is learned, but not where the playhead is (or USE LEARNED is off). |
| Amber edge | | The pitch was ambiguous: double-click to check which line the sub follows. |
| Red dot | | Part of what was learned no longer matches the audio, so that part is tracked live. |

A prompt in red says what went wrong and what to do, such as LOOP TOO SHORT (1 S MIN) or INTERRUPTED: PLAY IT AGAIN. Hover over LEARN or its prompt for the details.

### Clicks

- **Click** to learn the loop that plays now. While LEARN waits, listens or works, a click cancels.
- **Alt-click** forgets everything learned. For 10 seconds the prompt offers FORGOTTEN: CLICK TO UNDO.
- **Double-click** opens or closes the Learn view.
- **From the keyboard**, with LEARN focused: Return clicks it, Alt-Return forgets everything, and Shift-Return opens or closes the Learn view.

### The Learn view

The Learn view shows what LEARN learned, and lets you choose which line the sub follows. It takes the scope's place while it is open; close it with ×, Esc or another double-click on LEARN.

It draws the line the sub follows (teal) and the sub an octave below (amber), the other lines found (faint, each with a tag), the live tracker's dots, and in red any stretch that no longer matches. The mouse wheel zooms the pitch axis and a double-click fits it again.

<img src="docs/learn-view.png" alt="The Learn view on an engine run-up: the line the sub follows (teal) and the sub (amber) rise through the pass, the other lines found are faint with their tags at the right, and the live tracker's dots fall off the line after the first second and a half" width="1568">

- **Lines:** click another line, or its tag, and the sub follows that one instead, for example the line an octave up (x2). LEARN's own choice is tagged AUTO.
- **METHOD:** Engine suits sounds whose partials all move together, such as engines, drones and growls. Tonal suits notes, such as bass lines and melodies. Auto tries both and keeps the line that fits.
- **GAP FILL:** the longest stretch without a clear pitch that the learned line bridges, 0 to 1000 ms. Silences are never bridged, so notes keep their ends.
- **USE LEARNED:** off, the pitch is tracked live everywhere, and what was learned is kept.
- **CLEAR** forgets everything learned, with UNDO for 10 seconds. The menu at the left lists every learned passage and can forget the one on show.

### Good to know

- LEARN follows a sound whose pitch is in the recording throughout: an engine or exhaust recorded close, a voice, a creature, a bass. A recording that is mostly noise, such as a pass-by from the roadside, usually gives a broken line or none.
- Loop the passage on the timeline. A clip launcher, such as Live's Session View, repeats a clip while the timeline runs on, so LEARN never hears the loop come round.
- What is learned is saved with the session, so playback after reopening, and offline bounces, follow it too.
- Your host's own presets hold what LEARN learned, and loading one replaces it. To try settings without touching what is learned, use Subbertone's own presets.
- If the audio changes after learning (an edit, another take), the parts that no longer match are tracked live, and LEARN shows a red dot. Learn the passage again to update it.
- At another playback speed, such as half speed, the pitch is tracked live.
- On a stereo track, insert Subbertone in stereo, so it tracks both sides together.

## The sections

Each section below says what it does to the sound and which factory presets lean on it, so you can load one and hear it.

### Harmonics

The HARMONICS strip builds the sound bar by bar: the sub, its harmonics up to the sixteenth, and two deeper subs. The harmonics are what carry the weight on speakers too small to play the sub.

Click a bar to toggle it, drag to set it, drag across to draw, double-click to reset.

<img src="docs/harmonics.png" alt="The HARMONICS strip with PHASE ALIGN on: S3 and S2 are the deeper subs, H1 is the sub and H2 to H6 are set" width="701">

| Control | Range | Default | Description |
|---|---|---|---|
| **S3** | 0 to 100% | 0% (off) | A clean sub three octaves below the input. It sounds for inputs above about 190 Hz, such as engines. |
| **S2** | 0 to 100% | 0% (off) | A clean sub two octaves below the input. It sounds for inputs above about 95 Hz. |
| **H1** | 0 to 100% | 100% | Level of the sub itself. At 0 only the harmonics are left, and S2 and S3 if they are up. |
| **H2–H16** | 0 to 100% | H2–H6: 60, 40, 30, 24, 20%; H7–H16: 0% | Level of each harmonic of the sub. Silent while OVERTONES Amount is at 0%. |
| **PHASE ALIGN** | on / off | off | Lines the generated harmonics up with the bass's own, so they add up instead of cancelling. Works best on bass lines and hits; it helps much less on engines. |

Even harmonics land on the input's own harmonic series, so the sub stays consonant with the bass. Odd harmonics give more edge, and on engines the uneven "burble" of a cross-plane V8 or a boxer.

Small Speaker uses the default five bars with Amount 70%. Phantom Sub turns the sub off (H1 0%) and leaves strong odd bars. Bass Octaver, Kick Sub Tail, 808 Octave Drop, Vocal Giant and Voice Weld use odd bars only.

Most of the Engines presets lean on the even bars (H2, H4, H6, H8), with the odd ones low or off. No factory preset uses S2, S3 or PHASE ALIGN.

#### The deeper subs

S2 and S3 are two more clean subs, two and three octaves below the input. They glide and jump with the sub and stay locked to it. Like the sub, they fade as Drive rises.

Nothing is made below 20 Hz, so on bass guitar they mostly stay silent. On engines they add weight under the engine's own tone.

With the sub and both deeper subs at 100%, peaks can be about 9 dB higher than the sub alone, so watch the limiter.

### Detect

DETECT decides what the sub follows: how loud a note must be, how high it may go, and how fast the sub moves with it.

| Control | Range | Default | Description |
|---|---|---|---|
| **Threshold** | -60 to -20 dB | -50 dB | Level below which the sub stops. Lower lets tails ring on; higher separates notes and keeps the sub off hum and noise. Set it about 10–25 dB under the IN level your notes reach. |
| **Max Pitch** | 100 to 800 Hz | 250 Hz | Highest input pitch the sub follows. 250 Hz suits most bass and 808s. It doesn't limit a line LEARN learned. |
| **Glide** | 5 to 500 ms | 12 ms | How quickly the sub follows pitch changes. 5–15 ms keeps bass lines tight; 25–60 ms smooths the warble on engines; above about 150 ms suits only steady drones and hum. |

The Engines presets set Glide between 25 and 60 ms, and Engine Rumble and Rumble Weld 120 ms. Drone Undertone uses 250 ms and Mains Hum 50-60 400 ms; Bass Octaver and Kick Sub Tail keep it tight at 8 ms.

Max Pitch follows the engine: V12 Tearing Silk at 800 Hz, V10 Shriek 700 Hz, down to V-Twin High Revs at 120 Hz and Single High Revs at 100 Hz.

### Drive

DRIVE turns the clean sub into harmonics with one of six saturation types, from a warm octave-down bass to a growl.

| Control | Range | Default | Description |
|---|---|---|---|
| **Type** | 6 types | Tape | Saturation character (see below). |
| **Drive** | 0 to 100% | 30% | Blends the clean sub into its saturated harmonics and drives them harder. At 100% only the harmonics are left. |

| Type | Character |
|---|---|
| Tape | Smooth, odd harmonics |
| Valve | Warm, strong 2nd harmonic |
| Console | Harder knee, brighter |
| Transformer | Soft, mostly odd with a touch of 2nd |
| Rectifier | Even harmonics only: the cleanest "octave" sound |
| Wavefolder | Harmonics sweep upward as drive rises |

Clean Sub sets Drive to 0%. Four of the Character presets show one type each: Transformer Body at 40%, Console Grit at 80%, Talking Growl (Tape) at 75% and Fold Sweep (Wavefolder) at 70%. Warm Octave is Valve at 50% and Even Octave Rectifier at 60%.

Most Engines presets use Rectifier at a light 8%.

### Filter

FILTER shapes the Drive harmonics: darker, thinner and vocal, or hollow. With Env it sweeps on every note, for a growling, talking bass.

| Control | Range | Default | Description |
|---|---|---|---|
| **Mode** | Lowpass / Bandpass / Notch | Lowpass | Lowpass darkens the harmonics, bandpass keeps a band of them (thinner, vocal), notch cuts a band out (hollow). |
| **Cutoff** | 20 Hz to 20 kHz | 1 kHz | Where the filter works. For bass and 808s the harmonics sit roughly between 50 Hz and 1 kHz, so that is where it is heard. |
| **Reso** | 0 to 100% | 0% | Lifts the harmonics around the cutoff. |
| **Env** | -4 to +4 oct | 0 oct | Moves the cutoff with the input level. Decaying notes get a sweep, held notes a fixed shift; negative moves it down. |
| **Release** | 5 ms to 2 s | 150 ms | How slowly the cutoff falls back as a note fades. |

At Drive 0% there are no harmonics to filter.

Talking Growl is the filter's own preset: Bandpass at 400 Hz, Reso 60% and Env +2.5 oct. Fold Sweep sweeps the Wavefolder with Reso 40%, Env +3 oct and a 300 ms Release. Hollow Notch uses Notch with Reso 50% and Env -1.5 oct, so the cutoff falls as notes play.

### Overtones

OVERTONES sets how loud the harmonic bars are. Raise it when the bass has to be heard on phones and laptops.

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 0% | Level of the harmonic bars H2–H16; at 0% they are off. |
| **Pattern** | menu | | Sets the bars to a ready-made pattern: even only, odd only, full series, small speaker, upper partials, sparkle. Sub off leaves only the harmonics; Sub on brings the sub back. |

<img src="docs/patterns.png" alt="The PATTERN menu: ready-made harmonic patterns, plus Sub off and Sub on" width="364">

The Translation presets lean on it: Small Speaker at 70%, Laptop Lift at 100%, and Phantom Sub at 65% with the sub itself off. Most Engines presets sit between 60 and 70%.

### Output

OUTPUT sets the mix of generated sound and dry signal, and trims the sub for systems that cannot play the lowest notes.

| Control | Range | Default | Description |
|---|---|---|---|
| **LO CUT** | on / off | off | Switches the low cut on the generated sub, S2 and S3 included. It doesn't touch the dry signal. |
| **Lo Cut** | 10 to 80 Hz | 30 Hz | Frequency of the low cut. 30–40 Hz suits most systems. |
| **Hi Cut** | 20 Hz to 20 kHz | 20 kHz | Low-pass on everything the plug-in generates, not on the dry input. Around 100–300 Hz only the sub is left. |
| **Mix** | 0 to 100% | 50% | Crossfade between the input and the generated sound. 100% is the generated sound alone. |
| **Output** | -24 to +24 dB | 0 dB | Output level before the master stage, so it also drives the limiter. |

Sub Only plays the generated sound alone (Mix 100%) with Hi Cut at 300 Hz. Clean Sub keeps Mix at 35%. 808 Octave Drop switches LO CUT on at 25 Hz, and V8 Muscle Burble and Boxer Rumble at 30 Hz.

### Master

MASTER finishes the output: Density makes it louder and denser, and the limiter keeps its peaks under a ceiling.

| Control | Range | Default | Description |
|---|---|---|---|
| **Density** | 0 to 100% | 0% | Lifts the quieter parts so the sound gets louder and denser. At 0 it leaves the sound untouched. |
| **Shape** | -100 to +100 | 0 | Fine-tunes Density: negative lifts less, positive lifts more. Only audible with Density set high on loud material. |
| **LIMIT** | on / off | off | Brickwall limiter on the final output. Its gain reduction is shown in the MASTER header. |
| **Ceiling** | -12 to 0 dB | -1.0 dB | Highest peak the limiter lets out. Raise Output to push the sound into the limiter. |
| **Release** | 1 ms to 1 s | 150 ms | How quickly the limiter lets go after a peak. Short times are louder but distort bass; 100–300 ms suits most bass. |

<img src="docs/output-master.jpg" alt="The OUTPUT and MASTER sections, with LO CUT on and the limiter taking off 4.3 dB" width="626">

Phantom Sub is the only factory preset with LIMIT on. None uses Density.

### WELD

WELD is a saturator made for engines and voices. It hears the source and the generated sub together and thickens the harmonics of both, so the sub sits inside the sound rather than under it. It is off by default.

It saturates the low and high parts of the sound separately, either side of SPLIT, so the rumble does not roughen the harmonics above it. A quiet passage and a loud one come out about equally dense: an engine at idle and the same engine near the redline are thickened evenly. The loudness stays about the same as you raise AMOUNT.

<img src="docs/weld.png" alt="The WELD strip with TUNE open: ON, AMOUNT, SPLIT, FLARE and WARM, the SHAPING meters for the low and high band, TUNE, and LOW DRIVE, HIGH DRIVE, LOW TRIM, HIGH TRIM, SQUEEZE, HEAT, SUB GLUE and CROSSOVER" width="1568">

| Control | Range | Default | Description |
|---|---|---|---|
| **ON** | on / off | off | Switches WELD on or off. |
| **AMOUNT** | 0 to 100% | 35% | How much of the saturated sound is blended in. |
| **SPLIT** | 40 Hz to 8 kHz | 400 Hz | Where the low band ends and the high band starts. Lower it to saturate more of the body together with the top. |
| **FLARE / WARM** | two-way | FLARE | FLARE lets loud peaks through, with a slightly brighter top: the heavier sound. WARM rounds the peaks off, with a slightly darker top: the smoother one. |
| **TUNE** | open / closed | closed | Shows or hides the controls below. |
| **LOW DRIVE / HIGH DRIVE** | 0 to 48 dB | 48 dB | How hard each band is driven. Less drive gives fewer, softer harmonics. |
| **LOW TRIM / HIGH TRIM** | -12 to +12 dB | 0 dB | Each band's level as it leaves WELD. |
| **CROSSOVER** | GENTLE / MEDIUM / STEEP | MEDIUM | How much the two bands overlap at SPLIT. GENTLE overlaps them the most; STEEP keeps each band to itself. |
| **SQUEEZE** | 0 to 100% | 100% | Holds a run-up back a little as it gets louder. At 0% the saturated sound follows the input's level exactly. |
| **HEAT** | 0 to 100% | 100% | Flattens a loud low band, which adds rasp. Quieter material doesn't reach it. 0% is off. |
| **SUB GLUE** | 0 to 100% | 100% | How much of the generated sub goes through the saturation with the source. At 0% the sub passes WELD clean. |

**SHAPING** shows how much WELD is adding to each band (LO below SPLIT, HI above it).

Four factory presets switch WELD on. Run-Up Weld is Flat-6 Howl with WELD at 50% and SPLIT at 600 Hz. Rumble Weld is Engine Rumble's sound with WELD at 36%. Warm Idle Weld uses WARM at 40% with SPLIT at 300 Hz, and Voice Weld WARM at 30% with SPLIT at 900 Hz.

## Presets

Use the arrows either side of the preset name to step through presets, or click the name for the full list, grouped by category. SAVE stores the current settings as a user preset, and Subbertone always asks before replacing one. The list also has Save As, Delete and Show Presets Folder.

<img src="docs/presets.png" alt="The preset menu with the Engines category open" width="421">

There are 36 factory presets:

| Group | Presets |
|---|---|
| | Init (every control at its default) |
| **Music** | Clean Sub, Sub Only, Warm Octave, Even Octave, Bass Octaver, Kick Sub Tail, 808 Octave Drop, Vocal Giant, Drone Undertone, Voice Weld |
| **Character** | Transformer Body, Console Grit, Talking Growl, Fold Sweep, Hollow Notch, Upper Partials |
| **Translation** | Small Speaker, Laptop Lift, Phantom Sub |
| **Engines** | Engine Rumble, Inline-4 Rasp, Inline-6 Purr, Flat-6 Howl, V8 Muscle Burble, Flat-Plane V8 Wail, V10 Shriek, V12 Tearing Silk, V-Twin High Revs, Single High Revs, Boxer Rumble, 2-Stroke Brap, Rumble Weld, Run-Up Weld, Warm Idle Weld |
| **Utility** | Mains Hum 50-60 |

User presets are kept in:

- macOS: `~/Library/Audio/Presets/SammyJs/Subbertone`
- Windows: `%APPDATA%\SammyJs\Subbertone\Presets`

Each preset is a small `.subbertonepreset` file, easy to back up and share. Presets hold the controls only; what LEARN learned stays with the session.

## Visualiser

The visualiser draws the input, the harmonics and the sub output. It shows what Subbertone hears and makes; it does nothing to the sound.

The top right shows the input's pitch and the sub's, with LEARNED or LIVE before them: whether the pitch comes from what LEARN learned or from the live tracker. The bottom right shows the input level. Click a row to show or hide that trace. When there's no signal, it draws the Sweet Justice logo:

<img src="docs/idle-logo.jpg" alt="The visualiser with no signal, drawing the Sweet Justice logo in lines over the 3D grid" width="771">

**LINES.** Once something is learned, a LINES switch appears at the top left. Switch it on, and while a learned passage or sound plays, the visualiser shows what LEARN learned there, as the Learn view draws it. It only changes what the visualiser shows, never the sound.

<img src="docs/lines.png" alt="The visualiser with LINES on, over an engine run-up: the teal line the sub follows and the amber sub rise across the passage, the fainter lines at x2 and x1/2 are tagged at the right, the live tracker's dots fall away from the line after the first few seconds, and the playhead stands at 0:08.7" width="1568">

## About and updates

Click **?** at the top right to open the About window, with the credits, the version and the license.

- **CHECK FOR UPDATES** looks online for the latest Subbertone release and tells you if a newer one is out. Subbertone only checks when you click it.
- **Reference manual** opens the in-depth manual, a PDF that the installer puts on your computer. If the file isn't there, it opens the copy on the website.

<img src="docs/about.png" alt="The About window: created by Samuel Justice, with the Reference manual link and the CHECK FOR UPDATES button" width="474">

## Known limitations

Subbertone is built around engines first.

**What LEARN handles well**
- Close recordings of an engine or exhaust: run-ups, runs through the gears and steady revs. It does best on V10s, then V12s, flat-plane V8s and flat-sixes.
- Voices and bass, where it follows the notes.

**What it does not handle well yet**
- **Pass-bys, distant and in-car recordings.** The engine is often quieter than road and wind noise. These stay on live tracking, and the result is hit and miss.
- **Motorcycles with fast gear changes, and animal calls.** Only about half of motorcycle recordings give a clean line, and fewer animal calls.
- **V-twins, inline-4s and inline-5s** are in between.
- **The line can sit an octave higher than you want**, on some four-cylinder and two-stroke recordings. Double-click LEARN and pick a lower line in the view.
- **A wrong line doesn't always flag itself.** After learning something new, open the view and look at the line against the dots of the live tracker.
- **Live tracking on engines is unsteady.** Glide and Max Pitch help; LEARN is the fix.

**In AudioSuite**
- Process stereo clips in stereo (multichannel) mode. LEARN listens to Preview, never to Render.
- A learned sound stays available to new AudioSuite windows until Pro Tools quits. Forget it (Alt-click LEARN) to stop new windows from taking it over.

If something behaves oddly in your host, please [open an issue](https://github.com/samueljustice/plugins/issues).

## In the host

Latency is about 2.5 ms at 48 kHz. It is the same for every setting and the host compensates for it. Host bypass stays in time and switches without clicks.

It runs on mono or stereo tracks, with full DAW automation. In Pro Tools, Subbertone is offered in mono and stereo, not multi-mono or surround.

Every parameter, what LEARN learned, the preset name and the window size are saved with your session. The factory presets also appear in the host's own preset list.

The full reference manual, with every control in depth, is a PDF: [Subbertone reference manual](docs/Subbertone-Reference-Manual.pdf).

## System requirements

- macOS 11 or later (Apple Silicon and Intel): VST3, AU and AAX (Pro Tools)
- Windows 10 or later (64-bit): VST3 and AAX (Pro Tools)

## Building

### Prerequisites
- CMake 3.21 or higher
- Xcode Command Line Tools (macOS) or Visual Studio 2022 (Windows)
- JUCE, expected at `../SDK/JUCE` relative to this folder

### Build instructions

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugin is built to:
- VST3: `build/Subbertone_artefacts/Release/VST3/`
- AU: `build/Subbertone_artefacts/Release/AU/`

To also build a standalone app (handy for UI work), configure with:

```bash
cmake -B build-standalone -DCMAKE_BUILD_TYPE=Release -DSUBBERTONE_FORMATS=Standalone
```

### Installation

- Copy the `.vst3` bundle to `~/Library/Audio/Plug-Ins/VST3/`
- Copy the `.component` bundle to `~/Library/Audio/Plug-Ins/Components/`

## Credits

Created by Samuel Justice, Creative Sound Supervisor at [Sweet Justice](https://www.sweetjusticesound.com).

- UI font: [Azeret Mono](https://github.com/displaay/Azeret), SIL Open Font License 1.1.
- The filter, Density and the limiter are original designs.

## License

MIT License. See [LICENSE](LICENSE) for details.
