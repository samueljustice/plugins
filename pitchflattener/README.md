# SammyJs Pitch Flattener

A plug-in by **Samuel Justice** that learns one sound and plays it back with its pitch flattened. Use it to take the sweep out of a pass-by, the wail out of a siren, the climb out of an engine run-up or the wobble out of a held note. Play it the sound once and it renders a flat version, speeding the sound up and slowing it down from moment to moment the way a tape would; play the same recording again and the flat version plays in its place.

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

## Start here

Pitch Flattener is made for a rack, such as a sound library's DSP rack, or a track in a DAW: learn the sound, then play or render it.

1. **Put it on the sound.** Load Pitch Flattener in the rack or on the track that plays the sound.
2. **Press LEARN.** The button shows ARMED and waits for sound.
3. **Play the sound once, to its end.** The button shows LISTENING and counts the seconds. The sound passes through untouched while it is recorded. Learn stops after a second of silence, when the player stops, or when you press the button again (keeping what it heard). Learn also records while the plug-in is bypassed.
4. **Wait a moment.** The button shows ANALYSING while the plug-in reads the pitch and renders the flat version, then LEARNED.
5. **Play the same recording again**, at the same speed. From the start or from any point in it, the flattened sound plays in its place. Audition it, or render it as you would any effect.
6. **Choose the result.** Change TARGET, NOTE, AMOUNT, SOURCE, LENGTH or CHARACTER at any time, or correct the line in SCOPE; the flat version is rendered again from the same reading, with no need to learn the sound again.

To hear the input itself again, bypass the plug-in or press CLEAR.

### Starting points

- **A pass-by or a siren that should not get longer:** TARGET on HIGH POINT, the default.
- **A deeper, slower result:** TARGET on LOW POINT.
- **Vibrato, or the wobble in a held note:** TARGET on CENTRE, so the sound stays close to how it was.
- **The sound on a particular note:** TARGET on NOTE, then type the note into NOTE.
- **Some of the movement left in:** lower AMOUNT; 50% leaves half of it.
- **Sirens, whistles and feedback**, if the result wobbles: SOURCE on TONE. **Engines, props and drones:** SOURCE on ENGINE. **Voices and animal calls:** SOURCE on VOICE.
- **The same length as the original:** LENGTH on KEEP LENGTH, with CHARACTER on HARMONIC for tones, TRANSIENTS for ricochets and impacts, or VOICE for voices and creatures.
- **A run of calls, hits or passes:** learn them in one recording with short silences between them, and each is flattened to its own pitch.

## How the window is laid out

LEARN and its readouts sit along the top, the display with the learned sound fills the middle, and the controls that shape the result sit along the bottom. The next button to press pulses, a banner across the display announces each change, and the bar under the display says what is happening in plain words.

<img src="docs/screenshot.png" alt="The Pitch Flattener window playing a learned siren: the SCOPE display shows the TONE reading in cyan, marked PICKED, with the VOICE and ENGINE readings in grey below it, the orange target line at G#6 +36 and the lime play head at about 12 seconds; the readouts show the length going from 17.22 s to 12.78 s; the guidance bar says PLAYING THE FLATTENED SOUND; below, TARGET on HIGH POINT, SOURCE on AUTO, LENGTH on VARISPEED and CHARACTER dimmed" width="980">

- **1** [LEARN, CLEAR and the readouts](#learn-clear-and-the-readouts)
- **2** [SCOPE](#scope)
- **3** [Correcting the line](#correcting-the-line)
- **4** [Zooming in](#zooming-in)
- **5** [FLIGHT](#flight)
- **6** [The guidance bar](#the-guidance-bar)
- **7** [Banners](#banners)
- **8** [TARGET](#target)
- **9** [NOTE](#note)
- **10** [AMOUNT](#amount)
- **11** [SOURCE](#source)
- **12** [LENGTH](#length)
- **13** [CHARACTER](#character)
- **A** [About and updates](#about-and-updates)

## LEARN, CLEAR and the readouts

LEARN takes in the sound to be flattened, and the readouts beside it say how long the result is and which note it sits on.

<img src="docs/learn-row.png" alt="The top of the window: the title, DELAY 0.40 S, VERSION 3.1.1 and the ? button; below, the LEARN button reading LEARNED, PRESS TO LEARN ANOTHER, the CLEAR button, and the readouts LENGTH 17.22 S to 12.78 S and FLAT ON G#6 +36" width="964">

The **LEARN** button shows what the plug-in is doing, with a hint under the word:

| LEARN shows | Hint | What it means |
|---|---|---|
| **LEARN** | PLAY THE SOUND ONCE | Nothing is learned. The button pulses: it is the next thing to press. |
| **ARMED** | WAITING FOR SOUND | Learn is on and waiting for the sound to start. Press again to disarm it. |
| **LISTENING** | the seconds recorded | The sound is being recorded, and passes through untouched. Press again to stop there and keep what was heard. |
| **ANALYSING** | READING THE PITCH | The plug-in is reading the sound's pitch and rendering the flat version. |
| **LEARNED** | PRESS TO LEARN ANOTHER | A sound is learned. Press to learn another one in its place. |
| **NO PITCH** | PRESS TO LEARN ANOTHER | A sound is learned, but none of the three readings found a steady pitch in it, as with noise or a crash. It plays as it is, and the controls are dimmed (they keep their settings). |

Recording starts at the first sound, keeping a moment before it so the start is not cut off. It stops after a second of silence, judged against the loudest moment so far, so a field recording's noise floor still ends it. A click on its own is not taken for the sound: Learn keeps waiting.

While Learn is armed, listening or analysing, nothing is flattened, even if a sound was learned before: the input passes through.

<img src="docs/learn-armed.png" alt="LEARN reading ARMED, WAITING FOR SOUND, in lime, and beside it the CANCEL button" width="474">

| Control or readout | What it does |
|---|---|
| **CLEAR** | Forgets the learned sound and its corrections. Audio then passes through unchanged until another sound is learned. |
| **CANCEL** | The same button while Learn is armed, listening or analysing: stops Learn without learning anything. A sound learned before is kept and plays again. |
| **LENGTH** | The learned sound's length (cyan) and the flattened sound's length (lime). With KEEP LENGTH the two are the same. |
| **FLAT ON** | The note the sound is flattened to, with cents. When the recording holds several sounds, each flattened to its own pitch, it shows SEVERAL and how many. |
| **DELAY** | The delay the plug-in reports to the host: 0.40 s at ordinary block sizes, longer for very large ones (see [In the host](#in-the-host)). |
| **?** | Opens the About window: version, credits and the update check. |

Each instance holds one sound, of up to 120 seconds: Learn stops by itself at two minutes. Learning another sound replaces the first. For several sounds, use several instances, or learn them in one recording with short silences between them.

### What it recognises

Play the same recording again, at the same speed and at any level, from the top or from the middle, and the flat version takes over at the matching moment. It has to be that recording, not something that sounds like it: anything else passes through untouched.

- **What passes through untouched:** another take of the sound; the same sound layered with something louder than about 20 dB under it; a copy at another speed or pitch; a copy with its polarity inverted; a stereo file with its channels swapped; a dual-mono copy of a stereo learned sound (both channels the same mix); and a different file that only shares a hum or a tone with it.
- **Small changes a host makes are allowed for.** A host may smooth the file very slightly as it plays it, or shift it by a fraction of a sample; the plug-in still recognises it.
- **Layering.** To start, anything else in the input must be at least about 30 dB under the sound; once it is playing, anything louder than about 20 dB under it makes the plug-in let go. Nothing is heard until the match has held for the whole delay, so a moment that only resembles the sound never comes out flattened.
- **The flattened sound follows the playback level.** Play the recording louder or quieter than it was learned, and the flattened sound comes out louder or quieter by the same amount. A fade on the player comes out as a fade.
- **When it lets go.** The output returns to the input as soon as the input stops being the learned recording: another sound, a jump to another place (which it then finds), the player stopping (even in a quiet gap between sounds), or a host reset.
- **The start of a sound.** Once the plug-in has recognised the recording, the flattened sound plays from the sound's very first moment, even when a host's transfer fades the first moments in slightly.

## SCOPE

SCOPE is the learned sound as an exact graph: its pitch over time on a note scale, the pitch it is flattened to, and where playback is.

<img src="docs/scope.png" alt="The SCOPE display: DRAW and SNAP, the zoom buttons -, + and FIT, the FLAT tag and the SCOPE and FLIGHT tabs along the top; a note scale up the left and seconds along the bottom; the TONE reading in cyan, marked PICKED, sweeping up and down; the VOICE and ENGINE readings in grey below it, each with its tag; the orange target line with its TARGET G#6 +36 tag; the lime play head at about 12 s with lime ticks behind it on the target line; the sound's level along the bottom; and the overview bar under the time scale" width="956">

- **The three readings**: the sound's pitch read three ways, VOICE, ENGINE and TONE, each drawn as a line with its tag. The line the sound is flattened by is drawn in cyan, on top; the others are grey. With SOURCE on AUTO, **PICKED** marks the one Auto chose.
- **Clicking another line, or its tag**, flattens the sound by that reading instead (it sets SOURCE to it). Hover over a line to see what kind of sound it suits. A reading that found too little pitch in the sound to flatten by is drawn faint and cannot be chosen; its tooltip says so.
- **Dashed stretches** are where the reading found no pitch and the line only bridges the gap.
- **The target line** (orange) is the pitch the sound is flattened to, tagged with its note where the tag covers neither the line in use nor another tag.
- **The play head** (lime) shows where the flattened sound is while it plays, as a moment of the original, with a trail of lime ticks along the target behind it.
- **The level strip** along the bottom is the learned sound's level.
- **The overview bar** under the time scale shows the whole sound, with the part on view marked when zoomed in.
- **The tag place**, just left of the tabs, shows **FLAT** while the flattened sound is playing, and **RENDERING** while the flat version is rendered again after a change. If the flattened sound is playing meanwhile, it reads **RENDERING: STILL PLAYING THE PREVIOUS VERSION**: what you hear is the version from before the change until the new one takes over.

<img src="docs/rendering-tag.png" alt="The tag RENDERING: STILL PLAYING THE PREVIOUS VERSION, in lime" width="276">

<img src="docs/scope-other-line.png" alt="The SCOPE display with the VOICE reading chosen instead: it is drawn in cyan, the TONE and ENGINE readings are grey, and the target line sits at F#4 +29 at the line's low point" width="956">

Here SOURCE is set to VOICE and the target is the low point, so the voice reading is the line in use and the target line runs along the bottom of its sweep.

Click **SCOPE** or **FLIGHT** at the top right to switch views. The choice is saved with the session. Until you choose, the window shows FLIGHT while nothing is learned and SCOPE once something is.

### Correcting the line

A reading is sometimes wrong in places: it slips onto another partial, or wanders through noise. You can correct the line in use by hand, and the sound is flattened by the corrected line.

<img src="docs/editor.png" alt="The SCOPE display with a corrected line: between about 2.5 s and 6 s the TONE line has been pulled down into a flat run marked with orange points, the reading as it was shown faint above it; UNDO and RESET CURVE are lit beside DRAW and SNAP" width="956">

A correction says what the pitch really is at that moment. Pulling the line up says the pitch there is higher than was read, so that moment is slowed down further to bring it to the target; pulling it down does the opposite. The corrected line is drawn bright, with the reading as it was faint beneath it.

- **Pull the line**: drag it up or down anywhere to correct it there. Each place you pull stays as a point, drawn as a diamond; drag a point to move it. Hold Shift for fine moves. Double-click a point to remove it. While you drag, a tag shows the corrected note and the correction in cents.
- **One point** bends the line for a quarter of a second either side of it. Between points the correction runs in straight lines.
- **DRAW**: drag across the graph to redraw the line freehand. What you draw replaces the points under it, and the line either side stays where it was. Off, a drag pulls the line at one point.
- **SNAP**: corrections put the pitch on the nearest semitone. Hold Alt while pulling to let go of it.

<img src="docs/draw-tools.png" alt="The editing tools: DRAW lit, SNAP, UNDO, REDO dimmed and RESET CURVE, then the zoom buttons -, + and FIT" width="408">

| Tool | What it does |
|---|---|
| **UNDO** | Undoes the last correction (Cmd or Ctrl and Z, once the graph has been clicked). |
| **REDO** | Redoes the correction last undone (Shift, Cmd or Ctrl and Z). |
| **RESET CURVE** | Takes every correction off this reading, so the sound is flattened by the line as it was read. |

UNDO, REDO and RESET CURVE appear once the line has been corrected. While the mouse is over the line, the guidance bar says how to edit it.

Corrections can move the line by up to 24 semitones either way, with up to 512 points on a reading. They belong to the reading they were made on: each of the three readings keeps its own, and switching SOURCE brings back the corrections for that reading. They are forgotten by CLEAR or by learning another sound, and they are saved with the session along with the learned sound.

### Zooming in

Zoom in to check and correct the line closely, down to milliseconds and cents.

<img src="docs/zoomed.png" alt="The SCOPE display zoomed in to about 9.45 to 9.49 seconds: the time scale reads in milliseconds, the note scale shows D6 down to F#5, the TONE line runs nearly level with one correction point on it, and the overview bar marks the small part of the sound on view" width="956">

| To | Do this |
|---|---|
| Zoom time | Scroll up or down over the graph, or pinch on a trackpad. It zooms about the moment under the pointer. |
| Zoom pitch | Hold Alt and scroll. It zooms about the pitch under the pointer. |
| Move along the sound | Scroll sideways, or drag along the time scale and level strip, or drag in the overview bar. |
| Zoom time in or out by a factor of two | **+** and **-** at the top of the display. |
| See the whole sound | **FIT**: the whole sound, with the pitch range set to suit it. |

Time zooms in as far as 50 ms across the display, and pitch as far as two semitones. Zoomed far enough in, the time scale changes to milliseconds and the pitch grid adds lines every 25 cents, with the half-semitones labelled +50.

### Several sounds in one recording

If the recording holds several sounds, such as a run of calls, hits or passes, with a quarter of a second or more of silence between them, each sound is flattened to its own pitch: its own high point, centre, low point or start. A note chosen with NOTE applies to all of them.

<img src="docs/several-sounds.png" alt="Two sounds learned in one recording, with a shaded silence between them: FLAT ON reads SEVERAL 2, and the orange target line has one segment at TARGET C4 +42 for the first sound and another tagged G3 +45 for the second, linked faintly across the silence" width="956">

SCOPE shows one target segment per sound, with the silences shaded, and FLAT ON shows SEVERAL and the number of sounds. Hover over it for a reminder.

Learn stops after a second of silence, so keep the gaps between the sounds shorter than that. Silence here is judged against the loudest moment of the recording, and a very short blip is not counted as a sound of its own.

## FLIGHT

FLIGHT flies the learned sound as a course, its pitch as heard rising and falling beside the level lane of the flattened sound. The camera travels along the sound from start to end.

<img src="docs/flight.png" alt="The FLIGHT display: a pixelated 3D course; on the left a checkered track with cyan edges climbing towards numbered gates 13 and 14, on the right a level lime lane with a small dart riding it; the key PITCH AS HEARD and FLATTENED at the bottom left and T 12.36 / 17.22 S at the bottom right" width="956">

| On screen | What it stands for |
|---|---|
| **The track** (cyan edges, left) | The pitch as heard: it rises and dips exactly as the pitch line in use does. |
| **The flat lane** (lime edges, right) | The flattened sound: level at the target. With AMOUNT below 100% it moves part of the way back towards the track. |
| **The gates** | One across the track at every whole second of the sound, numbered. |
| **The dart** | Rides the lane at the play head while the flattened sound plays. |
| **T** at the bottom right | Where the flight is in the sound, and the sound's length. |

While nothing plays, the flight cruises along the sound at half speed and loops. While nothing is learned, it flies a demo course and says DEMO RUN.

## The guidance bar

The bar under the display says what to do or what is happening.

<img src="docs/guide.png" alt="The guidance bar under the display, saying LEARNED: PLAY THE SAME RECORDING AGAIN, AT THE SAME SPEED, TO HEAR IT FLATTENED. ANYTHING ELSE PASSES THROUGH." width="954">

| The bar says | When |
|---|---|
| PRESS LEARN, THEN PLAY THE SOUND ONCE | Nothing is learned. |
| LEARN IS ARMED: PLAY THE SOUND ONCE | Learn is waiting for the sound. |
| LISTENING: LET THE SOUND PLAY TO ITS END | The sound is being recorded. |
| ANALYSING THE SOUND | The pitch is being read and the flat version rendered. |
| LEARNED: PLAY THE SAME RECORDING AGAIN, AT THE SAME SPEED, TO HEAR IT FLATTENED. ANYTHING ELSE PASSES THROUGH. | Ready. |
| PLAYING THE FLATTENED SOUND | The recording was recognised and its flat version is playing. |
| THE FLATTENED SOUND HAS ENDED: IT IS SHORTER THAN THE ORIGINAL | VARISPEED: the flattened sound is shorter and has finished, while the original is still playing in the input. The output is silent until the original would have ended. |
| PLAYING THE END OF THE FLATTENED SOUND: IT IS LONGER THAN THE ORIGINAL | VARISPEED: the original has ended and the rest of the longer flattened sound plays out, until the input is no longer silent. |
| DRAG THE LINE TO CORRECT IT. DOUBLE-CLICK A POINT TO REMOVE IT. | The mouse is over the line in SCOPE. |
| DRAW ALONG THE GRAPH TO REDRAW THE LINE. ALT WHILE DRAGGING LETS GO OF THE SNAP. | The same, with DRAW on. |
| NO STEADY PITCH FOUND IN THIS SOUND: IT PLAYS AS IT IS. LEARN ANOTHER SOUND. | None of the three readings found a steady pitch in the sound. |
| LEARNED AT 48000 HZ, THE SESSION IS AT 96000 HZ: SET THE SESSION BACK TO 48000 HZ, OR LEARN THE SOUND AGAIN | The session runs at another sample rate than the sound was learned at (the rates shown are the real ones). |
| THE BOUNCE STARTED BEFORE THE NEW VERSION WAS READY: IT USED THE PREVIOUS ONE. BOUNCE AGAIN. | An offline render could not wait for the latest change to be rendered, so it used the version before. It goes when a newer version is ready. |

<img src="docs/guide-ended.png" alt="The guidance bar saying THE FLATTENED SOUND HAS ENDED: IT IS SHORTER THAN THE ORIGINAL" width="954">

## Banners

A banner across the display announces each change, and the next steps while you learn.

<img src="docs/banner-learn-first.png" alt="The orange LEARN FIRST banner across the display, with chevrons above it pointing up towards the LEARN button" width="920">

<img src="docs/banner-listening.png" alt="The magenta LISTENING 1.6 S banner, with a recording square before the words" width="920">

<img src="docs/no-pitch.png" alt="A sound with no steady pitch: LEARN reads NO PITCH, PRESS TO LEARN ANOTHER, in magenta; the magenta NO STEADY PITCH banner across the display; and the guidance bar saying NO STEADY PITCH FOUND IN THIS SOUND: IT PLAYS AS IT IS. LEARN ANOTHER SOUND." width="956">

| Banner | Colour | What it means |
|---|---|---|
| **LEARN FIRST** | orange | Nothing is learned. It blinks for a second in every four, with chevrons pointing up at LEARN. |
| **PLAY THE SOUND** | lime | Learn is armed: play the sound. |
| **LISTENING** | magenta | The sound is being recorded, with the seconds so far and a blinking recording square. |
| **ANALYSING** | cyan | The pitch is being read, with a bar sweeping along the banner. |
| **LEARNED** | lime | The sound is learned and flattened. Shown once, followed by **PLAY IT AGAIN**. |
| **FLATTENED** | lime | The flattened sound has started playing. After it, the FLAT tag stays lit while it plays. |
| **NO STEADY PITCH** | magenta | The sound was learned, but none of the three readings found a steady pitch in it: it is left as it is. |
| **WRONG SAMPLE RATE** | magenta | The session runs at another sample rate than the sound was learned at. It stays until the rates match. |
| **CLEARED** | white | The sound was forgotten. |

## The controls

The controls along the bottom shape the result: the pitch the sound is flattened to, how much of its movement goes, which reading of the pitch it follows, and whether its length is kept.

<img src="docs/controls.png" alt="The controls row: TARGET with HIGH POINT lit and LOW POINT, CENTRE, START and NOTE; the NOTE knob at A4, 0 cents, dimmed; the AMOUNT knob at 100%; SOURCE with TONE lit and AUTO, VOICE and ENGINE; LENGTH with KEEP LENGTH lit and VARISPEED; and CHARACTER with TRANSIENTS lit and HARMONIC and VOICE" width="954">

### TARGET

TARGET is the pitch the sound is flattened to, and with VARISPEED it also decides whether the result comes out shorter or longer. Where the sound is above the target it is slowed down, and where it is below it is sped up.

| Target | What it does | Use it for |
|---|---|---|
| **HIGH POINT** | Flattens the sound to the top of its pitch. The flattened sound is never longer than the original. The default. | A pass-by's approach, a siren's peak; any time the result should not get longer. |
| **LOW POINT** | Flattens the sound to the bottom of its pitch. The flattened sound is longer than the original. | A deeper, slower result. |
| **CENTRE** | Flattens the sound to the pitch it spends most of its time at, so it changes least overall, and its length changes least. | Vibrato and wobble, where the sound should stay close to how it was. |
| **START** | Flattens the sound to the pitch it opens on. | Sounds that should hold the note they begin with. |
| **NOTE** | Flattens the sound to the pitch set with the NOTE control. | Putting the sound on a particular note. |

The high point, centre and low point are counted by level, so a loud part of the sound outweighs a long quiet one, and a stray moment at the very top or bottom does not move them. With several sounds in one recording, each has its own.

The speed changes by up to three octaves either way, so pitch movement beyond that is not fully taken out.

### NOTE

NOTE puts the sound on a particular note, when TARGET is NOTE.

| Control | What it does |
|---|---|
| **NOTE** | The pitch the sound is flattened to when the target is NOTE (C1 to C8, A4 by default). Type a note name such as A3, or C#4 +20 for cents. It is dimmed for the other targets. |

Double-click NOTE to return it to A4.

### AMOUNT

AMOUNT leaves some of the movement in.

| Control | What it does |
|---|---|
| **AMOUNT** | How much of the pitch movement is taken out. 100% leaves the sound flat; 50% leaves half of its movement in. At 0% the learned copy still plays in place of the input, untouched in pitch. |

Double-click AMOUNT to return it to 100%.

### SOURCE

SOURCE says what kind of sound it is, which decides which reading of its pitch it is flattened by. The plug-in reads the pitch three ways, each suited to a kind of sound: voices, engines, and tones such as sirens and whistles.

| Source | What it does |
|---|---|
| **AUTO** | Reads the sound all three ways and uses the reading that leaves it flattest. The default. Choose a kind of sound when it gets it wrong. |
| **VOICE** | A sound with one clear pitch: voices, animal calls, single tones and whines, up to about 1 kHz. |
| **ENGINE** | Engines, props and rich drones, where many partials rise and fall together. |
| **TONE** | Sirens, whistles and feedback, or a whine inside noise: follows the strongest partial at any height. |

Auto's pick is a measurement, and the ear sometimes disagrees with it. If the result sounds wrong (it wobbles, or jumps where the sound does not), choose the kind of sound here, or click another line or its tag in SCOPE.

If the reading you choose finds too little pitch in the sound to flatten by, the sound is flattened by Auto's pick instead, so it is never left untouched while one of the readings can follow it. SCOPE then draws the pick in cyan as the line in use, while the SOURCE button stays where you set it.

A sound's pitch can sweep very fast, but it does not jump, so a sudden jump in a reading (a step to another partial or octave, or a voice breaking into a growl) is smoothed over and the flattening never lurches. The exception is a sweep that snaps back and starts again, such as a yelping siren: there the jumps are real, and they are kept.

### LENGTH

LENGTH chooses between the cleanest result, which changes the sound's length, and one that keeps the sound's own timing.

| Length | What it does |
|---|---|
| **VARISPEED** | Flattens by changing the speed, like slowing and speeding a tape. The cleanest result: a fast sweep comes out as flat as a slow one, with nothing smeared and no warble. The sound's length changes, so what you hear runs ahead of or behind the input. The default. |
| **KEEP LENGTH** | Flattens the pitch and keeps the sound's own timing and length. Choose a character to suit the sound. |

**With VARISPEED the length changes.** The sound plays faster where it is below the target and slower where it is above, so the result is shorter or longer than the original. HIGH POINT never makes the sound longer, LOW POINT makes it longer, and CENTRE changes the length least. When the result is longer, the plug-in tells the host how much longer, so a render keeps the end.

Played to its end, a longer VARISPEED result plays out its end until the input is no longer silent; a shorter one has already finished, and the input comes back when the original would have ended.

A shorter result also moves through the sound faster than the input does, and a longer one slower. So if a different file starts exactly like the learned one and then goes its own way, a moment of the learned sound's later material may be heard before the plug-in lets go.

**KEEP LENGTH** flattens exactly as VARISPEED does, then moves every moment back to where it was in the original without touching its pitch, so the result is just as flat and the length is the original's. LENGTH in the readouts then shows the same length twice. The flattened sound lines up with the input moment for moment, so it never plays past what has been checked against the learned sound. It takes longer to render than VARISPEED.

<img src="docs/keep-length.png" alt="The readouts with KEEP LENGTH on: LENGTH 17.22 S to 17.22 S and FLAT ON G#6 +36" width="474">

### CHARACTER

CHARACTER is how the length is brought back with KEEP LENGTH, to suit the sound. Under VARISPEED it is dimmed and keeps its setting.

| Character | Use it for | What it does |
|---|---|---|
| **HARMONIC** | Sounds that are mostly tone: sirens, drones, engines, pads. | Brings the length back with nothing singled out. The default. |
| **TRANSIENTS** | Sounds with hits in them: ricochets, impacts, anything percussive. | Keeps each hit sharp and in place, unstretched, and makes the time up just after it. |
| **VOICE** | Voices, creatures and animal calls. | Keeps the voice's own size and character. Flattening by speed alone makes a slowed voice sound bigger; VOICE keeps it the size it was, leaving the pitch alone. |

## About and updates

Click **?** at the top right for the About window, with the version, the credits and the licence. CHECK FOR UPDATES asks GitHub whether a newer version is out.

<img src="docs/about.png" alt="The About window: PITCH FLATTENER, SAMMYJS / PITCH FLATTENING FOR SOUND DESIGN, the version and build date; CREATED BY Samuel Justice with sweetjusticesound.com and sam@sweetjusticesound.com; UPDATES with the CHECK FOR UPDATES button; and CREDITS & LICENSE" width="500">

When the window opens, Pitch Flattener asks GitHub, at most once a day, whether a newer version is out. If there is one, it offers it once per host session: DOWNLOAD opens the Sammy J's Plugins page, with what's new and the installer, LATER closes the offer, and SKIP THIS VERSION does not offer that version again. Offline, nothing happens.

<img src="docs/update.png" alt="The update offer: PITCH FLATTENER 3.1.0 IS AVAILABLE, You have 3.0.0, with DOWNLOAD, LATER and SKIP THIS VERSION" width="624">

## In the host

**The delay.** The output is always the input delayed by a fixed time, whether the flat version or the input itself is playing, and bypass is delayed the same, so switching never shifts the audio in time. The plug-in reports the delay, so hosts that compensate delay line the result up with the original. It uses that time to find the recording, and check it, before the audio reaches the output. The delay is 0.4 s at ordinary block sizes, longer for very large ones (about 1 s for a block of 32768 samples at 48 kHz). DELAY at the top of the window shows the figure in use.

**Saved with the session.** The learned sound goes with the plug-in's settings, together with its hand corrections, the controls and the chosen view. When the session is reopened the window shows ANALYSING for a moment and is then ready, with no need to learn again. The audio is stored compressed without loss, up to 30 MB of it. A larger sound is saved only as a reference, which works only while the application that holds it is still running (another copy of the plug-in there can still find it); after that it has to be learned again.

**Other copies of the plug-in use the same sound.** A copy made from the same settings, such as the one a host builds for a render or a transfer, or another rack slot given the same settings, picks up the learned sound at once when the application already has it, and otherwise rebuilds it from the saved audio (ANALYSING, then ready). That is why spotting or bouncing a sound from a sound library's DSP rack comes out flattened, even though the host does it with a fresh copy of the plug-in.

**Automation.** TARGET, NOTE, AMOUNT, SOURCE, LENGTH and CHARACTER are host parameters, saved with the session and open to automation. The host lists LENGTH as Keep Length. A change renders the flat version again in the background.

**Rendering offline** works: when the host renders faster than real time, the plug-in waits (for a limited time) for its own work in progress instead of running ahead of it, so a bounce matches a real-time pass. It also notices when a host renders a file through it as fast as it can without saying so, and waits in the same way. If a wait ever gives up, the guidance bar says the bounce used the previous version and asks you to bounce again.

**The sample rate must match.** The flattened sound plays only at the sample rate it was learned at. At another rate the window says WRONG SAMPLE RATE and the audio passes through: set the session back to the rate it was learned at, or learn the sound again.

<img src="docs/other-rate.png" alt="The display with the magenta WRONG SAMPLE RATE banner, and the guidance bar saying LEARNED AT 48000 HZ: THE SESSION IS AT 96000 HZ" width="956">

**Mono and stereo.** A stereo sound on a mono track plays as the two channels mixed; a mono sound on a stereo track plays on both.

**Loud sounds stay under full scale.** If the flattened version would peak over -0.1 dBFS, it is turned down as a whole to fit.

The full reference manual, with every control in depth, is a PDF: [Pitch Flattener reference manual](docs/Pitch-Flattener-Reference-Manual.pdf).

## The diagnostic log

Pitch Flattener writes what the host asks of it, and how each pass went, to a text file:

- macOS: `~/Library/Logs/SammyJ/PitchFlattener.log`
- Windows: `%APPDATA%\SammyJ\Logs\PitchFlattener.log`

It starts afresh once it passes 4 MB, keeping one older copy. It is the file to send with a problem report.

When the input comes close to the learned sound without matching it, the plug-in also saves the two stretches it compared, the input and the learned sound, as WAV files in a **PitchFlattener captures** folder next to the log, so the difference can be heard. It saves at most three such pairs each time the application runs, and the folder keeps the newest three.

## System requirements

- macOS 11 or later (Apple Silicon and Intel): VST3, AU and AAX
- Windows 10 or later (64-bit): VST3 and AAX

## Building

### Prerequisites

- CMake 3.15 or higher
- Xcode Command Line Tools (macOS) or Visual Studio 2022 (Windows), with C++20
- JUCE 8.0.8 at `../SDK/JUCE` and Rubber Band 4.0.0, built as a static library, at `../SDK/rubberband-4.0.0`, relative to this folder
- The UI fonts in `Resources/Fonts`, and the update check from `../common`

### Build instructions

From the repository root:

```bash
cmake -S pitchflattener -B pitchflattener/build -DCMAKE_BUILD_TYPE=Release -DPITCHFLATTENER_BUILD_TESTS=ON
cmake --build pitchflattener/build --config Release
pitchflattener/build/PitchFlattenerCoreTests
pitchflattener/build/PitchFlattenerTests_artefacts/Release/PitchFlattenerTests
```

The bundles land in `pitchflattener/build/PitchFlattener_artefacts/Release/{AU,VST3}`, and are also copied to your plug-in folders after the build; add `-DPITCHFLATTENER_COPY_AFTER_BUILD=OFF` to skip that. Add `-DSAMMYJ_AAX=ON` to build AAX as well, with the AAX SDK bundled with JUCE or the one at `-DAAX_SDK_PATH=<folder>`. An unsigned AAX loads only in a developer build of Pro Tools. On macOS, `./build.sh` in this folder builds, signs and installs the VST3 and AU in one go.

`PitchFlattenerCoreTests` checks the pitch readings, the flattening and keeping the length on made-up sounds whose pitch is known (the figures under Measured, below). On macOS, `Tests/build_core_tests.sh` builds and runs it without CMake. `PitchFlattenerTests` checks the rest: finding the learned sound in the input, the engine driven through real audio blocks, the processor as a host sees it, and the window. `--png <folder>` writes pictures of the window in every state (the pictures on this page come from it), and `--sound <file>` learns that audio file for them.

### Measured

`PitchFlattenerCoreTests` makes sounds whose pitch moves in a known way, flattens each, and measures the result with a pitch meter that shares nothing with the plug-in's readings. "Travels" is how far the measured pitch moves over the whole sound, with the outer 5% of readings left out. These are the figures it prints.

With VARISPEED and SOURCE on AUTO:

| Sound | Reading Auto picked | Pitch travels before | After |
|---|---|---|---|
| A pass-by: a rich tone falling 7 semitones through the middle (4.00 s, flattened to its high point: 3.32 s) | Tone | 6.99 st | 0.00 st |
| A siren: a tone wailing between 700 and 1700 Hz | Tone | 15.17 st | 0.00 st |
| An engine run-up: a harmonic series climbing from 60 to 200 Hz | Voice | 19.60 st | 0.07 st |
| Vibrato: a voice-like tone wobbling a semitone at 6 Hz (flattened to its centre) | not printed | 0.91 st | 0.10 st |

- **A voice that breaks into a growl**: a scream rising 5.8 semitones, then a growl whose reading leaps far below it. The reading spans 44.44 semitones; the line used spans 5.77, with 2 leaps taken out, and the length goes from 4.00 s to 3.87 s rather than being stretched out of shape.
- **Several sounds**: two falling calls with half a second of silence between them. The first comes out flat at E4 and the second at C5, each on its own high point, both travelling 0.00 st.

With KEEP LENGTH:

- **The pass-by with a click every half second**: the pitch travels 0.12 st, the length is exactly the original's, and every click lands within 0.5 ms of where it was.
- **VOICE character**, on a falling voice whose formant stays at about 1200 Hz: near the end the formant sits at 1208 Hz in the sound, 1796 Hz with HARMONIC (moved up with the pitch), and 1173 Hz with VOICE (put back). The pitch travels 0.12 st.
- **TRANSIENTS character**, on a tone falling 19 semitones with hard clicks on it. Click sharpness (the share of the energy around a click that lies in the click's own few milliseconds): 0.85 in the sound, 0.47 after flattening by speed alone, 0.37 with HARMONIC, 0.46 with TRANSIENTS. Level just before a click, against the click: -7.9 dB by speed alone, -3.9 dB with HARMONIC (smeared ahead of the click), -8.2 dB with TRANSIENTS.

The same tests check that flattening to the high point never makes the sound longer, that the low point makes it longer, that the centre keeps a vibrato's length within 2%, that half the amount leaves half the movement, that a chosen note is hit by every sound in a recording, that a whine falling an octave and a half in 0.15 s in noise is followed, that a hand correction moves the result by the amount it says, and that noise and silence are left alone. All 67 checks pass.

`PitchFlattenerTests` drives the engine with real audio blocks and checks what comes out. What it plays, and what comes out:

| Played into the plug-in | What comes out |
|---|---|
| The learned file, from the start or from the middle | The flattened sound, from the matching moment. |
| The same file 6 dB louder | The flattened sound 6 dB louder, sample for sample. |
| The same file fading out by 60 dB over its last 1.5 s | The flattened sound fading with it, within 1 dB. |
| 0.2 s of the sound, then another tone | Nothing flattened is heard: the input passes bit for bit. |
| The sound with another sound layered 14 dB under it | The input, untouched. |
| A copy resampled 2% faster, or a semitone higher; a polarity-inverted copy; a copy with a DC offset | Not found. |
| The stereo file with its channels swapped | The input, untouched. |
| Another file of the same hum the learned recording opens with | The input, untouched. |
| A different steady tone at the pitch of a learned held note | The input, untouched. |
| Two sounds learned with room tone between, the player stopped in the gap | The output stops too. |
| The next file straight after a sound whose result is longer | The next file at once, not under the end of the result. |
| A host reset part way through, then silence | Silence. |
| 5 s of unrelated noise | Searched 6 times, not continuously. |
| The first 2 s of the sound, then silence (VARISPEED, shorter result) | The flattened sound stops at the input's cut; the last moment heard is the sound's 2.046 s. |
| The same with KEEP LENGTH | Nothing past the checked input is played. |
| The learned file delayed by 0.3 or 0.5 of a sample, or by 4.25 samples | Matched and flattened from its first sample, none of it dry. Left over after a plain level: -20.3, -16.0 and -21.8 dB; after the short fit: -33.5, -31.6 and -34.7 dB. |
| The learned file through linear interpolation at the same rate, or a gentle low-pass at 12 kHz | Matched and flattened from its first sample, none of it dry. Left over after a plain level: -19.9 and -25.5 dB; after the short fit: -62.7 and -61.7 dB. |
| A dual-mono copy of a stereo learned sound | The input, untouched. |
| A fresh copy of the plug-in, given the sound by its settings, rendering flat out without telling the plug-in | The whole file flattened, from the right sample. |

All 516 of its checks pass, including saving and reopening the learned sound, the window's states and the pictures on this page.

## Credits

Created by Samuel Justice, Creative Sound Supervisor at [Sweet Justice](https://www.sweetjusticesound.com).

- Built with [JUCE](https://juce.com), Raw Material Software Limited.
- Time stretching for KEEP LENGTH: [Rubber Band Library](https://breakfastquay.com/rubberband/) (GPL / commercial).
- UI font: [Azeret Mono](https://github.com/displaay/Azeret), The Azeret Project Authors, SIL Open Font License 1.1.
- Pitch tracking with thanks to Ben

## License

MIT License. See [LICENSE](LICENSE) for details.
