# Swooshbuckler changelog

## Unreleased

- **The window asks less of the host.** A plug-in's window is drawn on the same thread as the host's own screen, and with Swooshbuckler's window open some hosts slowed right down. The sea now draws 30 frames a second at most, where it had drawn up to 75 on a fast screen, and the window's other moving parts keep to the same 30. The track lanes, the modulation scopes and the ride strip no longer redraw while nothing in them is moving, and nothing in the window moves while it is in the Dock. The note on the water is no longer laid out again on every frame. The sound is unchanged.

## 2.4.0

### See what Filter and Swirl are doing

- **A plate over the bus while Filter's layer is open**, as the Output EQ's plate sits over Bus B. It draws the filter's response for its Type, slope and Resonance where the filter is right now, so it moves with the whoosh, Sweep's rhythm and any wire, with a square where the filter is, a band for how far it travels, a line for what the bus hears once the Filter wheel mixes it in, and the bus's own sound faint behind. The row under it reads the Type, where the filter is, its Q and its travel.
- **A plate over the bus while Swirl's layer is open.** For the Tape Flanger: the copy against the dry over the last four seconds, with the passes behind it, so you can watch it go through zero in the middle of each whoosh, and the comb the two copies make now. Phaser + Flanger, Phaser and Flanger show their sweep and their response; the Doubler shows how far behind its copy plays.
- The plates only show: everything is set on the layer under them. Bus A's stands over the foot of Tracks and Bus B's over the foot of the sea; both buses can have one up at once.

## 2.3.0

### Faders Together

- **Ride Mode: Faders Apart, Faders Together or Follow Master.** The Follow Master key in Ride is a box of three. Faders Apart is the ride as it was. **Faders Together** puts every track's fader on one repeating swell, flies one pass of each bus to every swell with its closest point on the swell's top, and with Aim on lands a hit there: structure beside the chaos.
- **Rate is the length of the swell** in this mode, 6 s to 1.6 s (3.5 s to start with), and reads it. Each pass lasts two swells. A change of Rate is taken up over about a second, so a hand or a modulator on Rate glides the passes instead of bending their pitch about. Chaos varies the size of each swell and how each pass flies, never the timing.
- **Behind Rate: Peak At, Stagger and Hit Every.** Where in the swell its top falls (20 to 80%), a fan of the tracks in track order (up to a tenth of a swell either side), and which tops get a hit (every one, or every second, third or fourth).
- The Ride panel counts down to each top ("Peak in 1.2 s") while the rig plays, and Render Variations starts each Whole Ride file at the bottom of a swell.

### What is behind a wheel

- **Swirl, Filter, Rate and Swell carry a notch**, a turned corner at their lower left. Double-click the wheel (or click the notch) and its panel turns over to show what is behind that one control, with Reset and Back in the title bar. Esc, Back or a second double-click turns it back. The front of the window is as it was but for the notches, the Ride Mode box and the EQ key.
- **A double-click on Swirl, Filter or Rate opens it** where it used to reset it. Shift-double-click resets every wheel, and a right-click on a wheel with a notch is a menu: Open, Type a Value, Reset.
- **Swirl has a Type**: Phaser + Flanger (Swirl as it was), Phaser alone, Flanger alone, Tape Flanger and Doubler. The first three share Feedback (either way up), Speed, Depth and Follow. The phaser alone has its notches in the middle of the sound, and the flanger alone sweeps up as each pass comes close and back down as it leaves.
- **Tape Flanger**: a second copy of the bus on a moving delay that runs either side of the first, so the two pass through zero. Motion (With the Pass, On Its Own, By Hand), Invert, Depth, Rate, Feedback, Wobble, and **Varispeed**: lean the second machine faster or slower and the gap drifts for as long as you lean, with a meter under the wheel and a double-click on it to slide home. Varispeed takes a modulator's wire. With Invert on, the two copies cancel alike at every frequency and level where they meet.
- **Doubler**: one delayed, wandering copy. Wave (Random, Sine, Triangle), Thicken, Spread, Delay, Wander, Rate and Feedback.
- **Filter has a Type** (Low Pass, High Pass, Band Pass, Notch), a 24 dB slope, Closed At, Resonance, Follow, and a rhythm of its own: Sweep, Rate and Shape.
- What is behind Swirl and Filter is part of a look: presets and A / B hold it; Randomise, the dice and Small Changes leave it alone.

### Swell that fires itself

- **Auto Swell**, behind Swell's notch and in its right-click menu: Off, On Peaks (just before each of Bus A's passes is closest) or On a Clock, with Every, Hold, Chance and Loose. The Swell button's second line says when it is on.
- **Swell is a host parameter**, so a DAW records presses of the button, its key and the sea. A modulator's wire can hold it (the depth sets how much of the modulator's range counts), and a sustain pedal holds it in every Keys mode. A lamp on the button lights while anything holds Swell.

### Output EQ

- **An EQ on the whole mix**, after Space and before Inflate and the limiter. The EQ key in Output's title bar draws its curve; click it for a graph over Bus B with six handles: Low Cut (12 or 24 dB an octave), Low Shelf, two bells with Q, High Shelf and High Cut, each within 12 dB either way. It belongs to the session, is one curve on every speaker and the LFE, and passes the sound untouched while it is flat or off.

### Followers for the middle of the whoosh and the filter

- **Four more Follower inputs**: Bus A Pass, Bus B Pass, Bus A Filter and Bus B Filter. A Pass input follows where that bus's whoosh is in time: nothing while the pass is far off, all the way up at the middle of the whoosh (the pass at its closest), and down again as it leaves. It goes by where the passes are, not by loudness, so a hit or a loud moment elsewhere does not move it. A Filter input follows how open that bus's filter is, whatever is moving it. A Follower takes a tenth of its usual time over these and is as quick down as up.
- **Tape Flanger's Motion has a fourth choice, With the Filter**: the second copy runs late while the bus's filter is closed and passes through zero where the filter is most open, so the flange keeps time with the filter's own Sweep.
- **With the Pass passes through zero in the middle of the whoosh**: about 45 ms before the pass is closest and about 45 ms after, as it is heard, on every pass, at any Rate and however near the pass comes.

### Other changes

- **The bus Filter moves smoothly.** Its cutoff used to step every 32 samples; it now glides from sample to sample. Renders differ from 2.2.1 by about −52 dB where the Filter is in.
- **Bus B's Filtered no longer clicks as Bus A comes in** from silence.
- Swirl's tooltip and the manual said the flanger comes in from about a third of the knob; it is about a seventh.

## 2.2.1

- **The app's icon on macOS is sharp at every size**, set on the system's dark rounded tile. It used to show shrunk on a pale tile in the Dock and garbled in the app switcher.

## 2.2.0

### Surround, up to 7.1.4

- **Seven widths: Mono, Stereo, Quad, 5.1, 7.1, 7.1.2 and 7.1.4.** Mono and Stereo are the stereo rig. From Quad up the rig plays in a room, and every pass, throw and hit is a sound with a place in it.
- **The passes fly through the room.** Each bus has a **Flight Path**: **Across** (side to side in front of you), **Through** (front to back, past one side of your head), **Overhead** (from the front speakers up over your head and down into the rear ones) or **Around** (round you: from in front, down one side, behind you and back up the other). A pass flies its path over the part of it you hear, and the bus's Width is how much of the path it travels. Stowaway's Fly has a Flight Path of its own. Randomise and the dice roll the paths.
- **Direction and Side.** Each bus (and Stowaway's Fly) has a **Direction**: Random, where each pass picks its own way, or always Left to Right or Right to Left (Across, in Stereo too), Front to Back or Back to Front (Through, Overhead), Clockwise or Anticlockwise (Around). And a **Side**: Random, Left or Right of your head (Through, Overhead), or the loudest point in front of you or behind you (Around). Both sit beside the bus's Flight Path as three stamped keys whose arrows follow the path (and in Stowaway's plate; folded, its note names Fly's path and way). A modulator wired to either decides pass by pass, as each pass starts, and the key it picks is underlined in the wire's colour. With Link on, Bus B takes Bus A's Flight Path, Direction and Side, and its controls show Bus A's.
- **Every pass at a height of its own.** **Height Varies** (the Varies knob beside Height, 50% to start with) lets each pass fly at its own height at 7.1.2 and 7.1.4, from ear level up towards the speakers overhead; Height still sets how much reaches them.
- **A hit lands where its whoosh is.** **Hit Position**: **With the Pass** (to start with), where the hit lands where the pass or thrown whoosh it belongs to is at that moment, left or right, in front or behind and as high, and flies on with it; **Front**, always in front at ear level; or **Random**, each hit at a place of its own round the room, the same places again from the same seed or batch. At Stereo the hit moves between left and right the same way. With nothing in the air a hit lands in front.
- **Hit Spread** (20% to start with): how far a hit bleeds into the other speakers, from a point at 0% to every speaker alike at 100% (never the LFE), as loud all the way. It is its own, apart from the room strip's Spread. You can wire a modulator to it and Randomise sets it. Both sit in the Hits panel in a group of their own, **Where It Lands**: Hit Position as three stamped keys (an arrow with the hit riding it, the hit in front of a head, hits scattered round a head) with the choice written under them, Hit Spread as a wheel. They rest at Mono, saying why in place. The Gate and Duck boxes moved to the Hits panel's title bar to make room.
- **Stereo hits keep their two sides.** A stereo hit is its left and its right, a little apart at its place and further apart as Hit Spread rises, so it narrows to a point smoothly, and it is as loud as a point as spread out (within 0.1 dB, for files whose sides are alike, unrelated or half opposed), with no extra limiting. The hits used to play their mono sum.
- **Render Variations gives each whoosh its own way, side and height,** so a batch has whooshes going both ways and passing on both sides, and each file says which ("This whoosh: Front to Back, Left."). A Direction or Side you have set is kept.
- **In a host the track decides the width**: put Swooshbuckler on a 5.1 instrument track and it plays 5.1. Pro Tools (AAX) is the host it is made for; the VST3 and the AU offer the same widths.
- **In the app, Speakers chooses it**, in Settings and on the room strip (one choice), Stereo to start with. The Audio Device dialog shows which output plays which speaker, its captions in the app's own words. With fewer outputs than the room has speakers you hear a stereo fold, held under the Ceiling, and Settings and the status line say so. A change of Speakers empties Last 60 s, so when that holds something you are asked first, with Save, Then Change.
- **A room strip along the foot of the sea**: Speakers, **Spread** (how far each sound spreads into the other speakers), **Height** (how much reaches the speakers overhead), Height Varies, **Centre Speaker** (Off to start with, so the centre stays clear for dialogue), **LFE Mode** and **LFE Level**. They rest at Mono and Stereo, where a note in the sea says why and that Render Variations still uses them for files of Quad and wider; a resting control's tooltip says why from its first line.
- **The LFE: Off, Discrete or Mixdown.** Off to start with. Discrete plays Stowaway's Sub and keeps it in the front speakers too; Mixdown plays the low end of the whole mix. Only what is under 120 Hz, with its own limiter. LFE Level is marked at −10 dB, which reads **(Mains)**: the level that plays in line with the main speakers in a calibrated room. When Discrete has nothing to play, the strip says **Nothing Feeds the LFE** in place, with a button that switches Stowaway on in Sub.
- **Space fills the room.** Its reverb comes back from every speaker, leaning towards where the sound has been, and from the speakers overhead by Height.
- **The output stage works the same at every width.** Inflate, Push and the limiter treat each side of the room as the stereo channel it stands for, so a pass gets the same character in 7.1.4 as in Stereo. One limiter gain holds every speaker under the Ceiling, and the LFE has a limiter of its own. Inflate shapes each sound as a whole and only that sound: speakers that carry different sounds do not pull at each other.
- **The LFE stays clean and in step.** Its limiter holds and lets go slowly, so a low note it is holding down gains no overtones above the LFE's 120 Hz filter. The main speakers' low end is kept in step with the LFE (7 to 10 ms later, no change of level) only while the LFE carries a copy of what they play; with LFE Mode Off, or Discrete with no Sub, they are left alone. Discrete with nothing on Stowaway's Sub is silent, and the room strip and Render Variations say so.
- **Speaker meters and a plan of the room.** In a room Output's knobs rise into one row and a meter for every speaker runs along the panel's foot, each named under it, the LFE last on a plate of its own with its own limiter's bar beside it (named GR); GR, Out and Trim keep the panel's full height, and Stereo's Output is as it was. The sea shows a plan of the room from above, with a lamp for each speaker, a dot for each sound (a moving pass or throw with an arrowhead the way it goes) and a hit as a soft glow where it lands, as big as Hit Spread makes it. The comets fly where the passes are.
- **Files at any width.** The tape and Last 60 s record every speaker; Settings can fold them to Stereo or Mono as they record, and a folded file says so. Render Variations has **Channels** of its own and renders straight at any width; for a room it spells out how the room is set (heard or not, even on a Stereo track) and which speakers will be silent, with **Set the Room** to go and change it. **Channel Order**: **Like Pro Tools** to start with, which writes every width header for header as Pro Tools 2026 bounces it (the WAV order with the speakers labelled up to 7.1.2; 7.1.4 in Pro Tools' own order with an iXML track list), or **WAV Standard**, labelled in the header at 7.1.4 too, with a line that spells out the order you get. Every WAV names its channels in iXML, a surround AIFF carries a channel layout macOS reads, and FLAC is always in its own order. Takes reads Pro Tools' files and its own the same way. **Multi-Mono** writes one file per speaker, ending with Pro Tools' speaker names (.L .C .R .Ls .Rs .LFE ..., the 7.1.2 tops .Lts .Rts), and Takes shows a set as one take.
- **Every rendered whoosh has a Closest marker** at its loudest moment, to snap to picture, in its own file and in One File with Markers; Takes draws it on the waveform. A file's description now leads with the variation, batch, width and room (Flight Paths, Spread, Height, Centre Speaker, LFE Mode) and never stops mid-word in the 256 characters Pro Tools and Soundminer show. Render Variations counts the files of a Multi-Mono batch ("100 whooshes, each as 12 mono files (1,200 files)"), rests Render while the chosen format can't be made, and lets the last batch's Done line go when you change a choice.
- **Fold-downs** use fixed mixes, and every fold you hear or write is held under the Ceiling. To Stereo every surround speaker goes straight to its side at −3 dB, as the broadcast fold of 5.1 does, so a whoosh that passes beside or behind you keeps its level in a Stereo fold.

### Other changes

- **A truer true-peak Ceiling.** The limiter reads the waveform between the samples with a longer, more exact reader and finds a peak that falls between its own readings. On anything the rig makes the peaks between the samples now stay within 0.1 dB of the Ceiling at every width, Mono and Stereo too (they could read 0.3 to 0.45 dB over on a sharp meter). The limiter's delay is 2.8 ms at 48 kHz (it was 2 ms) and 2.2 ms at 96 kHz (it was 1.8 ms), still constant and reported to the host.
- **Morph at 176.4 and 192 kHz no longer stalls small buffers.** A frame of the morph was worked in one go, which took a 64-sample buffer more than twice its own length once in every 32. The work is now spread over the next 5 ms, so no buffer gets more than a small share of it. The morphed sound is the same, 5 ms later inside the rig. At 96 kHz and below nothing changes.
- **Auditioning a take over a playing rig stays under the Ceiling.** The rig and the take were each under it but could add up to 6 dB over; what you hear is now turned down for as long as the two together are too loud.
- **A stereo bed is as loud wide as narrow.** On Bus B a stereo bed got louder the wider it played: up to 3 dB for a bed whose two sides have nothing in common, 5 dB for one whose sides partly oppose each other, and 2 to 4 dB at Mono. The bus is now held at the level its mono sum has alone, so Doppler, Width and Pass change the width and not the level (within 0.1 dB at Mono, Stereo and in a room). Stowaway in Dry does the same with its Width. A bed that was playing wide is therefore a little quieter than before (0.5 dB or so where the bus knobs start, for a very wide file); mono files are not touched.
- **The first whoosh thrown is as clean as the rest.** The first Throw after the plug-in was loaded, and the first file of every Render Variations batch, opened with a short burst of the tracks (a fifteenth of a second, up to 20 dB over what followed) before the whoosh rose. A rig at rest now starts with its sources let go.
- **The sound no longer depends on the host's buffer size.** The rig used to count its 32-sample steps from the start of each buffer, so a buffer that was not a multiple of 32 (or one a host split) gave a slightly different render, and tiny buffers cost up to three and a half times the processor. It now counts from when it starts: every buffer size gives the same samples, and one-sample buffers cost about a tenth more than large ones. The modulators and the controls they move are updated every 512 samples whatever the buffer.
- **The app's session has a file of its own.** The app kept its last session, sounds and all, in the settings file it shares with the plug-in, so a plug-in open in a DAW rewrote megabytes for every option it saved and could put back an older app session over the one the app saved when it quit. The shared file now holds only the small settings, each change writes only itself (so the app and every plug-in keep each other's changes), and an existing file gives the app's session to the app's new file the first time it is opened.
- **Last 60 s takes its memory only once it can be used,** at the first Play, arm or sound, so an instance that is never played costs nothing for it. In a room each instance holds at most 115 MB: at 48 kHz 2:30 of Quad, 1:40 of 5.1, 1:15 of 7.1, a minute of 7.1.2 and 50 seconds of 7.1.4 (the button says so). Mono and Stereo are as before.
- **Rendering above the session rate keeps one latency.** With Sample Rate above the session's, the first sound after the audio started came out about half a millisecond earlier than the latency the host is told (and than every later sound). It is now as late as the rest.
- **The tape says how to free a setting it holds.** Speakers and Sample Rate can't change while the tape is armed; the message now says to click the tape to disarm it, and names the control.
- **One way of writing each name.** Small joining words stay small in every name, as they already did in most: "One File per Variation", "Date and Time", "Reset to Defaults", "Linked to A".
- **A calmer sea.** The lines of the sea stay where they are and only the waves travel along them, more slowly than before. The lines used to slide away to the horizon all the time, which made the whole picture rush backwards.
- **Render Variations: just type a name.** The Batch Name box is always there to type in, and typing a name sets File Names to Batch Name and Counter for you.
- **Render Variations: every whoosh is a whoosh of its own.** With My Settings, New Passes your settings stay exactly as they are, and each whoosh of a batch carries on through your sounds from where the last one stopped, the way the rig does when you press Throw several times in a row. The first starts at each track's flag. Whole Ride files carry on from one to the next in the same way.
- **Each pass flies its own way.** How near it comes (so how loud and bright it is, and how steeply the pitch bends: Chaos sets how much this varies), when it is closest (anywhere from a third to two thirds of the way through), the balance of your tracks as the ride moves them, and where each modulator is in its cycle. The same batch number still gives the same files.
- **The constellation in the sea's sky is the logo now.** Some forty stars draw the grenade (a clear circle for the pull ring, the cap as one block, the lever and the round body), the cherry in front of it in rosy stars and the two stems, over a faint haze of the two shapes, and it is nearly twice the size, so you can tell what it is. It used to be a small tangle.
- **A new app icon in the window's look.** The crossed cutlasses on a brass plate with cut corners and bolted gussets, over a night sea with a coral comet and the moon. The smallest sizes (a Finder list, the Windows taskbar) are drawn simpler so they stay sharp.

## 2.1.0

### Stowaway: one extra bus

- **Stowaway is a third bus beside Bus A and Bus B**, with a **Mode** menu and five knobs that keep their names in every mode: **Follow**, **Low End**, **Filter**, **Drive** and **Width**. The Mode decides what it is: the rig's **Sub**, a **Wake** behind Bus A's passes, a third mover (**Fly**), or a layer that is only ridden (**Dry**).
- **It is optional, and starts switched off.** Its plate has an **On / Off** switch that says which it is in a word. Off, Stowaway is silent and does no work, and tracks sent to it wait unplayed instead of moving to another bus. Switching fades it in or out over 60 ms, so it never clicks.
- **Send a track to it from the lane's bus tag**: Auto, Bus A, Bus B, Hits or **Stowaway**. A Stowaway track's tag carries an **S** and its lane takes Stowaway's kelp green. Choosing Stowaway while it is off switches it on in the same undo step, and the status line says so. The choice is saved with the session.
- **Rumble goes there by itself** while Stowaway is on and its Mode is Sub. Otherwise a Rumble track on Auto plays on Bus A. A bus chosen by hand always stays.
- **In the host.** The switch, **Stowaway Mode** and the five knobs are in the parameter list and can be automated. The knobs read by the mode in use, and the host is told to read them again when the Mode changes. A value typed in the host works in every mode: **95 Hz** for the crossover, **Under 1 kHz**, **Over 300 Hz** or **Open** for Filter in the other modes (a number alone is found on the side Filter is on), and a percentage for the rest. The same goes for typing into the wheels. The knobs can be wired to the modulators.

### Sub

- **Only the low end comes through, in mono, whatever you send it.** A 20 Hz high-pass, then a crossover of 48 dB per octave that **Filter** sets from 40 to 250 Hz (120 Hz where it starts). White noise comes out more than 60 dB down one octave above the crossover and more than 140 dB down two octaves above, at any sample rate up to 192 kHz.
- **Follow makes it swell with Bus A.** At 0% it is a steady sub; at 100% it rises and falls as far as Bus A does, and every 10% takes on a tenth of that. With no track on Bus A it follows Bus B, and with none on either its own tracks are ridden instead, so it is never stuck silent.
- **Follow does not turn it down.** The sub is turned up by as much as the swell it follows takes away, learned over a few passes: about 4.5 dB at 100% under a typical bed, never more than 6 dB.
- **Low End and Drive come after the crossover.** Low End adds a note an octave down and overtones just above the crossover; Drive thickens the sub and flattens its swell, and does the same to a quiet rumble as to a loud one. A second low-pass after them keeps what they add within about an octave above the crossover.
- **Width is not used in Sub** and reads Mono.

### Wake

- **A trail behind Bus A.** Stowaway opens as Bus A falls away and sits behind the pass that has just gone by, so every pass drags a wake. With no sound on Bus A it goes by Bus A's passes alone, so it is never stuck silent.
- **Follow** is how far it shuts between passes (0% a steady layer, 100% silent until Bus A falls), **Width** is how far out it sits, and **Low End**, **Filter** and **Drive** colour it.

### Fly

- **A third mover.** Stowaway's tracks fly their own doppler passes, one Fly-By at a time, apart from Bus A's and Bus B's. **Width** is how far across each pass travels, and **Low End**, **Filter** and **Drive** colour the sound before it flies.
- **Follow ties its passes to Bus A's.** At 0% they keep their own time; at 100% each one is at its closest at the same moment as one of Bus A's.
- **Its passes repeat.** They are drawn from a random source of Fly's own, started from the rig's seed: a bounce and each of the Variations comes out the same every time, and Bus A's and Bus B's passes are where they would be without it.
- **A Pass S marker** is written in a take where each of Fly's passes is at its closest. Aim, Link and Pass Mode leave Fly alone.
- **It sleeps when it has nothing to play.** With no track on Stowaway, a silent one, or the rig stopped and its passes rung out, it does no work. Flying, it measured 0.9% of one processor core at 48 kHz.

### Dry

- **Riding only.** Stowaway's tracks play at their faders and rides with no movement, no Fill echoes, no Space and no Everything tremolo, and join the mix straight at the output stage.
- **Follow** is how much of the ride they keep, **Filter** still applies, and a stereo file keeps its left and right, as wide as **Width** says. Low End and Drive are not used.

### Stowaway with the rest of the rig

- **Filter outside Sub is a tilt.** Open in the middle, a low-pass below it (down to 150 Hz) and a high-pass above it (up to 2.5 kHz). It reads **Open** in the middle and what gets through either side, such as **Under 670 Hz**.
- **Changing the Mode never clicks.** Stowaway fades out over 30 ms, changes over in silence and fades back in, by hand or under automation. A track changing bus is faded across too.
- **The modes are matched in level, all four.** The same sound on Stowaway comes out within about 1.5 dB in Sub, Wake, Fly and Dry at the starting settings (measured on a drone, a bed and a gappy sound). Fly is silent between its passes, so each pass is louder to make up for it: about 7 dB louder than the same sound flying by on Bus A.
- **Outside Fly its tracks play in the middle.** They reach the output through Space and the Everything tremolo like the buses (except in Dry), and feed neither Bus A nor Bus B. Take Turns, Link and the morph stay between Bus A and Bus B.
- **Throws reach Stowaway too**, with the rig playing or from rest: from rest its tracks swell to the throw's peak and are gone with its tail; with the rig playing the throw lifts them to their fader level and no further. In Wake a throw leaves its own trail behind its peak, and in Fly it is flown as on the buses.
- **The hits duck Stowaway** in Wake, Fly and Dry, by Hit Duck like the buses. In Sub they leave it alone, so the low end stays under a hit.
- **A Follower can follow Stowaway**: the Follows menu reads Bus A, Bus B, Hits, Stowaway, Output, Master, Master Pitch, Master Brightness.

### Presets, Randomise and the empty start

- **Five new factory presets built around Stowaway**: **Sub Under Jets** (a planted sub under fast fly-bys), **Deep Quake** (a low, driven sub under slow swells), **Debris Wake** (a trail behind every fly-by), **Three Movers** (both buses and Stowaway all flying) and **Dry Rider** (an untouched layer riding over a heavily worked rig). Each switches Stowaway on and sets its Mode. A preset never moves a track, so in Wake, Fly and Dry there is nothing on Stowaway until you send a track there, and the two Sub presets want a Rumble track (or any track sent there). When a preset switches Stowaway on with nothing on it, the status line says so and how to put a track there.
- **Presets and Randomise never switch Stowaway off.** The other presets leave the switch where it is and put the Mode and knobs back where they start. Randomise and Stowaway's own die roll its five knobs and never its Mode.
- **Swooshbuckler starts empty.** The Tracks panel opens on the plain drop zone: drop your own sounds in, or click it to browse. The Load Demo Sounds button is gone, and no demo sounds are built into the app or the plug-in.

### Stowaway on the screen

- **Mod 4 is lemon yellow, no longer lime.** Stowaway's plate sits beside the modulators and its kelp green was too close to Mod 4's lime, most of all in the lighter kelps its lanes take. The modulators are now lilac, sky blue, rose and lemon; Stowaway keeps its kelp.
- **Its own plate**, at the bottom left beside Modulation: its nameplate with an **S**, the **On / Off** switch, the **Mode** menu, five wheels with their values, a scope strip, a die and a lock. A wheel that does nothing in the current Mode rests, and every wheel's tooltip says what it does in that Mode.
- **Off, the whole plate rests**: darker, a hollow **S**, and **Off** in its scope's window. Tracks waiting on it rest too: the lane is dimmed, its ride line lies still, and its tag shows a hollow **S** and says so.
- **The plate folds.** Folded, it is a slim plate with the switch, the Mode, a line saying what Stowaway is now and its scope, and Modulation has the rest of the row. The chevron, or a click on the nameplate, opens it to show the wheels, the die and the lock, and Modulation gives up the width. It eases open and shut, opens by itself the first time Stowaway is switched on, and is remembered in the session.
- **Stowaway shows in the sea**, in kelp green, with its name: a Sub lifts the whole swell and colours the water, a Wake lays a trail where Bus A's comet has just been, Fly is a third comet, and Dry is a lantern floating in the middle that glows with its level. Switched off, it shows nothing.
- **The window is 1520 x 924**, 24 taller than before, to give the bottom row room for Stowaway's plate. At its smallest it still opens whole on a 1440 x 900 screen.
- **Modulation is laid out as the other panels are**: its name, its hint and the **Cables** button in a title bar along the top, and the four modulators under it across the panel's width.

### Render Variations

- **What Varies says what you get**: **My Settings, New Passes** (where it starts: every knob, wire and modulator exactly as you set it, only the passes differ), **My Settings, Small Changes** (with **How Different**, how far each file may stray from your sound) and **Randomise Everything**.
- **What Each File Is**: **One Whoosh**, a single thrown whoosh from silence until it rings out, or **Whole Ride**, a set number of seconds (1 to 120) of the rig as you hear it with Play on, ride, passes, hits and modulation running. A ride is taken after two seconds of playing, so it never starts from silence, and fades for a moment at each end.
- **Batch** takes the place of the number you had to type: **New Batch Every Time**, **Repeat Last Batch**, or **Repeat Batch...** from the last six by name, date and time. A repeated batch gives the same files again with the same settings and sounds. The batch's number is still written into every file and shown in small print when a batch is done.
- **File Names**: **Counter**, **Date and Time**, **Preset and Counter** or **Batch Name and Counter** (a name you type), with a line that shows what the first file will be called. Nothing is ever written over.
- **Files**: **One File per Variation**, **One File with Markers** (every variation in one long file with a named marker at the start of each and a gap of silence between, 0.5 s to start; cue points in WAV, markers in AIFF, a list in the comments of FLAC; one take in Takes), or **Both**.
- A WAV or AIFF file has no room for markers once it reaches 4 GB, so a one-file batch that big is not started: the panel says so before you press Render and suggests fewer or shorter variations, or FLAC.
- **Before you render, the panel says what you will get**: for example "100 files, one whoosh each: about 5 minutes of sound, ready in about 20 seconds."
- Every menu item says beside it what it gives, and the tooltips say it in plain words.

## 2.0.0

### Interface

- **A new finish for the whole window: stamped ship's plates.** Every panel is a flat iron plate with hard, square corners, a pressed edge and a slotted bolt in each corner. Buttons, menus and tags are smaller plates set into it with their names stamped in, and scopes, waveforms, meters and text boxes are windows cut into the plate. Nothing is a pill and nothing has round corners except the things that are round on a ship: the wheels, the bolts, the lamps and the jacks. One rope runs under the header. The sea is a rectangular window in an iron frame with a bolted plate in each corner.
- **Hard edges everywhere.** Nothing in the window has a rounded corner: panels, buttons, menus, tags, text boxes, meters, fader caps, popup menus and the icons are all square-cornered, with sharp joins on their outlines. Only things that are round in life stay round: the wheels, the Swell button, bolts, lamps, jacks, ropes and cables, the moon and the stars.
- **A landscape window, with the tracks and the sea on top.** The window is now 1520 x 900. Tracks and the sea sit side by side across the top two fifths, and the sea is over three times the size it was. Under them are Ride, Bus A and Bus B in one row, then Hits and Output, then Modulation along the bottom. Every control is still on the one screen.
- **Knobs line up in columns.** Bus A, Bus B and the Hits share one knob spacing, and the Hits' seven knobs sit directly under Bus A's.
- **The header is in three groups**, with a thin rule between them: transport (Follow Host, Play, New), presets (Undo, Redo, the preset box, A / B, Randomise, its history and the star) and tape (the tape, Last 60 s, Variations, Takes). Settings is at the far right.
- **Ride is laid out again**: Swell at the left, the knobs in a row with Throw Length at the end, Throw under its Throw Length knob, and Follow Master beside Auto Ride.
- **Hits is laid out again**: the gate light, Aim, Sync Hits and the Gate and Duck boxes are together at the left of the panel.
- **Peak Tremolo** has its switch and name along the top of its group, its two menus at the left and its three knobs beside them.
- **Bus B's Ducked and Filtered** sit in a tinted group marked From Bus A, and while Link is on its Doppler and Width read Linked to A.
- **Window size.** The first time, the window opens at its full size or the largest that fits whole on your screen. It can be made smaller down to 85% and larger up to 200%.
- **The sea is the hero, and it moves properly.** It runs on the screen's own frame clock, up to sixty times a second however fast the screen is, and the swell rolls away smoothly instead of stepping. Rows go colder and hazier towards the horizon, the near crests are drawn as curves, and the water has its own colours so nothing on it can be mistaken for a bus. The sky is kept in one picture and painted again only when the view changes shape, and after five seconds of quiet the sea steps at a third of the rate.
- **The sea answers what it hears.** A pass leaves a bump in the water under it that rolls away with the swell; a hit fires a short cherry glow along the horizon and a ring on the water; a click drops a ripple where it landed; holding Swell raises the swell; and the moon's halo warms and widens while the limiter is holding the output down. A thrown whoosh is the same comet in brass, and brighter, labelled Throw.
- **The moon moved to the left of the sky**, with its glitter path on the water below it, clear of the Morph button and the readouts.
- **The mark in the stars.** Every so often, and whenever a take is put away, brighter stars pick out the outline of the logo in the sky, joined by faint lines. It twinkles for a few seconds and fades away. It replaces the outline that used to trace itself after a silence.
- **Comet labels keep their distance** from the panel's name, the recording lamp, the Morph button and each other.
- **One recording time.** The sea shows a blinking cherry lamp and the word Rec; the time is on the tape's own button in the header.
- **An empty sea says what to do.** With no sounds loaded it is calm, with one line of hint.
- **The morph pad docks** over the lower right of the sea on a plate of its own, with the sea dimmed behind it, instead of covering the whole picture. Two thirds of the sea stay in view.
- **The Morph button sits in the sea's top right**, clear of the moon and the readouts.
- **Scope strips.** What Bus A, Bus B, the Hits and the Output send on is drawn in a strip the width of the panel along its bottom, in place of the small waveform in the title bar.
- **New: the ride's last 8 seconds** in the Ride panel: where the ride has had Bus A's faders (coral) and Bus B's (turquoise).
- **Track lanes are coloured by their bus**: coral on Bus A, turquoise on Bus B, cherry on the Hits, with each further track on the same bus a step lighter or darker. The bus tag carries the bus's letter (A, B, or H for the Hits) on a small plate. The morph's ropes take the same colours.
- **Four whole tracks are always in view.** With more than four, the list scrolls a track at a time and never shows half a lane. Once tracks are loaded, the drop zone is one slim line under them.
- **A saved take is announced in the Tracks title bar**, in brass, and a click on the message opens Takes.
- **Modulators are laid out the same way whatever their type**, and each says what it is wired to ("1 wire - Bus B Swirl"). Cables now leave their jack straight up, out of the top of the card.
- **A new knob.** Every knob is a chunky, flat ship's wheel with six spokes, one of them a sand pointer you can't miss, inside a ring that fills with the value in its section's colour. There are two sizes on the whole screen, and the rows in Bus A, Bus B and the Hits sit on shared columns.
- **Every knob shows its value all the time**, under its name, in its own units ("6.4 s", "+3.0 dB", "35%"). It updates as you drag. Typing a value (right-click or Alt-double-click) and double-click to reset work as before.
- **The wheel turns with your hand.** While you drag, the wheel is exactly where the value is; let go while turning and it coasts on a touch before it settles. Presets and Randomise still swing the wheels in.
- **Modulation rings.** Each wire on a knob is a thin ring outside the value ring, in its modulator's colour; more wires stack outwards, a negative depth is dashed, and a dot shows where the modulation has the value right now.
- **Tidier cables.** Plugs sit on the right of the wheel's rim, never on a knob's name or value, and each cable comes up beside the text and turns in to its plug. Put the mouse on a modulator's card or on one of its plugs and its cables stand out while the others fade.
- **Meters with numbers.** GR and Out are slotted windows with their names above and a number under each: the deepest recent reduction and the highest recent peak, in dB. The Out bar turns brass above −6 dB and cherry for the last decibel. The Trim fader has a scale beside it and its setting under it.
- **Meters you can read.** GR and Out have dB marks, fall back at the same speed whatever the buffer size, and keep a line at the deepest recent reduction and the highest recent peak. The GR number shows the deepest recent reduction, so a short hit is not missed. Out shows the level going to tape, before Trim, so turning your monitoring down no longer makes a take look quiet.
- **Swell is a flat brass boss** with eight block handles, still the biggest thing in the Ride panel, with Throw right under it.
- **Buttons, chips, menus, switches and faders each have one look.** A button is an iron plate with a dark lip under it; switched on, the whole plate turns brass, or its section's colour, with dark lettering, and one that switches something carries a small square lamp slot that fills in. Play is the one brass key. **M** and **S** are small tags. Menus have a drawn arrow. A switch is a slot with a block that slides across, and **Peak Tremolo** is one, as are the choices in Settings that are on or off. Faders have a rectangular block cap in a slot, and the Output meters are slots cut in the plate.
- **Drawn icons** for the things that were letters: the cross that removes a track, the arrows either side of the preset name, the play and stop glyphs, the die on Randomise, the sliders on Settings and the page on New.
- **Three ways a control can be out of play, each drawn differently.** Greyed out: it can't be used now (the gate's knobs while Aim is on). Hollow, with a dashed arc or edge: it can be set but does nothing until something else is switched on (Peak Tremolo's knobs while it is off, Energy with Auto Ride off, Follow Master without a Master). A chain link in the other bus's colour: it is following another control (Bus B's Doppler, Width and Pass while Link is on).
- **One accent colour.** The two golds are now one brass, used for everything that is not a section. Bus A is coral, Bus B turquoise, the Hits cherry, and the four modulators have colours of their own (lilac, sky blue, rose and lime) that are none of those.
- **Each panel's title sits on a nameplate** riveted to the panel, with a tally in the section's colour at its left: a letter for Bus A and Bus B, a burst for the Hits, a picture for the others. The bus tag on each track is a small square plate in its bus's colour.
- **The names over the comets step aside** while the morph pad is open.
- **The scrollbar in Tracks, the Trim fader and the corner you resize by** are drawn in the same style as everything else.
- **The line over each waveform** (its length, its sounds, its file, or which hit is aimed) sits on a dark plate, so it reads over a loud sound and over the hit marks.
- **One way of writing names.** Every control, button, menu and tag is in Title Case ("Skip Silence", "Auto Ride", "Last 60 s", "Peak Tremolo") and every hint and message is a sentence. Nothing is in capitals any more except single letters (A, B, M, S) and acronyms (GR, LFO, MIDI), and the same name is written the same way in the window, the tooltips, the messages and this manual. A few names changed their small words to match: **One File per Whoosh**, **Match Pitch to Master**, **Show in Finder**.
- **Text always fits.** Every label, value and message is measured before it is drawn: it is set a little smaller when it has to be, never smaller than a readable size, and only a name of yours (a file, a preset, a track) is ever cut, in its middle so its start and its take number both stay. The smallest text in the window is larger than before, the faint text is easier to read, and the meter scales are full size.
- **Tooltips**: every one now starts with the control's name.
- **Tooltips come in two parts.** Rest on a control and it says its name and what it is set to out of what it can be; stay a moment longer and it grows into the whole explanation, with how to handle it and its key at the end. The how-to line that used to be repeated on every knob is now written once.
- **Plain words in the track tooltips**: Remove now says what it does.
- **One clock for everything that moves**, stepped with the real time of the frame, so nothing runs slow when the window is busy and no spring is thrown across the screen by a late frame. Sound still answers instantly; the interface eases, and never for longer than a quarter of a second.
- **The tape's reels spin up and coast down** instead of starting and stopping dead, the record lamp breathes while the tape is armed and waiting (and is solid while it writes), and Last 60 s flicks the reels back half a turn.
- **Each track's colour stripe breathes with its ride**, so the left edge of the track list reads as a row of lanterns.
- **A wire clicks in.** The plug drops onto its knob and settles, and the knob's ring flashes in the wire's colour.
- **A preset or a roll passes through the window as a wave**: the knobs set off left to right, row by row, over a quarter of a second, instead of all at once.
- **The die tumbles** through three faces when you roll it, then settles.
- **What the rig says back is said where you can see it**: a plate at the top of the open water that rises into place and fades after a couple of seconds. The footer keeps the same line as a log.
- **The web address and the version in the header are quieter**, so the transport and the tape read first.
- **The file name is shown on each track**, after its length and its count of sounds in the waveform (cut in the middle when it is long) and in the track name's tooltip.
- **A long preset name is never cut short** in the preset box: it is set a little smaller to fit.
- **New: Licences in About**, showing the notices of the software and typefaces Swooshbuckler is built with. They are also in THIRD-PARTY-NOTICES.md.
- **The manual is a full tour of the new window**, with a picture of every panel and of the things that open over it (Takes, Render Variations, the shortcuts list, a track lane, a throw on its way in, a rope from the morph to a track), an In a DAW section (which kind of track, what MIDI notes do, Follow Host, automation, where recordings go) and a table of every key.

### Performing

- **New: Load Demo Sounds.** A button in the empty Tracks panel fills four tracks with sounds made on the spot: a growl (Bus A), a stereo wind bed and air swishes (Bus B) and four hits. Press Play and you have a whoosh to shape before you have loaded anything of your own. One Undo takes them out again.
- **New: Throw.** A Throw button in the Ride panel (and the F key) fires exactly one whoosh: a single pass on both buses with a long approach, a peak and a shorter tail, and with Aim on the hits land on its peak. While the rig plays it goes on top of the ride. With the rig stopped you get just that one whoosh and then silence, so single whooshes can be made one at a time. The peak is heard half a Throw Length after you throw (within a few thousandths of a second), and the top of the Ride panel counts down to it ("Peak in 1.2 s"). The new **Throw Length** knob sets how long it lasts, from 0.3 to 6 seconds, or follows Rate.
- **New: Keys.** A Keys menu in the Ride panel sets what MIDI notes do. **Swell**: any held note holds Swell, as before. **Pitch**: the held notes set the pitch, each as its distance from middle C added to the Pitch knob; a chord is dealt out over the tracks in order, lowest note to the first track, so each layer gets its own pitch, and letting go glides back. **Throw**: every note throws one whoosh at that note's pitch, with how hard you play setting how close and loud it passes. The notes you hold are shown at the top of the Ride panel.
- **The app listens to every MIDI keyboard.** MIDI inputs are opened when the app starts and when a keyboard is plugged in.
- **New in the plug-in: Follow Host.** On by default: the rig plays while the DAW's transport plays and stops, with its tail, when it stops. Every transport start begins the ride from the same place, so the same project bounces the same way each time. Switch it off in the header to start and stop only with Play.
- **Play can be automated**, and the play state is saved with a DAW project. The app still always opens stopped.
- **Bounces keep the tail.** The plug-in now tells the host how long its tail can ring (6.5 seconds).
- **New: the Master track.** A star on each lane makes that track the Master, the one sound the others can follow (one at a time). Swooshbuckler then works out how the sound moves over its length: its loudness, its pitch and its brightness. Three things use it. **Followers** can follow **Master**, **Master Pitch** or **Master Brightness**, so any knob moves with the Master sound as it plays. **Match Pitch To Master** (right-click a lane) sets a pitched track's Semitones and Cents so it sits on the Master's pitch, to the nearest cent. **Follow Master**, a new button in the Ride panel, makes every other track's ride swell with the Master's loudness instead of its own slow wave; Energy still sets how deep the dips go.
- **New: choose a track's bus.** The bus tag on a lane is now a menu: **Auto** (by sound type, the default), **Bus A**, **Bus B** or **Hits**. A bus chosen by hand is marked ` *`, and the track keeps its type and its name. Saved with the session.
- **New: morph ropes.** Drag the rope from the A or B handle under the morph pad onto a track and that side of the morph is that one track, not its whole bus; the rest of the bus plays on unmorphed. Rope one side or both. With the morph off a roped track plays through its bus as usual. Double-click a handle to let the rope go. Ropes are saved with the session and let go when their track is removed.
- **The Master, the buses you chose and the ropes can all be undone**, and Render Variations renders with them.
- **A modulator's Follows menu is longer** (Master, Master Pitch and Master Brightness come after Output). If a DAW project automates that menu itself, check that lane: saved sessions and projects open with the same choice as before.
- **New: type a value.** Right-click a knob (or Alt-double-click it) and type a value in its own units, such as "-12 dB", "4.2 s" or "35%"; Return keeps it, Esc cancels. It works on every knob, the track faders, Semitones, Cents and Master Trim, and a typed value is one Undo step. Alt-click on a knob no longer resets it (double-click does).
- **New: Learn MIDI CC.** Right-click a track's fader or the Energy knob, choose Learn MIDI CC and move a fader or knob on a MIDI controller: it moves that control from then on. Nothing is mapped until you do, and the mappings are kept in the settings.
- **New: keyboard shortcuts.** Return is Play / Stop, R is Randomise, T arms and stops the tape and L saves the last minute, alongside F for Throw, the space bar for Swell and Cmd+Z / Shift+Cmd+Z for Undo and Redo. They never fire while you are typing in a text box or while a panel is open.
- **Shortcuts you can see and change.** Settings now lists every action Swooshbuckler can do with the key it has: click a row and press the key you want, Esc leaves it as it was and Backspace takes the key away. A key another action already has is only moved once you say so, and **Reset to Defaults** puts them all back. Your keys are kept with the rest of the settings. There are keys for the rolls ([ and ]), for keeping one (K), for stepping through the presets (, and .), for the morph pad (M), the cables (C), Takes, Render Variations and Settings, as well as the ones that were there before.
- **The key is shown wherever the action is**: beside the item in the menus, at the end of the control's tooltip, and - in the app on a Mac - in a menu bar of its own (File, Edit, Transport and View). No control spells a key out in its own words any more, so a key you change reads the same everywhere, including the hint under Swell, the sea's tooltip and the line along the foot of the window.
- **Wander carries on with the window closed.** The morph dot's wander now runs inside the rig, so it keeps moving when the Swooshbuckler window is closed and is part of an offline bounce. It no longer moves the Morph X and Morph Y controls, so it writes no automation.
- **New wander shape: Butterfly**, the butterfly curve, at the end of the shape menu.
- **New: a history for Randomise.** Two arrows beside Randomise step back and forward through the last 20 rolls and the settings you had before the first of them; each comes back as you left it. A star keeps the current roll as a preset of your own.
- **New: section dice and locks.** Ride, Bus A, Bus B, Hits and Output each have a die that rolls just that section, and a padlock that keeps the section out of the header's Randomise (and out of Randomise Everything in Render Variations). The locks are saved with the session.
- **Randomise leaves every other knob where it is.** A roll used to put every control it didn't roll back to its default, so Hold, Floor, Return, Width, Bend and Throw Length were reset each time. Now only the rolled knobs move. Width and Bend have joined the roll, within safe ranges (Width 35 to 100%, Bend 30 to 90%). Factory presets are still complete looks that reset what they don't set, and the tooltip says so.

### Recording And Rendering

- **New: Render Variations.** A Variations button in the header opens a panel that renders a batch of whooshes straight to files, in the background and much faster than real time (100 whooshes of 3 seconds in about 20 seconds). Choose the **Count** (1 to 1000, 100 unless you change it), the **Length** of each whoosh, and **What Varies**: **Randomise Everything** (a fresh Randomise roll per file), **Small Changes** (the settings as they are, nudged by up to **Amount**, with each track starting a little further in) or **Seed Only** (the same settings, different passes). Each file is one thrown whoosh rendered from silence until its tail has rung out, through the same output stage as the tape and in the tape's format, named `<Name>_001` onwards in a dated folder of its own (or a folder you choose, where numbers carry on and nothing is written over). A progress bar shows the percentage, "37 of 100", the file in hand and the time left; **Cancel** keeps the files already rendered and leaves nothing half-written. The rig keeps playing while a batch renders, and the header button shows how far it is. The same **Batch Seed** renders the same batch again, and every file's description lists the settings it was made with. The rendered files join Takes.
- **New: Takes.** A Takes button in the header, with a count, opens the last 20 recordings of this run: tape takes, whoosh files and Last 60 s saves, each with a small waveform, its name and its length. Click one to hear it (it plays over the rig and is not recorded), drag it out to the Finder, Explorer or a DAW track, show it in its folder, star it to keep it in the list, or bin it to the system trash. Clicking a "Saved ..." message now opens Takes.
- **New: One File per Whoosh** (in Settings, off by default). The armed tape closes its file each time a whoosh has ended and opens the next for the next one, so a session of riding leaves a folder of separate, numbered whooshes. A whoosh has ended when the level has sat about 25 dB under its peaks for three quarters of a second, or when a thrown whoosh has rung out with the rig stopped. Sounds with less than a fifth of a second of level in them are not kept.
- **Markers in WAV takes.** Takes carry cue points with labels at every doppler pass peak (Pass A, Pass B), every thrown whoosh's peak (Throw) and every aimed, synced or gated hit (Hit), so a long take arrives already spotted in tools that read WAV cues.
- **File names you can use.** Recordings are named after the preset, or a **Take Name** you set in Settings, with a four-digit counter that carries on while Swooshbuckler is open: `Jet Passes_0007.wav`. **File Names** in Settings switches to the date and time form.
- **Every file says how it was made.** WAV, AIFF and FLAC recordings all carry a description (version, preset and the main settings) and a **Creator**, which you can set in Settings.
- **Last 60 s can keep 3 or 5 minutes.** **Keep the Last** in Settings sets it. The sound is held in memory: about 23 MB a minute at 48 kHz, 92 MB a minute at 192 kHz.
- **New setting: Skip Silence** (in Settings, on by default). The armed tape now judges quiet against the recent peaks: it stops rolling once the output has sat about 25 dB under them for three quarters of a second, and starts again, a quarter second early, when the sound comes back, with a short fade at each join. Before, it only stopped under a fixed, very low level, which a playing rig never reaches. Deep, slow swells leave gaps for it to skip; a busy rig with a steady bed is still recorded almost whole. Switch it off and the tape rolls all the time, for one continuous take.
- **Last 60 s is written the way the tape is set**: the same File Type, Bit Depth, Sample Rate and Channels (it was always a stereo WAV at the rig's rate).
- **16-Bit recordings are dithered**, so quiet fades end in a faint steady hiss and not in grit.
- **More room for a slow disk at high sample rates.** The tape buffers about 3 seconds of audio at any rate before anything is lost (at 192 kHz it was under 0.7 s). If audio is lost, the message that names the saved file says how much, and the figure is now right at high sample rates.
- **Recordings name their author.** The broadcast-wave details in WAV files give Samuel Justice as the originator reference.

### Keeping Work

- **New: your own presets.** **Save Preset...** in the preset list saves the settings as they are under a name, and they appear under **Your Presets** after the factory ones, with **Rename Preset...**, **Delete Preset** and **Show Preset Folder**. Tick **Include Modulators and Wires** to store those too. Each preset is a small `.swooshpreset` file in a `Swooshbuckler Presets` folder beside the settings: send the file to share it, drop one on the window to load it. **<** and **>** step through your presets as well.
- **New: A / B.** An A / B button in the header holds two sets of the settings a preset owns; click to switch, and **Copy to Other** in the preset list copies across. Both sets are saved with the session.
- **New: Undo and Redo for everything.** Two arrows in the header, and Cmd+Z / Shift+Cmd+Z wherever you last clicked in the window, take back knob moves, presets, Randomise rolls, section dice, A / B, New and track edits, in the order you made them. A preset or a roll is one step however many knobs glide. New is one step too: Undo brings back the tracks, the settings and the wires.
- **New: session files.** **Save Session As...**, **Save Session**, **Open Session...** and **Recent Sessions** in the preset list (Cmd+S, Shift+Cmd+S and Cmd+O in the app) keep a whole session, audio included, in one `.swooshsession` file. The app's window title shows the session's name, and a session file dropped on the window opens. The app and the plug-in read each other's files.
- **Sessions are about a quarter smaller.** The saved state (session files, the app's own copy and what a DAW project stores) is now written in a compact form: a session with 7 seconds of audio went from 1167 KB to 877 KB. Sessions and projects saved before still open.
- **The app keeps a safety copy of your session.** About once a minute when something has changed, and a few seconds after a track is loaded, edited or removed, the session is saved in the background without holding up the interface. If the app doesn't quit properly, the next launch opens that copy.

### Sound

- **New: Pass Mode.** Each bus has a Pass menu in its title bar. **Bed** is the two overlapped doppler passes as before: a steady level, best for beds and air. **Fly-By** plays one pass at a time, with a long approach, the peak at the closest point and a shorter tail, so a tone or a sound with a sharp start is heard once and at one pitch (in Bed the incoming and outgoing pass sound together about a third of the time; in Fly-By under a tenth, and far quieter). The passes peak at the same moments, so Aim, Link and the sea work the same; a linked Bus B uses Bus A's mode. Both buses start on Bed. The presets Jet Passes, Monster Swells and Fast and Furious now use Fly-By on Bus A.
- **New: stereo beds.** A stereo file used to be folded to mono when it was loaded, which is right for a doppler pass but narrowed wide ambiences. A stereo file whose two sides differ now keeps its width, and a stereo sound on Bus B with Pass set to Bed plays wide: as wide as the file at Doppler 0%, folding into the moving point as Doppler rises, and scaled by Width. Bus A, the hits, thrown whooshes and Fly-By passes still play the mono sum, and so does a track with Vari off or a sound being morphed. Mono files and older sessions sound exactly as before. A stereo sound takes about twice the memory of a mono one, and sessions store the extra only for sounds that have it.
- **The passes move the colours when the faders are still.** With Auto Ride off, a low Energy, or Swell held, Low End, Swirl and Filter now follow how close each doppler pass is, not just the level (which hardly moves then). On a steady sound with Auto Ride off, the Filter and Swirl now sweep with every pass about as much as they do with the ride on, and the Low End lift comes down between passes. With the ride at its default depth or deeper, the sound is unchanged.
- **Fly-By is as loud as Bed.** A bus on Fly-By used to be about 1 to 2 LU quieter than the same bus on Bed. Its passes are now 1.8 dB louder, which puts the two modes within half a LU of each other on steady and gappy sounds alike. The presets that use Fly-By (Jet Passes, Monster Swells, Fast and Furious) are that much louder.
- **Auto Ride off and Swell no longer run hot.** With every fader up all the time the mix was about 4 dB louder into the limiter (which then squashed the peaks by 5 to 6 dB). The mix is now eased down to match the ridden level, by up to about 5 dB, so switching Auto Ride compares movement and not loudness, and Push and Inflate behave the same either way. A Swell is still a push: the level comes up at once and eases back over a couple of seconds if you keep holding. Settings with Energy at 35% or more sound as before; sessions with Auto Ride off or a lower Energy are quieter and less squashed.
- **A touch of head shadow.** When a pass is off to one side, the ear turned away from it hears a little less top end, so a pass feels like it goes around your head. It is subtle, and a mono fold-down is as solid as before.
- **Doppler pitch like a real fly-by.** A pass now rises in pitch on the way in by more than it drops on the way out (at Doppler 100% and Bend 100%: about 9.4 semitones up, 6 down), the way a passing car or plane sounds. The total bend is the same size. High Bend settings sound more like a scream coming in and less like a dive.
- **Bend changes the pitch only.** How a pass swells and brightens is set by Doppler alone; turning Bend down no longer flattens the swell or makes the bus louder.
- **The two passes of a bus stay half a pass apart at any Chaos**, so a bus keeps a steady level (with Auto Ride off, a bed no longer dips and bumps at random as Chaos goes up). Chaos still varies each pass's length, speed, closeness and direction.
- **Low End's sub octave is steadier.** It follows the lowest part of the sound (about 40 to 120 Hz) and no longer flips at random on the noise between sounds, which was heard as rumble after a sound stopped.
- **Fill echoes are different on every track.** Each track has its own echo times (around 0.5, 1 and 2 s, in uneven ratios), so layered tracks no longer echo together on a half-second grid.
- **A new reverb in Space.** The reverb is now a smooth, dense room with no metallic ring: eight delay lines that feed each other, breathing slightly so no single note rings on. It starts about 15 ms after the sound and leaves the low end (below about 150 Hz) dry, so whooshes and hits stay clear in front of it, and it is wide while staying solid in mono. The tail grows from about 1 second to about 5 as Space goes up.
- **Space no longer leans on the limiter.** The dry sound is eased down as the room comes up (by up to about 5 dB at 100%), so the top of the knob is a wash and not just more level: at Space 100% the limiter now works about a quarter as hard on the default sounds, and the output is a little quieter there (under 1 dB). At the default 30% the level is about the same as before. The swells stay a little more distinct at the top than they were.
- **The Space echoes are less rigid.** The two ping-pong echo times are no longer in a simple ratio and each drifts by a few milliseconds, so the repeats don't settle into a fixed pattern.
- **Filter, Swirl and Low End recover sooner after a big swell.** The recent peak they measure against now falls back over about one pass (it follows Rate), not over a fixed few seconds.
- **The same feel at every sample rate and buffer size.** The glides behind the knobs, the ducking and the level matching are now timed in milliseconds, not in processing steps.
- **True-peak limiting.** The limiter now reads the waveform between the samples as well as at them, so a take stays under the Ceiling when it is converted to another sample rate or format, or played through a converter. On noisy hits the level between the samples used to reach about 3.5 dB over full scale with the Ceiling at −0.3 dB; it now stays at the Ceiling. The limiter's delay is 2 ms (it was 1.5 ms), still constant and reported to the host.
- **The limiter lets go to suit the sound.** A short over, such as a hit, is let go within a few hundredths of a second, so it no longer pulls the whoosh down behind it for a tenth of a second or more. Reduction that lasts is held steadily and let go over about a second, so a loud swell keeps more of its shape at high Push and heavy bass stays cleaner.
- **Inflate comes before Push.** Inflate now works on the mix at its own level and Push drives the result into the limiter, so Inflate does the same thing wherever Push is. The default sound is as loud as before (within 0.2 LU, as are the factory presets).
- **The morph keeps the dynamics of both buses.** With the dot between A and B, the level now follows the mix of the two buses' loudness, so a swell or a hit on one bus comes through at nearly its full size (about 3 dB down in the middle of the pad). Before, a swell on the louder bus was pulled halfway down towards the quieter one (a swell 26 dB over the other bus came out 13 dB down in the middle). With the two buses at different levels, the middle of the pad is now louder than it was, and the level moves evenly from one side to the other in every mode.
- **Glide keeps attacks sharper.** When a hit arrives, the gliding partials line up on it and no longer smear ahead of it. With the dot near one side there is now nothing ahead of the hit; towards the middle of the pad there is about 5 dB less than before.
- **Stop lets the tail ring out.** Pressing Stop lets go of the sounds and lets the Fill echoes, the passes in flight and Space die away, in your speakers and on the tape, for up to 6 seconds, then rests. A take used to end in a cut at full level 60 ms after Stop; now it ends with its tail. Play during the tail starts again at once.
- **Vari on and off are closer in level when pitched up.** With a track's Semitones up, Vari on now carries a small make-up (1 dB per octave). On a hissy sound the two settings used to differ by 2 to 2.4 LU at +7 and +12 semitones; they are now within 1.4 LU, and within 1.1 LU on tonal sounds.
- **Cleaner pitched-up samples.** A track playing faster than it was recorded (Pitch or Semitones up, or a 96 kHz file in a 48 kHz session) no longer folds its high end back down as harsh, off-pitch tones: what would go above the top of the range is filtered out. Bright, hissy sounds pitched far up are quieter than they were, because that fold-back was most of their level. A sound playing at its own speed is sample-for-sample the file, and slightly brighter than before when it plays a little off speed.
- **Auto gain respects peaks.** The automatic loudness trim no longer lifts peaky sounds (hits, clicks) over full scale: it stops when the loudest peak reaches 0 dBFS. Such tracks come in quieter than before; steadier sounds are levelled as they were.
- **Fast doppler passes stay clean.** A pass that comes in fast plays the sound up to twice as fast, and the top of a bright sound used to fold back down as whistles sweeping the wrong way. What would go above the top of the audible range is now filtered out: a 20 kHz test tone through the fastest pass used to leave fold-back only 4 dB under the sound, and now leaves it 70 dB under. Bright sounds also keep a little more top end through every pass. The rig uses about 1% more of one processor core.

### Fixes

- **A rope stays off its handle.** The rope from the morph's A or B handle to a track is tied under the handle's plate, so it no longer lies across the letter and the name written on it.
- **Play straight after Stop doesn't click.** Pressing Play while the sounds were still letting go (the first 60 ms after Stop) used to cut them mid-wave. They now fade out over 5 ms first, then start again.
- **Swirl no longer clicks.** The phaser and flanger sweeps are now smooth from sample to sample. Before, they moved in small steps about 1,500 times a second, which put a faint grit on clean, tonal sounds at high Swirl.
- **Space at 0% is really empty.** Turning Space back up no longer plays back old echoes and reverb from before it was turned off.
- The doppler delay is worked out at full precision, which removes a trace of noise on long, slow passes at high sample rates.
- **Switching the morph on and off is clean.** The morph runs about 43 ms behind the buses, and its fade used to mix the live sound with that late copy, which was heard as a doubled sound for a third of a second. The fade now runs against a copy of the buses lined up with the morph, joined on with a 10 ms splice. Switching the morph on again no longer plays back a scrap of sound from the last time it was on.
- **Vari off holds its level.** Noisy sounds used to come out 1 to 3 dB quieter through the pitch shifter, more the further the shift; a steady tone could move by up to 0.8 dB with the setting. Both now come out at the level they went in. Shifting up still loses whatever goes above the top of the audible range, as it must.
- **Hits with Vari off have no pre-echo.** A shifted hit used to be preceded by about 20 ms of its own sound, some 25 dB under it. Nothing of a hit is now heard before it starts.
- **A take with no sound leaves no file.** Arming the tape and stopping it before anything played used to leave an empty file behind.
- **The tape stops rolling when the rig rests.** With Skip Silence on, the tape used to show as capturing from Stop until the next Play. It now stops once the tail has died away.
- **Tape settings changed in the app are kept.** A change to the recording folder, format or Auto-Arm made while the app was open could be undone when the app quit and saved the session. The app and the rig now share one settings file handler.
- **The safety copy is only written when you change something.** With Wander on, the moving morph dot used to count as a change, so the session was saved every minute for as long as the app ran. Only your own edits count now. Dragging how deep a wire reaches counts as an edit too (it didn't before, so that change could be missing from the copy).
- **Undo uses about half the memory.** Each undo step in Tracks held the sound plus the extra copies the rig keeps for clean pitched-up playback (nearly as much again). A step now keeps only the sound and gets its copies back when you undo to it. The whole undo history is also limited to about 500 MB of audio: past that, the oldest edits are forgotten first, and the latest one can always be undone.
- **Replaced sounds are freed when the audio stops.** A sound you had replaced or removed could stay in memory for as long as the audio device was stopped. It is now let go at once.
- **The wander shape that traces the logo is called Cherries.** Sessions and presets that use it are unaffected.
- **Start flags are saved.** A track's start flag now comes back with the session and with the plug-in's state in a project. Loading a new file onto a track, or removing the track, puts the flag back at the top, and Cmd+Z (Ctrl+Z on Windows) brings it back along with the sound.
- **Every added file is accounted for.** The status line says how many files went in, how many didn't fit ("2 didn't fit (ten tracks at most)") and which couldn't be read, and tells you when only the first 10 minutes of a long file were loaded ("Loaded the first 10:00 of 23:41"). Status messages use plain words throughout ("Added", "Removed").
- **Pasting between sample rates is clean.** Copying from a file at one sample rate and pasting into a track at another converts the audio with the same filtered resampler the tracks play through.
- **Safer sample swaps.** Sample data that has been replaced is kept until playback has really let go of it, even if the audio engine is paused or bypassed at that moment.
- **Cleaner monitoring at a high Sample Rate.** When the tape's Sample Rate is above the device's, what you hear (and what your DAW gets) is now filtered before it is brought down to the device rate, so the extra high end no longer folds back into the audible range, and it is held to the Ceiling again afterwards. The reported delay stays exact. The recorded file was always clean and is unchanged.
- **A smaller app.** An unused graphics library is no longer built in. Nothing looks or sounds different.

## 1.4.2

- **New-version notice.** Swooshbuckler tells you when a new version is out: when you open it and a newer release has been published, a small window offers Download (the release page), Later or Skip this version. It checks in the background at most once a day, and says nothing when you're offline. The sound, the parameters and saved sessions are unchanged from 1.4.1.

## 1.4.1

- **The passes in the sea show their bus.** Each doppler pass glows in its bus's colour (coral for A, turquoise for B) with a small label above it naming the bus, and the track when it is the only one on that bus.

## 1.4.0

- **Every knob reworked so all of its travel is usable.** Each one was measured across its range and remapped; the details and numbers are in [docs/knob-audit.md](docs/knob-audit.md). The main changes:
  - Energy dips evenly in dB, all the way to silence. Fill's echoes come after the fader, so they fill the ride's dips. Chaos varies the size of each swell. Rate shows the swell time.
  - Track faders are 30 dB faders in dB, and Pitch is finer near the middle.
  - Width really pans, at any Doppler. Filter sweeps instead of just turning the level down. Drive and Swirl add character without jumping in level. Ducked by A reaches -20 dB, and Filtered by A works whatever the Filter is set to.
  - Hit Boost is -3 to +12 dB, Duck reaches -12 dB, Floor is curved, and Sensitivity is spread out in every gate mode (Level now follows the recent peak).
  - Push is 0 to +15 dB, Ceiling -6 to 0 dB, Master Trim stops at 0 dB, and Space no longer pushes wide beds out of phase. Inflate's last 30% gets harder.
  - Tremolo Depth and Threshold read in dB and are even.
  - Modulators run from 20 s cycles to 8 Hz and reach every knob without being smoothed away. Random starts moving straight away, and the Follower runs from 2 s to 26 ms. Morph X holds its level, and Glide no longer collapses.
- **Removed:** the Input parameter (the plug-in has no audio input).
- Saved sessions and automation use the new curves, so they can sound different.

## 1.3.0

- **AIM: hits on the peaks.** On by default for new sessions: Swooshbuckler looks ahead to each doppler pass's peak on buses A and B and fires every hit track early by its own lead-in, so the transients land right on the peak. Sensitivity sets which peaks earn a hit. Sessions saved before keep the hit gate they were made with.
- **Peak Tremolo.** A tremolo that shakes only the loudest moments, deepening as the level nears its peak: On/Off, Sine, Square or Flutter, and whether it shakes everything, the buses or the hits, with Depth, Rate and Threshold. It sits at the left of Output.
- **Master Trim.** A fader by the OUT meter for how loud you hear it; the tape still records at full level.
- **Modulation depth from the control.** Cmd-drag (Ctrl on Windows) a modulated knob to set its newest wire's depth, including negative; Cmd-double-click sets +50%. Negative wires draw dashed.
- **Modulate each track's pitch.** Drag a MOD jack onto a track's Semitones box for smooth pitch modulation (a 100% wire swings two octaves).

## 1.2.0

- **LINK the buses.** A LINK button in Bus B's title bar makes bus B fly the same doppler passes as bus A (same moment, closeness and direction) with A's Doppler and Width, so the two buses move as one source for a consistent whoosh. B keeps its own Bend. Turn it off (the default) to keep energy beds on B moving on their own; B's own Doppler and Width come back as you left them. Switching it fades bus B briefly instead of clicking.

## 1.1.0

- **Per-track pitch.** Every track has its own Semitones (±24) and Cents (±100), on top of the Ride's Pitch knob, and a **VARI** switch:
  - VARI on (the default): varispeed, like tape. The pitch and the speed change together.
  - VARI off: the pitch changes and the speed stays the same, through a new pitch shifter built for Swooshbuckler. It keeps attacks sharp and adds about 43 ms of delay to that track; synced hits allow for it.
  - Pitch glides to a new setting, and switching VARI fades the track rather than clicking. Each control is a host parameter, saved with the session; presets leave them alone.

## 1.0.2

- **Listed under Sammy J.** Hosts show it in a Sammy J folder with the other plug-ins, and the Windows installer names Sammy J as the publisher. The sound, parameters and saved sessions are unchanged.

## 1.0.1

- **Tracks show their bus.** Each track's name row has a BUS A, BUS B or HITS tag in that section's colour, and it follows the sound type.
- **Clearer names.** Sound types, presets, wander shapes, menu items, tooltip headings and the parameter names your DAW sees are in Title Case ("Tonal Content", "Steady Energy"). Tracks named after their type are no longer numbered. Old sessions still find their preset.
- **Undo across tracks.** Cmd+Z (Ctrl+Z on Windows) undoes the latest load or removal on any track, and selects it. Remove three tracks and three presses bring them all back. Shift+Cmd+Z redoes.
- **Boost shows the real gain.** The hits' Boost knob now reads −6 to +12 dB (default +6 dB), the gain the hits actually get. The sound is unchanged.
- **Follower source.** A Follower modulator can follow Bus A (the default), Bus B, the Hits or the Output.
- **Lorenz wander.** The morph pad's default wander shape is the Lorenz attractor: two wings, never the same path twice.
- **Morph pad tidy-up.** The shape menu has room for its names, and the moon no longer shows through the MORPH ON button.
- **Tape reels** run the right way.
- **Type tooltips** say what each type is for.
- **About** says what Swooshbuckler does, and the copyright year is the build year.
- **Windows** no longer offers CAF and M4A files, which only load on macOS.
- **README** is a full tour of the window, with a screenshot of each part.

## 1.0.0

First release: the app (macOS and Windows), VST3 and AU.
