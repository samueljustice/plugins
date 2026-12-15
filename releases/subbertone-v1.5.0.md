# subbertone-v1.5.0

# Subbertone 1.5.0

**WELD, a two-band saturator.** A new strip along the bottom of the window: ON, AMOUNT, SPLIT and a FLARE / WARM switch. WELD thickens the source and the generated sub together. Its clip point follows the level of what it is fed, so a quiet idle and a loud redline, or a soft and a loud syllable, get the same density of harmonics. It works in two bands, split where you choose, so the low end doesn't roughen the top. FLARE is the heavier character and lets peaks through; WARM rounds them off. TUNE opens the fine controls: push and level for each band, slope, squeeze, heat, and how much of the sub goes through it. Four new presets use it. It is off by default.

**LEARN without a timeline.** LEARN now works in a sound library's rack and in Pro Tools AudioSuite. Press LEARN and play the sound once (in AudioSuite, Preview it). Subbertone learns it, and when that sound plays again, in an audition, a transfer or a Render, it recognises it and the sub follows the learned line. What it learned travels with the plug-in's settings, so a transfer or a new instance has it too. In a session with a timeline, LEARN works as before.

**LINES on the visualiser.** Once something is learned, a LINES switch appears on the scope. Switch it on to see the learned lines, the sub, the live tracker and the playhead for the passage that is playing.

**Good to know**
- The window is a little taller, to fit the WELD strip.
- Subbertone's reported delay is slightly longer (122 samples at 48 kHz, up from 95), whether WELD is on or off. Hosts compensate for it.
- With WELD off, existing sessions and presets sound exactly as they did.
- With WELD on, Subbertone uses about four times the processing, because WELD runs oversampled to stay clean.
- On loud material, a high AMOUNT comes out a little quieter, because the saturated sound is held in.

**Known limitations**
- LEARN without a timeline is new and has been tested against simulations of these hosts, not yet across real sessions. If it misbehaves, the plug-in keeps a log at `~/Library/Logs/SammyJ/Subbertone.log` (on Windows, `SammyJ\Logs` in your application data folder) that shows what happened; please send it with a note of what you did.
- Play a sound from its start when you learn it. If LEARN is pressed while a sound is already playing, it waits for the next play.
- Another take of the same engine can be followed briefly (about a tenth of a second) before it is let go.
- The rest of the list is in the README under Known limitations.
