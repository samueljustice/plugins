# De-Honk

A plug-in by **Samuel Justice** that takes the honk out of the low mids of a finished mix. It can also reach down into the sub bass and up into the upper mids.

In a trailer mix, many of the sounds and much of the music have each been through a bass enhancer, a saturator or another harmonic generator. Each one adds harmonics above the bass so it reads on small speakers. Summed across the mix, those harmonics pile up between roughly 120 and 500 Hz as a nasal, boxy build-up. De-Honk listens for that build-up as the mix plays and takes it down with narrow cuts that come and go with it. The bass and the body of the mix are left alone.

It goes on the master bus, before the limiter. It works in mono, stereo and surround up to 7.1.4, and with Lookahead off it adds no latency. It comes as VST3, AU and AAX plug-ins and as a standalone app, for macOS and Windows. Hosts list it as **SammyJs De-Honk**.

**This is an early test build (0.0.4).** It is for a few people to try on real mixes and report back. Controls, presets and the sound may change before the first full release, and sessions saved with it may not open the same way in a later version.

<img src="docs/screenshots/pond.png" width="960" alt="The De-Honk window in the pond view during a busy passage of a trailer mix: geese on the bank where it is cutting, the sound recordist working them, trees at the range edges, and the pond and graph switch at the top right of the picture; below, the band view with a cut of 3.7 dB, the shelf of seven range tabs with each range's frequencies, the knobs, the Delta and Compare buttons under their listen caption, and the bottom row.">

## Getting the test build

The test build is on its own release page, not in the Sammy J's Plugins installer. Samuel sends the link to the people testing it. There is one installer for each system:

- **macOS** (`DeHonk-0.0.4-macOS-Installer.pkg`): the VST3, AU and AAX plug-ins and the app. Choose Customize to pick. Signed and notarised; universal (Apple silicon and Intel), macOS 11 or later.
- **Windows** (`DeHonk-0.0.4-Windows-Installer.exe`): the VST3 and AAX plug-ins and the app. 64-bit Windows 10 or later. The installer may not be code-signed, so Windows may warn before running it: choose More info, then Run anyway.

The AAX for Pro Tools is signed by hand after the release is made. Until it is, the installers on the release page have no AAX in them; download them again once it is there.

**If you tried an earlier test build.** Sessions and presets saved with it come back as they were, and nothing new is switched on in them. One thing differs: Woof's lowest edge now covers 20 to 80 Hz where it covered 45 to 80 Hz, so automation written for that edge lands on different frequencies. The edge's saved setting is not affected. The [change log](https://github.com/samueljustice/plugins/blob/main/dehonk/CHANGELOG.md) lists what changed in each build. The installers remove the first test build's `De-Honk` files, so a host never sees two copies; to the host it is still the same plug-in.

## How it works

De-Honk splits what it watches into six ranges, each with its own kind of build-up, and has a seventh, Snap, for clicks. It measures the mix in narrow bands, a semitone apart, compares each band with its neighbours, and cuts a band that stands out. A cut goes in and lets go as the build-up comes and goes, so a passage without honk passes through untouched. It acts only while the mix is louder than the Threshold.

Bass enhancers add their harmonics above a low fundamental. De-Honk protects a fundamental it can hear below a band, so a note's own pitch is kept while the harmonics piled on top of it are reduced.

There are two ways of deciding what stands out, set by **Detection**:

- **Fast** looks at each band as it is now and cuts a build-up as soon as it shows.
- **Steady** looks at each band's level averaged over about a second, and only cuts a peak that is narrow: a lift that is broad across the spectrum is left alone. It is steadier, and kinder to dense, noisy textures such as rumbles and thick ambiences. On real mixes it cuts about half as much. The price is time: it is slower to catch a new build-up, typically by one to three seconds, and in a dense mix it may leave a mild one alone.

Neither is the right answer for every mix. The cuts themselves, how fast they go in and how slowly they let go, are the same at both.

## The two views

The picture in the upper half of the window has two views. The small switch at its top right, **pond** and **graph**, chooses between them. The choice is saved with the session, and a new De-Honk opens in the view chosen last. It is not a parameter, so a host cannot automate it. Everything under the picture (the range tabs, the knobs, the bottom row) is the same in both.

- **Pond** is the pond with the band view under it. The pond is for glancing at while mixing; the band view is the exact reading.
- **Graph** is one large graph of the spectrum from 20 Hz to 20 kHz, with the cut being applied drawn over it. It is the view for setting ranges and limits precisely. While the graph is showing, the pond is not drawn at all.

### The graph

<img src="docs/screenshots/graph-upper.png" width="960" alt="De-Honk in the graph view with Woof, Tub, Fog, Yap and Sting on and Woof's lower edge at 20 Hz: the cut curve hangs from 0 dB with a dip in each range's colour, the Max Cut line steps down to 3 dB under 58 Hz and to 4 dB over Yap and Sting, and below it the mix's spectrum in blue has red where the cuts take from it. The chip at the lower right reads cut 5.5 dB.">

The upper part of the graph is the cut. A dark line hangs from 0 dB and dips where De-Honk is cutting, each dip filled in its range's colour. This is the cut that reaches the output, on the dB scale at the right. A pale shape behind each dip shows the deepest it has been in the last second or so.

The lower part is the mix. The blue shape is its spectrum. It shows the shape only and is not on the cut's scale. Red under a dashed line is what the cut takes out of it.

Each range is a shaded stretch with its name at the top. A range that is switched off is grey. Snap has a small tab of its own under the cut scale, around 2.5 kHz. The chip at the lower right gives the deepest cut at the moment.

The bar at the left is the level of the whole mix in dBFS, which is what the Threshold is compared with. It turns red once the mix is over the Threshold.

Three things can be dragged, as in the band view (see below): the round handles at the top between the ranges, the Threshold (the flag on the level bar), and Max Cut (the dashed line, with a grip at its right-hand end). The Max Cut line steps where a range has a limit of its own: under 58 Hz, over Yap and Sting while their amount is locked, and over any range whose amount is unlocked.

A click on a range in the graph selects it, as a click on its tab's name does. With Delta on, a click does something else: see [Listen](#listen).

### The band view

The strip under the pond is the exact reading in the pond view: the sound coming in as blue bars, a semitone each, from 20 Hz to about 7 kHz; what is being taken out in red; and the ranges as coloured stretches. The number at the right is the deepest cut at the moment. Bars below 41 Hz appear only while Woof is on and reaches down there, and bars above 2.6 kHz only while Yap or Sting is on, because those bands are measured only when a range uses them.

Three things in it are set by dragging them. The pointer changes over anything that can be dragged, the handle lights up, and a label shows its value. A handle moves from where it is by as far as you drag it; hold Shift (or Cmd) to move it a tenth as far. A double-click puts it back to its default.

- **The edges between ranges:** the vertical lines with a round handle at the top. Drag left or right.
- **Threshold:** the grip on the level bar at the left, and its line across the bands. Drag up or down. The level bar (captioned "level") shows the level of the whole mix, which is what the Threshold is compared with. The bar, the grip and the line turn red while the mix is over it and De-Honk is acting.
- **Max Cut:** the dashed line across the top, with a grip at its right-hand end. Drag up or down.

With the dialogue sidechain on, a small dot under a bar marks a band that is being left to the dialogue.

## Controls

**Threshold** (-60 to 0 dBFS, default -16). De-Honk acts only while the mix is louder than this. It is fully off below it and fully on 6 dB above. At the bottom of the range, Always, it acts at any level. Set it with the knob or by dragging it in the band view or the graph.

**Depth** (0 to 100%, default 50%). How much of the detected excess is removed. No cut goes deeper than Max Cut. At 0 nothing is cut. A range whose amount is unlocked uses its own depth.

**Max Cut** (3 to 12 dB, default 6 dB). The deepest any one cut may go, whatever Depth is set to; neighbouring cuts can overlap slightly. Set it with the knob or by dragging the dashed line in the band view or the graph. Three things can be lower than the knob says: under 58 Hz no cut goes deeper than 3 dB; Yap and Sting stop at two thirds of Max Cut while their amount is locked (4 dB at the default); and a range whose amount is unlocked uses its own max cut.

**Focus** (Broad to Narrow, default 20). How narrow a build-up has to be to count. Broad responds to a whole bump; Narrow responds only to single ringing resonances. The cuts themselves are narrow either way. A range whose amount is unlocked uses its own focus.

**Attack** (5 to 40 ms, default 14 ms). How quickly a cut goes in once a build-up has been found. In the window, turn it down for a faster attack, up for a slower one. In a host's automation lane and on a control surface Attack runs the other way round: higher is a shorter attack. The time shown is right either way. Release sets how a cut lets go. A range whose timing is unlocked uses its own attack.

**Release** (50 ms to 1.5 s, default 400 ms). How slowly a cut lets go once its build-up has gone. Longer holds each cut steadier; shorter follows the mix more closely. It is for cuts that have settled on a clear build-up: a light cut that comes and goes, or one whose build-up has moved to the next note, lets go quickly whatever is set here. Under the Threshold every cut closes straight away. A range whose timing is unlocked uses its own release.

**Detection** (Fast or Steady, default Fast). The two-part switch under the knobs. See [How it works](#how-it-works).

### The ranges

The seven tabs on the shelf under the picture are the ranges, each in its own colour: the colour of its stretch of the band view and the graph. Under its name each tab shows the frequencies it covers, and follows the edges as they are moved; Snap's reads "clicks, 2.5 kHz".

- **Woof:** the low end booming on every hit, about 60 to 110 Hz. Its lower edge can be dragged down to 20 Hz. Off at first.
- **Tub:** tubby weight just above the bass, about 110 to 200 Hz. This is where added bass harmonics pile up first. On at first.
- **Fog:** low mids clouding over when music and effects stack up, about 200 to 400 Hz. On at first.
- **Bark:** hard, shouty midrange, about 400 Hz to 1.5 kHz. Off at first.
- **Yap:** a narrow peak in the upper mids that keeps coming back, like a ring on one note, about 1.5 to 3 kHz. Off at first.
- **Sting:** the same higher up, where a peak that keeps coming back turns piercing, about 3 to 6 kHz. Off at first.
- **Snap:** sharp clicks and pops around 2.5 kHz. It takes the edge off a pop that the rest of the sound does not share, and leaves drum hits and steady sounds alone. It works at any level, whatever the Threshold. Off at first.

The edges between the ranges can be moved in the band view and the graph, each within its own stretch: the bottom of Woof from 20 to 80 Hz, then 90 to 150 Hz, 160 to 280 Hz, 300 to 600 Hz, 800 Hz to 2.2 kHz (the top of Bark), 2.5 to 4 kHz (between Yap and Sting) and 4.5 to 7 kHz (the top of Sting).

A tab does two things. **Its lamp** (the square at its left) switches the range on or off; the dot in the lamp turns red while the range is cutting. **A click on its name** selects the range, to work on it alone: the range's own controls appear in the drawer under the shelf, the band view and the graph fade the other ranges, and in the pond only that range's creatures move. Click the name again, or the empty shelf, to go back to all of them. Selecting a range changes nothing in the sound.

**Woof below 58 Hz.** With Woof's lower edge under 45 Hz, Woof also works on the sub bass. Down there a held bass note looks the same as build-up, so De-Honk is careful: the cuts are wider, they go in more slowly (a new sub tone is cut only after a couple of seconds), and none goes deeper than 3 dB, whatever Max Cut says, Woof's own included. The Max Cut line shows the 3 dB limit as a step. Sub hits are eased around, by the amount Impact Guard is set to, so they keep their weight.

**Yap and Sting.** These make narrow moving cuts like the other ranges, but they wait for a peak to come back several times before cutting it. At the default attack that takes a few seconds, and a note that passes gets no cut. On a finished mix they often do nothing at these settings. To make one work harder, open its timing padlock and give it a faster attack of its own, a few milliseconds. It then acts within a fraction of a second, and it also cuts more of the music: held notes, and held vowels in dialogue. On a music stem by itself, what these ranges cut is notes. With the dialogue key on they leave the dialogue alone, and on passages led by dialogue they then do little to the rest. Snap is not changed by them.

### The range drawer

With a range selected, the drawer under the shelf holds five bars in two groups, each group behind a padlock:

- **timing:** attack (2 to 100 ms, default 14 ms) and release (50 ms to 1.5 s, default 400 ms).
- **amount:** depth (0 to 100%, default 50%), focus (Broad to Narrow, default 20) and max cut (3 to 12 dB; default 6 dB, and 4 dB for Yap and Sting).

A locked group follows the main knobs: its bars are greyed, cannot be moved, and show what the knobs come to for this range. Every range starts with both groups locked. Click a padlock to open it, and the bars in its group become the range's own. They start at the defaults above, not at where the main knobs are, so check them after opening a padlock if the main knobs have been moved. The two padlocks are separate, so a range can keep the main Depth, Focus and Max Cut and have its own timing, or the other way round.

Own timing is for a range that pumps or wobbles when the others do not, or for making Yap or Sting act sooner. Own amount is for a range that needs more or less cutting than the rest. Snap works on single clicks and has no controls of its own.

<img src="docs/screenshots/range.png" width="960" alt="De-Honk in the graph view with the Tub tab selected and its drawer open: the timing padlock closed with attack 14 ms and release 400 ms greyed, the amount padlock open with depth 70%, focus 35 and max cut 9.0 dB. The Max Cut line steps down to 9 dB over Tub, and the other ranges are faded.">

### The bottom row

**Impact Guard** (0 to 100%, default 100%). Keeps the cuts out of big hits. When something lands across the whole spectrum at once (an explosion, a slam, a hit), no new cut is made while it sounds, and a cut that is already open is eased off as far as the hit drowns out what it was there for, by up to the amount on the bar. The cuts come back as the hit dies away. The same amount sets how far Woof's lowest cuts are eased for a sub hit, and how far a cut in Yap or Sting is eased when its note is struck again. The square lamp before its name is its switch: it turns the guard off and on again at the amount it had. The lamp fills with yellow while the guard is up.

**Link** (default Linked). Linked: every channel shares one detection, so the image does not move. Grouped: the front pair, the centre, the surrounds and the heights each share within their group; it is offered in surround only. Unlinked: each channel is cut on its own.

**Lookahead** (Off, 5, 10 or 20 ms; default Off). Delays the audio so each cut is in place when a transient arrives. It adds the chosen latency, which is reported to the host. Off adds none.

**Dialogue Key** (off at first; the bar from 0 to 100%, default 100%). The dialogue stem on the sidechain (key input) tells De-Honk what the dialogue is, so it leaves it alone. See below.

### Beside the knobs

**Delta** and **Compare**, under the caption "listen": see [Listen](#listen).

**Mix** (0 to 100%, default 100%). The balance between the untreated signal (0%) and the treated signal (100%).

**Trim** (-12 to +12 dB, default 0). Output level, after the mix.

### The top row

**Presets.** The arrows step through the presets, and the name opens the list. A * after the name means the settings have changed since the preset was loaded or saved. Save stores the current settings as a user preset under the name you type (it says so if the name cannot be used or the preset could not be written); user presets can be deleted, factory presets cannot. The factory presets are Master bus (the defaults), Master bus, dialogue keyed (the same with Dialogue Key on), After a bass enhancer, Printed stem, Narrow focus only, Master bus, heavy, and Master bus, steady (the defaults with Detection at Steady).

**Bypass.** Passes the signal through untreated, with the same latency and without a click.

**The name.** A click on "de-honk" opens the About page: the version, links to Samuel's site and email, and a button that checks for a newer version. The address beside the name opens the site.

**Help.** Rest the pointer on a control for about a second and a note about it opens beside it. It closes when the pointer moves on or anything is clicked.

## The dialogue sidechain

De-Honk cannot tell a voice's own low mids from build-up around it. Given the dialogue stem, it can: a band the dialogue accounts for is not cut, so the voice is not thinned, while build-up well above the dialogue in the same band is still cut. With Snap on, a click that is the dialogue's (a hard consonant) is left alone as well. The Dialogue Key bar sets how far: at 100% a band that is all dialogue is left entirely alone.

**Routing.** The plug-in has a second input, a sidechain called **Dialogue**. Send the dialogue stem to it, then switch Dialogue Key on with its square lamp.

- **Pro Tools:** this is the key input. Send the dialogue stem (a send from the dialogue bus or track is fine) to a spare bus, and choose that bus in the key input menu at the top of De-Honk's window. Pro Tools gives a plug-in a mono key, so a stereo stem arrives summed or as one side; either works. Choose the key input while the transport is stopped: the output can drop out for a moment as the key connects or disconnects.
- **Logic:** choose the dialogue stem's bus or track in the Side Chain menu at the top of the plug-in window.
- **Other hosts (VST3):** De-Honk offers a sidechain input, mono or stereo. Turn the host's sidechain on for the plug-in and send the dialogue stem to it, as for a compressor's key.
- **The standalone app** has no sidechain.

The stem can arrive at any level. De-Honk looks for it in the mix and works out how loud the dialogue is there, so a stem sent quiet, or a stereo stem summed hot into a mono key, is taken at the level the dialogue really has. That takes the first half second or so of dialogue after the plug-in is loaded; until then the stem is taken at the level it arrives at. In surround with Link at Grouped or Unlinked, only the channels the dialogue is in are left alone.

The stem should be in time with the mix. A few milliseconds either way make no difference, and up to about 20 ms costs a little of the protection; beyond that the stem is no longer found in the mix. A send taken after plug-ins with latency on the dialogue, or a stem printed with an offset, can put it out of time.

**The lamp.** The round lamp at the end of the Dialogue Key bar is lit while the stem is arriving, whether Dialogue Key is on or not, so the routing can be checked first. It turns red when the stem is not doing its job: it cannot be found in the mix (the wrong stem, or far out of time), or it accounts for nearly everything in the mix (the mix itself is on the key), in which case De-Honk is being held off everywhere.

## Listen

Two buttons beside the knobs, under the caption "listen", let you hear what De-Honk is doing. One works at a time, and the picture says which one you are hearing. Neither is saved with the session.

**Delta** plays only what is being removed: the difference between what goes in and what comes out, a solo of the cuts. The picture reads "hearing: delta (removed only)". If it sounds only ugly, the settings are right. If you hear wanted bass or body in it, lower Depth or switch off the lowest range.

**Delta of one range.** In the graph view, with Delta on, click a range to hear only what that range removes. The graph reads "hearing: delta, tub only" (or whichever range) and fades the others. Snap is chosen by its small tab. Click the same range again, or the graph outside the ranges, to go back to everything that is removed. This works in the graph view only; switching to the pond goes back to the whole delta. A range that is switched off removes nothing, so its delta is silence.

<img src="docs/screenshots/graph-solo.png" width="960" alt="De-Honk in the graph view with Delta on and Tub clicked: the Delta button is dark, Tub's stretch is bright and the other ranges are faded, the chip at the lower right reads hearing: delta, tub only, and a label by the pointer reads click: all of the delta.">

**Compare** plays the untreated mix, latency-matched and level-matched, for an A/B of before and after. The picture reads "hearing: untreated". Hold it to listen, or click it to keep it on and click again to return. It fades over to the untreated signal and back, so it does not click. The host's bypass is not touched. The level match follows the treated and untreated levels over about the last second and a half, all the time, so where nothing is cut the two match. From one moment to the next they can differ by a few tenths of a dB.

## The pond

The pond view's picture shows what De-Honk is doing, slowly enough to glance at while mixing. When the mix is quiet it settles down.

- **Geese** are the cuts. One lands where a cut has been open for a moment and stays a few seconds at least. They arrive one at a time, at most two to a range. The sound recordist picks one goose at a time, turns and walks or runs to it, and holds the microphone over it; now and then he swings the boom at it.
- **The trees** stand at the five edges from the bottom of Woof to the top of Bark, each straight above that edge's handle in the band view. They move when an edge is dragged.
- **The weather** turns only when De-Honk is kept hard at work: cuts near Max Cut in several places for a while bring cloud and then rain, and it clears when things ease.
- **The jumping fish** is Snap taking out a click.
- **The beaver's dam** grows while the low mids stay clogged and noisy, and shrinks as they clear.
- **The turtles** pull into their shells while Impact Guard is holding back for a hit. With Impact Guard off they sleep.
- **The frog** tenses as a cut nears Max Cut and leaps off its lily pad when one reaches it.
- **Dragonflies** come out while the dialogue sidechain is being listened to.
- **The reeds** are scenery: they stand in clumps, sway while the pond is busy and come to rest when it is still.
- **The recordist** sits down with a flask in Bypass, listens closely in Delta, and looks from side to side in Compare.

With a range selected, only that range's geese come, go and move, and the recordist minds only them. Everyone else stays where they are, faded back, until the range is let go. For Snap he points the microphone at the shallows and only the fish reacts.

The creatures can be clicked; the pointer becomes a hand over them. A turtle topples off the log into the water and climbs back, the beaver waves or slaps its tail, the frog jumps off its pad, a goose tumbles away and waddles back, the recordist tips his hat or waves as soon as his hands are free, the dragonflies scatter, and the goose out on the water tips up. None of it changes the sound.

## Surround

De-Honk accepts the same layout in and out, from mono to 7.1.4. With Link at Linked every channel gets the same cuts, so nothing moves in the image. Grouped keeps the front pair, the centre, the surrounds and the heights each together. The LFE channel is passed through untouched.

## New versions

A full release of De-Honk looks for a newer full release when its window opens, at most once a day, and says so with Download, Later and Skip this version; it says nothing if it cannot reach the release page. A test build like this one does not look by itself: to see whether there is a newer test build, open the About page and press Check for updates.

## Reporting back

Tell Samuel what you used it on, what it did well and where it got in the way: a cut you could hear working, wanted bass or body going missing, a hit that lost its weight, dialogue going thin with and without the sidechain, whether you preferred Fast or Steady, whether Yap and Sting caught what you would call harsh and at what attack, whether Woof taken down to 20 Hz cleared sub build-up without thinning held sub notes, a host or layout where it misbehaved. A short bounce with De-Honk on and off helps more than a description. Include the host and its version, the sample rate and the layout.

## Credits

De-Honk is by Samuel Justice.
