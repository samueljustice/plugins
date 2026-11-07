# subbertone-v1.2.0

![Subbertone 1.2.0](https://raw.githubusercontent.com/samueljustice/plugins/main/releases/images/subbertone-v1.2.0-screenshot.jpg)

## Subbertone 1.2.0

### New
- **Presets**: 32 factory presets in Music, Character, Translation, Engines and Utility groups (from inline-4 to V12, V-twin and 2-stroke engines), plus your own presets saved as plain `.subbertonepreset` files.
- **Full recall**: every parameter, the preset name and the window size are saved with the session. Factory presets are exposed as host programs, so VST racks and tools such as Soundminer recall Subbertone exactly.
- **Harmonic editor**: 16 bars (H1 is the sub, H2–H16 its harmonics) with live activity meters. Click to toggle, drag to set, drag across to draw. A PATTERN menu has ready-made sets, including "Sub off" for the small-speaker trick.
- **Overtones**: an Amount control for the harmonic bars, so the sub stays audible on laptops and phones.
- **MASTER section**: Inflate (with a Curve control) and a look-ahead brickwall limiter with a gain-reduction meter.
- **Lo Cut**: a 48 dB/oct low cut on the generated sub (10–80 Hz), switchable.
- **Glide** control for the sub's pitch changes.
- **Resizable interface**: scale the window from 55% to 140%. It is remembered per instance.
- The visualiser draws the Sweet Justice logo when there's no signal, and the header links to sweetjusticesound.com.

### Improved
- Much steadier pitch tracking on difficult sources such as engines: octave jumps are confirmed before the sub follows them, and short dropouts are held. Clean note changes in bass lines are still followed quickly, and a note after a rest starts on its own pitch.
- Host bypass is now latency-compensated and click-free, and the sub carries on in the background, so un-bypassing never replays old audio.
- A DC offset in the input no longer triggers a phantom sub.
- Switching the Lo Cut glides smoothly instead of dipping the sub.
- Every menu, dialog and tooltip now matches the plugin's look.
- The interface is laid out in processing order: DETECT → DRIVE → FILTER → OVERTONES → OUTPUT → MASTER.

### Notes
- Subbertone now reports about 2 ms of latency (the limiter look-ahead and the Inflate oversampling). Hosts compensate for it automatically.
- Sessions saved with 1.1.0 load in 1.2.0 with the same settings, and Glide starts at 12 ms, the value 1.1.0 used. The new controls start at their defaults. The new pitch tracker can make the sub follow some material a little differently.
- Requires macOS 11 or later (Apple Silicon and Intel). The Windows VST3 no longer needs the Visual C++ runtime to be installed.

### Download
- **macOS**: `SammyJs_Subbertone_Installer.pkg` installs the VST3 and AU (signed and notarised). The zips hold the same plug-ins for manual installs.
- **Windows**: `SammyJs_Subbertone_Installer.exe` installs the VST3, or use `Subbertone-Windows-VST3.zip`.
