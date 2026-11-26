# DOOM EQ 0.0.3

A six-band EQ whose display runs DOOM. A toy, and a test build.

**New in 0.0.3**
- **In Pro Tools** DOOM EQ is now listed under EQ in the plug-in menus, not Other.
- **DOOM SOUND** says when the host isn't sending audio. Most DAWs, Pro Tools among them, run plug-ins all the time, so the game always plays. Soundminer only runs them while a file plays, so there the button reads SOUND: HOST IDLE between files. The standalone app plays the game's sound all the time.
- **Everything drawn DOOM-style:** tooltips, the band right-click menu, scrollbars, the resize corner and value typing now use the HUD font and metal plates. LEVEL and OVERLAY show their values on the bar while you point at them.

**In 0.0.2**
- **Presets, About and updates:** the Sammy J preset bar and menu, 12 factory presets, About (version, credits, licences, CHECK FOR UPDATES), all drawn DOOM-style.
- **Smoother and lighter:** about a fifth of the CPU it used to take. Type changes, band on/off and bypass no longer click. High bells keep their shape near Nyquist.
- **BYPASS** compares with and without the EQ. Host bypass now silences DOOM too.
- **Easier to play:** **`** takes and leaves command; leaving pauses your game. Shift+number switches weapons, cheats work, and Cmd shortcuts reach your DAW. **F1** or **?** shows every control.
- **DOOM SOUND** hands over between instances, and music changes no longer click.
- **Mono tracks** can use DOOM EQ mono-in, stereo-out.

**Install:** run the installer for your system. They start with the VST3, AU (macOS) and app; once the AAX has been PACE-signed, the installers are rebuilt with it in, under the same names. The plug-ins are also attached as zips.

DOOM EQ includes [doomgeneric](https://github.com/ozkl/doomgeneric) (GPL-2.0), so it is GPL-2.0. The game data is [Freedoom](https://freedoom.github.io) (BSD).
