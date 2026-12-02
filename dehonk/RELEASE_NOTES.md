## De-Honk 0.0.4 (test build)

De-Honk is a plug-in by Samuel Justice for the master bus of a trailer mix, before the limiter. When many of the sounds and much of the music have each been through a bass enhancer or a saturator, their added harmonics pile up in the low mids as a nasal, boxy build-up. De-Honk listens for that build-up as the mix plays and takes it down with narrow cuts, leaving the bass and the body alone. It works in mono, stereo and surround up to 7.1.4.

This is the fourth build for testing. Controls, presets and the sound may change before the first full release, and sessions saved with it may not open the same way in a later version. What each control does is in the [De-Honk README](https://github.com/samueljustice/plugins/blob/main/dehonk/README.md).
<<<<<<< HEAD
=======

### New in 0.0.4

- Pro Tools now lists De-Honk under **EQ** in its plug-in menus. It used to appear under Other. Nothing else changes from 0.0.3.
>>>>>>> origin/main

### New in 0.0.4

This build answers what a mixer testing the last one asked for: controls for each range, a graph of the actual cuts, finer control in the upper mids, and reach down to 20 Hz.

- **A second view, the graph.** A switch at the top right of the picture chooses pond or graph. The graph shows the spectrum from 20 Hz to 20 kHz with the cut that is being applied, what it takes out, the deepest each cut has been lately, the ranges as shaded stretches, and every handle: the range edges, the Threshold and Max Cut. The choice is saved with the session and is the view a new De-Honk opens in. It cannot be automated.
- **Two new ranges, Yap and Sting.** Yap covers about 1.5 to 3 kHz and Sting about 3 to 6 kHz. Both are off by default. They make narrow moving cuts on a peak that keeps coming back. At their default settings they act rarely. Give one a faster attack of its own (a few milliseconds) and it works harder, and takes more of the music with it.
- **Woof down to 20 Hz.** Woof's lower edge can be dragged down to 20 Hz; its default is unchanged. Under 58 Hz the cuts are wider and slower, and none goes deeper than 3 dB. The Max Cut line shows the limit.
- **Each range's own controls.** The drawer under the range tabs has two padlocks. Timing covers the range's attack and release; amount covers its depth, focus and max cut. Locked, the range follows the main knobs.
- **Delta of one range.** In the graph view, with Delta on, click a range (or Snap's small tab) to hear only what that range removes. Click it again, or the empty graph, for the whole delta.

Sessions and presets from 0.0.3 come back as they were, with nothing new switched on.

The full list is in the [change log](https://github.com/samueljustice/plugins/blob/main/dehonk/CHANGELOG.md).

### Known in this build

- With Delta on, choosing a range that is switched off plays silence.
- Automation written for Woof's lower edge in 0.0.3 lands on different frequencies, because that edge now covers 20 to 80 Hz. Its saved setting is not affected.
- This build has not yet been tried in Pro Tools or on Windows.
- The Windows installer may still be unsigned, so Windows may warn before running it: choose More info, then Run anyway.
- In a host's automation lane and on a control surface Attack runs the other way round from the knob in the window: higher is a shorter attack. The time shown is right either way.
- The key input has not been tried in Pro Tools or Logic. If the sidechain does not appear or the Dialogue Key lamp does not light, say which host. In Pro Tools, choose the key input with the transport stopped: the output may drop out for a moment as it connects.
- A test build does not look for newer versions by itself. Open the About page and press Check for updates.

The AAX for Pro Tools is signed by hand after this release is made. Once it is, the two installers below are replaced with ones that include it. If the installer offers no AAX, download it again later.

### Downloads

| File | Contents |
|---|---|
| `DeHonk-0.0.4-macOS-Installer.pkg` | macOS installer: VST3, AU, the app, and the AAX once signed |
| `DeHonk-0.0.4-Windows-Installer.exe` | Windows installer: VST3, the app, and the AAX once signed |
| `DeHonk-0.0.4-macOS-VST3.zip`, `DeHonk-0.0.4-macOS-AU.zip`, `DeHonk-0.0.4-macOS-App.zip`, `DeHonk-0.0.4-Windows-VST3.zip`, `DeHonk-0.0.4-Windows-App.zip` | The plug-ins and the app on their own |
| `DeHonk-0.0.4-macOS-AAX.zip`, `DeHonk-0.0.4-Windows-AAX.zip` | The signed AAX on its own, once signed |

The macOS downloads are signed and notarised. Universal (Apple silicon and Intel), macOS 11 or later. Windows: 64-bit Windows 10 or later; the installer may not be code-signed, so Windows may warn before running it.
