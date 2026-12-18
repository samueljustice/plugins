# Swooshbuckler

A whoosh-making rig by **Samuel Justice**. Drop in up to ten sounds, press play, and Swooshbuckler rides the faders across them so the layers swell, pass by and fall away. You get a steady stream of doppler passes, swells, hits and tails. Arm the tape and it records every one into a single file, skipping the silence.

Swooshbuckler is a standalone app for macOS and Windows, and also a VST3 plug-in (both platforms), an Audio Unit (macOS) and an AAX plug-in for Pro Tools. It plays in Mono, in Stereo, or in a surround room up to 7.1.4, with every pass flying through the room: see [Surround](#surround).

It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

The full reference manual, with every control in depth, is a PDF: [Swooshbuckler reference manual](docs/Swooshbuckler-Reference-Manual.pdf).

## Start here

1. **Drop sounds into Tracks**, or click the drop zone to browse. Anything works: cloth, air, engines, animals, metal, voices. Each file gets its own looping track. Swooshbuckler finds the separate sounds in it, guesses what type of sound it is, and sends it to Bus A, Bus B, Stowaway or the Hits.
2. **Press Play.** With **Auto Ride** on (it is by default), every track's fader moves by itself at its own speed. When the layers swell together you get a whoosh.
3. **Shape it** with Energy, Rate and Chaos, or try a preset or **Randomise**.
4. **Arm the tape** (Arm). It records whenever there's sound and skips the quiet stretches. Click again to stop and close the file.
5. Missed a good one? **Last 60 s** saves the last minute, even if the tape wasn't armed.

Hold **Swell**, the space bar or any MIDI note to push every fader up at once. Press **Throw** (or the F key) for one whoosh on demand, with the rig playing or stopped.

### Starting points

- **Whoosh straight away:** a couple of Energy Beds on Bus B and one or two growls or tones on Bus A. Add impacts for punctuation.
- **A steady stream of energy:** "Steady Energy" or "Gentle Breeze": a shallow ride (Energy 20% and 14%) and slow passes.
- **Jets and vehicles going by:** "Jet Passes": dramatic doppler (90% on Bus A) on fly-bys. For any single object going by (a jet, a car, a creature's call), set that bus's Pass to Fly-By, so each sound is heard once, at one pitch.
- **Monster passes:** "Monster Swells" (Pitch −7 st, deep swells, plenty of Low End), or lower Pitch, raise Low End and Bend, and slow the Rate yourself.
- **Fast and busy:** "Fast and Furious": short passes (Rate 2.4 s) and Chaos at 70%.
- **Sparkle and magic:** "Magic Dust": pitched up 7 semitones, heavy Swirl and a lot of Space.
- **Impacts:** "Heavy Hits". For tight synced hits, put two or three impacts on Hits, turn on Sync Hits and raise Boost.
- **Weight underneath:** "Sub Under Jets" or "Deep Quake" with a low rumble loaded. For debris trailing each pass, "Debris Wake"; for three things in the air, "Three Movers". See [Stowaway](#stowaway).
- **Every layer moving like one sound:** make that sound the [Master](#the-master-track) and set Ride Mode to Follow Master.
- **Single whooshes, one at a time:** stop the rig, arm the tape and press Throw for each one.
- **A hundred of the sound you have:** [Render Variations](#render-variations).

## How the window is laid out

The header runs along the top. Under it are **Tracks** on the left and **the sea** on the right. Then a row of **Ride**, **Bus A** and **Bus B**; then **Hits** and **Output**; and along the bottom **Stowaway** and **Modulation**, with a hint and message line under them.

<img src="docs/screenshot.png" width="1520" alt="The whole Swooshbuckler window in a 7.1.4 room: the header with Follow Host, Stop, New, undo and redo, the preset box, A, Randomise, the roll arrows and star, the tape, Last 50 s, Variations, Takes and Settings; Tracks with four lanes on the left and the sea with comets, the moon and the plan of the room on the right, the room strip under it; then Ride with the Swell button, Bus A and Bus B with their wheels; then Hits with its gate lamp, Where It Lands and seven knobs, and Output with the Peak Tremolo, Space, Inflate, Push, Ceiling, the speaker meters, GR, Out and Trim; and along the bottom Stowaway folded and the four modulator cards">

- **A** [About and updates](#about-and-updates)
- **1** [Header bar](#header-bar)
- **2** [Presets and Randomise](#presets-and-randomise)
- **3** [Recording](#recording)
- **4** [Render Variations](#render-variations)
- **5** [Takes](#takes)
- **6** [Settings](#settings)
- **7** [Tracks](#tracks)
- **8** [The sea](#the-sea)
- **9** [Morph pad](#morph-pad)
- **10** [The room strip](#the-room-strip)
- **11** [Ride](#ride)
- **12** [Bus A and Bus B](#bus-a-and-bus-b)
- **13** [Hits](#hits)
- **14** [Where a hit lands](#where-a-hit-lands)
- **15** [Output](#output)
- **16** [Output EQ](#output-eq)
- **17** [Stowaway](#stowaway)
- **18** [Modulation](#modulation)
- **19** [Wiring](#wiring)

### Where each sound goes

```
 Tracks ─┬─> Bus A (tonal, crackle, mixed) ─────────┐
         ├─> Bus B (beds, air)  <── ducked by A ────┤
         ├─> Stowaway (rumble) ─────────────────────┼─> Output ─> tape
         └─> Hits (impacts) <── gate opens on A + B ┘
```

Tracks loop your sounds and the ride moves their faders. Each track's sound type decides which bus it plays on. Bus A and Bus B turn their tracks into doppler passes, and when Bus A gets loud it ducks and darkens Bus B, so the two don't pile up. The hits land on the biggest moments, and Output adds space, loudness and a limiter before the tape. The brass arrows between the sections show this flow, and a strip along the bottom of each panel shows the last 3 seconds of what it sends on.

### Using the controls

Every knob is a ship's wheel with a sand pointer, and under it its name and its value, always in its own units. The ring around the wheel fills with the value in its section's colour. Every control has a tooltip: rest on it and it tells you its name and what it is set to, and a moment later the whole explanation.

- **Drag** a wheel to turn it, **double-click** to reset it, and **right-click** it (or Alt-double-click) to type a value in its own units.
- A control drawn hollow, with a dashed edge, can be set but does nothing until something else is switched on. One showing a chain link is following another control.

The window resizes from its bottom right corner and keeps its shape, from 85% up to 200%. It opens at the size you left it.

### What is behind a wheel

<img src="docs/images/layer-swirl.png" width="476" alt="Bus A turned over to what is behind Swirl, with Tape Flanger chosen">

The front of the window keeps to one knob for one idea. Five controls have more behind them, and each carries a **notch**, a small turned corner at its lower left: **Swirl** and **Filter** on each bus, **Rate**, and the **Swell** button. The notch is filled once something behind it has been changed.

**Double-click the wheel**, or click its notch, and its panel turns over to what is behind that one control (Swell opens from its notch, since a press already swells). **Reset** puts the layer back as it starts; **Back** or **Esc** closes it. **Shift-double-click** resets a wheel with a notch.

The layers: [Faders Together](#faders-together) behind Rate, [Auto Swell](#auto-swell) behind Swell, and on each bus [what is behind Swirl](#what-is-behind-swirl) and [what is behind Filter](#what-is-behind-filter).

## Header bar

The transport, the presets and the tape, from left to right. Settings is at the far right.

<img src="docs/images/header.png" width="1520" alt="Header bar">

| Control | What it does |
|---|---|
| **Follow Host** (plug-in only) | On (the default): the rig plays and stops with your DAW's transport. Off: only Play starts and stops it. |
| **Play / Stop** | Starts and stops the whole rig. Stop lets the echoes, the passes in flight and Space ring out, so a take ends with its tail and not a cut. |
| **New** | A new session: empties the tracks, puts every control back and removes every wire. One **Undo** brings it all back. |
| The middle group | Undo and redo, the [presets](#presets-and-randomise), A / B, Randomise and the roll history. |
| The right-hand group | The tape and **Last 60 s** ([Recording](#recording)), **Variations** ([Render Variations](#render-variations)), **Takes** ([Takes](#takes)) and **Settings** ([Settings](#settings)). The title opens [About](#about-and-updates). |

A status line along the bottom of the window shows a hint and the latest message.

## Tracks

This is where your sounds live: up to ten files, each on its own looping lane. Four lanes are in view at once; with more, the list scrolls.

<img src="docs/images/tracks.png" width="840" alt="Tracks">

### Loading sounds

- Drag audio files anywhere onto the window, or click the drop zone to browse. Each file takes the next empty track; drop one onto a lane to replace its sound.
- Swooshbuckler reads WAV, AIFF, FLAC, OGG and MP3, and on macOS also CAF and M4A. Each track is levelled automatically, so quiet and loud files sit at similar levels.
- Every sound plays from its mono sum, which is what a doppler pass needs: one point that moves. A stereo bed on Bus B keeps its width (see [Stereo beds](#stereo-beds)).
- Swooshbuckler finds the separate sounds in a file and guesses its type from the audio and the file name: "hit", "boom" and "slam" suggest an Impact, "wind", "drone" and "rain" an Energy Bed, "whoosh", "cloth" and "sword" Air / Swish. Naming your files well gets better guesses.

### A track lane

<img src="docs/images/track-lane.png" width="816" alt="A track lane">

| Part | What it does |
|---|---|
| **Name** | Named after its sound type until you rename it (double-click). |
| **Bus tag** | Where the track plays. See [Choosing the bus](#choosing-the-bus). |
| **Star** | Makes this track the [Master](#the-master-track). |
| **Type badge** | The sound type. Click it to change it, or choose **Auto** to go back to the guess. |
| **Skip Silence** | On (the default): the gaps between the sounds are skipped, so a recording full of pauses becomes a steady source. Off: the whole file loops, silence and all. |
| **Fader** | The track's level (default −2.1 dB). With Auto Ride on, how high the ride can take the track. |
| **Semitones / Cents** | The track's own pitch, up to 24 semitones either way, added to the Ride's Pitch. Drag up or down on a box; double-click to reset. |
| **Vari** | On (the default): like tape, up an octave also plays twice as fast. Off: the pitch changes and the speed stays. |
| **M / S / x** | Mute, solo and remove. |
| **Waveform** | The yellow **flag** marks where the track starts playing. Click or drag to move it; double-click to put it back. The line across it traces the track's level over the last 8 seconds. |

**Two takes of one sound:** load the same file on two tracks and detune one by 10 to 20 cents with Vari off, for a thicker, chorused layer. **Keep a hit's timing but change its size:** pitch an impact down with Vari off and it lands on the same beat, just heavier.

### Sound types

| Type | What it's for | Plays on |
|---|---|---|
| Tonal Content | Sounds with a pitch or a voice: growls, squeals, creatures, tones. | Bus A |
| Crackle | Busy, broken-up texture: fire, debris, sparks. | Bus A |
| Rumble | Low end: sub, thunder, rumble. | Stowaway while it is on and its Mode is Sub, otherwise Bus A |
| Mixed Content | A bit of everything, or no single clear type. | Bus A |
| Energy Bed | Steady sound with body: wind, drones, engines, rain. | Bus B |
| Air / Swish | Air movement: swishes, cloth, flaps, sword swings. | Bus B |
| Impact | Hits and transients. | Hits |

### Choosing the bus

A track plays on the bus its sound type picks until you say otherwise. Click the **bus tag** on its lane (or right-click the lane and open **Plays On**) and choose:

- **Auto**: the bus the type picks, as in the table above. This is the default.
- **Bus A**, **Bus B**, **Hits** or **Stowaway**: the track plays there whatever its type. Choosing Stowaway switches it on; if Stowaway is switched off later, its tracks wait silent.

The type and the name stay as they are, so a growl can sit under the beds on Bus B, or a swish can go through the hits, and still be called what it is.

### The Master track

<img src="docs/images/track-master.png" width="816" alt="The Master star and a bus chosen by hand">

One track can be the **Master**: the sound you want everything else to move like. Click the **star** on its lane. Swooshbuckler reads how loud, how high and how bright that sound is over its length, and three things use it:

- **Follower modulators.** A [Follower](#modulation) can follow **Master**, **Master Pitch** or **Master Brightness**. Wire it to any knob and that knob moves with the Master sound: Bus B's Filter opening as the Master gets brighter, Space growing as it gets louder, another track's Semitones rising with its pitch.
- **Match Pitch to Master.** Right-click a pitched track's lane and choose **Match Pitch to Master**: its Semitones and Cents are set so it sits at the Master's pitch. A sound with no clear pitch (wind, noise, a hit) is left alone.
- **Follow Master**, a choice of **Ride Mode** in the [Ride](#ride) panel: every other track swells with the Master's loudness instead of its own slow wave. Raise Energy for layers that vanish between its swells.

### Hit sync view

When **Sync Hits** is on in the Hits section, every track on Hits slides so the hit it fired last sits on a shared red dashed line. If a track reads "no hits found", turn its Skip Silence off: the whole file then fires as one hit.

## The sea

The sea at the top right pictures what the rig is sending out, so you can see the passes you hear.

<img src="docs/images/sea.png" width="652" alt="The sea">

- **The waves** are the output's spectrum, lows on the left and highs on the right.
- **Each doppler pass** is a comet in its bus's colour (coral for Bus A, turquoise for Bus B), closer the closer the pass and brighter the louder it is. A thrown whoosh is a brighter comet in brass.
- **Stowaway** shows in kelp green, by its Mode: the swell lifts in Sub, a trail lies behind Bus A's comet in Wake, a third comet flies in Fly, and a lantern glows in the middle in Dry.
- **A hit** fires a short cherry glow along the horizon and a ring widening on the water.
- **The moon's** halo warms and widens while the limiter is holding the output down.
- **Click the water** for a short swell, and a ripple where you clicked.
- **The room strip** along its foot holds the surround room's controls: see [The room strip](#the-room-strip). **Morph** (top right) shows the [morph pad](#morph-pad).

## Morph pad

The morph blends Bus A into Bus B, so the two sounds trade tone and pitch rather than just crossfading: a growl turning into a wind.

<img src="docs/images/morph-pad.png" width="652" alt="Morph pad">

Click **Morph** over the sea to show the pad, then switch the morph on with **On**. The Morph button only shows and hides the pad; the morph keeps running when the pad is hidden.

- **Blend / Glide / Cross** pick the mode.
- **The dot**: left is Bus A and right is Bus B in every mode. Up and down depends on the mode. **Click or drag** to move it, **double-click** to put it back in the middle.

| Mode | What it does | Bottom | Top |
|---|---|---|---|
| **Blend** | Morphs the tone of A into B's. | **Mix**: both sounds' pitches stay audible. | **Fuse**: one fused hybrid texture. |
| **Glide** | The pitches inside the sound slide from A's to B's. | **Move**: the character moves with the pitch. | **Shape**: the character stays put while the pitch moves. |
| **Cross** | A vocoder: one bus played through the other's tone. | **B thru A** | **A thru B** |

- **Wander** (the play button at the top right) moves the dot along a shape by itself, so the morph keeps moving. The slider sets how fast, from a slow drift to busy; the menu picks the shape: **Lorenz** (the default, a chaotic loop that never repeats), **Cherries**, **Figure Eight**, **Rose**, **Circle** or **Butterfly**.

The morph's switch and its wander belong to your session: presets and Randomise leave them alone.

### Ropes: morphing two single sounds

<img src="docs/images/morph-rope.png" width="1500" alt="A rope from the morph to a track">

Each side of the morph listens to its whole bus. To morph one particular sound instead, **drag the rope** from the **A** or **B** handle under the pad and drop it on a track's lane.

A roped side is that one track; the rest of its bus plays on unmorphed. A rope reaches any track, the hits included, and the result still flies with the buses' passes. Double-click a handle to let its rope go.

To morph a growl into a wind, rope side A to the growl and side B to the wind, switch the morph on and let the dot wander. Everything else keeps playing around them.

## Ride

This is where the whooshes come from. Riding the faders is the job Swooshbuckler takes off your hands: with Auto Ride on, each track's fader rises and falls at its own speed, so the layers swell, overlap and fall away.

<img src="docs/images/ride.png" width="404" alt="Ride">

| Control | Range (default) | What it does |
|---|---|---|
| **Swell** | button | Hold it to push every track's fader up to its full level, over the ride; let go and the ride takes over again. The space bar, a MIDI note (Keys on Swell) and a sustain pedal do the same. |
| **Throw** | button | Throws one whoosh now. See [Throw](#throw). The F key does the same. |
| **Auto Ride** | on / off (on) | The faders move by themselves. Off: each fader stays where you set it, and the passes do the moving. |
| **Ride Mode** | Faders Apart / Faders Together / Follow Master (Faders Apart) | **Faders Apart**: each fader on a slow wave of its own, so the swells overlap and never repeat exactly. **Faders Together**: one repeating swell for all; see [Faders Together](#faders-together). **Follow Master**: every track swells with the [Master track](#the-master-track). |
| **Energy** | 0–100% (35%) | How deep the ride dips the faders between swells, down to silence at 100%. |
| **Rate** | 25 s to 1.9 s (6.4 s) | How fast the faders move: the readout is the time of one rise and fall. It also sets how long each doppler pass lasts. |
| **Fill** | 0–100% (15%) | Long, soft echoes on each track, so the sound hangs on into the dips of the ride and the gaps of gappy sounds. |
| **Chaos** | 0–100% (40%) | How unpredictable it all is. At 0% the rides and passes repeat in a steady pattern. Higher: each swell and each pass gets its own size, speed, closeness and direction, and tracks jump about in their sounds. |
| **Pitch** | ±24 semitones (0) | Plays every track higher or lower, like changing tape speed: lower is also slower and heavier. |
| **Throw Length** | Rate, or 0.3–6 s (Rate) | How long a thrown whoosh lasts. Its peak is halfway through. Fully left it reads **Rate**: as long as the ride's own passes. |
| **Keys** | Swell / Pitch / Throw (Swell) | What MIDI notes do. See [Keys](#keys). |

**In the presets:** Energy is the depth of the swells: "Monster Swells" at 92%, "Fast and Furious" at 90% and "Deep Quake" at 85% against "Gentle Breeze" at 14% and "Steady Energy" at 20%. Rate runs from 2.4 s in "Fast and Furious" to 13 s in "Gentle Breeze" and "Deep Quake". "Monster Swells" pitches everything down 7 semitones, "Deep Quake" 5, and "Magic Dust" up 7. **Gappy recordings** (single swishes, takes with pauses) work best with Skip Silence on and a little Fill.

### Faders Together

<img src="docs/images/layer-together.png" width="404" alt="Ride turned over to Faders Together">

Faders Together gives the movement a structure: every track's fader rides the same repeating swell, each bus flies one pass to every swell, closest at its top, and with **Aim** on a hit lands there too. The faders, the passes and the hit arrive together, swell after swell.

Rate is then the length of one swell (6 s to 1.6 s), Chaos varies the swells but never the timing, and the top of the Ride panel counts down to the next top ("Peak in 1.2 s"). Double-click **Rate** for its own controls:

| Control | Range (default) | What it does |
|---|---|---|
| **Hit Every** | 1, 2, 3 or 4 Peaks (1 Peak) | Which tops get a hit: every one, or every second, third or fourth. It needs Aim on. |
| **Peak At** | 20–80% (50%) | Where in each swell its top falls. 50%: a build as long as the fall. 70%: a long build and a short tail. |
| **Stagger** | 0–100% (0%) | Fans the tracks in one after another, in track order, either side of the top. At 0% every fader peaks together. |

### Auto Swell

<img src="docs/images/layer-swell.png" width="404" alt="Ride turned over to Auto Swell">

Swell can fire itself, so the push comes without a hand on it. Click Swell's notch, or right-click Swell.

**Auto Swell** is Off, **On Peaks** (Swell is held just before each of Bus A's passes is closest, so every pass gets a push) or **On a Clock** (every 0.5 to 30 seconds, as **Every** says). **Hold** sets how long each push lasts, **Chance** how likely each one is, and **Loose** how far one On a Clock may wander from its place.

### Throw

<img src="docs/images/throw-keys.png" width="402" alt="Throw, Throw Length and Keys, with a throw on its way in">

**Throw** fires exactly one whoosh: a single doppler pass, the same on both buses, with a long approach, the peak as it goes by and a shorter tail. It plays your tracks through each bus's own Low End, Swirl, Filter and Drive, and with **Aim** on the hit tracks land on its peak.

- **While the rig plays**, the throw goes on top of the ride. **With the rig stopped**, you hear just that one whoosh and its tail: arm the tape and press Throw for single whooshes one at a time.
- **The peak is heard half a Throw Length after you throw**, and the Ride panel counts down to it, so you can place it against picture.

### Keys

The **Keys** menu at the top right of the Ride panel sets what MIDI notes do, so you can play the rig from a keyboard.

| Keys | What notes do |
|---|---|
| **Swell** | Any held note holds Swell. |
| **Pitch** | The held notes set the pitch, counted from middle C. A chord is dealt out over your tracks, so each layer gets its own pitch. |
| **Throw** | Every note throws one whoosh at that note's pitch. How hard you play sets how close and how loud it passes. |

## Bus A and Bus B

Each bus turns its tracks into a moving source: doppler passes that fly across the stereo field, swelling, brightening and bending in pitch as they go by. Bus A ("growls, tones, crackle, rumble - and the key for B") is the aggressive bus. Bus B ("air and beds, ducked and filtered by A") sits under it.

<img src="docs/images/bus-a.png" width="476" alt="Bus A">

<img src="docs/images/bus-b.png" width="604" alt="Bus B">

| Control | Default (A / B) | What it does |
|---|---|---|
| **Doppler** | 55% / 40% | How dramatic each pass is: how close it comes, and how much it swells and brightens as it goes by. |
| **Width** | 70% / 70% | How far each pass travels across the stereo field, from the middle to fully side to side (in a surround room, along its Flight Path). |
| **Bend** | 70% / 60% | How much the pitch rises on the way in and drops as the pass goes by, like a real fly-by, up to a race-car scream and drop. |
| **Low End** | 35% / 30% | Weight: a sub octave and low overtones that grow at the bus's loudest moments. |
| **Swirl** | 30% / 30% | Movement inside the sound: a phaser, then a flanger that sweeps as the passes come and go. See [What is behind Swirl](#what-is-behind-swirl). |
| **Filter** | 30% / 40% | Opens as each pass swells and closes in its tail, so the tails are dark and the peaks bright, like air rushing past. See [What is behind Filter](#what-is-behind-filter). |
| **Drive** | 12% / 0% | Saturation, from gentle thickening to a hard, flattened growl. |
| **Ducked**, **Filtered** (B only) | 35%, 30% | How far Bus A pushes Bus B down, and darkens it, at A's peaks. |
| **Pass** (title bar) | Bed / Bed | **Bed**: the passes overlap, so the bus keeps a steady level: for beds, air and long energy files. **Fly-By**: one pass at a time, a long approach, the peak at its closest and a shorter tail, so each sound is heard once, at one pitch: for a single clear whoosh, tones and sharp starts. |
| **Link** (B's title bar) | off | Bus B flies Bus A's passes, so the two move as one source, for one clean pass. Leave it off when B carries a bed that should keep moving on its own. |
| **Take Turns** (B's title bar) | off | The louder bus plays and the other ducks under it, so they trade places. Turn it on if the buses fight. |
| **Flight Path**, **Direction**, **Side** | Across, Random, Random | Where and which way the passes fly. See [Flight Paths](#flight-paths). |

How Bus B gets out of Bus A's way follows the Hits section's **Duck** box and **Return** knob.

**In the presets:** "Jet Passes" and "Sub Under Jets" push Doppler to 90% on A, "Debris Wake" to 85%; "Gentle Breeze" keeps both buses at 30%. "Magic Dust" is mostly Swirl (66% on A, 73% on B). "Monster Swells" gives Bus A 80% Low End and 40% Drive. "Jet Passes", "Monster Swells", "Fast and Furious", "Sub Under Jets", "Deep Quake" and "Debris Wake" put Bus A on Fly-By, and "Three Movers" both buses.

### Stereo beds

A wide ambience should stay wide. A stereo sound on **Bus B** with **Pass** on **Bed** keeps its width: as wide as the file at Doppler 0%, folding in towards the moving point as Doppler rises. Everywhere else a pass plays the mono sum: a fly-by is one point going past.

### What is behind Swirl

Double-click a bus's **Swirl** (or click its notch) to choose what kind of movement it is. The first box is its **Type**; the Swirl wheel is how much, whatever the Type. Each bus has its own.

| Type | What it is |
|---|---|
| **Phaser + Flanger** | Swirl as it starts out: the phaser, with the flanger coming in as you turn it up. |
| **Phaser** | The phaser alone, its notches sweeping through the middle of the sound. |
| **Flanger** | The flanger alone, its comb sweeping up as each pass comes close and back down as it leaves. |
| **Tape Flanger** | A second copy of the bus that can run ahead of the first as well as behind it, so the two pass through zero, as two tape machines drifting past each other do. |
| **Doubler** | One delayed copy of the bus that wanders a little, for a thicker sound. |

Phaser + Flanger, Phaser and Flanger share **Feedback** (−100 to +100%, +55%: more is a stronger, more ringing colour), **Speed** (0.1× to 8×), **Depth** and **Follow** (100%: it opens and closes with each pass; 0%: it sweeps by itself).

The Tape Flanger has its own controls: **Motion** (With the Pass puts it through zero in the middle of every whoosh, with no hands; On Its Own, By Hand or With the Filter), **Invert**, **Depth**, **Rate**, **Feedback**, **Wobble**, and **Varispeed**, a lean on the second machine that springs back to the middle. The Doubler has **Wave**, **Thicken**, **Spread**, **Delay**, **Wander**, **Rate** and **Feedback**. Each is explained in the reference manual and in its tooltip.

While Swirl's layer is open, a plate above the bus shows what the swirl is doing as you play: for the Tape Flanger you can watch the copy go through zero in the middle of each whoosh.

<img src="docs/images/flanger-view.png" width="888" alt="The plate over Bus A showing its Tape Flanger: the copy against the dry over the last four seconds, and the comb it makes now">

### What is behind Filter

Double-click a bus's **Filter** (or click its notch) to change what kind of filter rides the passes and give it a rhythm of its own. The Filter wheel stays how much.

<img src="docs/images/layer-filter.png" width="476" alt="Bus A turned over to what is behind Filter">

| Control | Range (default) | What it does |
|---|---|---|
| **Type** | Low Pass / High Pass / Band Pass / Notch (Low Pass) | **Low Pass** closes in the tail. **High Pass** thins the tail and lets the low end back as the pass swells. **Band Pass** and **Notch** move a band, or a notch, up as the pass swells and down in its tail. |
| **24 dB** | on / off (off) | A steeper filter. |
| **Shape** | Sine / Triangle / Ramp Up / Ramp Down / Square / Random (Sine) | The shape of the filter's own rhythm. |
| **Closed At** | 20 Hz–2 kHz (170 Hz) | Where the filter sits in the tail of a pass. |
| **Resonance** | 0–100% (0%) | A peak at the edge of the filter. |
| **Follow** | 0–100% (100%) | 100%: it opens with each pass. 0%: it stays put and the Filter wheel is a plain cutoff. |
| **Sweep** | 0–100% (0%) | How far the filter's own rhythm moves it, up to three octaves either way. |
| **Rate** | 0.05–20 Hz (1 Hz) | How fast that rhythm runs. |

While Filter's layer is open, a plate above the bus draws the filter moving with the whoosh, over the bus's own sound.

<img src="docs/images/filter-view.png" width="888" alt="The plate over Bus A showing its filter: the response curve, its travel, what the bus hears and the bus's sound behind">

What is behind Swirl and Filter is part of a look: presets and A / B hold it, and a preset that does not set it puts it back as it starts. Randomise and the dice leave it alone.

## Hits

Every Impact track plays here. The hits jump up and push both buses down out of the way, so each impact punches through the whoosh.

<img src="docs/images/hits.png" width="888" alt="Hits">

There are two ways of timing them:

- **Aim** (on by default): the hits are aimed at the peaks of the doppler passes, so the impacts land right where each pass is closest. Closer passes on a louder bus earn a hit more easily, against **Sensitivity**. The gate's own controls rest, and the lamp reads Aimed Hits.
- **The hit gate** (Aim off): the hits play only when the gate opens. The gate listens to Bus A and Bus B together.

| Control | Range (default) | What it does |
|---|---|---|
| **Gate** box | Peaks / Level / Jumps / Open (Peaks) | What opens the gate. **Peaks**: the loudest moments of the two buses. **Level**: any time they're louder than a level set by Sensitivity. **Jumps**: sudden rises, however loud or quiet. **Open**: no gate, the hits always play. |
| **Duck** box | Volume / Darken / Mids (Volume) | How a ducked bus gets out of the way: turned down, darkened, or only its crowded middle turned down. Bus B follows it too when Bus A ducks it. |
| **Sensitivity** | 0–100% (50%) | How easily the hits fire. Low: only the biggest moments. High: often. |
| **Boost** | −3 to +12 dB (+6 dB) | How loud the hits come in when they fire. |
| **Release**, **Hold**, **Floor** | 459 ms, 60 ms, Closed | With the gate: how long the hits tail out after it shuts, how long it stays open after the last trigger (longer stops it chattering), and how far it closes between hits. |
| **Duck** | Off, or down to −12 dB (−4.8 dB) | How far the hits push Bus A and Bus B down. |
| **Return** | Fast, or 20 ms to 1 s (Fast) | How fast ducked buses come back up. Slower is smoother, with less pumping. |
| **Sync Hits** | on / off (off), with Aim off | Every Impact track fires its next hit on one shared beat, so their transients line up into one big hit. See the [hit sync view](#hit-sync-view). |

**In the presets:** "Heavy Hits" fires often (Sensitivity 70%) and hits hard: Boost +10 dB, a longer Release (687 ms) and Duck at −9.6 dB. "Monster Swells" boosts by +9 dB and ducks by −8.4 dB. "Gentle Breeze" brings the hits in at 0 dB.

### Where a hit lands

Where a hit is heard and how big it is, in the cherry-edged group named **Where It Lands**.

| Control | Range (default) | What it does |
|---|---|---|
| **Hit Position** | With the Pass / Front / Random (With the Pass) | **With the Pass**: the hit lands where the whoosh it belongs to is, and travels on with it, so a whoosh and its impact are one event in one place. **Front**: always in front of you. **Random**: each hit lands at a place of its own. |
| **Hit Spread** | 0–100% (20%) | How far a hit bleeds into the other speakers. At 0% it is a point where it lands; at 100% it is in every speaker alike. At Stereo, it is how wide a stereo hit is. |

At Mono both rest: every hit is in the middle.

## Output

The last stage before your speakers and the tape: shake the loudest moments, add space, make it louder and hold it under a ceiling.

<img src="docs/images/output.png" width="604" alt="Output">

At its left is the **Peak Tremolo**, a tremolo that shakes only the loudest moments, so the dynamics flutter where the whoosh is biggest.

| Control | Range (default) | What it does |
|---|---|---|
| **Peak Tremolo** | on / off (off) | Switches it. Its **Shape** is Sine (a smooth throb), Square (hard chops, like a helicopter) or Flutter (a random wobble, like wings or a loose flap); it **Shakes** Everything, Buses A + B (leaving the hits solid) or the Hits. |
| **Depth**, **Rate**, **Threshold** | −8.3 dB, 1.5–30 Hz (6.7 Hz), −4.7 dB | How far the level dips at the peak, from a slow throb to a buzzing flutter, and how near its peak the level has to be before it starts shaking. |
| **Space** | 0–100% (30%) | Echoes and a smooth, wide reverb around the whole mix, its tail growing as you turn it up. At the top it's a big wash that smooths out the swells. |
| **Inflate** | 0–100% (30%) | Louder and denser without new peaks, so quieter detail comes forward. The last 30% makes it harder and grittier. |
| **Push** | 0 to +15 dB (+3 dB) | How hard the mix drives into the limiter. It can't clip. |
| **Ceiling** | −6 to 0 dB (−0.3 dB) | The limiter's true-peak ceiling. For a delivery with a true-peak limit, set it 0.3 dB under the limit. |
| **GR**, **Out**, **Trim** | meters, and silence to 0 dB | How much the limiter is working, the level going to tape, and how loud you hear it. The tape records before Trim, so turning it down never makes a quieter take. |

If the gain reduction number is coral all the time, back off Push or raise Ceiling.

**In the presets:** Space is 70% in "Magic Dust", 55% in "Dry Rider" and 45% in "Gentle Breeze". Presets and Randomise leave Inflate, Push, Ceiling, Trim and the Peak Tremolo alone; the Output die rolls Space and, gently, Inflate and Push.

### Output EQ

One EQ for the whole mix, before the limiter, so the Ceiling holds whatever you boost.

<img src="docs/images/output-eq.png" width="604" alt="The Output EQ's graph over Bus B, with Output under it">

Click the **EQ** key in Output's title bar and a graph opens over Bus B, with the output's spectrum faint behind the curve.

**Drag** a handle for frequency and gain; the two cuts wait parked at the ends until you pull one in. The **mouse wheel** sets a bell's width, **double-click** flattens a handle, and **Flat** under the graph flattens them all.

| Handle | Range | Default |
|---|---|---|
| **Low Cut** | Off, or 20 Hz–1 kHz | Off |
| **Low Shelf** | 30–600 Hz, ±12 dB | 100 Hz, 0 dB |
| **Low Mid** | 40 Hz–16 kHz, ±12 dB, Q 0.3–8 | 300 Hz, 0 dB, Q 1 |
| **High Mid** | 40 Hz–16 kHz, ±12 dB, Q 0.3–8 | 3 kHz, 0 dB, Q 1 |
| **High Shelf** | 1–18 kHz, ±12 dB | 8 kHz, 0 dB |
| **High Cut** | 1–20 kHz, or Off | Off |

The EQ belongs to the session: presets, Randomise and A / B leave it as it is. It is applied to every file Render Variations writes.

## Stowaway

One extra bus beside Bus A and Bus B, for a layer that should not fly about with the others, or that should fly on its own: a sub, a trail behind each pass, a third mover, or a layer left untouched.

<img src="docs/images/stowaway.png" width="356" alt="Stowaway's plate, open"> <img src="docs/images/stowaway-folded.png" width="180" alt="Stowaway's plate, off and folded">

It starts switched **off**, its plate folded at the bottom left. A track gets there from its lane's bus tag (see [Choosing the bus](#choosing-the-bus)); Rumble goes there by itself while Stowaway is on and its Mode is Sub. To hear it straight away, load a low rumble and switch Stowaway on: it moves there and becomes the sub.

- **On / Off** is the switch beside its name. Off, Stowaway is silent and tracks sent to it wait unplayed.
- **Mode** decides what it is: Sub, Wake, Fly or Dry.
- **The chevron** at the right of the plate opens and folds it. Open, it shows its five knobs, **Follow**, **Low End**, **Filter**, **Drive** and **Width**, with its die and lock. The knobs read by the Mode in use; one that does nothing in that Mode rests.

| Mode | What it is for, and the preset that uses it |
|------|----------------|
| **Sub** | The low end under everything. **Sub Under Jets**: crossover 100 Hz, Follow 90%, a little Low End and Drive, under Bus A's fast fly-bys. **Deep Quake**: crossover 70 Hz, Low End 70%, Drive 45%, under slow, deep swells pitched down. Put on a rumble, or anything with weight. |
| **Wake** | A trail behind each of Bus A's passes. **Debris Wake**: Follow 100%, Width 85%, the Filter thinning its low end, with Bus A on Fly-By so every pass drags a trail. Put on debris, spray, rattle, a tail of air. |
| **Fly** | A third thing in the air. **Three Movers**: Follow 0% (its own time), Width 100%, with both buses on Fly-By. Put on another engine, a voice, a tone. |
| **Dry** | A layer that stays what it is. **Dry Rider**: Follow 60%, Width 100%, over buses with plenty of Swirl, Drive and Space. Put on a voice, a production sound. |

The Stowaway presets switch it on, but a preset never moves a track: in Wake, Fly and Dry, send a track there from its lane's bus tag. Until then Stowaway is on and silent, and the status line says so. The other presets leave the switch where it is.

### Sub

The mode Stowaway starts in: the low end under everything, planted in the middle. Whatever you send it, only its low end comes through: a full-range roar on Stowaway gives you its rumble and nothing else. **Follow** (70%) is how much the sub swells with Bus A's passes, from steady to rising and falling as far as Bus A does. **Low End** adds a note an octave below and overtones above it, which is what lets a small speaker hear the sub. **Filter** is the crossover, 40 to 250 Hz (120 Hz): how high the sub reaches. **Drive** thickens it and flattens its swell. Width is not used: a sub is mono.

### Wake

A trail behind Bus A. Stowaway is shut while a pass of Bus A's comes in and goes by, opens just behind it as Bus A falls away, and fades as the pass leaves, so every pass drags its own wake, on the side the pass is heading. **Follow** (70%) is how far the trail shuts between passes: at 0% it is a steady layer, at 100% silent until Bus A falls away. A throw leaves a trail too.

### Fly

A third mover. Stowaway's tracks fly their own doppler passes, one at a time, apart from Bus A's and Bus B's; how fast they come follows Rate and how much they vary follows Chaos. **Follow** (70%) is how closely its passes are tied to Bus A's: at 0% they keep their own time, at 100% the two go by together. In a surround room it has its own Flight Path, Direction and Side. A pass stands out more than the same sound on a bus: pull the track's fader down if its passes stand too far out.

### Dry

Riding only. Stowaway's tracks play at their faders and rides and skip everything else: no movement, no Fill, no Space. Use it for a layer that must stay exactly what it is: a voice, a production sound, a guide. **Follow** (70%) is how much of the ride they keep, from still at their faders to ridden as deep as any track. Low End and Drive are not used.

### The knobs in Wake, Fly and Dry

| Knob | Starts at | What it does |
|------|-----------|--------------|
| **Low End** | 0% | Adds a note an octave under the low band, and a low lift. Not used in Dry. |
| **Filter** | Open | A tilt. In the middle it is open; below, it darkens the sound; above, it thins its low end. The readout says what gets through: **Under 670 Hz**, **Open**, **Over 550 Hz**. |
| **Drive** | 0% | Thickens it. Not used in Dry. |
| **Width** | 100% | Wake: how far out the trail sits. Fly: how far across each pass travels. Dry: how wide a stereo sound plays, from mono to as wide as the file. |

The modes are matched in level, so changing the Mode changes what Stowaway does, not how loud it is.

## Modulation

Four modulators that move any knob you wire them to, so the sound keeps changing without your hands on it: Bus B reacting to Bus A, the room opening on every impact, a slow drift in pitch.

<img src="docs/images/modulation.png" width="1312" alt="Modulation">

They run along the bottom: **Mod 1** (lilac), **Mod 2** (sky blue), **Mod 3** (rose) and **Mod 4** (lemon). Each can be one of four types, picked from the upper menu on its card:

| Type | What it does | Knob |
|---|---|---|
| **LFO** | A repeating wave that swings each wired knob up and down: Sine, Triangle, Ramp, Square or Steps (a new random value every cycle). | **Rate**: one cycle every 20 s to 8 Hz |
| **Random** | A smooth random wander up and down, never the same twice. | **Rate**: as above |
| **Follower** | Follows the loudness of **Bus A**, **Bus B**, the **Hits**, **Stowaway** or the whole **Output**, or the [Master track](#the-master-track) (**Master**, **Master Pitch**, **Master Brightness**). Or where a bus is, not how loud: **Bus A Pass** and **Bus B Pass** rise to the top in the middle of each whoosh; **Bus A Filter** and **Bus B Filter** follow how open that bus's filter is. | **Speed**: slow and smooth to fast and jumpy |
| **Macro** | One knob that turns every knob it's wired to, each by its own depth. It's a host parameter, so you can automate it. | **Amount** |

Some ideas: follow **Bus A** with a wire on Bus B's Filter to make B react to A; follow **Hits** with a wire on Space to make every impact open up the room; put a slow Random on Pitch. Wire a Follower on Bus A Pass to Bus A's Swirl and the swirl comes in as each whoosh reaches its middle; wire a Follower on Bus A Filter to Bus B's Drive and Bus B bites as Bus A's filter opens.

The modulators and their wires belong to your session: presets and Randomise leave them alone, unless a preset of your own was saved with them.

### Wiring

Drag a modulator's jack onto any knob to wire it; one modulator can move several knobs.

<img src="docs/images/cables.png" width="1520" alt="Cables">

- **The jack** is the round socket at the top left of each card. Drop the cable on a knob to wire it; drag from the same jack again to wire more.
- You can wire every knob in Ride, Bus A, Bus B, Hits and Output, as well as Spread, Height, Hit Spread, Direction and Side, each track's **Semitones** box and the **Swell** button. Not the morph pad, the track faders, the Output EQ or the controls on a layer.
- Each wire leaves a **plug** on the knob's rim, and a ring in the modulator's colour showing how far it moves the knob.
- **Set the depth**: Cmd-drag the knob itself (Ctrl-drag on Windows), or drag the plug up or down, from −100% to +100%. New wires start at +50%. A negative depth draws its ring dashed and moves the knob the other way.
- **Right-click** a plug for Invert, set depths or Pull Out the Wire. **Clear** on a card pulls out all of its wires. **Cables** shows or hides the cables.
- Several wires on one knob add together. Wires move the sound but never the knob itself, so your DAW automation stays clean.

## Recording

The tape catches what you play, so you can keep riding the controls and listen back for the good ones.

- **The tape (Arm).** Click to arm. Everything you hear goes into one file until you click the tape again.
- **Skip Silence** (on by default, in Settings). The tape pauses while the output is quiet against its recent peaks and starts again, attack and all, when the sound comes back. A busy rig with a steady bed is recorded almost whole. Switch it off for one continuous take.
- **One File per Whoosh** (off by default, in Settings). The armed tape writes a separate file for each whoosh, so a session of riding leaves a folder of numbered whooshes and not one long take to cut up.
- **Markers.** WAV takes carry labelled cue points, so a long take arrives already spotted in tools that read them: **Pass A** and **Pass B** where a pass goes by at its closest, **Pass S** for Stowaway's own passes, **Throw** at the peak of a thrown whoosh, and **Hit** where a hit lands.
- **Last 60 s.** Swooshbuckler always keeps the last minute of output (or 3 or 5, by **Keep the Last** in Settings). Click it to save that, even if the tape wasn't armed. In a big room the button shows the length it holds ("Last 50 s").
- **File names** look like `Jet Passes_0007.wav`: the Take Name from Settings (or the preset's name), then a counter.

**Leave the tape armed** while you play with the controls: it only writes when there's sound. **Press Stop and wait for the tail** before you close a take: the echoes and Space ring out onto the tape. **Record at 96 or 192 kHz** if you plan to pitch the whooshes down later.

### Takes

Every recording of this run in one list, to hear, keep and drag out.

<img src="docs/images/takes.png" width="1520" alt="Takes">

Click **Takes** in the header to open the list, newest first: tape takes, whoosh files, Last 60 s saves and rendered variations, up to 20.

| Part of a row | What it does |
|---|---|
| Star | Keeps the take in the list. When the list is full the oldest take without a star leaves first. Leaving the list never deletes a file. |
| Waveform and name | Click to hear the take, over whatever the rig is doing; it is never recorded. **Drag the row** out to the Finder or Explorer, or straight onto a track in your DAW. |
| **Show**, Bin | Shows the file in the Finder or Explorer, or moves it to the trash. |

## Render Variations

This is where the time is saved. Spend twenty minutes dialling in a sound you like, then ask for 100 of it: the same settings, wires and modulation, with different passes each time.

<img src="docs/images/variations.png" width="1520" alt="Render Variations">

Click **Variations** in the header. The batch renders in the background, much faster than real time, from your session as it is when you press Render. The rig you hear keeps playing, and you can keep working.

| Control | What it does |
|---|---|
| **How Many** | 1 to 1000. |
| **What Each File Is** | **One Whoosh**: a single pass, like pressing [Throw](#throw), until its tail has rung out. **Whole Ride**: a stretch of the rig as you hear it with Play on. |
| **Length** | One Whoosh: 0.3 to 6 seconds to go by. Whole Ride: 1 to 120 seconds a file. |
| **What Varies** | **My Settings, New Passes**: your settings, with each pass flying its own way. **My Settings, Small Changes**: a family of sounds around the one you dialled in, as far apart as **How Different** says. **Randomise Everything**: a fresh roll for every file. |
| **Batch** | A new batch every time, or **Repeat Last Batch** for the same whooshes again, in another file type or with one knob changed. |
| **File Names**, **Folder** | How the files are named (nothing is ever written over), and where: by default a dated folder of its own in the recordings folder. |
| **Files** | One file per variation, one long file with a marker at each, or both. |
| **Channels** | Mono to 7.1.4, whatever your track is, so the same batch can be had at every width. |

**Render** starts the batch and **Cancel** stops it, keeping the files already made. Every rendered whoosh has a marker named **Closest** where the pass is nearest, so an editor can snap it to picture. Before you press Render the panel says what you will get and roughly how long it will take. Every file carries the value of every control it was made with, so a favourite can be dialled in again by hand.

## Settings

Where recordings go and how they're written. These belong to Swooshbuckler itself, not to a session, and are shared by the app and every copy of the plug-in.

<img src="docs/images/settings.png" width="1520" alt="Settings">

Click **Settings** to open; close it with Close, Esc, or a click outside the panel.

| Setting | Options (default) | What it does |
|---|---|---|
| **Recordings Are Saved To** | (your Desktop) | **Choose...** picks a folder, **Show** opens it. |
| **File Type** | WAV / AIFF / FLAC (WAV) | FLAC is lossless and about half the size. WAV files also get markers. |
| **Bit Depth** | 16-Bit / 24-Bit / 32-Bit Float (24-Bit) | 32-Bit Float can't clip in the file, and is WAV only. |
| **Sample Rate** | Session / 44.1 to 192 kHz (Session) | A higher rate keeps the extra high end, which is good for pitching down later. |
| **Channels** | the room's width / Stereo / Mono | What the tape and Last 60 s write: the room as you hear it, folded to Stereo, or Mono for sounds you'll pan yourself. |
| **Channel Order**, **File Layout** | Like Pro Tools / WAV Standard; Interleaved / Multi-Mono | How a surround file is laid out. See [Files at any width](#files-at-any-width). |
| **Auto-Arm on Opening** | (off) | Arms the tape as soon as Swooshbuckler opens, so you never miss the first good take. |
| **Skip Silence**, **One File per Whoosh** | (on), (off) | See [Recording](#recording). |
| **Take Name**, **Creator**, **File Names** | | The start of every file's name (empty: the preset's), who made it (empty: Samuel Justice), and a counter or the date and time. |
| **Keep the Last** | 1 / 3 / 5 Minutes (1 Minute) | How much Last can save after the fact. |
| **Speakers**, **Audio Device...** | | The app only: what you are listening on, and the audio output. See [Surround](#surround). |
| **Shortcuts** | | Every action with its key. See [Changing the keys](#changing-the-keys). |

## Sessions

The app reopens where you left off, and keeps a safety copy while it runs, so after a crash you lose a minute at most. In a DAW, the project keeps the plug-in's state.

A session can also be saved as a file of its own, to keep several pieces of work or to move one to another machine or into a DAW. The commands are in the **Session** part of the preset list (click the preset name):

| Command | What it does |
|---|---|
| **Save Session As...** | Writes the whole session, with all the audio in the tracks, to one `.swooshsession` file that needs nothing else. |
| **Save Session** | Saves to the session's file again. |
| **Open Session...** | Opens a session file. Dropping a `.swooshsession` file on the window does the same. |

The plug-in has the same commands, so a session made in the app opens in a DAW and the other way round.

## Surround

Swooshbuckler plays in a room of speakers as well as in stereo. In a surround room every pass, throw and hit has a place in the room, and the passes really travel: from one side to the other in front of you, from the front to the back past you, up over your head, or once round you. This is the thing a panner can't do quickly by hand: each pass flies its own way, with its doppler, its swell and its brightness all following where it is.

The widths are Mono, Stereo, Quad, 5.1, 7.1, 7.1.2 (two speakers overhead) and 7.1.4 (four overhead). At Mono and Stereo the room's controls rest. 7.1.2 is the widest Dolby Atmos bed, so use it (or 5.1 or 7.1) for a track that feeds an Atmos bed. In a DAW the room is the width of the plug-in's track; in the app, choose **Speakers** on the room strip or in Settings.

### The room strip

The room's own controls, along the foot of the sea. They belong to your session: presets, Randomise and the dice leave them alone.

<img src="docs/images/room-strip.png" width="652" alt="The room strip at 7.1.4">

| Control | Range (default) | What it does |
|---|---|---|
| **Spread** | 0–100% (0%) | How far each sound spreads into the other speakers. At 0% a pass is heard where it is; at 100% it fills the room, still leaning towards where it is. |
| **Height** | 0–100% (100%) | How much of a pass's height, and of Space, reaches the speakers overhead. At 0% everything stays at ear level. 7.1.2 and 7.1.4 only. |
| **Varies** (Height Varies) | 0–100% (50%) | How much the height of each pass differs from the next one's. At 0% passes fly at ear level and Overhead passes fly their whole arch. 7.1.2 and 7.1.4 only. |
| **Centre Speaker** | Off / On (Off) | Off: a sound in the middle comes from left and right together, so the centre speaker stays clear for dialogue. On: the centre speaker plays it. |
| **LFE Mode** | Off / Discrete / Mixdown (Off) | What plays from the LFE. See [The LFE](#the-lfe). |
| **LFE Level** | −40 to 0 dB (−10 dB, which reads **(Mains)**) | How loud the LFE is. −10 dB plays in line with the main speakers in a calibrated room; higher adds weight. |

In a room the comets on the sea fly where the passes are, a plan of the room in the lower left of the water shows each sound's place, and Output shows a meter for each speaker.

### Flight Paths

Each bus has a **Flight Path** menu at the left of its strip, with its **Direction** and **Side** beside it, and Stowaway has its own for its passes in Fly. The bus's **Width** knob is how much of the path a pass travels.

| Flight Path | Where the passes go |
|---|---|
| **Across** (the default) | From one side to the other, in front of you. |
| **Through** | From the front to the back, past you, out to one side of your head. |
| **Overhead** | From the front speakers up over your head and down into the rear ones. In a room without speakers overhead it is heard at ear level. |
| **Around** | Round you, at the same distance all the way: from in front, down one side, behind you and back up the other. Once round at a Width of 70%. |

- **Direction**: **Random** (each pass picks its own way), or one way for every pass: **Left to Right** or **Right to Left** on Across, **Front to Back** or **Back to Front** on Through and Overhead, **Clockwise** or **Anticlockwise** on Around. It works in Stereo too.
- **Side**: **Random**, **Left** or **Right**: the side of your head a Through or Overhead pass takes. On Around, Left puts the loudest point in front of you and Right behind you.
- A modulator wired to Direction or Side decides pass by pass: a square LFO alternates them.

Direction and Side are set to the picture, so presets and Randomise leave them alone; Randomise does roll the Flight Paths. Render Variations gives every whoosh of a batch a way, a side and a height of its own.

### The LFE

| LFE Mode | What plays from the LFE |
|---|---|
| **Off** (the default) | Nothing, for mixers who make their own LFE. |
| **Discrete** | Stowaway's Sub, while Stowaway is on in Sub mode. It stays in the front speakers as well, so nothing is lost without a subwoofer. |
| **Mixdown** | The low end of the whole mix. |

Discrete plays only Stowaway's Sub: with no Sub, the LFE is silent, and the room strip says **Nothing Feeds the LFE** with a **Use Stowaway Sub** button.

### Files at any width

- **The tape and Last 60 s** record the room as you hear it. **Channels** in Settings can fold it down to Stereo or Mono as it records.
- **Render Variations** renders each file at its own width: the way to get the same batch in Mono, Stereo, 5.1 and 7.1.4. For stereo files, render at Stereo rather than folding a room down. A first 5.1 batch has a silent centre and LFE (Centre Speaker and LFE Mode start Off); the panel says so before you render.
- **Channel Order: Like Pro Tools** (the default) writes each width as Pro Tools bounces it; **WAV Standard** differs only at 7.1.4. **Multi-Mono** writes one mono file per speaker, named the way Pro Tools names them (`Whoosh_001.L.wav` ...). 7.1.2 and 7.1.4 in FLAC need Multi-Mono.
- It is channel-based only: no Dolby Atmos objects, no binaural or Ambisonics.

### A multichannel interface in the app

Choose the room in **Speakers** in Settings, then click **Audio Device...**, choose the interface and switch on its outputs. The speakers go to the outputs in the usual order of a 5.1, 7.1 or Atmos monitoring room (L R C LFE, then the surrounds, then the speakers overhead), and Settings spells it out. With too few outputs you hear the room folded to stereo; the tape still gets every speaker.

## Presets and Randomise

The quickest way to a new sound: twelve factory presets, a Randomise that rolls a musical setting, and a die on each section.

The factory presets are **Steady Energy**, **Jet Passes**, **Monster Swells**, **Gentle Breeze**, **Fast and Furious**, **Magic Dust** and **Heavy Hits**, and five built around [Stowaway](#stowaway): **Sub Under Jets**, **Deep Quake**, **Debris Wake**, **Three Movers** and **Dry Rider**. Pick one from the preset name, or step through them with **<** and **>**. Every control glides to its new setting while it plays, so you can switch mid-whoosh. Grab a knob during the glide and your move wins.

A preset is a complete look: every control it owns that it doesn't set goes back to its default. **Randomise** rolls Energy, Rate, Fill, Chaos and Pitch, the bus knobs, the hit knobs and Hit Spread, Space, Stowaway's five knobs, and each bus's and Stowaway's Flight Path, within ranges that never leave a pass stuck in the middle or screaming. Everything else stays where you set it.

Presets and Randomise set the sound, not your session. They leave these alone:

- your tracks and everything on their lanes, and the morph's switch and wander
- the output stage and the Output EQ
- the room strip, Direction and Side
- how the rig is played: Auto Ride, Ride Mode and what is behind Rate and Swell, Aim, Sync Hits, Hit Position, the Gate and Duck modes, Take Turns, Link, Keys and Throw Length
- the modulators and their wires (unless a preset of your own was saved with them)

**Back to Defaults** in the preset list puts every control a preset owns back to its default. It's much gentler than New, which also empties the tracks and pulls out the wires.

### Section dice and locks

Each of Ride, Bus A, Bus B, Hits and Output has a small die and a small padlock in its title bar, and so has Stowaway while its plate is open.

- **The die** rolls just that section. The Output die rolls Space and, gently, Inflate and Push.
- **The lock** keeps that section out of the header's Randomise. Lock the bus you like and keep rolling the rest.

### The roll history

The two triangles beside Randomise step back and forward through the last 20 rolls, the header's and the section dice alike. Each stop comes back as you left it, so a tweak you made on a roll is still there. The star keeps the settings you have now as a preset of your own (Roll, Roll 2, ...).

### Your own presets

| Command | What it does |
|---|---|
| **Save Preset...** | Saves the settings under a name. Tick **Include Modulators and Wires** to store the modulators and every wire as well. |
| **Rename Preset...**, **Delete Preset**, **Show Preset Folder** | Act on the preset of yours that is loaded, or open the folder. |

Each one is a small `.swooshpreset` file in a `Swooshbuckler Presets` folder beside Swooshbuckler's settings file. To share a preset, send the file. To load one you were sent, drop it on the window.

### A / B

The **A** / **B** button in the header holds two sets of the controls a preset owns, for comparing two versions of a sound. Click it to go to the other. **Copy to Other** in the preset list copies the settings you have now into the other set. Your tracks, the output stage and the modulators are the same on both.

### Undo and redo

The two curved arrows in the header, and Cmd+Z / Shift+Cmd+Z (Ctrl+Z / Ctrl+Shift+Z on Windows), take back and do again what you changed, in the order you did it: a move of a control, a preset, a roll, A / B, New, and loading, removing and editing a track. Play and Stop are not steps, and neither is automation from a DAW or a press of Swell.

## About and updates

<img src="docs/images/about.png" width="1520" alt="About">

Click the **Swooshbuckler** title or the version number to open About: the version, which format you're running, the build and the credits. **Copy Version** copies the version and your operating system, for a bug report. **Licences** shows the notices and licences of the software and typefaces Swooshbuckler is built with.

When a newer Swooshbuckler has been published, a small window offers **Download** (opens the download page), **Later** (it comes back the next time Swooshbuckler opens) or **Skip This Version**. It looks at most once a day.

What's changed in each version is in the [changelog](CHANGELOG.md).

## Keyboard, mouse and MIDI

Every key below can be changed in **Settings** (see [Changing the keys](#changing-the-keys)). Ctrl stands in for Cmd on Windows.

| Action | Key |
|---|---|
| **Play / Stop** | Return |
| **Throw** | F |
| **Swell** | Space bar (hold) |
| **Arm the Tape** | T |
| **Save the Last Minutes** | L |
| **Randomise** | R |
| **Previous Roll** / **Next Roll** | [ and ] |
| **Keep This Roll** | K |
| **Previous Preset** / **Next Preset** | , and . |
| **Undo** / **Redo** | Cmd+Z and Shift+Cmd+Z (Ctrl+Y also redoes) |
| **New**, **Open**, **Save** and **Save As** a session | Cmd+N, Cmd+O, Cmd+S, Shift+Cmd+S |
| **Takes** | Cmd+1 |
| **Render Variations** | Cmd+2 |
| **Settings** | Cmd+, |
| **Morph Pad** | M |
| **Cables** | C |

Esc closes Settings, Takes, Render Variations or About, then the Output EQ's graph, then the layers. The single keys do nothing while you are typing in a text box.

| Mouse | What it does |
|---|---|
| Double-click a knob | Resets it, or opens what is behind it if it has a notch. |
| Right-click a knob, or Alt-double-click it | Type a value. |
| Cmd-drag a knob | Sets the depth of its newest wire. |
| Drop a `.swooshpreset` or `.swooshsession` file on the window | Loads the preset, or opens the session. |

### Changing the keys

<img src="docs/images/shortcuts.png" width="346" alt="The shortcuts list in Settings">

**Settings** has a **Shortcuts** list down its right-hand side. Click a row and press the key you want; Backspace takes the key away. If another action already has that key, you are asked whether to move it. **Reset to Defaults** puts every key back. Your keys are the same in the app and in every DAW.

### MIDI controllers

A track's fader, and the Energy knob, can follow a fader or knob on a MIDI controller:

1. Right-click the track's fader (or the Energy knob) and choose **Learn MIDI CC**.
2. Move the fader or knob on your controller. The status line says which one was learned.

The same menu has **Forget MIDI CC**. One controller can be learned for several things, to move them together. The mappings are the same in every session, in the app and the plug-in.

## In the host

The full reference manual, with every control in depth, is a PDF: [Swooshbuckler reference manual](docs/Swooshbuckler-Reference-Manual.pdf).

- **Put it on an instrument track.** Swooshbuckler is an instrument: it makes sound from the tracks you load into it, not from the track it sits on.
- **The track's width is the room's**: Mono, Stereo, Quad, 5.1, 7.1, 7.1.2 or 7.1.4. Surround is checked in Pro Tools.
- **Follow Host** starts and stops the rig with the transport, from the same place each time, so a bounce of the same project is the same every time. The tail is bounced too, in a host that respects plug-in tails.
- **Automation**: every knob, fader and switch is a host parameter, Play included, so you can start and stop the rig at exact places. Each track's fader is "Track 1" to "Track 10".
- **MIDI notes** do what [Keys](#keys) says. On **Throw**, each note's whoosh peaks half a Throw Length after the note, so you can place whooshes on the timeline note by note.
- **Recordings** go to the folder set in [Settings](#settings), not into the project. Drag a take from **Takes** onto a track, or record the plug-in's output as you would any instrument.
- **Keys** work while the Swooshbuckler window has the keyboard; some hosts keep the space bar and Return for their own transport.
- **Saved with the project**: the sounds, every setting and wire, Follow Host, the play state, Keys and Throw Length. Settings and learned MIDI controllers are shared by every project and the app.

## System requirements

- macOS 11 or later, universal (Apple silicon and Intel), signed and notarised: the app, VST3, AU and AAX (Pro Tools)
- Windows 10 or later (64-bit): the app, VST3 and AAX (Pro Tools)

On macOS the installer is a disk image (click **Customize** to choose plug-ins and formats) with an uninstaller. Every version's own files are on the [releases page](https://github.com/samueljustice/plugins/releases?q=swooshbuckler).

## Building

### Prerequisites
- CMake 3.21 or later
- Xcode command line tools (macOS) or Visual Studio 2022 (Windows)
- JUCE 8.0.8 at `../SDK/JUCE`, relative to this folder

### Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

This builds the app, the VST3 and the AU (macOS) into `build/Swooshbuckler_artefacts/Release/`, along with the offline test programs: `SwooshbucklerRig`, `SwooshbucklerCargo`, `SwooshbucklerClassify`, `SwooshbucklerPitch`, `SwooshbucklerMorph`, `SwooshbucklerMaster`, `SwooshbucklerSession`, `SwooshbucklerRender`, `SwooshbucklerKeep`, `SwooshbucklerRouting`, `SwooshbucklerStowaway`, `SwooshbucklerRoom`, `SwooshbucklerSurround`, `SwooshbucklerWide`, `SwooshbucklerSpaceLfe`, `SwooshbucklerOutput`, `SwooshbucklerFiles`, `SwooshbucklerExport`, `SwooshbucklerApp`, `SwooshbucklerFirstRun` and `SwooshbucklerUi`. Pass `-DSWOOSHBUCKLER_TESTS=OFF` to skip the tests, or `-DSWOOSHBUCKLER_FORMATS="Standalone;VST3"` to choose the formats. Add `-DSAMMYJ_AAX=ON` to build the AAX as well (unsigned, so it loads only in Pro Tools Developer until it is signed).

### Version

The version lives in one place, `SWOOSHBUCKLER_VERSION` in [CMakeLists.txt](CMakeLists.txt). Release builds override it from the tag. The copyright year in the About panel is the year it was built.

### Looking at the interface

`SwooshbucklerUiShot` draws the real window offline, with five sounds of its own playing (made in the tool, in [tools/DemoSounds.cpp](tools/DemoSounds.cpp); the app and plug-in have none of them), and writes PNG files: the whole window, one picture per panel, and every panel and menu that opens over it. It also checks every text it draws: that it fits its box, is no smaller than the smallest size, sits on no other text and is capitalised by the one rule (Title Case for control names, sentence case for sentences, capitals only for single letters and acronyms). It exits with an error when a text fails, so run it after changing anything you can see. `SwooshbucklerUi`, one of the test programs, runs the same checks at three window sizes.

```bash
cmake -B build -DSWOOSHBUCKLER_TOOLS=ON
cmake --build build --target SwooshbucklerUiShot
./build/SwooshbucklerUiShot_artefacts/Release/SwooshbucklerUiShot --out ui-shots --scale 1.0 --list
```

`--scale` takes 0.5 to 2.0, `--list` prints every text with its box and every panel with its bounds (a panel that runs into another, or out of the window, is a fault), `--sea` adds a picture of the sea at each of its moments and times a frame of it, and `--state` opens a session file instead of the tool's own sounds. The colours, spacing and type sizes all live in [Source/Theme.h](Source/Theme.h).

### Channel ident files

`SwooshbucklerIdent` writes test files for checking where each channel of a surround file lands in Pro Tools, Soundminer or any other program: one file (or Multi-Mono set) for every width, Channel Order and File Layout. The speakers take turns: the first speaker in the order Pro Tools lists a track's channels (L C R ...) beeps once, the second twice, and so on, each at a pitch of its own (the LFE low), and each turn has a marker with the speaker's name. A `README.txt` in the folder is the checklist: what each file should play where, in Pro Tools, Soundminer and with the signed AAX.

```bash
cmake -B build -DSWOOSHBUCKLER_TOOLS=ON
cmake --build build --target SwooshbucklerIdent
./build/SwooshbucklerIdent_artefacts/Release/SwooshbucklerIdent ident-files --types wav,aif,flac
```

### The pictures in this manual

Every picture above is drawn by the same tool, at twice the window's size. To draw them all again after changing anything you can see:

```bash
tools/make-docs-images.sh
```

It builds the tool if it is not there, writes straight into `docs/` and `docs/images/`, and keeps nothing of yours: its own settings and recordings go to a scratch folder. Look at what it wrote before committing. `--docs` on the tool itself does the same into a folder you name.

Each picture is shown at half the width it was drawn at, so it stays sharp on a high-resolution screen: a new picture goes in as `<img src="..." width="<half its pixels>" alt="...">`.

The numbered picture on the manual page is `docs/manual-map.json`: the marks' positions on `docs/screenshot.png`, as fractions of its width and height. Redraw the screenshot and the marks may need moving.

### Icon

The icon is drawn in code, in [tools/IconRender.cpp](tools/IconRender.cpp). After changing it, regenerate `Resources/icon.png` (the 1024 px master), `Resources/icon-small.png` (32 px, drawn simpler for the smallest sizes) and `Resources/icon.ico` (the Windows installer's), and commit all three. `--sheet` writes a sheet of the icon from 256 down to 16 px on dark and light grounds to judge it small:

```bash
cmake -B build-icon -DSWOOSHBUCKLER_TOOLS=ON -DSWOOSHBUCKLER_TESTS=OFF -DSWOOSHBUCKLER_FORMATS=Standalone
cmake --build build-icon --target SwooshbucklerIcon
./build-icon/SwooshbucklerIcon_artefacts/SwooshbucklerIcon Resources/icon.png
```

### Releasing

Releases are built by [build-release_swooshbuckler.yml](../.github/workflows/build-release_swooshbuckler.yml). Push a tag and it builds, tests, signs and publishes everything:

```bash
git tag swooshbuckler-v1.0.0
git push origin swooshbuckler-v1.0.0
```

The number in the tag becomes the version everywhere: the About panel, the bundles and both installers. Before tagging, rename `## Unreleased` in CHANGELOG.md to the version.

The tests run on both platforms: every test program on macOS, and the engine tests (those that need no window or audio device) built with MSVC and run on Windows. Run the workflow by hand on the branch first (Actions, Run workflow) so the tag is never the first Windows build.

The update message in Swooshbuckler points at this release as soon as it exists, but the AAX is signed by hand afterwards ([aax-signing.yml](../.github/workflows/aax-signing.yml) waits for it), so have the iLok ready and sign it straight after the release run: until then the Sammy J installer has no new AAX for Pro Tools users.

When the release finishes, the combined Sammy J installer ([build-release_bundle.yml](../.github/workflows/build-release_bundle.yml)) rebuilds itself with the new version, so the "Everything" downloads pick it up.

- **macOS**: uses the same signing secrets as the other plug-ins. The p12 must hold both the Developer ID Application and the Developer ID Installer certificates. `APPLE_ID`, `APPLE_APP_PASSWORD` and `APPLE_TEAM_ID` are for notarisation.
- **Windows**: add `WINDOWS_CERTIFICATE_PFX_BASE64` and `WINDOWS_CERTIFICATE_PASSWORD` (a code-signing certificate as base64 .pfx) to sign the app, the VST3 and the installer. Without them the Windows build is unsigned.

You can also run the workflow by hand (Actions → Build and Release Swooshbuckler → Run workflow) to get the files without publishing a release.

## Credits

- Made by Samuel Justice at [Sweet Justice Sound](https://www.sweetjusticesound.com).
- Fonts: [Pirata One](https://fonts.google.com/specimen/Pirata+One) by Rodrigo Fuenzalida and Nicolas Massi, and [IBM Plex Sans Condensed](https://github.com/IBM/plex) by IBM, both under the SIL Open Font License 1.1.
- Built with [JUCE](https://juce.com).
- VST is a registered trademark of Steinberg Media Technologies GmbH.
- The notices and licences of everything it is built with are in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md), and under **Licences** in About.

## License

MIT License. See [LICENSE](LICENSE).
