# De-Honk changes

## 0.0.4

<<<<<<< HEAD
The fourth test build. It is published as a pre-release and is not in the Sammy J's Plugins installer. It answers what a mixer testing 0.0.3 asked for: controls for each range, a graph of the actual cuts, finer control in the upper mids, and reach down to 20 Hz.

**A second view: the graph**

- A switch at the top right of the picture, pond or graph, chooses the view. The graph shows the spectrum from 20 Hz to 20 kHz: the cut that reaches the output as a line hanging from 0 dB with each dip in its range's colour, a pale shape for the deepest each cut has been in the last second or so, the mix's spectrum in blue, and in red what the cut takes out of it. The ranges are shaded stretches.
- Everything that can be dragged in the band view can be dragged in the graph: the edges between the ranges, the Threshold (the flag on the level bar at the left) and Max Cut (the dashed line). The Max Cut line steps where a range has a limit of its own.
- A click on a range in the graph selects it, as its tab does.
- The choice of view is saved with the session, and a new De-Honk opens in the view chosen last. It is not a parameter and cannot be automated. The pond is not drawn while the graph is showing.

**Two new ranges: Yap and Sting**

- Yap covers about 1.5 to 3 kHz and Sting about 3 to 6 kHz, above Bark. Both are off by default. The edge between them can be set from 2.5 to 4 kHz and the top of Sting from 4.5 to 7 kHz.
- They make narrow moving cuts, and wait for a peak to come back several times before cutting it. At the default attack that takes a few seconds and a passing note gets no cut, so on a finished mix they act rarely. A faster attack of the range's own (a few milliseconds, behind its timing padlock) makes them act sooner and on more, music notes and held vowels included.
- While its amount is locked, Yap or Sting goes no deeper than two thirds of Max Cut (4 dB at the default 6 dB).
- With the dialogue key on they leave the dialogue alone. Snap is as it was.

**Woof down to 20 Hz**

- Woof's lower edge can be dragged down to 20 Hz (it stopped at 45 Hz). Its default is still 60 Hz, and Woof is still off by default.
- Under 58 Hz the cuts are wider and slower, and none goes deeper than 3 dB whatever Max Cut says. The Max Cut line shows this as a step. Sub hits are eased around, by the amount Impact Guard is set to.

**Each range's own controls**

- The drawer under the range tabs now has five bars in two groups, each behind a padlock: timing (attack, release) and amount (depth, focus, max cut). A locked group follows the main knobs. Every range starts with both locked.
- Woof, Tub, Fog, Bark, Yap and Sting each have all five. Snap has none.

**Delta of one range**

- In the graph view, with Delta on, a click on a range (or on Snap's small tab) plays only what that range removes. A click on it again, or on the graph outside the ranges, plays the whole delta. The graph says which is playing.

**Also**

- The band view runs from 20 Hz to about 7 kHz and shows all six ranges. Bars below 41 Hz and above 2.6 kHz appear only while a range that uses them is on.
- The shelf has seven tabs.
- In the host's parameter list the new parameters are named after their ranges: Yap On, Sting On, Edge Yap/Sting, Edge Sting High, and for each range Timing Locked, Attack, Release, Amount Locked, Depth, Focus and Max Cut.

**Sessions.** Sessions and presets from 0.0.3 come back as they were, with nothing new switched on. Automation written for Woof's lower edge in 0.0.3 lands on different frequencies, because that edge's range is now 20 to 80 Hz where it was 45 to 80 Hz. The edge's saved setting is not affected.

**Known in this build**

- With Delta on, choosing a range that is switched off plays silence.
- Not yet tried in Pro Tools or on Windows.
- The Windows installer may still be unsigned.
=======
The fourth test build. Pro Tools now lists De-Honk under EQ in its plug-in menus instead of Other. Nothing else changes: the sound, the presets and saved sessions are as in 0.0.3.
>>>>>>> origin/main

## 0.0.3

The third test build. It is published as a pre-release and is not in the Sammy J's Plugins installer.

**New names.** Solo Honk is now Delta; Diff is now Compare. They sit under a small "listen" caption, and with Delta on the band view reads "hearing: delta (removed only)". What they do has not changed. The other renames:

- Sharpness is now Focus.
- Speed is now Attack, and shows the attack time it gives, from 5 to 40 ms (14 ms by default). In the window, turned up, the attack is slower. In a host's automation lane and on a control surface it runs the other way round: higher is a shorter attack. The time shown is right either way. A session keeps its setting, and automation written with 0.0.2 still drives it.
- Dialogue is now Dialogue Key, and its bar is Dialogue Key Amount in the host. The sidechain input is still called Dialogue.
- In the host's parameter list, the range switches are Woof On, Tub On, Fog On, Bark On and Snap On, the edges are Edge Woof Low, Edge Woof/Tub, Edge Tub/Fog, Edge Fog/Bark and Edge Bark High, and Link is Channel Link (it is still Link in the window).
- The factory preset Heavy is now "Master bus, heavy", and "Narrow resonances only" is now "Narrow focus only". A session saved on either under its old name still comes back on it.
- The level bar in the band view is captioned "level" (it was "mix", like the Mix control).

Only names have changed: every parameter keeps its place and its values, so sessions, presets and automation from 0.0.2 come back as they were.

**The window**

- Each range tab shows the frequencies it covers under its name, and follows the edges as they are dragged. Snap's reads "clicks, 2.5 kHz". The tabs' tooltips give the same figures.
- Mix and Trim sit level with Detection, under the listening buttons.
- Woof's description says the low end booming on every hit (it said barking, which is Bark's word).
- The tooltips use the words a mixer is likely to look for: Delta's says it is the difference between in and out, a solo of the cuts; Compare's says level-matched and A/B, before and after; Dialogue Key's says sidechain and key input.

**The pond.** The sound recordist and the animals are livelier.

## 0.0.2

The second test build. It is published as a pre-release and is not in the Sammy J's Plugins installer.

**The name.** Hosts now list it as SammyJs De-Honk, and its files are called `SammyJs De-Honk`. The installers remove the 0.0.1 files. To the host it is the same plug-in, so sessions saved with 0.0.1 should still open.

**Sound and controls**

- Dialogue sidechain. Route the dialogue stem to the plug-in's sidechain (the key input in Pro Tools) and switch Dialogue on: a band the dialogue accounts for is left alone, and with Snap on so is a click that is the dialogue's. The bar beside it sets how far, and a lamp shows the stem arriving. The stem can arrive at any level: De-Honk finds it in the mix and measures how loud the dialogue is there, in each channel, so a quiet send or a stereo stem summed into a mono key works as well as one at mix level, and in surround with Link at Grouped or Unlinked only the channels the dialogue is in are left alone. The lamp turns red if the stem cannot be found in the mix or is most of it. Measured on a library of 47 finished mixes with their dialogue stems: in the 36 mixes where a cut was open in a band that is the dialogue's, that cut fell from 1.6 dB to under 0.06 dB on average (0.12 dB with the stem sent 12 dB quiet), and on a typical mix 96% of the cut elsewhere was kept. On six of them with Snap on, Snap cut into 8 to 24% of the moments that were mostly dialogue without the stem and 0.1 to 1.5% with it. A new factory preset, "Master bus, dialogue keyed", has it switched on.
- Detection, Fast or Steady, a switch under the knobs. Fast cuts a build-up as soon as it shows, as before. Steady waits until a build-up has held for a while, and leaves a lift alone when it is broad rather than narrow: it does about half as much on real mixes, is steadier, and is kinder to dense, noisy textures, but it is slower to catch a new build-up, and in a dense mix it may leave a mild one alone. A new factory preset, "Master bus, steady", is the defaults at Steady.
- Each of Woof, Tub, Fog and Bark can have its own attack and release. A range is locked to Speed and Release until its lock is opened.
- Link is now three choices, Linked, Grouped and Unlinked, where it was a percentage. Grouped links the front pair, the centre, the surrounds and the heights each within their group, and is offered in surround only. A 0.0.1 session comes back as Linked from 50% up and Unlinked below.
- Diff fades to the untreated signal and back over 80 ms, so switching it no longer clicks. Its level match follows the treated and untreated levels over about a second and a half, all the time, so where nothing is cut the two match.
- Impact Guard's lamp is now its switch: it turns the guard off and on again at the amount it had, and fills with yellow while the guard is up.
- Snap is called Snap in the host's parameter list (it was listed as Click).
- The factory preset for use straight after a bass enhancer is now called "After a bass enhancer". A session saved on it under its old name still comes back on it.

**The window**

- The Threshold and Max Cut can be dragged in the band view, like the range edges: the Threshold by its grip on the level bar or its line across the bands, Max Cut by its dashed line. The pointer and a highlight show what can be dragged, a label shows the value, Shift moves it finely, and a double-click puts it back. The two knobs are still there.
- The band view's bars, its level bar and the Threshold now share one scale, so the Threshold's line is at the same level on all of them.
- The ranges are tabs on a shelf under the band view, each in its range's colour, without meters. A tab's lamp switches the range; a click on its name selects it. With a range selected, only its creatures move in the pond, the band view fades the others, and its attack, release and lock appear under the shelf.
- Mix and Trim have moved under the listening buttons.
- Tooltips wait a little over a second, open beside the control they describe and not over it, and close on a click or when the pointer moves away. They are short.
- Menus, the save and delete dialogs, text boxes and scrollbars are drawn in the window's own style, inside the window.
- An About page, opened by clicking the name: the version, links to Samuel's site and email, a check for a newer version (test builds included) and the licence.
- The update check the other Sammy J plug-ins have, for full releases: a message when a newer full release is out. A test build does not look by itself; the About page's check does.
- Saving a preset says so when the name cannot be used or the preset could not be written.

**The pond**

- It runs at 60 pictures a second from the screen's own refresh (it was 30) and is drawn at the display's full resolution, with smoothed edges on a display of ordinary density.
- It is calmer. A goose comes only for a cut that has been open a moment and stays a few seconds at least. They arrive one at a time, at most two to a range, and keep out of each other's way when they land and leave. The recordist picks one goose and stays with it, turns before he sets off, walks or runs to it with a proper stride, and swings the boom only now and then. Only the goose he is working on honks at him. The small jokes come one at a time.
- With a range selected, the creatures of the other ranges stay exactly where they are, faded back: none arrives, leaves or moves.
- The weather turns only when De-Honk is kept hard at work, and the creatures keep their colours when it does.
- A tree stands at each range edge, straight above that edge's handle in the band view, in the colour of the range to its right, and moves when the edge is dragged.
- The reeds are scenery now, in clumps, and no longer show the spectrum; the band view does that.
- The creatures can be clicked, and the pointer becomes a hand over them: a turtle topples off the log into the water, the beaver waves or slaps its tail, the frog jumps, a goose tumbles away, the recordist tips his hat or waves, the dragonflies scatter, the goose on the water tips up. None of it changes the sound.
- Dragonflies come out while the dialogue sidechain is being listened to.

## 0.0.1

The first test build, for a few people to try on real mixes. It is published as a pre-release and is not in the Sammy J's Plugins installer.

- VST3, AU and AAX plug-ins and a standalone app, for macOS and Windows. Mono, stereo and surround up to 7.1.4.
- Four modules (Woof, Tub, Fog, Bark) that find build-ups in the low end and low mids and take them down with narrow cuts, and Snap for clicks around 2.5 kHz.
- Threshold, Depth, Max Cut, Sharpness, Speed and Release; Impact Guard, Link, Mix, Trim, Lookahead and Bypass; module edges dragged in the band view; factory and user presets.
- Solo Honk and Diff, to hear what is removed and what the mix sounded like before.
