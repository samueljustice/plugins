<div align="center">

# Sammy J's Plugins

**Some of the toys and utilities I've made for us at [Sweet Justice Sound](https://www.sweetjusticesound.com), given for free.**

I taught myself C++ during the mid-2010s whilst working on titles, but my knowledge only goes so far. These plug-ins are experiments: ideas that have been sitting in my head for a while, built with what I know and with help.

![VST3](https://img.shields.io/badge/VST3-222?style=flat-square)
![AU](https://img.shields.io/badge/AU-222?style=flat-square)
![Standalone](https://img.shields.io/badge/Standalone-222?style=flat-square)
![AAX](https://img.shields.io/badge/AAX-222?style=flat-square)
[![Built with JUCE](https://img.shields.io/badge/built%20with-JUCE-8DC63F?style=flat-square)](https://juce.com)
![Downloads](https://img.shields.io/github/downloads/samueljustice/plugins/total?style=flat-square&color=d00a35)

<!-- get-them-all:start (written by .github/workflows/build-release_bundle.yml; edits here are replaced) -->
### Get them all

[![Get them all for macOS](https://img.shields.io/badge/Get_them_all-macOS-000000?style=for-the-badge&logo=apple&logoColor=white)](https://github.com/samueljustice/plugins/releases/download/bundle-v2026.12.22.405/SammyJ-Plugins-2026-12-22-1643-macOS.dmg)
[![Get them all for Windows](https://img.shields.io/badge/Get_them_all-Windows-0078D6?style=for-the-badge&logo=windows&logoColor=white)](https://github.com/samueljustice/plugins/releases/download/bundle-v2026.12.22.405/SammyJ-Plugins-2026-12-22-1643-Windows-Installer.exe)

<sub>One installer with the newest version of every plug-in: Swooshbuckler 2.4.0 · Sound Advice 1.1.1 · Subbertone 1.5.2 · Pitch Flattener 3.1.2 · Reversinator 2.1.1 · Roarschach 1.3.3 · Tonal Recall 0.2.3 · Justex 1.0.2.<br>
Apps, VST3, AU and AAX. It replaces older copies, and comes with an uninstaller (macOS: on the disk image; Windows: Settings &gt; Apps).<br>
Built 22 Dec 2026, 16:43 UTC. Older versions are on the <a href="https://github.com/samueljustice/plugins/releases">releases</a> page.</sub>
<!-- get-them-all:end -->

<sub>If these get some use in your work and you'd like to chip in, you can <a href="https://www.paypal.com/donate/?business=sam%40samueljustice.net&no_recurring=1&item_name=Sammy+J%27s+Plugins">toss a coin in the jar</a> on PayPal. Every bit goes towards more of them.</sub>

<br>

| [Roarschach](#roarschach) | [Swooshbuckler](#swooshbuckler) | [Tonal Recall](#tonal-recall) |
|:---:|:---:|:---:|
| [<img src="roarschach/docs/hero.gif" width="250" alt="Roarschach">](#roarschach) | [<img src="swooshbuckler/docs/screenshot.png" width="250" alt="Swooshbuckler">](#swooshbuckler) | [<img src="tonalrecall/docs/screenshot.png" width="250" alt="Tonal Recall">](#tonal-recall) |
| <sub>A modular voice processor for exploration and fun</sub> | <sub>Generates whooshes from up to ten sounds</sub> | <sub>Pitch-matches sound effects to music in Pro Tools AudioSuite</sub> |

| [Pitch Flattener](#pitch-flattener) | [Reversinator](#reversinator) | [Sound Advice](#sound-advice) | [Subbertone](#subbertone) |
|:---:|:---:|:---:|:---:|
| [<img src="pitchflattener/docs/screenshot.png" width="180" alt="Pitch Flattener">](#pitch-flattener) | [<img src="reversinator/docs/screenshot.png" width="180" alt="Reversinator">](#reversinator) | [<img src="soundadvice/docs/screenshot.png" width="180" alt="Sound Advice">](#sound-advice) | [<img src="subbertone/docs/screenshot.jpg" width="180" alt="Subbertone">](#subbertone) |
| <sub>Learns a sound and plays it back with its pitch flat</sub> | <sub>Real-time reverse effects</sub> | <sub>Advice from sound professionals</sub> | <sub>Sub and harmonics for bass</sub> |

</div>

## Justex

<p align="center">
  <img src="justex/docs/screenshot.jpg" alt="Justex" width="1040">
</p>

Ben Minto and I modelled the input limiter and converter of a Fostex FR-2 field recorder from measurements of a real unit. Its limiter is slow to grab and quick to let go. Drive it hard and the front of a sound clips flat on the converter, the limiter catches up and holds the body, then lets go and the tail rushes back. Recordists have been overloading these recorders on purpose for years to get that.

It has the unit's own controls behind a copy of its panel, and a few the unit never had: slower or quicker timing, a limiter for each channel, a second pass through the unit, de-crackle to take out the clicks hard clipping leaves, and MATCH to keep the level fair while you compare.

**VST3** (macOS, Windows) · **AU** (macOS) · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/justex/)

## Roarschach

<p align="center">
  <img src="roarschach/docs/hero.gif" alt="Roarschach" width="820">
</p>

A modular voice processor. It has fifteen modules (pitch and throat size, a small speaker in a room, a vocoder, a ring modulator, growl, tube saturation, a tracked sub and others) and you can drag them into any order. Each module has a die that randomises it within sensible ranges, and there are 51 presets to start from. The input and output stages learn one level for each take and keep it with the session, so a bounce matches what you heard.

The picture above the chain is an ink blot that forms out of cloud and moves with the voice. It does nothing to the sound.

<details>
<summary>More screenshots</summary>
<br>
<p align="center">
  <img src="roarschach/docs/view-forming.gif" alt="Roarschach ink blot gathering out of the cloud" width="400"> <img src="roarschach/docs/view-dissolving.gif" alt="Roarschach ink blot tearing back into smoke" width="400">
</p>
<p align="center">
  <img src="roarschach/docs/colour-moods.gif" alt="Roarschach cloud settled in three colours: pale blue-grey at Init, ember red and warm stone" width="604">
</p>
<p align="center">
  <img src="roarschach/docs/panel-out.png" alt="Roarschach output stage" width="300"> <img src="roarschach/docs/tooltip.png" alt="Roarschach tooltip" width="474">
</p>
</details>

**VST3** (macOS, Windows) · **AU** (macOS) · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/roarschach/)

## Swooshbuckler

<p align="center">
  <img src="swooshbuckler/docs/screenshot.png" alt="Swooshbuckler" width="820">
</p>

A whoosh maker. Drop in up to ten sounds and it moves every fader by itself, so the layers swell, fly past and fall away. Hold Swell, or a MIDI note, to push it harder. Swirl, Filter and Rate change the character, and there is more behind each of them when you double-click.

When you like what you hear, ask for a hundred variations, or a thousand, and it renders them while you carry on. It works in mono, stereo and surround up to 7.1.4, where every whoosh flies its own path through the room. It runs as an app as well as a plug-in.

<details>
<summary>More screenshots</summary>
<br>
<p align="center">
  <img src="swooshbuckler/docs/images/morph-pad.png" alt="Swooshbuckler spectral morph pad" width="400">
  <img src="swooshbuckler/docs/images/sea.png" alt="Swooshbuckler the sea" width="400">
</p>
<p align="center">
  <img src="swooshbuckler/docs/images/tracks.png" alt="Swooshbuckler tracks" width="820">
</p>
</details>

**App** (macOS, Windows) · **VST3** · **AU** · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/swooshbuckler/)

## Subbertone

<p align="center">
  <img src="subbertone/docs/screenshot.jpg" alt="Subbertone" width="820">
</p>

Made mostly for cars and other engines. It follows the pitch of an engine, a voice, a bass or a drone and adds a sub an octave below. Draw in its harmonics and it goes from plain weight, to a bass you can hear on small speakers, to a growl. WELD thickens the sound and its sub together.

For engine run-ups and anything else that is hard to follow as it plays, loop the passage and press LEARN. It is new and works best on close engine and exhaust recordings; the [known limitations](subbertone/README.md#known-limitations) say what it doesn't handle well yet.

<details>
<summary>More screenshots</summary>
<br>
<p align="center">
  <img src="subbertone/docs/harmonics.png" alt="Subbertone harmonic editor with Phase Align on" width="701">
</p>
<p align="center">
  <img src="subbertone/docs/output-master.jpg" alt="Subbertone OUTPUT and MASTER sections" width="626">
</p>
<p align="center">
  <img src="subbertone/docs/presets.png" alt="Subbertone presets menu" width="400">
  <img src="subbertone/docs/patterns.png" alt="Subbertone patterns menu" width="400">
</p>
</details>

**VST3** (macOS, Windows) · **AU** (macOS) · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/subbertone/)

## Tonal Recall

<p align="center">
  <img src="tonalrecall/docs/screenshot.png" alt="Tonal Recall" width="820">
</p>

Pitch-matches a sound effect to the music under it. It's for trailer work, where stings, hits and tails should land on one of the music's notes. You play it the music, then the effect, and it works out a shift, shows it as a curve you can edit, and stamps it onto the clip when you render. The clip keeps its length and its hits stay where they were.

It is an offline tool for Pro Tools AudioSuite, not a live effect. The VST3 and AU versions work the same way in other hosts.

<details>
<summary>More screenshots</summary>
<br>
<p align="center">
  <img src="tonalrecall/docs/music.png" alt="Tonal Recall music panel" width="400"> <img src="tonalrecall/docs/tail.png" alt="Tonal Recall effect scan with a predicted tail" width="400">
</p>
<p align="center">
  <img src="tonalrecall/docs/strip-shift.png" alt="Tonal Recall shift, Bend, Stamp and Trim" width="820">
</p>
<p align="center">
  <img src="tonalrecall/docs/playing.png" alt="Tonal Recall playing the stamped effect, with the playhead on the effect's scan" width="820">
</p>
</details>

**AAX AudioSuite** (macOS, Windows) · **VST3** and **AU** for offline use in other hosts<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/tonalrecall/)

## Pitch Flattener

<p align="center">
  <img src="pitchflattener/docs/screenshot.png" alt="Pitch Flattener" width="820">
</p>

Takes the pitch movement out of a sound: the sweep of a pass-by, a siren's wail, an engine's climb, vibrato. Press Learn and play the sound once, then play it again and hear it hold still, at the top of its pitch, the bottom, the middle, where it starts, or on a note you type.

It can keep the sound's own timing or let the length change with the speed. Where it reads the pitch wrong you can pull the line into place by hand. It works on the recording it learned; anything else passes through untouched.

<details>
<summary>More screenshots</summary>
<br>
<p align="center">
  <img src="pitchflattener/docs/editor.png" alt="Pitch Flattener SCOPE with a corrected line" width="820">
</p>
<p align="center">
  <img src="pitchflattener/docs/flight.png" alt="Pitch Flattener FLIGHT view" width="820">
</p>
<p align="center">
  <img src="pitchflattener/docs/controls.png" alt="Pitch Flattener TARGET, NOTE, AMOUNT, SOURCE, LENGTH and CHARACTER" width="820">
</p>
</details>

**VST3** (macOS, Windows) · **AU** (macOS) · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/pitchflattener/)

## Reversinator

<p align="center">
  <img src="reversinator/docs/screenshot.png" alt="Reversinator" width="820">
</p>

A real-time reverser. It recreates the three effects of Backwards Machine (Reverse Playback, Forward Backwards and Reverse Repeat), rebuilt from a study of the original's signal flow and checked against the original's own renders, which it matches at better than 0.999 correlation. What's different is a resizable window, a display that shows the read heads sweeping back along a road into the past, and no clicks when you change a setting.

**VST3** (macOS, Windows) · **AU** (macOS) · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/reversinator/)

## Sound Advice

<p align="center">
  <img src="soundadvice/docs/hero.gif" alt="Sound Advice: the cover opens and an entry is written in" width="640">
</p>

Not an effect: a page of advice. Pick what you're working on (mixing, creatures, dialogue, silence, running a team) and roll the die, and it shows you something a working sound person said or did about it, with the production it came from and a link to the source. There are 910 entries from 147 people: mixers, sound designers, editors, game audio directors, and a Disney Imagineer on leading creative work, plus a category of working tips from Sweet Justice Sound. It behaves like a book: it opens on a closed cover, each entry is written in, and rolling the die shuts the book and opens it at a new page.

Audio passes straight through it, so it can sit on a mix bus, or run as an app on another screen.

**App** (macOS, Windows) · **VST3** · **AU** · **AAX**<br>
[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/soundadvice/)

## Toys

Small things made for fun, not to be taken seriously. They aren't in the installer; each has its own download.

- **[DOOM EQ](toys/doomeq)**: a six-band EQ whose display runs DOOM, which you can play and EQ.

## For developers

<details>
<summary><b>Building from source</b></summary>
<br>

Every project builds with CMake and expects its dependencies in `SDK/` at the root of this repository (not committed):

| Dependency | Used by |
|---|---|
| [JUCE](https://github.com/juce-framework/JUCE) 8.0.8, at `SDK/JUCE` | Swooshbuckler, Sound Advice, Subbertone, Pitch Flattener, Reversinator, Roarschach, Tonal Recall, Justex, Stretch Armstrong |
| [RubberBand](https://breakfastquay.com/rubberband/) 4.0.0, at `SDK/rubberband-4.0.0` | Pitch Flattener, Tonal Recall, Stretch Armstrong |

Then, from a project's folder:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

See each project's README for its own options.

**AAX:** add `-DSAMMYJ_AAX=ON` to build the AAX format too (macOS and Windows), and `-DAAX_SDK_PATH=<folder>` to use Avid's AAX SDK instead of the one bundled with JUCE (see [`cmake/AAX.cmake`](cmake/AAX.cmake)). The SDK isn't in this repository: it's Avid's. The release workflows fetch it from a private repository and upload each plug-in's AAX as a build artifact. That build is unsigned: Pro Tools needs it signed with PACE's wraptool, which needs the iLok, so signing is done by hand on the machine the iLok is plugged into. After each release, the **AAX signing** workflow waits at two stages: *Sign on the Mac* (plug the iLok into the Mac and run `sign-aax`; Notarise AAX then publishes `<Name>-<version>-macOS-AAX.zip`) and *Sign on the PC* (move the iLok to the PC and run `sign-aax` there; publishes `<Name>-<version>-Windows-AAX.zip`). Each stage waits 30 minutes; re-run the workflow with the tag to sign later. When both stages are done, the Sammy J's Plugins installer rebuilds with the signed AAX, so it always carries every plug-in's AAX; the per-plug-in pages all link to that installer. `sign-aax` signs every release waiting at its stage, so one iLok swap covers releases made together. `bundle/install-aax-signer.sh` installs it on the Mac, with a Sign AAX app to click (keep it in the Dock), and `bundle/install-aax-signer-windows.ps1` on the PC, with a Sign AAX shortcut to click (on the Desktop and in the Start menu; pin it to the taskbar), each with a prompt that asks when signing is waiting. On the PC, `sign-aax` runs `bundle/sign-aax-windows.ps1`, which signs with a code-signing certificate instead of a Developer ID and uploads the zip straight to the release (there's no notarisation on Windows). The *Sign on the PC* stage only runs while the repository variable `AAX_WINDOWS_SIGNING` is `true`.

</details>

<details>
<summary><b>Making a release</b></summary>
<br>

Each project has a GitHub Actions workflow in `.github/workflows/` that builds, signs and notarises it for macOS (and builds it for Windows where supported), then publishes a release. Push a tag named after the project to start one, for example:

```bash
git tag swooshbuckler-v1.0.0
git push origin swooshbuckler-v1.0.0
```

The tag prefixes are `swooshbuckler-v`, `soundadvice-v`, `subbertone-v`, `pitchflattener-v`, `reversinator-v`, `roarschach-v`, `tonalrecall-v`, `justex-v` and `stretcharmstrong-v`.

**Every update, before tagging:**

1. Bump the version (each project's CMakeLists, and where its workflow says so, its installer script).
2. Say what's new in the plug-in's own docs: its `CHANGELOG.md`, the version history in its `README.md`, or its `RELEASE_NOTES.md` (which becomes the release text, so head it with the new version). Update its README's tour and screenshots for anything that looks or works differently.
3. Update the plug-in's section on this page. This README is also the website, [sammyjplugins.com](https://sammyjplugins.com/), which the Pages workflow republishes whenever it changes.
4. Run `bundle/check-release-docs.sh <id> <version>`. The Release docs workflow runs it again on the tag and fails (GitHub emails) if a step was missed.
5. Push the tag, one tag per push (GitHub ignores pushes of more than three tags). Every update must be its own tagged release: installed copies find new versions by their plug-in's own tag (`<prefix>X.Y.Z`), not by the combined installer.
6. Sign the AAX when the AAX signing run asks (iLok in the Mac, **Sign AAX**, then the PC); the combined installer then rebuilds.

When a plug-in's release finishes, `build-release_bundle.yml` rebuilds the combined **Sammy J's Plugins** installer for macOS and Windows from every plug-in's newest release, and publishes it as the repository's Latest release (tagged `bundle-v<date>.<run>`, with the build's date and time in the file names, like `SammyJ-Plugins-2026-11-08-1253-macOS-Installer.pkg`). It then points the **Get them all** buttons at the top of this README at those files and says when they were built (it rewrites the block between the `get-them-all` markers and commits it), and deletes the installer releases it replaces. It doesn't rebuild the plug-ins; it repackages what their releases published. The plug-ins it includes are listed in [`bundle/plugins.txt`](bundle/plugins.txt). Every plug-in's own download link, here and in its README, points to this installer, so those never need editing. On macOS the download is a disk image holding the installer and **Uninstall Sammy J's Plugins**, an app that removes everything again and, if asked, the settings and presets listed in [`bundle/userdata.txt`](bundle/userdata.txt); on Windows the installer's own uninstaller does the same. Run it by hand from the Actions tab to rebuild it now.

</details>

**License:** each project and dependency has its own license; see the LICENSE file in each folder.

---

<div align="center">

### Made by Samuel Justice

Creative Sound Supervisor at **[Sweet Justice](https://www.sweetjusticesound.com)**

<sub>Found a bug or have an idea? <a href="https://github.com/samueljustice/plugins/issues">Open an issue</a>.</sub>

</div>
