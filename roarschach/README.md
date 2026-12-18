# Roarschach

A modular voice processor by **Samuel Justice**, built for exploration and fun. One insert holds fifteen modules that run in any order, between an input stage and an output that keeps the level steady and can push it loud. Use a few lightly for a bigger, wider voice, or stack them into creatures, machines and anything in between.

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

<img src="docs/hero.gif" alt="The Roarschach window with the Kaiju preset, in motion: a pale sheet with a warm ember blush, black ink lettering and knobs, and a boxed view at the top where lit ember-red cloud drifts above the two rows of module tiles; a voice starts and dark ink gathers out of the cloud by flow into a mirrored blot with a tall middle and smoky arms reaching up and out, while the meters and the vocoder's band display move; a hit as the roar starts sends a lit swell out through the cloud, and a warm light opens in the rift down the blot's middle; the voice stops and the blot tears back into smoke" width="880">

## Start here

1. Put it on a voice track and play. The creature wakes when it hears sound.
2. Pick a preset from the name at the top, step with < and >, or roll the die beside them.
3. Each tile is one module: its light switches it on, its knobs shape it, its chip picks a mode.
4. Drag a tile by its header to move it in the chain. A tile's die gives that module new settings.
5. Cmd+Z (Ctrl+Z on Windows) straight after a roll or a preset load brings back the sound you had. OUTPUT sets the level.

### Starting points

- **Instant creature:** start from a Creatures preset, then set PITCH and SIZE for how big it should be.
- **Big but clear:** "Big Bad Narrator" or "Giant". Keep GROWL and ROAR low and let DETAIL keep every word up front. For barely-processed size, try "Simple Size".
- **Gravelly throat:** turn the VOCODER on with GRAVEL at 40–70%, and add some GROWL.
- **Machine voice:** a Machines preset, or turn RING on and try Track Follow at a ratio of ×0.5 or ×1.5.
- **Two voices at once:** "Possessed", or lower MIX to 70–80% so some of the performance stays under the creature.
- **Just more detail:** "Detail Only" brings up breaths and word endings and holds down shouts, with every creature module off.
- **Crunchy and loud:** "Crunch Lift" or "Smashed", or turn OUTPUT's Auto off, set Release to a few milliseconds and raise Push.
- **Weight on small speakers:** raise OVERTONE, or try "Phone Monster".
- **High sample rate recordings:** set PITCH to −12 or −24 st with Formant on Follow to bring the ultrasonic detail down into the voice.
- **Try moving the modules:** load a Signal Flow preset, then choose Reset Chain Order from any module's ••• menu to hear the same settings in the default order.

## How it is laid out

The voice comes in through **IN**, runs through the fifteen modules (two rows of eight in the window, read left to right, top row first) and leaves through **OUTPUT**. IN and OUTPUT always stay at the ends; everything between them can move.

The window, with the modules in the default order:

<img src="docs/roll-before.jpg" alt="The whole Roarschach window: the preset bar along the top with the die, SAVE and the ? button; the view with the ink blot under it; then the IN tile on the left, the fifteen module tiles numbered 01 to 15 in two rows, the RANDOMISE ALL slot after the last of them, and the OUTPUT tile on the right" width="880">

- **A** [Preset bar](#presets)
- **B** [About and updates](#about-and-updates)
- **C** [The view](#visualiser)
- **D** [IN](#in)
- **01** [PITCH](#pitch)
- **02** [CHAMBER](#chamber)
- **03** [CLEAN](#clean)
- **04** [DE-ESS](#de-ess)
- **05** [DETAIL](#detail)
- **06** [VOCODER](#vocoder)
- **07** [RING](#ring)
- **08** [SHIMMER](#shimmer)
- **09** [GROWL](#growl)
- **10** [SWIRL](#swirl)
- **11** [ROAR](#roar)
- **12** [ENSEMBLE](#ensemble)
- **13** [TAME](#tame)
- **14** [SUB](#sub)
- **15** [OVERTONE](#overtone)
- **E** [RANDOMISE ALL and the dice](#the-dice)
- **F** [OUTPUT](#output)

Where a module sits changes the sound:

- CHAMBER after PITCH puts the pitched voice in the room; after ROAR it is an amp into a cabinet; last, it puts the whole creature in the room.
- ROAR before GROWL drives the voice and then chops it; ROAR after GROWL distorts the chopped voice.
- SUB before ROAR sends the octave through the tube, so its rumble gets harmonics locked to the voice.
- The VOCODER late in the chain vocodes everything before it.

The Signal Flow presets each show one of these placements.

The chain is mono up to the first module that makes stereo: ENSEMBLE, SHIMMER in Stereo mode, or CHAMBER with WIDE above 0%. An **ST** tag at the end of that module's footer marks the point.

### Moving modules

- **Drag** a module by its header. While you hold it, the other tiles slide aside to show where it will land. Press Escape to cancel.
- **The ••• menu** in the header: Move to Start, Move Earlier, Move Later, Move to End, Move After (any other module), Turn Off / Turn On, and Reset Chain Order (back to the default order above).
- **The keyboard**: with one of a module's controls focused, Alt+Left moves it one place earlier and Alt+Right one place later.

Moving a module while audio plays never clicks. The order is saved with the session and with presets, and the host can automate it (see [In the host](#in-the-host)).

<img src="docs/strip-dragging.png" alt="GROWL lifted out of the second row and carried into the first, with the space it will drop into outlined and the other tiles moved aside" width="1744">

<img src="docs/move-menu.png" alt="RING's ••• menu: its place in the chain (3 of 15), Move to Start, Move Earlier, Move Later, Move to End, Move After, Turn Off and Reset Chain Order" width="420"> <img src="docs/mode-menu.png" alt="RING's mode menu, one list under four headings: RING CARRIER with Sine (ticked), Triangle and Square; RING TRACK with Fixed (ticked) and Follow; RING MODE with Ring (ticked) and AM; RING BODY with Off, Box (ticked) and Can" width="280">

### The window size

The window scales from 65% to 125% by dragging its corner (never larger than the screen). A new window opens as large as the display comfortably allows, and the size you choose is remembered.

## Using the controls

Every control has a tooltip: hover over it to see what it does, and where its useful range is.

A knob the current settings do not use is dimmed, and still turns (SHIMMER's Rate at Amount 0, for example, or GROWL's Rate with the Throat shape); one that does only a little is half-dimmed.

A module that is Off shows a hollow light, open knobs and OFF in its footer. The footer of each module shows what the module is doing right now (hover over it for an explanation). The die beside the mode chip rolls the module, and the ••• button moves it.

**Knobs.** Drag a knob up and down; hold Shift while dragging for fine control. Shift can be pressed or let go in the middle of a drag without a jump. The mouse wheel moves a knob in steps that land on round values:

| Knob | Wheel step | With Shift |
|---|---|---|
| PITCH (semitones) | 1 st | 1 cent |
| Percent | 1% | 0.1% |
| Decibels | 0.5 dB | 0.1 dB |
| Octaves (OVERTONE Freq) | 0.05 oct | 0.01 oct |
| Hz, ratio, ms | 1% of the travel | 0.1% of the travel |

Right-click a knob for **Reset to Default** (it shows the default, and is greyed out when the knob is already there) and **Type a Value**; where the host offers its own options for the parameter, they follow under a HOST heading. Double-click also resets a knob.

**Mode chips.** The chip under the knobs opens one list with all of the module's choices, each under a heading such as SWIRL CIRCUIT and SWIRL MOTION, the current ones ticked. To step the first choice the chip shows without opening the list, scroll over the chip, or move to it with Tab and press Up or Down. It stops at either end.

**Solo.** Alt-click a module's On switch to hear it alone: every other module goes off. Alt-click it again to turn back on the modules that were on. Alt-clicking another module's switch moves the solo there. The modules that were on are remembered until another preset or the session is loaded; after that, Alt-click starts a new solo. The switches change as one edit, so the host records one step per click.

<img src="docs/tooltip.png" alt="The tooltip over RING's Freq knob: The carrier frequency. 110-450 Hz gives a metallic voice; below about 50 Hz it becomes a tremolo; above about 1.3 kHz it squeaks. Shift-drag for fine control. The mouse wheel moves it in small steps, with Shift in finer ones. Right-click to reset it or type a value; double-click also resets it." width="618">

## The modules

The close-ups below are from the Kaiju preset; RING and OUTPUT are from Cyber Commander, and the CHAMBER tiles from the presets named under them. Each chapter says what the module does to a voice and which factory presets lean on it, so you can load one and hear it.

### IN

IN brings every take to one working level before the modules, so a quiet take and a loud one drive the creature the same way.

<img src="docs/panel-in.png" alt="The IN tile: the Input knob, the AUTO button, an input level meter and the voice's pitch" width="112">

| Control | Range | Default | Description |
|---|---|---|---|
| **Input** | −24 to +24 dB | 0 dB | Level into the plug-in, before everything else. With Auto on, it raises or lowers the levelled voice by half as much. |
| **Auto** | on / off | On | Brings any voice to the same working level, so every module reacts the same way to a quiet or a loud take. It sets that level from the performance itself, not from room tone or noise, and keeps it for the take, so a whisper stays a whisper and a roar a roar; OUTPUT takes the same amount back. Turn it off and on again to set it afresh for a new take. |

The meter shows the input level and the readout the voice's pitch. A stereo input is summed to mono here.

Auto settles on the loudest part it has heard: a louder passage turns it down, and it does not turn up again by itself.

On a track that carries several takes at different levels, the loudest of them sets the level for all; turn Auto off and on to start again from the next one, or use one instance per take. A take heard only as breath, hiss or a whispered rasp is raised by at most 12 dB until some pitched voice comes in.

### PITCH

PITCH makes the voice lower or higher and, separately, the throat bigger or smaller. Lower and bigger is a bigger creature; a few semitones down is a bigger human. DRIVE adds warmth or grit after it.

<img src="docs/panel-pitch.png" alt="The PITCH tile at -9 st with Size 60% and Drive 35%, in Shift and Follow" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Pitch** | −24 to +12 st | −2 st | How far the voice is shifted, in semitones. −2 to −4: a bigger human; −5 to −9: a creature; −10 to −14: a monster (add Size, or Formant Keep to hold the words). Below −15 the words blur with Follow; above +6 the throat stops following. In Mono mode it sets the note held (0 st = C3). |
| **Size** | 0 to 100% | 0% | Makes the throat bigger: deeper, with more body. With Pitch below −18 st and Follow, the throat is already as big as it goes, so Size only adds body. |
| **Drive** | 0 to 100% | 1% | Tube drive after the shift: up to about 25% warmth, 35–70% grit, 100% heavy. |
| **Mode** | Shift / Snap / Mono | Shift | Shift moves the voice by the set interval. Snap also lands each note on the nearest semitone. Mono holds the voice on one note, set by Pitch (0 st = C3). |
| **Formant** | Follow / Keep | Follow | Follow moves the throat with the pitch, for a bigger or smaller creature. Keep leaves the throat where it is, so only the pitch changes and the words hold. |

Most creatures start here. Kaiju and Thing Next Door sit at −9 st and Use Your Words an octave down; Hoarse Hoarder goes to −8 st with Formant on Keep, so the words stay crisp. Simple Size uses only −1 st.

Snap steps the voice to semitones like a played synth: Golem and Robot Ogre use it for a stepped, mechanical voice, and Ball Bearing an octave up for a chirpy machine. Mono holds the voice on one note, the monotone drone of Possessed.

In Keep, rough and breathy sound (growls, croaks, breath, weak consonants) moves with the pitch too, while esses stay where they are; at large shifts a rough voice can flutter in tone between its pitched and unpitched parts.

The modules that follow the voice's pitch (the VOCODER, RING on Follow, SUB, OVERTONE on Tracked and GROWL's Throat shape) follow the shifted voice when they come after PITCH.

#### Recordings at high sample rates

At 96 or 192 kHz, a −12 or −24 st shift with Formant on Follow brings the recording's ultrasonic content down into the audible band: at 192 kHz, a 40 kHz component lands at 10 kHz cleanly. Nothing before PITCH in the default order cuts that top end.

This is the point of recording creature performances at high sample rates, and PITCH's range goes down to −24 st for it.

### CHAMBER

CHAMBER plays the voice through a small speaker into a tight, resonant room, then blends it back under the untreated voice.

A little gives a voice an edge and a sense of size; more puts it inside a box, a booth or a can. The rooms are small and ringing, not a hall reverb. CHAMBER is Off by default, and sits right after PITCH.

Thirteen presets use it, from the touch of room in Simple Size to Thing Next Door heard through the wall of the next room; they are listed under [Presets](#presets).

| Control | Range | Default | Description |
|---|---|---|---|
| **AMT** (CHAMBER Amount) | 0 to 100% | 50% | How much of the voice played into the room is blended under the dry voice. 15–35% adds a subtle edge, 45–65% is a clear chamber; around 80% the two are equal; at 100% the room leads. |
| **TAIL** (CHAMBER Resonance) | 0 to 100% | 40% | How much the room rings after each sound. Lower is tight and boxy; higher lets its resonances sustain longer. The level stays the same. |
| **EDGE** (CHAMBER Edge) | 0 to 100% | 30% | Drives the small speaker into breakup: grit at 15–35%, a cranked speaker at 50–70%, torn and buzzing towards 100%. Heard once AMT is about 60% or more. |
| **WIDE** (CHAMBER Width) | 0 to 100% | 35% | How far the room spreads to the sides. 0% keeps it centred; 100% is the room's full stereo. Summed to mono it sounds the same at any setting. |
| **Room** | 10 rooms (below) | Concrete Room | The room the speaker plays into. |
| **Speaker** | Tiny / Small / Horn | Small | The speaker the voice is played through. Tiny is thin and nasal, Small a compact full-range box, Horn a narrow, honking paging horn. |
| **Boom** | Off / Light / Medium / Heavy | Light | Low-end weight added after the whole chain, a shelf at 110 Hz: Light +3 dB, Medium +6 dB, Heavy +9 dB. |

The names in brackets are the ones the host shows. The mode chip shows the room; click it for one list with the rooms, the speakers and the Boom settings under their own headings, the current choices ticked (the wheel over the chip steps the room). When CHAMBER is on, its footer shows the room and how long it rings at the current TAIL.

<img src="docs/chamber-off.png" alt="CHAMBER Off, as in Init: a hollow light, open knobs at AMT 50%, TAIL 40%, EDGE 30% and WIDE 35%, the chip reading CONCRETE and the footer OFF" width="151"> <img src="docs/chamber-simple-size.png" alt="CHAMBER in Simple Size: AMT 30%, TAIL 30%, EDGE 15%, WIDE 70%, the chip reading RESONANT (Resonant Chamber, with the Small speaker and Medium Boom in its menu), the footer showing the room ringing for 0.62 s and the ST tag" width="151"> <img src="docs/chamber-tin-can-drone.png" alt="CHAMBER in Tin Can Drone: AMT 75%, TAIL 90%, EDGE 40%, WIDE 30%, the chip reading TIN BOOTH (with the Tiny speaker and Boom Off), the footer showing 0.82 s and the ST tag" width="151"> <img src="docs/panel-chamber.png" alt="CHAMBER in Iron Tyrant, sixth in the chain: AMT 60%, TAIL 65%, EDGE 60%, WIDE 50%, the chip reading STEEL BOX (with the Horn speaker and Heavy Boom), the footer showing the room's decay and the ST tag" width="151">

<img src="docs/chamber-menu-room.png" alt="CHAMBER's mode menu, one list under three headings: CHAMBER ROOM with Steel Box, Resonant Chamber (ticked), Concrete Room, Tin Booth, Padded Cell, Wood Chamber, Timber Room, Soft Bloom, Party Wall and Tower Block; CHAMBER SPEAKER with Tiny, Small (ticked) and Horn; CHAMBER BOOM with Off, Light, Medium (ticked) and Heavy" width="441">

<img src="docs/chamber-menu-speaker.png" alt="The CHAMBER SPEAKER section of the same list: Tiny, Small (ticked) and Horn" width="224"> <img src="docs/chamber-menu-boom.png" alt="The CHAMBER BOOM section at the foot of the same list, above the mode chip: Off, Light, Medium (ticked) and Heavy" width="224">

<img src="docs/chamber-tooltip-edge.png" alt="The tooltip over CHAMBER's EDGE knob: Drives the small speaker into breakup: grit at 15-35 %, a cranked speaker at 50-70 %, torn and buzzing towards 100 %. Heard once AMT is about 60 % or more. Shift-drag for fine control. The mouse wheel moves it in small steps, with Shift in finer ones. Right-click to reset it or type a value; double-click also resets it." width="601"> <img src="docs/chamber-move-menu.png" alt="CHAMBER's ••• menu: CHAMBER (2 of 15), Move to Start, Move Earlier, Move Later, Move to End, Move After, Turn Off, and Reset Chain Order greyed out because the chain is in the default order" width="353">

| Room | Character | Decay (about) |
|---|---|---|
| **Steel Box** | Bright and metallic | 0.4 s |
| **Resonant Chamber** | Long and ringing | 0.7 s |
| **Concrete Room** | Hard and dense | 0.6 s |
| **Tin Booth** | Thin, with a sharp ring | 0.5 s |
| **Padded Cell** | Dark and short | 0.35 s |
| **Wood Chamber** | Warm | 0.55 s |
| **Timber Room** | Sparse and soft | 0.55 s |
| **Soft Bloom** | A diffuse swell, with almost no ring | 0.2 s |
| **Party Wall** | A big concrete room heard through the wall: dark and booming | 0.8 s |
| **Tower Block** | Further down the hall: darker still, a low body that hangs | 0.8 s |

The decays are at TAIL 40%; TAIL shortens them to about half or stretches them up to 1.6 times. The rooms are small: the ring ends within about 0.4 to 0.7 s. For a long space, follow the plug-in with a reverb.

No room clips or gets past OUTPUT's ceiling, at any setting or place in the chain. At AMT 100% a room gives OUTPUT's limiter a few dB more to do, most with TAIL low and the Tiny or Horn speaker.

- **Where it sits** decides what goes into the room. After PITCH (the default) the pitched voice is in the room, and CLEAN's gate then trims its tail. After ROAR it is an amp into a cabinet: the speaker tames ROAR's fizz. Last, it puts the whole creature, SUB included, in the room.
- **Boom** works after the whole chain wherever CHAMBER sits, so it also lifts SUB and the pitched voice. On presets that are already low and dense, keep it at Off or Light: Medium and Heavy make OUTPUT's limiter duck the voice's presence.
- **The rooms** are captured rooms, licensed for use only within Roarschach (see [License](#license)).

### CLEAN

CLEAN gets a voice ready for the creature stages: it shapes the tone, closes on room noise between words and evens out the level.

<img src="docs/panel-clean.png" alt="The CLEAN tile with Contain 22% and Gate 40% and the Voice tone, the gate open" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Contain** | 0 to 100% | 22% | Evens out the level and catches peaks before the creature stages. It starts working at the bottom of the travel. |
| **Gate** | 0 to 100% | 47% | Closes on room noise between words; higher settings close further and harder. 25–40% suits dialogue. |
| **Tone** | Flat / Voice / Heavy / Radio | Voice | The voice EQ. Flat leaves the voice as it is, Voice cleans up the low mids, Heavy cuts the boom and low mids hard for a tight, forward chest (it thins the lows), Radio is a narrow, lo-fi band. |

Most presets leave it at the Voice tone. Radio narrows the voice to a lo-fi band, as in Ogre Radio, Spore Throat, Rasp Machine and Tin Can Drone; Heavy gives the tight, forward chest of Cyber Commander, Angry Pepper Pot and Ball Bearing. Loud & Contained raises Contain to 60%.

The gate closes on room tone that sits at least 30 dB under the loud part of the take. A noisier recording than that is only partly reduced at the default; raising Gate closes further but starts to take the quiet edges of words. Clean a very noisy recording before it reaches the plug-in.

### DE-ESS

DE-ESS softens harsh S and T sounds and leaves a rasp or a hiss that belongs to the performance alone.

<img src="docs/panel-deess.png" alt="The DE-ESS tile with Amount 54% in Split" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 51% | How far sibilance is turned down: about 5 dB at 25%, 9 dB at 50%, 15 dB at 75% and 20 dB at 100% on a normal ess. It follows the voice: a steady rasp or hiss passes, an ess that jumps out is caught. |
| **Mode** | Split / Wide | Split | Split dips only the top of the voice, from about 3 kHz up. Wide turns the whole voice down for the length of the ess, which also tames lisps and mouth noise but dips the words; if the sound lasts longer than a third of a second Wide lets go, so it never sits on a long hiss. |

It is on in nearly every preset at about 50%. The presets turn it down where hiss and mouth noise are the character: Ball Bearing at 9%, Spore Throat at 14%, Upside Down and Angry Pepper Pot at 19%. Rasp Machine uses Wide.

It acts only while an ess sounds, so the vowel after it keeps its brightness. It compares each sound with how bright the voice normally is, so a breathy or rasping performance keeps its top end. A sound as bright as an ess is always treated as one, however long it lasts, so a pure hiss is turned down.

Above about 75% it reaches into a steady rasp too, and at 100% speech loses some of its brightness. When a rasp follows speech with no pause, or on the first ess after playback starts, it takes a moment to adjust.

### DETAIL

DETAIL brings up the small sounds of a performance: breaths, consonants, word endings. It holds the loud syllables where they are and pushes them into a soft ceiling, so under a big creature every word stays up front.

<img src="docs/panel-detail.png" alt="The DETAIL tile with Low 30% and High 25% in Natural, showing the lift" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Low** | 0 to 100% | 25% | Lifts the quiet parts (breaths, consonants, tails) while the loud syllables stay where they are. 40–60% is a clear lift; it never lifts the room tone the gate is taking out. |
| **High** | 0 to 100% | 19% | Pushes the loud parts up into a soft ceiling: denser and more forward. 30–60% is a strong, even level. |
| **Speed** | Natural / Snappy | Natural | How quickly the level follows the voice. Natural is smooth; Snappy recovers faster and sounds more lively. |

Detail Only is DETAIL on its own on a natural voice, and Big Bad Narrator uses it at Low 60% to stay clear. Respirator Rasp, Iron Lung and Breathing Walls turn Low almost all the way up to bring breaths and wheezes forward; Demon Whisper lifts breath and spit into a hissing presence. Breathing Walls puts DETAIL last, so it lifts every tail and breath the other modules make.

DETAIL leaves the room tone between lines alone, so it lifts the voice, not the noise floor. Low notes, and a voice after PITCH down or SUB, come through clean.

### VOCODER

VOCODER puts a gravelly machine buzz under the words, one or two octaves down. The words stay clear. Off by default.

<img src="docs/panel-vocoder.png" alt="The VOCODER tile with Gravel 35% at -2 Oct, its footer showing the level of each band" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Gravel** | 0 to 100% | 41% | How much of the buzzing machine voice is heard. About 30% is gritty with the words fully intact; about 70% is a dominant buzz. |
| **Octave** | −1 Oct / −2 Oct | −1 Oct | How far below the voice the buzz sits: −1 Oct is low and buzzy, −2 Oct lower and rougher. Its weight stays above the deepest bass. |

It is the bed of the Vocoder presets: Gravel Pit at 88%, Two Octaves Down at 75% on −2 Oct, Pulse Choir and Iron Lung. Kaiju and Hoarse Hoarder lay a lighter two-octave bed (35% and 30%) under a big creature, and Gravel Throat sets it at 50% under a grinding chop for a dry, rasping throat.

Its place changes it: after a hot ROAR, as in Vocoded Fire, it turns bright and gritty. Esses and breath keep their level at every Gravel setting.

### RING

RING makes a voice metallic: robots, machine larynxes, bells. It can sit at one frequency or follow the voice's pitch, and it can put the voice inside a small metal box. Off by default.

<img src="docs/panel-ring.png" alt="The RING tile with Amount 45% and Freq 150 Hz, Sine carrier, Fixed, Ring mode and the Box body" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 40% | How much of the metallic voice is heard. About 20% adds a metallic edge, 50% is an equal metallic blend, 100% is pure ring. |
| **Freq** (Track Fixed) | 20 Hz to 4 kHz | 150 Hz | The carrier's frequency, which sets the metallic colour. 110–450 Hz gives a metallic voice; below about 50 Hz it becomes a tremolo; above about 1.3 kHz it squeaks. |
| **Ratio** (Track Follow) | ×0.25 to ×4 | ×1.00 | The carrier as a multiple of the voice's pitch. Whole-number ratios stay in tune with the voice; in-between ratios clang; below ×0.35 it chops. |
| **Carrier** | Sine / Triangle / Square | Sine | The carrier waveform. Sine is smooth, Triangle a softened sine, Square buzzy and hard. |
| **Track** | Fixed / Follow | Fixed | Fixed holds the carrier at one frequency. Follow moves it with the voice's pitch. |
| **Mode** | Ring / AM | Ring | Ring leaves only the metallic tone: the voice loses its own pitch. AM keeps the voice and adds the metallic tone around it. |
| **Body** | Off / Box / Can | Off | Puts the voice inside a small resonant box. Box is a hard, hollow enclosure; Can is smaller and more metallic. |

The second knob is Freq when Track is Fixed and Ratio when Track is Follow.

Cyber Commander sets it at 45% and 150 Hz in a Box, a voice pushed through a machine larynx; Robot Ogre adds a 20% metallic edge at 220 Hz.

On Follow it stays in tune with the voice. Respirator Rasp's carrier at half the voice's pitch gurgles inside a Can, and Rasp Machine buzzes a fifth above the voice with a Square carrier.

At 28 Hz and 100%, Angry Pepper Pot chops the whole voice into a staccato electronic stutter. After ENSEMBLE, as in Clanking Choir, each voice of the crowd rings like its own bell.

### SHIMMER

SHIMMER makes a voice liquid: a wobble that beats through it, from a slow swell to a fast warble.

<img src="docs/panel-shimmer.png" alt="The SHIMMER tile with Amount 22% and Rate 11 Hz, Up" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 18% | A liquid wobble through the voice. 15–30% is a subtle layer; 90–100% a full wobble. |
| **Rate** | 0.5 to 25 Hz | 11 Hz | How fast the wobble beats. 0.5–2 Hz is a liquid swell, 3–9 Hz a warble, 13 Hz and up rough. |
| **Mode** | Up / Down / Up+Down / Stereo | Up | Up and Down wobble differently, Up+Down uses both, Stereo puts one on each side (summed to mono, Stereo wobbles less). |

Turned up and slow it sounds underwater: Kraken uses 92% at 3 Hz, Iron Lung 77% at 2 Hz, Liquid Beast 62% at 1.5 Hz. In Stereo it spreads around the listener, as in Demon Whisper and Chopped Space. Possessed runs it at 12 Hz; Stairwell Stalker and Respirator Rasp keep it low, around 20% on Down.

### GROWL

GROWL chops the voice many times a second, for a rough, fluttering throat. Low, it adds texture; high, it is an obvious growl; slow, it stutters.

<img src="docs/panel-growl.png" alt="The GROWL tile with Depth 40% and Rate 24 Hz, Rattle and Warm" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Depth** | 0 to 100% | 25% | How deeply the voice is chopped. 15–35% adds texture; 45–100% is an obvious growl. |
| **Rate** | 2 to 150 Hz | 27 Hz | How fast the chop goes. 5–7 Hz stutters, 20–35 Hz growls, 60–100 Hz buzzes. Not used by the Throat shape. |
| **Shape** | Sine / Opto / Square / Throat / Rattle | Sine | Sine is smooth, Opto pulses like a lamp, Square switches hard. From about 10 Hz up these three are a little uneven, for a rough voice rather than a steady chop; slower, they are a regular tremolo. Rattle speeds up as the voice gets louder. Throat locks to half the voice's pitch (Rate is not used). |
| **Character** | Clean / Warm / Grind | Warm | How much the chop roughens the tone. Clean only changes the level, Warm rounds the low end, Grind adds a gritty edge. Grind sits at about the level of Warm on a normal take. |

Rattle is the bark: Hellhound uses it at 60% with Grind, a rattle that speeds up when it barks, and Kaiju, Spore Throat and Stairwell Stalker use it too. Grind adds the grit of Gravel Pit and Gravel Throat.

Square switches hard, for a stomp or a stutter: Golem at 8 Hz, Robot Ogre at 11 Hz, Chopped Space at 6 Hz, late in its chain. Opto at 12–14 Hz is the heavy, slow chop of Cave Troll and Thing Next Door.

Throat follows the voice and gives Throat Singer, Possessed, Use Your Words and Cyber Commander their throaty undertone.

### SWIRL

SWIRL is a phaser: a hollow sweep through the voice. Slow, it is liquid; faster, it talks and warbles.

<img src="docs/panel-swirl.png" alt="The SWIRL tile with Amount 21% and Rate 0.35 Hz, Liquid 4 and LFO+Level" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 21% | How much of the sweeping phaser is mixed in. |
| **Rate** | 0.05 to 10 Hz | 0.35 Hz | How fast the phaser sweeps. 0.15–0.5 Hz is slow and liquid, 1–2.5 Hz animated, 4 Hz and up a warble. |
| **Circuit** | Liquid 4 / Smooth 4 / Talky 4 / Deep 6 / Deep 12 / Dark 5 | Liquid 4 | The phaser's character, from a liquid sweep (Liquid 4) to a dense, deep one (Deep 12). Deep 6 stays at the same level however far Amount goes. |
| **Motion** | LFO / LFO+Level / Random | LFO+Level | What moves the sweep. LFO is steady, LFO+Level sweeps further on loud words, Random wanders. |

Liquid Beast and Kraken sweep Deep 6 slowly, at 0.25 Hz, for a wet, rolling body. Gargoyle's Talky 4 gives a talking phaser; Stairwell Stalker uses a dark, slow Dark 5.

After ROAR, as in Scorched Swirl, its notches cut through the grit instead of being blurred by it. Giant leaves it off, for a plain big human.

### ROAR

ROAR is a tube: warm when it is low, gritty and dense when it is pushed. Its Tone chooses whether the bass or the treble breaks up first.

<img src="docs/panel-roar.png" alt="The ROAR tile with Drive 61% and Tone Bass 15%, Line" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Drive** | 0 to 100% | 45% | Tube saturation. 25–45% gives warmth and presence; 70–100% grit. Drive changes the tone, not the level: turning it up does not make the voice louder. |
| **Tone** | Bass 100% to Treble 100% | Treble 3% | Tilts what the tube drives harder: the bass or the treble. It works at any Drive. |
| **Voicing** | Line / Mic | Line | Line drives the tube flat. Mic first trims the boom and the air, as from a close microphone. |

Low, around 25–30%, it gives the voices presence, as in Big Bad Narrator, Giant and Subtle Size. Hellhound and Ogre Radio push it past 70% for a snarl. Mic voicing gives Ogre Radio, Vocoded Fire, Rasp Machine and Gargoyle a close-mic bite.

Within a line, loud words still drive it harder than quiet ones.

Tilted to the bass at low Drive it gives low-end girth without much grit, as in Upside Down and Hoarse Hoarder.

Its place matters as much as its Drive: Scorched Swirl puts it before the modulation, Molten Chorus after ENSEMBLE so each side distorts differently, Sub Furnace after SUB so the rumble gets harmonics locked to the voice, and Ribcage after SUB and OVERTONE for a barrel-chested roar.

The first time a take plays at a new Drive, Tone or Voicing, its level settles over the first seconds, and again when the take reaches a louder passage. From the second pass it does not move, so a bounce matches playback: play the loudest part of the take once before committing.

At high Drive quiet passages, breaths and room tone between loud words come up, so put CLEAN's gate before ROAR if that matters.

### ENSEMBLE

ENSEMBLE turns one voice into a crowd of three or six, spread to the sides. It makes the chain stereo.

<img src="docs/panel-ensemble.png" alt="The ENSEMBLE tile, Off, with Amount 10% and Width 10%, 3 voices, Medium" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 10% | How much of the chorus of voices is mixed in. The chorus leaves the low end, below about 120 Hz, as it is, so it stays solid. |
| **Width** | 0 to 150% | 10% | How far the chorus spreads to the sides. Past about 100% the chorus thins when the mix is summed to mono. Width is held back whenever the sides would outweigh the voice in the middle, so the image stays in phase. |
| **Voices** | 3 / 6 | 3 | How many voices sing along: 3 is tight, 6 is a crowd. |
| **Motion** | Slow / Medium / Fast / Vibrato | Medium | How the voices drift. Slow, Medium and Fast set the movement; Vibrato makes them waver in pitch. |

Kraken, Liquid Beast, Pulse Choir and Clanking Choir set it high, about 65–77% with six voices, for a choir or a body that fills the sides. Use Your Words and Stairwell Stalker keep it lower, with six slow voices, for a crowd behind the voice.

Before ROAR, as in Molten Chorus, each side distorts differently; before RING, as in Clanking Choir, the crowd turns metallic.

The low end stays in the middle. Vibrato on a low voice can sit about 1 dB under the dry level. With six voices on a low held note, a mono fold can dip for a moment; three voices are steadier there.

### TAME

TAME holds back harsh top end only when it jumps out: a scream's edge, harsh consonants, the fizz of a driven stage.

<img src="docs/panel-tame.png" alt="The TAME tile with Amount 19%" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 6% | Holds back harsh top end when it jumps out. Low settings leave a bright voice alone; higher settings hold back its loud moments, then its whole top end. |

Most presets keep it at 6–10%. The harder ones raise it to 15–25%, among them Kaiju, Iron Lung, Gravel Pit, Two Octaves Down, Rasp Machine, Cyber Commander and Vocoded Fire; Use Your Words goes to 40%.

A performance that is bright all the way through keeps its top end at low settings. Below about 7% TAME never acts on a voice just because it is loud, so a screech keeps its edge. Higher settings reach further, into the loud moments and then a steady rasp. To hold a scream's top back, use 15 to 25%.

### SUB

SUB adds an octave below the voice that follows its pitch: weight for a big human, or a deep rumble under a creature.

<img src="docs/panel-sub.png" alt="The SUB tile with Level 75% and Drive 65%, Follow and Resonant, showing the octave's level and frequency" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Level** | 0 to 100% | 49% | How much of the octave is added. 40–65% is a solid octave. It follows the voice's own level: at the default it sits a little under the voice at most. With Overtone in Replace, Sub Level also adds weight through the overtones. |
| **Drive** | 0 to 100% | 20% | Drive on the octave. Up to about 20% it stays clean; above that it gets thicker and growlier. |
| **Register** | Follow / Tight / Deep | Follow | Where the layer sits. Follow is one octave under the voice. Tight is one octave under, kept at 55 Hz or above. Deep goes as many octaves under the voice as it takes to land between about 46 and 131 Hz: a true sub under any voice, howls and screeches included. |
| **Character** | Clean / Resonant / Thick | Clean | The octave's colour. Clean is a pure low tone, Resonant rings and drives harder, Thick adds a second, fuller layer. |

Giant and Big Bad Narrator add it for plain size. Deep puts a true sub under any voice, howls included: Cave Troll, Two Octaves Down and Thing Next Door use it. Tight keeps a light octave no lower than 55 Hz, as in Symbiote, Golem, Upside Down and Stairwell Stalker.

Kaiju and Hellhound drive it hard (65–70%) for a growling low end. Sub Furnace sends a Thick octave through ROAR, so the rumble gets harmonics locked to the voice.

The readout shows the layer's frequency. Each phrase after a pause picks its octave from its own pitch, so a line plays the same wherever playback starts from a pause.

The layer rings a little longer than the voice, so at the very start and end of a sound it can be the louder of the two for a moment, and with Drive turned up it can rise slightly past the voice. SUB followed by a strong OVERTONE can add up to slightly more than the voice.

### OVERTONE

OVERTONE lets a voice's weight be heard on speakers that cannot play its low end: phones, laptops, small radios.

<img src="docs/panel-overtone.png" alt="The OVERTONE tile with Amount 35% and Freq +0.00 oct, Beast and Add, its bands at 45 and 90 Hz" width="151">

| Control | Range | Default | Description |
|---|---|---|---|
| **Amount** | 0 to 100% | 4% | How much of the overtone layer is added. The overtones let the voice's weight be heard on small speakers without adding more bass. In Add the layer starts to be heard from about a third of the way up; in Lean and Replace the original low end is cut more as Amount rises. The layer never comes out louder than the voice. |
| **Freq** | −1 to +1 oct | 0 oct | Moves the overtone bands up or down together. Higher translates better to small speakers; lower is warmer. |
| **Pattern** | Chest / Throat / Beast / Speaker / Broad / Tracked | Chest | Which low regions are turned into overtones. Chest: body and octave. Throat: gruff upper growl. Beast: hollow, odd-heavy snarl. Speaker: high overtones for small or radio-like creatures. Broad: one wide low band. Tracked: follows the voice's pitch exactly. |
| **Mode** | Add / Lean / Replace | Add | Add keeps the original low end. Lean lowers it. Replace removes it, so the low end is heard only through its overtones. |

Phone Monster is built on it: Speaker in Replace, so the low end is heard only through its overtones. Beast gives the hollow snarl of Kaiju and Ribcage, Throat the gruff upper growl of Gravel Throat and Hellhound, Speaker the small, radio-like voices of Spore Throat and Ball Bearing. Chest, the default, is under Golem, Giant and Gargoyle. Throat Singer uses Tracked.

On howls and higher voices a pattern moves up with the voice; the readout shows where it sits. The octave is chosen at the start of each phrase, so playing from the middle of a phrase can sound different from the whole line: bounce from a pause. Tracked follows the pitch itself and suits very high voices.

Placed after SUB (the default), OVERTONE also makes SUB's octave audible on small speakers.

### OUTPUT

OUTPUT keeps the processed voice at the level it came in, then pushes it loud and dense against a ceiling, from clean to crunched. Mix blends the untreated voice back in.

<img src="docs/panel-out.png" alt="The OUTPUT tile with the MATCH switch on in its header, Push +8.0 dB, Ceiling -2.5 dB, Clip 3 dB, Shape Soft, Attack 2 ms, Release 60 ms, Auto on and Mix 100%, with the output, gain reduction and clip meters" width="292">

| Control | Range | Default | Description |
|---|---|---|---|
| **Push** | 0 to +24 dB | +6.5 dB | Drives the voice into the ceiling. Push 8–12 is clean and dense; for loud, Push 14–18 with Clip 6–9. The peaks never pass the ceiling. |
| **Ceiling** | −12 to 0 dB | −1 dB | The highest level the output can reach; nothing passes it. It sets the output level only: Push decides how hard the limiter works. |
| **Clip** | Off to 18 dB | Off | How many dB of each peak above the ceiling are clipped instead of limited. Raise Push to drive into it. |
| **Shape** | Soft to Hard | Soft | Clip shape. Soft rounds the peaks gently; Hard clips them flat, which is brighter and more aggressive. |
| **Attack** | 0.2 to 10 ms | 2 ms | How early the limiter starts turning down before a peak. With Auto off and a short Release, 0.3–3 ms crunches the low end. |
| **Release** | 1 ms to 1 s | 60 ms | How fast the limiter recovers. With Auto off: 2–10 ms crunch, 25–60 ms grit, 200 ms and up clean. |
| **Auto** | on / off | On | Keeps the low end clean whatever the material, by setting the recovery for you. Release sets how quickly it breathes. |
| **Match** | on / off | On | Level match, the switch at the top of the tile: holds the processed voice at the level of the input (see [The output stage](#the-output-stage)). Off: the voice leaves at the level the modules give it, and Push still drives it into the ceiling. |
| **Mix** | 0 to 100% | 100% | Blends the processed voice with the untreated voice, lined up with it and at the same loudness, so Mix changes the character, not the level. |

Loud & Contained, Crunch Lift and Smashed are built on it, and Hellhound and Rasp Machine crunch or clip their output.

The meters show the output level (with the ceiling marked), how hard the limiter is working (GR) and how much the clipper takes (CLIP). See [The output stage](#the-output-stage) for how Attack and Release shape the crunch.

#### The output stage

OUTPUT always ends the chain. In order, it:

1. **Matches the level** of the processed voice to the input, so turning modules on and off does not make the voice much louder or quieter. It does not ride the level or duck after a loud sound.

   The **MATCH** switch at the top of the OUTPUT tile (Level Match in the host, on by default) switches it off. The matching never drives the voice into the ceiling by itself: that is Push's job.
2. **Pushes** the voice by up to +24 dB. Lowering the Ceiling lowers the output without driving the limiter harder.
3. **Mixes** in the untreated voice at the same loudness as the processed one, so Mix changes the character, not the level, and the ceiling holds at any Mix.
4. **Limits** at the **Ceiling**. More Push is louder and denser; the peaks never pass the ceiling.
5. **Clips** what the limiter leaves for it. **Clip** sets how many dB of each peak above the ceiling are clipped instead of limited (Off by default), and **Shape** sets the clipper from Soft (rounded peaks) to Hard (flat peaks, brighter and more aggressive).

**Attack and Release decide whether the limiting is clean or crunchy.** A limiter that lets go fast enough follows the low end and adds a dense, buzzy distortion on top of the voice: maximizer crunch, which sounds big on roars and impacts.

- **Release** sets how much crunch there is. Very short releases (2 to 10 ms) crunch clearly; 25 to 60 ms is gritty; from about 200 ms up it is clean.
- **Attack** sets how low the crunch reaches. At 2 ms (the default) it is everything below about 250 Hz, the whole low end of a creature voice; at 5 ms only the lowest notes; at 10 ms almost nothing. 0.3 to 3 ms is the crunchy range. Shorter attacks are also punchier.
- **Auto** (on by default) keeps the low end clean whatever the Attack. Release still sets how quickly Auto breathes. Turn Auto off to use Release directly.

For crunch, turn Auto off, set Release to a few milliseconds, and raise Push until you hear it. Lower Mix to blend the crunched voice with the clean one. The Utility presets Crunch Lift and Smashed are starting points.

**Play a take through once before bouncing.** IN, ROAR and the level match settle on the first play of a take, loudest part included, and the session keeps what they found, so a region plays the same from wherever playback starts and a bounce matches what you heard. A preset starts close on its first play.

## The dice

Three kinds of die roll new settings: one beside the preset name, one after the last module, and one on every module.

<img src="docs/dice-preset-tooltip.png" alt="The preset bar showing Kaiju, with the pointer on the die after the next-preset arrow and its tooltip: Loads a random factory preset, never the one showing. Every factory preset comes up once before any comes up again. Right-click any die to undo a roll (or press Cmd+Z straight after clicking it)." width="456">

<img src="docs/dice-roll-all-tooltip.png" alt="RANDOMISE ALL, the die in the empty slot after the last module, under the pointer with its tooltip: Rolls a new creature: turns three to seven modules on (the rest off) and gives every module's knobs and modes new settings, each inside its useful range. Shift-click to roll only the modules that are on: every On switch stays as it is. A module held from its die's right-click menu is left as it is. The module order, IN and OUTPUT stay as they are, so the level stays safe. Right-click any die to undo a roll (or press Cmd+Z straight after clicking it)." width="537">

<img src="docs/dice-module-tooltip.png" alt="PITCH's small die, beside its SHIFT · FOLLOW mode chip, under the pointer with its tooltip: Rolls new settings for PITCH: its knobs and modes, each inside its useful range. Its On switch and its place in the chain stay as they are. Right-click it and choose Hold in Randomise All to keep PITCH as it is when Randomise All rolls the rest. Right-click any die to undo a roll (or press Cmd+Z straight after clicking it)." width="556">

Each roll is one step you can take back: right-click any die for **Undo** and **Redo** (with the keyboard, Shift+F10 on a die opens the same menu), or press Cmd+Z (Ctrl+Z on Windows) straight after clicking a die, and Shift+Cmd+Z (Shift+Ctrl+Z) to redo.

Once you use another control, these keys go back to the host's own undo; some hosts keep them for themselves anyway, and the right-click menu always works. Undo takes back only what the roll changed, and a knob you turned afterwards stays where you put it, even one the roll had changed.

A preset loaded from the preset bar (the list, the arrows or the preset die) is a step in the same history (see [Presets](#presets)); a preset or session loaded any other way, from the host's own preset list or a session recall, even the same one again, ends it. The host sees every control a roll changes, so it records the roll and its automation follows.

- **Random preset** (the die beside the preset name): loads a random factory preset, never the one showing. Every factory preset comes up once before any comes up again.
- **Randomise all** (the die after the last module): a new creature. It turns three to seven modules on and the rest off (at least two of them ones that change the voice, not only CLEAN, DE-ESS, DETAIL and TAME), and gives every module's knobs and modes new settings. A dot appears after the preset name, as for any edit. **Shift-click** it to roll new settings for the modules that are on only: every On switch, and every module that is off, stays as it is.
- **A module's die** (beside its mode chip): new settings for that module's knobs and modes only. Its On switch and its place in the chain stay as they are.
- **Hold in Randomise All**: right-click a module's die and choose it to keep that module (its On switch and its settings) as it is when Randomise All rolls the rest. A held die carries a small ink pin on its corner. Held modules that are on count towards the three to seven. The holds are saved with the session and stay through preset loads; they are not parameters, so the host does not record them.

<img src="docs/dice-held.png" alt="PITCH held: its die carries a small ink pin on its top corner, beside CHAMBER's plain die, and the die's right-click menu shows Undo Roll, Redo Roll and Hold in Randomise All (ticked)" width="331">

<img src="docs/dice-undo-menu.png" alt="The menu from right-clicking RANDOMISE ALL straight after a roll: Undo Roll All, and Redo Roll greyed out" width="200">

One RANDOMISE ALL roll from the Big Bad Narrator preset. Before, PITCH, CHAMBER, CLEAN, DE-ESS, DETAIL, ROAR, TAME and SUB are on; after, CLEAN, VOCODER, RING, GROWL, ENSEMBLE and SUB are, every module has new settings, a dot follows the preset name, and the ink blot has taken a new shape and the window a new colour. The module order, IN and OUTPUT are as they were.

<img src="docs/roll-before.jpg" alt="The whole window with the Big Bad Narrator preset playing a voice: PITCH, CHAMBER, CLEAN, DE-ESS, DETAIL, ROAR, TAME and SUB switched on, a dark mirrored ink blot with two heavy legs hanging low that curl at their feet and a warm light in a gap near its top, in pale blue-grey cloud with a warm blush, and the sheet and controls in the same cool grey" width="880">

<img src="docs/roll-after.jpg" alt="The same window after one RANDOMISE ALL roll: a dot follows the name Big Bad Narrator, and CLEAN, VOCODER, RING, GROWL, ENSEMBLE and SUB are on with new settings while the other modules are off; the cloud has drifted to a clear blue lit with straw-yellow light, the sheet and the controls' accent have turned blue with it, and the blot has gathered into two broad, smoky wings either side of a small dark head" width="880">

A roll only lands where a knob is useful, never in its dead or harsh corners, and each mode is picked evenly from its options (Boom leaves out Heavy).

The dice never move a module or touch IN or OUTPUT, so the level stays about where it was and nothing passes the ceiling. Knobs glide to their new values and modules fade in and out, so a roll does not click while audio plays.

## Presets

Use the arrows either side of the preset name to step through presets, or click the name for the full list, grouped by category. The die after the arrows loads a random factory preset (see [The dice](#the-dice)). SAVE stores the current settings as a user preset, and the list also has Save As, Delete and Show Presets Folder.

A preset load from the preset bar can be undone: choose **Undo Load** in the list, or press Cmd+Z (Ctrl+Z on Windows) straight after loading, to get back the sound you had, edits and all. **Redo Load** loads the preset again, so you can compare the two. Loads and dice rolls share one history.

<img src="docs/header.png" alt="The preset bar: the previous and next arrows either side of the preset name (Kaiju) on a ruled line, the random-preset die, SAVE and the About button (?)" width="500">

The list opens with Init, then one submenu per group, with the current preset ticked in its group. Your own presets are under USER.

There are 51 factory presets: Init and six groups.

<img src="docs/preset-menu-machines.png" alt="The preset list open from the preset name, with Cyber Commander loaded: FACTORY with Init and the Creatures, Voices, Machines, Signal Flow, Vocoder and Utility groups, then USER, Undo Load and Redo Load, Save As, Delete (greyed for a factory preset) and Show Presets Folder; the Machines group is open, listing Cyber Commander (ticked), Respirator Rasp, Rasp Machine, Robot Ogre, Iron Tyrant, Tin Can Drone, Angry Pepper Pot and Ball Bearing" width="474">

<img src="docs/preset-menu-creatures.png" alt="The Creatures group open with Symbiote ticked: Symbiote, Liquid Beast, Gravel Throat, Cave Troll, Kaiju, Gargoyle, Hellhound, Golem, Kraken, Throat Singer, Spore Throat, Hoarse Hoarder, Thing Next Door and Stairwell Stalker" width="482"> <img src="docs/preset-menu-voices.png" alt="The Voices group open with Simple Size ticked: Big Bad Narrator, Demon Whisper, Giant, Possessed, Ogre Radio, Simple Size, Upside Down and Use Your Words" width="474">

| Group | Presets |
|---|---|
| | Init (every control at its default: a slightly lower, bigger voice with a light wobble, growl, tube edge, sub and overtones) |
| **Creatures** | Symbiote, Liquid Beast, Gravel Throat, Cave Troll, Kaiju, Gargoyle, Hellhound, Golem, Kraken, Throat Singer, Spore Throat, Hoarse Hoarder, Thing Next Door, Stairwell Stalker |
| **Voices** | Big Bad Narrator, Demon Whisper, Giant, Possessed, Ogre Radio, Simple Size, Upside Down, Use Your Words |
| **Machines** | Cyber Commander, Respirator Rasp, Rasp Machine, Robot Ogre, Iron Tyrant, Tin Can Drone, Angry Pepper Pot, Ball Bearing |
| **Signal Flow** | Scorched Swirl, Molten Chorus, Sub Furnace, Ribcage, Tar Pit, Breathing Walls, Chopped Space, Vocoded Fire, Clanking Choir |
| **Vocoder** | Pulse Choir, Two Octaves Down, Gravel Pit, Iron Lung |
| **Utility** | Detail Only, Subtle Size, Clean Lift, Loud & Contained, Crunch Lift, Smashed, Phone Monster |

Every preset sets every control, including the module order. The Signal Flow presets move modules to show what a placement does: for example, Tar Pit drives and chops the voice before PITCH lowers it, and Breathing Walls puts DETAIL last, so it lifts every tail and breath the other modules make.

Six character presets are each built around one technique, and each works best with the delivery it describes:

- **Upside Down** (Voices): a deep, creaking villain voice. Your own voice stays at pitch and in the centre, is levelled in gentle stages, and gets low-end girth and a tight, clean octave underneath, with the top gently softened, all in a wide room.
- **Use Your Words** (Voices): a commanding voice that seems to come from inside the listener. It is pitched an octave down and played through a rattling speaker into a small room, with a heavy low-end thump and a crowd of voices, then blended half and half with your natural voice, which stays on top.
- **Spore Throat** (Creatures): a dry, human-sounding horror throat. The low end is cut away, the voice is narrowed to its mid-range screech, the wet mouth clicks are lifted, and a rattle speeds up as you get louder. Perform the clicks and screeches yourself: it frames a performance rather than inventing one.
- **Hoarse Hoarder** (Creatures): an enormous beast that still speaks clearly. The voice is pitched eight semitones down with a lower throat, over a gravelly vocoder bed and a light rumble, with breaths lifted between lines, in a wide, ringing chamber.
- **Angry Pepper Pot** (Machines): a furious voice in a metal shell. A low ring modulator chops the voice into a staccato electronic stutter, and nothing else colours it. Shout, and pitch your delivery up to hector.
- **Ball Bearing** (Machines): a small, chirpy machine. The voice is raised an octave and stepped to semitones, with a faint synthetic buzz, a quick warble and a tiny speaker. Coo and chirp short syllables rather than speaking.

A few contrasting presets, each playing the same voice, with the colour settled for the preset (the window's paper and the controls take the same colour as the cloud):

<img src="docs/preset-simple-size.gif" alt="Simple Size: PITCH at -1 st, CLEAN, DE-ESS, TAME and CHAMBER on and everything else off; a dark mirrored blot with two thin arms swept up and out, in pale blue-grey cloud, light settings keeping the default colour" width="440"> <img src="docs/preset-cyber-commander.gif" alt="Cyber Commander: CLEAN, RING, PITCH, ROAR, DE-ESS, DETAIL, GROWL and TAME on, with CLEAN and RING moved ahead of PITCH; a broad, heavy blot with smoky arms at its shoulders, in cold blue cloud on a blue-grey sheet" width="440">
<img src="docs/preset-symbiote.gif" alt="Symbiote: PITCH, CLEAN, DE-ESS, SHIMMER, GROWL, SWIRL, ROAR, ENSEMBLE, TAME and SUB on; a wide blot of two heavy lobes joined low, with curls of ink at their tips, in rose-violet cloud on a mauve sheet" width="440"> <img src="docs/preset-iron-tyrant.gif" alt="Iron Tyrant: CHAMBER after ROAR in Steel Box with the Horn speaker, and PITCH, CLEAN, DE-ESS, DETAIL, GROWL, TAME and SUB on; a heavy blot with marbled shoulders and ragged legs, in warm stone-coloured cloud on a stone sheet" width="440">
<img src="docs/preset-upside-down.gif" alt="Upside Down: CLEAN, DE-ESS, DETAIL, PITCH at 0 st, ROAR, TAME, SUB at Tight, ENSEMBLE and CHAMBER last in Concrete Room; a body between two curling wings, in teal-grey cloud on a sea-green sheet" width="440"> <img src="docs/preset-spore-throat.gif" alt="Spore Throat: no pitch change and no room, with CLEAN on Radio, DE-ESS, DETAIL, GROWL on Rattle, ROAR on Mic and OVERTONE on Speaker, Lean; a wide blot on long legs that curl at their feet, in crimson rose cloud on a rose sheet" width="440">
<img src="docs/preset-ball-bearing.gif" alt="Ball Bearing: PITCH at +12 st on Snap, CLEAN, VOCODER, RING, SHIMMER, DE-ESS, DETAIL, CHAMBER in Padded Cell with the Tiny speaker and OVERTONE on; a broad blot with two horned arms swept up, in pale sky-blue cloud" width="440"> <img src="docs/preset-stairwell-stalker.gif" alt="Stairwell Stalker: PITCH at -4 st, CLEAN, DE-ESS, DETAIL, SHIMMER, GROWL on Rattle, SWIRL, ROAR, ENSEMBLE, TAME, SUB and CHAMBER last in Tower Block at full width; a dense blot with feathered wings spread across its top, in slate-blue cloud" width="440">

Every preset except the deliberately loud Utility ones (Loud & Contained, Crunch Lift and Smashed) plays at about the same loudness as Init, and starts close to it on its first play.

Thirteen presets use CHAMBER:

- **Simple Size**: a subtly bigger, wider voice with a touch of chamber and low-end weight. The voice is lowered a semitone and lightly cleaned, and a little of a hard, resonant room is blended under it, with no creature effects.
- **Iron Tyrant**: a low, driven voice fed from ROAR into a horn speaker in a steel box, like an amp into a cabinet. Metal modes ring on every syllable, over a heavy low end.
- **Tin Can Drone**: talking down a pipe. A tiny speaker in a ringing tin booth, through CLEAN's Radio tone.
- **Use Your Words**: the octave-down voice played through a small speaker into a rattling concrete room with Heavy Boom, right after PITCH.
- **Ball Bearing**: the raised voice played through a tiny speaker in a padded cell, a dead box at the end of its chain.
- **Thing Next Door**: a slow, low creature with a heavy chop and a deep octave, heard mostly through the wall of the next room: Party Wall at Chamber 85%, so the room leads.
- **Stairwell Stalker**: a hissing stalker, barely lower, with breaths lifted, a quick rattle and a wide crowd of voices, ringing far down the hall in Tower Block at full width and a long Resonance.
- **Big Bad Narrator** sits in a warm wooden room. **Cave Troll**, **Gargoyle** and **Demon Whisper** put the whole creature in a room, with CHAMBER last: concrete, hard stone and a soft bloom. **Upside Down** and **Hoarse Hoarder** do the same in a concrete room and a resonant chamber, so the octave and the rumble ring in the room too.

User presets are kept in:

- macOS: `~/Library/Audio/Presets/SammyJs/Roarschach`
- Windows: `%APPDATA%\SammyJs\Roarschach\Presets`

Each preset is a small `.roarschachpreset` XML file, easy to back up and share. Any control a preset doesn't contain is set to its default.

## Visualiser

The view above the chain is an ink creature: a mirrored blot that the voice gathers out of a cloudy sky. It moves with the voice and shows what the modules are doing; it does nothing to the sound. It is not a face or a figure; what it looks like is left to you.

**Asleep**, the view is a slow sky of lit cloud, with banks, gaps and shaded undersides, a cool blue-grey at the default settings. The cloud is faintly grey because it carries a little ink everywhere.

**When a voice comes in**, the cloud near the middle starts to turn, and the ink in it streams inwards along mirrored eddies, leaving the cloud it came from paler. It gathers first as dark shreds in several places, then they join into one folded mass: a body on the middle line, lobes and limbs to both sides, bays where the cloud shows through. Where the ink is densest the cloud in front of it parts.

Until a new instance first hears sound, one line of help appears at the bottom of the view after a moment of quiet.

<img src="docs/view-forming.gif" alt="Pale blue-grey cloud drifts; a voice starts and streaks of dark ink gather out of it by flow, folding into a mirrored blot with curling plumes of smoke rising from it" width="720">

**While it sounds**, the mass never holds a pose. The flow keeps carrying its edge off as smoke and the voice keeps pulling more ink in, so its inside is marbled by where the ink came from, and banks of cloud drift across parts of it. Louder sound stirs the eddies faster.

**A roar** tears a ragged rift open down its middle. The rift follows the phrase with weight, rather than snapping open on every syllable, and the blot swells larger and darker while the roar lasts, letting the swell go over seconds afterwards. In some blots the rift is lit from inside by a warm glow, with lit breath drifting out into the cloud; in others it stays a dark tear onto the shaded cloud behind. The light comes and goes.

<img src="docs/view-roar.gif" alt="A broad mirrored blot of dark ink swirling in pale blue-grey cloud with a quiet voice; a roar starts, the blot swells darker and its edges tear and curl, and a warm light opens in the rift down its middle" width="720">

**When the voice stops**, the ink lets go: its limbs tear into ribbons first, then smoke, then the grey of the cloud, and a few seconds later nothing of its outline is left. After 1.5 seconds of silence the label ASLEEP appears; the creature gathers itself again as soon as sound comes back.

**While the host bypasses the plug-in**, or stops sending audio, the creature sleeps: the ink lets go at once, nothing ripples it, and the readouts and the chain's meters rest. It wakes as soon as the host plays sound through it again.

<img src="docs/view-dissolving.gif" alt="The voice has stopped: the blot loosens, its middle clears unevenly and the ink tears into grey smoke that drifts back into the cloud" width="720">

**Every blot is different.** Each instance grows its blot from its own seed, and each preset gives it a different one, so the same preset looks different in another session. The session keeps the blot and how far it has grown.

**It evolves.** Sustained intensity (loud, heated, growling, driven sound, not just high knob settings) slowly grows it: a young blot is a dense mass the eddies barely tear; as it grows, more lobes and limbs arrive one at a time, the eddies tear it into ribbons, and branches keep reaching outwards. The change takes minutes, not seconds, and never jumps.

Quiet lets it settle back over minutes; after a long, hard session it only drifts all the way back after a long stretch of quiet.

Which modules carry the sound also leans its character: SHIMMER, SWIRL and ENSEMBLE make its limbs longer, looser and droopier; ROAR, GROWL and the clipper make its middle heavier and its rift wider; the VOCODER, RING and OVERTONE make it branch earlier and reach further; SUB and a low PITCH make it hang lower and move more slowly.

<img src="docs/view-evolution.gif" alt="The same blot seed at four stages of growth in turn, swirling in pale blue-grey cloud with a quiet voice: a compact dense blot, then larger ones with more lobes and with curls of ink reaching out to the sides" width="720">

**Its colour follows your settings.** The clouds lean slowly towards a colour that suits the sound you have set up:

- Heavier ROAR, GROWL, PITCH Drive, a deeper pitch, SUB Drive, OUTPUT Push and Clip and CHAMBER's EDGE warm it towards ember red.
- The VOCODER, RING, SHIMMER, Snap or Mono pitch, the Radio tone and the metal rooms turn it a clear electric blue.
- SWIRL, ENSEMBLE and OVERTONE tint it violet.
- A big CHAMBER room (a high AMT and a long TAIL) leans it to a lichen green-grey on its own, and turns the other colours towards stone.

Mixed settings mix their colours: heavy drive with the vocoder is a rust, drive with SWIRL a crimson rose, the vocoder with SWIRL an indigo, drive in a big room a warm stone and the vocoder in one a teal. Only the modules that are on and how far their knobs are turned count, not where they sit in the chain. Init and light settings keep the pale blue-grey, and so does Mix at 0%.

The dense ink stays near black in every colour; its thin edges and the loose ink in the cloud take a little of the hue, and the light in the rift keeps a warm glow of its own. The colour never jumps: after a preset change, a roll of the dice or a turned knob it drifts to the new colour over several seconds.

The window follows the cloud too: its paper takes a pale wash of the same colour and the controls one deeper accent of it, always light enough that the near-black ink of the text, knobs and meters stays easy to read.

<img src="docs/colour-moods.gif" alt="One blot seed with three presets in turn, each with its colour settled: Init in the default pale blue-grey, Kaiju in ember red and Iron Tyrant in warm stone; each preset also gives the blot a different shape" width="720">

Right-click the creature for **Evolution: Live** (it keeps evolving), **Evolution: Frozen** (it holds its current form and colour, also after the editor is closed or the project reloaded; it still moves with the voice) and **Reset creature** (it eases back to a young blot over a few seconds and grows a new one).

Under **Visualiser** in the same menu, **Full** shows the creature at its best, **Low** is lighter on the computer, and **Off** shows a still cloud (the readouts and the ASLEEP label still follow the sound). The choice applies to every instance on this computer.

<img src="docs/creature-menu.jpg" alt="The creature's right-click menu over the ember-tinted view: a CREATURE heading with Evolution: Live (ticked), Evolution: Frozen and Reset creature, then a VISUALISER heading with Full (ticked), Low and Off, each with a short description" width="445">

**Each module leaves its own trace.** Whatever form the creature has taken, every module changes the shape, the flow or the ink in its own way, as strongly as the module is working (nothing while it is Off), so you can see which modules are doing the work. With many on at once they still bend one blot.

- **PITCH** sets its weight: shifted down the mass is wider and lower and its loose ink sinks; shifted up it is taller and thinner and the ink rises. SIZE makes it larger.
- **CLEAN** tidies it: the frayed edge pulls back to a clean one, and while the gate is shut the limbs draw back towards the body and the rift closes.
- **DE-ESS**: each S throws a fine spray of ink off the rim round the rift, drawn back in as the de-esser acts.
- **DETAIL** sets the edge's fingers: Low gives it broad scallops, High a hairline fringe.
- **VOCODER** lays layers through the ink along the way it is carried; Gravel makes the ink clot.
- **RING** sends ripples through the shape from the rift, spaced by the carrier.
- **SHIMMER** sends small pale beads rising through the dark ink.
- **GROWL** runs an uneven ruffle along the edge at the growl's own rate and depth.
- **SWIRL** turns a pair of whorls either side of the body that wind its limbs into spiral arms, with the cloud turning round them; the sweep moves them in and out.
- **ROAR** tears the rift wider and swells and darkens the body, with faster eddies.
- **ENSEMBLE** leaves pale echoes of the outline stepped outwards, in drifting patches, spaced by its Width.
- **TAME** pulls the limbs in and rounds the edge off, and the body darkens while it holds back.
- **SUB** heaves the whole mass slowly at the sub's own pace, hangs a dark pool of ink under it, and each new low note pushes the ink outwards once.
- **OVERTONE** draws thin wisps of ink up out of the top of the body, one for each overtone, as long as that overtone is loud, bent by the flow and torn at the tips; in Replace the body thins as they grow. Below about 10% of Amount it draws none, and they reach their full length from about a third.
- **CHAMBER** turns the cloud into the room: the near cloud thickens into walls at the edges of the view, the room's ringing sends slow bands outwards through the cloud, and the blot's shadow in it grows long and soft.
- **OUTPUT**: a limiter working hard darkens the body, and a clipped peak throws a few beads of ink off its rim.

<img src="docs/view-modules.gif" alt="The Possessed preset with a quiet voice: a dark mirrored blot in lavender-blue cloud, its arms streaming and curling and smoke lifting off its top as the modules stir the ink" width="720">

**Hits ripple it.** A hit with weight in the low end (a stomp, a thump, a heavy low attack at the start of a roar) ripples the picture like a struck water surface: one broad swell leaves the body's edge at once, fast at first and slowing as it spreads, and settles over about two seconds.

Its slope catches the light, lifted where it faces up and shaded where it faces down, so the cloud heaves visibly without any line being drawn; it is wider than it is tall, and the cloud bends and breaks it up.

A stronger hit makes a larger swell. A hit that follows close behind adds to the swell already spreading rather than starting another. The syllables of steady talking, sung notes, bright consonants and a held tone do not ripple it; a sustained low end makes the surface tremble finely instead.

<img src="docs/view-ripple.gif" alt="A dark mirrored blot swirling in pale blue-grey cloud with a quiet voice; two heavy thumps each send one lit swell out from the blot's edge through the cloud, which heaves and settles" width="720">

The top corners show the voice's pitch (F0) and how much DETAIL is lifting and holding.

## About and updates

The About window, behind **?** at the top right, has the credits, a five-step quick start, the plug-in's latency, the version and the license. CHECK FOR UPDATES looks online for the latest Roarschach release and tells you if a newer one is out. Roarschach only checks when you click it.

<img src="docs/about.png" alt="The About window: created by Samuel Justice, a five-step quick start with the latency the plug-in reports (45.7 ms, 2192 samples at 48 kHz), the CHECK FOR UPDATES button and the MIT license" width="500">

## In the host

Latency is about 46 ms. It is the same for every setting and every module order, and the host compensates for it. Host bypass stays in time and switches without clicks. The output rolls off gently above 18 kHz.

It runs on mono or stereo tracks, with full automation. Every parameter, the module order, the preset name and the window size are saved with your session, and the factory presets also appear in the host's own preset list.

**Automating the order.** The fourteen modules other than CHAMBER each have a position parameter, 1st to 14th, that counts only those fourteen; CHAMBER's position parameter is the place it is inserted among them (before 1st, after 1st, ... after 14th). The tiles number all fifteen, so for a module after CHAMBER the host shows one place lower than its tile.

**Names in the host.** Each parameter's name in the host starts with its module: PITCH Size, ROAR Drive, ENSEMBLE Width, OUTPUT Clip Shape, IN Gain. A host that shows short names gets the longest form that fits, such as PI Size.

The full reference manual, with every control in depth, is a PDF: [Roarschach reference manual](docs/Roarschach-Reference-Manual.pdf).

## System requirements

- macOS 11 or later (Apple Silicon and Intel): VST3 and AU
- Windows 10 or later (64-bit): VST3

## Building

### Prerequisites
- CMake 3.22 or higher
- Xcode Command Line Tools (macOS) or Visual Studio 2022 (Windows)
- JUCE 8.0.8, expected at `../SDK/JUCE` relative to this folder

### Build instructions

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugin is built to:
- VST3: `build/Roarschach_artefacts/Release/VST3/`
- AU: `build/Roarschach_artefacts/Release/AU/`

Options:

- `-DROARSCHACH_FORMATS=Standalone` builds a standalone app instead (handy for UI work), or `-DROARSCHACH_FORMATS="AU;VST3;Standalone"` for all three.
- `-DROARSCHACH_IR_DIR=<folder>`, with the `ROARSCHACH_IR_KEY` environment variable set to 64 hex digits, packs CHAMBER's room captures from that folder into the build, encrypted. The captures are not in this repository; without them CHAMBER uses its modelled rooms.
- `-DROARSCHACH_TESTS=ON` builds `RoarschachTests`, an offline test runner that drives the real processor at several sample rates and block sizes:
  - `RoarschachTests` runs every test: parameters, constant latency, exact dry and bypass nulls, the dry's phase match, stereo, click-free module moves in any order, the output ceiling, state round-trip, every factory preset, non-finite input, block sizes, native-rate pitch at 192 kHz, RING, OVERTONE and CHAMBER, CHAMBER's headroom in every room (`chamberclip`), the editor, the dice, and CPU use. `--quick` runs shorter versions, and test names (for example `RoarschachTests latency presets`) run only those. It exits non-zero on a failure.
  - `RoarschachTests --render in.wav outdir [--preset NAME]...` renders a file through factory presets at the file's own sample rate. `--only`, `--without` (module codes such as `GR` or `RM`) and `--order` change the chain for the render, and `--roll FROM TO` renders one Randomise All roll per seed (with `--metrics out.json`, the loudness of each).
  - `RoarschachTests --snapshot out.png` writes a picture of the editor, and `RoarschachTests --snapshots folder` writes the window, the chain, menus, a tooltip and a drag, with the creature.

### Installation

- Copy the `.vst3` bundle to `~/Library/Audio/Plug-Ins/VST3/`
- Copy the `.component` bundle to `~/Library/Audio/Plug-Ins/Components/`

### Measurements

Every knob's travel was measured on real voice recordings and mapped so that all of it does something, and the dice and the presets stay inside the useful part of it; the measurements are in [docs/parameter-audit.md](docs/parameter-audit.md).

## Credits

Created by Samuel Justice, Creative Sound Supervisor at [Sweet Justice](https://www.sweetjusticesound.com).

- UI fonts: [Marcellus](https://github.com/google/fonts/tree/main/ofl/marcellus) and [Source Sans 3](https://github.com/adobe-fonts/source-sans), both under the SIL Open Font License 1.1 (each font's licence is beside it in [Resources/Fonts](Resources/Fonts)).
- All the signal processing is original, built on [JUCE](https://juce.com).

## License

The code is under the MIT License. See [LICENSE](LICENSE) for details.

CHAMBER's bundled rooms (the room captures that release builds carry inside the plug-in) are not covered by the MIT License: they are © Samuel Justice, all rights reserved, and licensed for use only within Roarschach. See [LICENSE-IRS](LICENSE-IRS).
