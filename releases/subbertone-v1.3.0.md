# subbertone-v1.3.0

![Subbertone 1.3.0](https://raw.githubusercontent.com/samueljustice/plugins/main/releases/images/subbertone-v1.3.0-screenshot.jpg)

## Subbertone 1.3.0

### New
- **Phase Align**: a new switch in the HARMONICS header. It lines the generated harmonics up with your bass's own harmonics, so they add up instead of cancelling. Notes thin out far less, and repeats of the same hit come out at the same level. It turns the phases of the generated harmonics, not the levels you set, and adds no latency.
  - On a test bass line (8 notes played twice, through two presets), the share of moments where one of the note's own harmonics comes out more than 1 dB weaker than the dry bass alone drops from 45–62% to 6–7%, all of it in the first 300 ms of a note. On identical 808 hits, the low end now varies by 0.04–0.22 dB instead of 1.2–2.9 dB.
  - It works best on bass lines and hits such as 808s. On engine recordings it helps much less, and with some presets not at all.
  - It is off by default. With it off, Subbertone sounds exactly as 1.2.0 did.

### Improved
- The About window's copyright year is the year the plug-in was built.

### Notes
- Sessions and presets saved with 1.2.0 load with Phase Align off, so they sound exactly as before. Loading a factory preset also turns it off.
- With Phase Align on, the output can get louder, because the generated harmonics stop cancelling the bass: in our tests about 1.1–1.7 dB on a bass line and 0.5–0.8 dB on 808s. Check Output or the limiter if you switch it on late in a mix.
- Switching Phase Align while a note holds is click-free. Switched on during playback, it listens for 0.1–0.3 s before it lines anything up. Its sound engine uses about 30% more CPU while it's on.
- It does little on sounds whose harmonics come from Drive with Reso at 2% or more, and on chords (two notes at once) it can cancel more than with it off. With it on, a note after a short gap starts on its own pitch instead of gliding in from the previous note, so presets with a long Glide lose that swoop.
- The README now has a tour of the interface with close-up screenshots, covers Phase Align, and explains the LO CUT switch in more detail.

### Download
- **macOS**: `SammyJs_Subbertone_Installer.pkg` installs the VST3 and AU (signed and notarised). The zips hold the same plug-ins for manual installs.
- **Windows**: `SammyJs_Subbertone_Installer.exe` installs the VST3, or use `Subbertone-Windows-VST3.zip`.
