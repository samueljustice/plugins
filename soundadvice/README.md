# Sound Advice

A page of advice from people who work on film, TV and game sound: sound designers, mixers, editors and audio directors, plus a Disney Imagineer on leading creative work. Pick what you're working on (mixing, trailers, creatures, dialogue, silence, running a creative team...) and it shows you something one of them said or did about it. Roll the die for another.

Made by **Samuel Justice**. It comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest), one installer for all of these plug-ins.

<p align="center">
  <img src="docs/hero.gif" alt="Sound Advice: the cover opens and an entry is written in" width="640">
</p>

## Start here

1. Put it on any track, or open the Sound Advice app on its own.
2. Click the category name at the top and choose what you're working on, or step through the categories with ‹ and ›.
3. Read the entry. Click the person's name to open their IMDb page, or the source line at the foot to read the original.
4. Roll the die (or press Return) for another from the same category.
5. The ‹ at the bottom left brings back the one before.

### Starting points

- **Something on anything:** Anything deals from every category.
- **A mix:** Mixing, the largest category, or Dialogue.
- **A trailer:** Trailers, or Sweet Justice Tips, which are mostly on trailers, music editing and mixing.
- **A creature:** Creatures & Voices.
- **A quiet scene:** Silence & Restraint.
- **Running a team:** Creativity & Teams.

## The window

The window is one page: the category along the top, the entry in the middle, who said it and where it came from under it, and the die at the foot.

It behaves like a book. It opens on a closed cover, which swings open onto an entry, and the entry is written in letter by letter.

<img src="docs/window.png" alt="The Sound Advice window in the paper theme: SOUND ADVICE and the category MIXING between ‹ and › along the top with the moon at the right; FIELD NOTE over the entry in large type; under a small rule the name SKIP LIEVSAY and a line of credits; at the foot the back arrow on the left, the source line SOUNDWORKS COLLECTION · 2020 in the middle and the die on the right" width="560">

- **1** [Category](#categories)
- **2** [Night and paper](#night-and-paper)
- **3** [The entry](#the-entries)
- **4** [Who said it](#who-said-it-and-where)
- **5** [Where it came from](#who-said-it-and-where)
- **6** [The one before](#another-and-the-one-before)
- **7** [The die](#another-and-the-one-before)

Drag the bottom-right corner to resize.

## Categories

Pick what you're working on and the entries come from that category. Click the category name at the top to choose from the list, which shows how many entries each one has, or step through them with ‹ › beside it.

| Category | Entries |
|---|---|
| Mixing | 293 |
| Action & Impact | 114 |
| Trailers | 54 |
| Creatures & Voices | 87 |
| Ambience & Worlds | 121 |
| Dialogue | 182 |
| Field Recording | 200 |
| Weapons & Vehicles | 62 |
| Sci-Fi & Magic | 153 |
| Horror & Tension | 54 |
| Silence & Restraint | 75 |
| Music & Sound | 90 |
| Games | 31 |
| Story & Emotion | 127 |
| Craft & Technique | 237 |
| Collaboration & Career | 82 |
| Creativity & Teams | 75 |
| Sweet Justice Tips | 48 |

**Anything** deals from all of them.

The Creativity & Teams category draws on a Disney Imagineer's book about creative work: leading teams, finding a theme, critique, risk and knowing when to stop. The Sweet Justice Tips category is 48 working tips from Sweet Justice Sound, mostly on trailers, music editing and mixing; they aren't tied to a production and link to the studio's site.

## Night and paper

The moon at the top right turns the page to night, a dark theme; the sun turns it back to paper. The page dissolves from one to the other.

![Sound Advice, in the paper and night themes](docs/screenshot.png)

## The entries

910 entries from 147 people and one studio, kept to concrete, technically creative advice: sources and processing, recording, design methods and specific mix decisions, each tied to the production it came from.

The sound designers and mixers all have film, TV or game credits on IMDb, and every entry links to the interview, article or SoundWorks Collection video it came from. Nothing predates 2005, either in the source or in the work it describes, apart from the Star Wars prequels.

There are two kinds:

- **Quotes**, in quotation marks and italics: their own words, kept short. When a quote is about a particular film, show or game, it's named above it ("On Arrival").
- **Field notes**: a technique, decision or story from that source, retold in a sentence or two. "Field note" is printed above them.

## Who said it, and where

Under each entry are the person's name, a line of their credits, and the source it came from.

Click a person's name to open their IMDb (or other profile) page; click the source line at the foot of the page to read the original article. Right-click for a menu with Copy, Read the source and the person's page.

## Another, and the one before

The die deals another entry from the same category; the ‹ at the bottom left brings back the one before.

Each category is a shuffled deck: you see every entry in it once before any comes round again. Rolling the die or choosing a category shuts the book and opens it at the new page; going back turns the page.

## Keys

| | |
|---|---|
| Die, Return or → | Another from this category |
| ‹ (bottom left), ← or Backspace | The one before |
| ‹ › at the top, ↑ ↓ | Previous / next category |
| Category name | Choose from the list |
| Moon / sun | Night or paper |
| ⌘C / Ctrl+C, or right-click | Copy |

## Updates

When a newer version is out, a card says so over the page, with the version you have. Download opens the download page, Later puts the card away, and Skip this version stops it offering that one.

## In the host

It's a VST3 / AU / AAX plug-in (audio passes straight through, untouched) and a standalone app (no audio device at all), so it can sit on a mix bus or on a second screen.

The category and theme are saved with your session; every time you open it (or reopen the window) it deals a fresh entry.

The full reference manual, with every control in depth, is a PDF: [Sound Advice reference manual](docs/Sound-Advice-Reference-Manual.pdf).

## System requirements

On macOS the app, VST3, AU and AAX (signed and notarised, universal, macOS 11+); on Windows the app, VST3 and AAX.

## Changes

See [CHANGELOG.md](CHANGELOG.md).

## Building

Needs JUCE 8.0.8 at `../SDK/JUCE` (see the [root README](../README.md)).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/SoundAdviceTests_artefacts/Release/SoundAdviceTests
```

`-DSOUNDADVICE_TOOLS=ON` also builds `SoundAdvicePreview`, which renders the editor to PNGs without a host:

```bash
./build/SoundAdvicePreview_artefacts/Release/SoundAdvicePreview previews 6
./build/SoundAdvicePreview_artefacts/Release/SoundAdvicePreview --hero docs/screenshot.png <paper-entry-id> <night-entry-id>
```

`--ink`, `--turn` and `--cover` (each `<out.png> <entry-id>`, with `night` after it for the dark theme) render frames of the writing, the page turn and the cover opening, for checking the animations without a window. `--icon Resources/icon.png` redraws the app icon (and `icon.ico` beside it). `--film <out-dir> <entry-id>` writes the frames of the animated picture at the top of this page (the cover opening, the entry written in, the book shutting), which `ffmpeg` turns into `docs/hero.gif`. The `--hero` form makes the two-theme picture under Night and paper; `docs/window.png` is its paper half. Entry ids are in `Resources/quotes.json`.

### The database

The entries live in `data/*.json`, one file per research group, each entry with its person, kind, categories and source (title, publication, URL, year). `tools/build_quotes.py` checks them (known person and category, a source URL, quotes 15 words or fewer, no duplicates), gives each a stable id and writes `Resources/quotes.json`, which is embedded in the plug-in:

```bash
python3 tools/build_quotes.py
```

To add an entry, add it to a data file (or a new one) with its source, run the script and rebuild. `data/credits.json` sets the credits line shown under each name. To leave someone out, put their name in `data/omit.txt`; to drop a single entry (too generic, a fragment, a near-duplicate), put its id in `data/omit-entries.txt`. Either way the research stays in the data files and the build just skips it. `data/contexts.json` names the production a quote is about, shown above it. `data/rewrites.json` changes an entry's wording (for example to name who did the work) without changing its id. The `SoundAdviceTests` program checks the built database: a sanity floor of 300 entries, every category stocked, and the no-repeat dealing.

### Releases

Push a tag `soundadvice-vX.Y.Z` from `main` to build, sign, notarise and publish a release (`.github/workflows/build-release_soundadvice.yml`): a macOS installer (`.pkg`, with the app, VST3 and AU), the app on its own (`.dmg`), a Windows installer (VST3 and app) and zips of each. The tag's number becomes the version everywhere. Pull requests that touch `soundadvice/` build, test and package without releasing, and the workflow can be run by hand for a dry run.

## Credits

Type: [Cormorant Garamond](https://github.com/CatharsisFonts/Cormorant) by Christian Thalmann, under the SIL Open Font License (`Resources/Fonts/OFL.txt`).

The words and work belong to the people quoted. Each entry links to where it came from; go and read the originals, they're better than any summary.
