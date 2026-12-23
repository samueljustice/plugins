# Sammy J plug-in standards

The checklist a new Sammy J plug-in (JUCE 8, C++) is held against, so it behaves, installs, updates and reads like the ones already in this repository. Each rule says why after the dash where there is a reason. Where the existing plug-ins disagree, the variants are listed and the rule follows the majority or the newest; items marked **Sam to confirm** are open decisions, not rules.

Sources: the code and scripts named in each rule, `git log` on this repository, and Sam's decisions as recorded by earlier sessions.

"Released plug-ins" below means the seven in `bundle/plugins.txt` (Swooshbuckler, Sound Advice, Subbertone, Pitch Flattener, Reversinator, Roarschach, Tonal Recall). DOOM EQ (`toys/doomeq`) is a toy with test builds. Stretch Armstrong has a folder and workflow but is not in the installer.

## 1. Identity

These values are what hosts, saved sessions and installers recognise a plug-in by. Pick them once, before the first build anyone else runs.

- [ ] `COMPANY_NAME "Sammy J"` - every released plug-in uses it since commit c94d090 (2026-11-07), so hosts list them together; Logic shows AUs as "Sammy J: <name>". Not "Samuel Justice", "Sweet Justice", "Sweet Justice Sound" or "Sammy J Plugins".
- [ ] `PLUGIN_MANUFACTURER_CODE SJus` for a new plug-in - used by Subbertone, Swooshbuckler, Sound Advice, Roarschach, Tonal Recall, Stretch Armstrong and DOOM EQ (and the retired De-Honk). Pitch Flattener and Reversinator use `Sjus`.
- [ ] Never change an existing plug-in's manufacturer code or plug-in code - in JUCE 8.0.8 the AU component's `manufacturer`/`subtype`, the AAX manufacturer and product ids (`JucePlugin_AAXManufacturerCode`, `JucePlugin_AAXProductId` in `JUCEUtils.cmake`) and, with `JUCE_VST3_CAN_REPLACE_VST2=0`, the VST3 class ids (`VST3ClientExtensions::convertJucePluginId`) are all built from these two codes. Change either and saved sessions and automation no longer find the plug-in. This is why `Sjus` stays on Pitch Flattener and Reversinator.
- [ ] `PLUGIN_CODE` is four characters, unique, first letter upper-case and the rest lower-case - JUCE's AU rule (GarageBand 10.3 wants exactly this form). Some older codes break it (`SAdv`, `StAr`, `DmEQ`); they stay as they are. Codes already taken, under any manufacturer code: `Subb`, `Swsh`, `SAdv`, `Pftf`, `Revr`, `Rrsc`, `Tnrc`, `StAr`, `DmEQ`, `DHnk` (De-Honk, retired: do not reuse). Plug-ins in private repositories hold others, so ask Sam before picking one.
- [ ] `BUNDLE_ID com.samueljustice.<id>` - every plug-in in this repository. JUCE uses it as the default `AAX_IDENTIFIER`, so it must not change after release either.
- [ ] `<id>` is the folder name: lower case, no spaces (`tonalrecall`, `pitchflattener`). The same id is used in `bundle/plugins.txt`, the release tag prefix `<id>-v`, the workflow file `build-release_<id>.yml`, the update check and the manual page `/<id>/` - `aax-signing.yml` finds a release's build by the workflow file name `build-release_<tag prefix>.yml`.
- [ ] `PRODUCT_NAME` (also the bundle file name, e.g. `SammyJs Tonal Recall.vst3`): six plug-ins use `"SammyJs <Name>"` (Subbertone, Pitch Flattener, Reversinator, Tonal Recall, Stretch Armstrong, DOOM EQ), three use the bare name (Swooshbuckler, Sound Advice, Roarschach). **Sam to confirm** which a new plug-in uses. Never rename it after release - the installers and uninstallers find bundles by this name.
- [ ] `COMPANY_COPYRIGHT "Copyright ${COPYRIGHT_YEAR} Samuel Justice"`, with `string(TIMESTAMP COPYRIGHT_YEAR "%Y")` and `add_compile_definitions(COPYRIGHT_YEAR="${COPYRIGHT_YEAR}")` - the year is the build year, not typed in (commit df80a8c). Set in Pitch Flattener, Reversinator, Roarschach, Tonal Recall and DOOM EQ; the others leave it unset.
- [ ] `COMPANY_WEBSITE "https://sweetjusticesound.com"` - used by Roarschach, Sound Advice, Swooshbuckler, Tonal Recall and DOOM EQ. Variants: Reversinator `https://www.sweetjusticesound.com`, Pitch Flattener `""`, Subbertone and Stretch Armstrong unset. Linking the company is allowed; the plug-in is still credited to Samuel Justice (see section 3).
- [ ] Contact email: `sam@samueljustice.net`, in `COMPANY_EMAIL` and in the About panel (Sam, 2026-12-18, for new plug-ins). The About panels released before then show `sam@sweetjusticesound.com` (Reversinator also sets it as `COMPANY_EMAIL`; Pitch Flattener sets `""`; the rest leave it unset); they change only when Sam asks.
- [ ] Internal studio tools are not Sammy J plug-ins and have their own maker name and codes - ask Sam; do not copy theirs.

## 2. Update check

- [ ] Build the shared check, never a copy: add `${CMAKE_CURRENT_SOURCE_DIR}/../common/SammyJUpdateCheck.cpp` to the target - one fix reaches every plug-in at its next release.
- [ ] Create it in the editor only: `std::make_unique<sammyj::UpdateCheck>("<id>", "<id>-v", JucePlugin_VersionString, callback)` - see the usage note in `common/SammyJUpdateCheck.h`.
- [ ] Declare the `UpdateCheck` member after the popup and anything its callback uses - members are destroyed in reverse order, so the check stops first (Subbertone, Pitch Flattener, Roarschach, Tonal Recall comment this).
- [ ] Do not start it when the editor is built outside a host or the app: guard on `processor.wrapperType != juce::AudioProcessor::wrapperType_Undefined` (Roarschach; DOOM EQ also waits for `isShowing()`) - tests, snapshot tools and screenshot harnesses would otherwise go online and write the user's update cache.
- [ ] Never run it from the processor or the audio thread - it runs on its own low-priority thread and calls back on the message thread.
- [ ] Release from this repository - the check reads `https://api.github.com/repos/samueljustice/plugins/releases` and takes the newest non-draft, non-pre-release tag starting with `<id>-v` whose rest is numbers and dots. A plug-in released anywhere else is never offered an update.
- [ ] Keep a per-plug-in tagged release for every update - installed copies find new versions by their own tag, not the combined installer's `bundle-v…` release (Sam, 2026-11-14).
- [ ] Popup, in the plug-in's own style (`Source/UpdatePopup.{h,cpp}` in most plug-ins): title "<Name> <latest> is available", line "You have <current>.", buttons Download, Later, Skip this version. Download calls `info.openDownloadPage()`, which opens https://sammyjplugins.com/; Skip calls `sammyj::UpdateCheck::skipVersion(info)`.
- [ ] Behaviour you get for free and must not work around: at most one network request a day per plug-in, 5 s timeout, silent on any failure, one popup per version per host session however many instances are open.
- [ ] The cache is `~/Library/Application Support/Sammy J/Updates.settings` (macOS) or `%APPDATA%\Sammy J\Updates.settings` (Windows), keys `<id>.lastCheck`, `.latest`, `.url`, `.skipped`. The uninstallers remove it with the user data.
- [ ] Test harnesses that do build a real editor in host mode must sandbox `HOME` and the network, or delete `Updates.settings` afterwards.

## 3. About panel

The released plug-ins with an About window (Subbertone, Pitch Flattener, Roarschach, Reversinator, DOOM EQ) share the same contents, each drawn in the plug-in's own style:

- [ ] Order: the plug-in's name; a tagline `SAMMYJS  /  <WHAT IT IS>`; `VERSION <x.y.z>  /  BUILT <date>` (the build date from `BUILD_TIMESTAMP` when CI passes it, else `__DATE__ __TIME__`); a CREATED BY section with Samuel Justice; links to sweetjusticesound.com and the contact email (section 1); an UPDATES section with a Check for Updates button and its status line; a LICENSE section.
- [ ] Credit Samuel Justice (plus any co-maker by name). Never brand a public plug-in as Sweet Justice: no "by Sweet Justice", no Sweet Justice title or logo as the plug-in's branding - Sam does not want people to think Sweet Justice made them. A link to sweetjusticesound.com, or his role "Creative Sound Supervisor at Sweet Justice" beside his name, is fine.
- [ ] Check for Updates queries the same releases list with `?per_page=100` and the `<id>-v` prefix, skipping pre-releases and drafts - Reversinator and Pitch Flattener ask for 100; without it GitHub returns 30, which can miss a plug-in's newest tag in this busy repository. Status texts in use: "You have the latest version", "Version <x> is available", "Could not reach GitHub" / "Failed to check for updates", "No releases found".
- [ ] If the editor disables the Check button while it runs, move keyboard focus to a sibling first - disabling the focused component drops focus altogether (Reversinator lends it to the close button).
- [ ] Licence text: the plug-in's `LICENSE` file (MIT for every released plug-in) with "Copyright (c) <COPYRIGHT_YEAR> Samuel Justice", then the third-party credits (JUCE, used under the JUCE licence; any library or font with its licence). DOOM EQ is GPL v2 because it links doomgeneric; any GPL dependency makes the plug-in GPL.
- [ ] A plug-in that models another product says it is an independent recreation, not affiliated with or endorsed by its maker (Reversinator's About).

## 4. Formats and build

- [ ] JUCE 8.0.8 at `SDK/JUCE`, added with `add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../SDK/JUCE ${CMAKE_CURRENT_BINARY_DIR}/SDK/JUCE)` (toys use `${SAMMYJ_ROOT}/SDK/JUCE`). `SDK/` is git-ignored; CI clones JUCE at tag 8.0.8 into it (`JUCE_VERSION: 8.0.8` in the newer workflows).
- [ ] In a git worktree, symlink the main checkout's `SDK` into the worktree root and add `/SDK` to `.git/info/exclude` - `SDK/` exists only in the main checkout, and the `SDK/` ignore pattern does not match a symlink.
- [ ] Formats in a cache variable, `set(<ID>_FORMATS "AU;VST3" CACHE STRING ...)`, plus `Standalone` only for plug-ins that ship an app (Swooshbuckler, Sound Advice, DOOM EQ).
- [ ] AAX through `cmake/AAX.cmake`: `include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/AAX.cmake)` then `sammyj_enable_aax(<ID>_FORMATS)` before `juce_add_plugin`. `-DSAMMYJ_AAX=ON` adds AAX on macOS and Windows; `-DAAX_SDK_PATH=<folder>` builds against Avid's SDK instead of the one JUCE bundles.
- [ ] Set `AAX_CATEGORY` from day one - without it Pro Tools lists the plug-in under "Other" (fixed for every plug-in in PR 135; IS_SYNTH plug-ins are Instrument).
- [ ] Multi-mono: no repository-wide policy. Set `DISABLE_AAX_MULTI_MONO TRUE` when the channels are processed together (Subbertone, which sums its channels) - multi-mono runs one instance per channel, linked only by parameters.
- [ ] Never commit the AAX SDK, PACE's tools or settings, or the Pro Tools PTSL SDK - they are under their owners' licences. CI fetches the AAX SDK from a private repository with `.github/actions/aax-sdk` and the `AAX_SDK_DEPLOY_KEY` secret.
- [ ] macOS: `CMAKE_OSX_ARCHITECTURES "x86_64;arm64"` (universal) and deployment target 11.0, set before `project()` with `FORCE` only when empty, so `-DCMAKE_OSX_DEPLOYMENT_TARGET=...` still wins (Reversinator, Roarschach, Subbertone, Tonal Recall, DOOM EQ; Swooshbuckler and Sound Advice get 11.0 from their workflows).
- [ ] Windows: static runtime, `set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")` - the installers ship no Visual C++ redistributable. Any static library linked in must use the same runtime (Tonal Recall builds Rubber Band with `-Db_vscrt=mt`). Not yet in Swooshbuckler, Sound Advice or Stretch Armstrong.
- [ ] `JUCE_VST3_CAN_REPLACE_VST2=0` - every plug-in sets it; it keeps the VST3 ids derived from the two codes.
- [ ] `COPY_PLUGIN_AFTER_BUILD FALSE` by default - a build should not overwrite the copy installed in the user's plug-in folders.
- [ ] `XCODE_ATTRIBUTE_HARDENED_RUNTIME_ENABLED YES` and Developer ID signing attributes - needed for notarisation. Entitlements plists must have LF line endings (codesign cannot parse CRLF).
- [ ] The version lives in one place: `set(<ID>_VERSION "x.y.z" CACHE STRING ...)` feeding `project(<Name> VERSION ${<ID>_VERSION})` (newer plug-ins) or `project(<Name> VERSION x.y.z)`. Pass it to the code as `PLUGIN_VERSION` or use `JucePlugin_VersionString`; never type it twice.
- [ ] Line endings are mixed (older files CRLF, newer LF, no `.gitattributes`): keep a file's existing endings when editing it.

## 5. Signing and release

### Workflow

- [ ] One workflow per plug-in, `.github/workflows/build-release_<id>.yml`, named `Build and Release <Name>` - `aax-signing.yml` and `build-release_bundle.yml` match runs by these names.
- [ ] Triggers: tag push `<id>-v*`, `workflow_dispatch` (a dry run with the same artefacts and no release), and `pull_request` on `<id>/**`, `common/**`, `cmake/**` and the workflow file - so problems show before a tag (Roarschach, Sound Advice, Swooshbuckler, Tonal Recall, DOOM EQ have it; the older workflows do not).
- [ ] First job reads the version from CMakeLists and fails if the tag disagrees.
- [ ] Builds and runs the plug-in's tests before packaging: at least the core tests on both OSes (Tonal Recall runs its editor tests on macOS only).
- [ ] macOS: sign the bundles with Developer ID, notarise, then staple with retries (7 tries with a growing pause) - Apple's ticket fetch has dropped the connection for minutes (stapler error 68). Secrets: `APPLE_DEVELOPER_CERTIFICATE_P12_BASE64`, `APPLE_DEVELOPER_CERTIFICATE_PASSWORD`, `APPLE_ID`, `APPLE_APP_PASSWORD`, `APPLE_TEAM_ID`.
- [ ] Windows: Authenticode signing through Azure Artifact Signing with `.github/actions/windows-signing` (and its `sign.ps1`); the job needs `environment: windows-signing` and `permissions: id-token: write`. Signing is on while the repository variable `AZURE_SIGNING_PROFILE` names the profile (`sweetjustice-public`); Inno Setup signs the installer and uninstaller via `/DSigned`.
- [ ] Download buttons and release text say "Download for macOS/Windows", never "signed" (Sam, 2026-12-09: added and then removed on both sites).
- [ ] Build an unsigned AAX on both OSes and upload it only as an artifact named `<Target>-macOS-AAX-unsigned` / `<Target>-Windows-AAX-unsigned` - never attach it to the release; Pro Tools loads it only once PACE-signed.
- [ ] Publish with `make_latest: false` - the combined installer is the repository's Latest release and the download links depend on that. Use `RELEASE_NOTES.md` as the release body. Versions `0.0.x` are published as pre-releases (DOOM EQ's workflow) and are skipped by the update check.

### Tagging

- [ ] Tag `<id>-vX.Y.Z` on the merge commit on main, matching the CMakeLists version. Push one tag per push - GitHub creates no push events when more than three tags arrive at once.
- [ ] Versions are three numbers; the update check compares them numerically and ignores anything else in the tag.
- [ ] Every update is its own tagged, published release (see section 2). Never fold an update into the combined installer only.
- [ ] Dry-run with `workflow_dispatch` on the branch before tagging, and read the release body after publishing.

### AAX signing (PACE)

- [ ] AAX is signed by hand with Sam's iLok, which moves between his Mac and his PC: the Mac first, then the PC. The `AAX signing` workflow (`.github/workflows/aax-signing.yml`) runs after each tagged release and waits `AAX_SIGN_WAIT_MINUTES` (default 30) at each stage, then fails with an email; re-run it with the tag to sign later.
- [ ] On the Mac: `sign-aax` (installed by `bundle/install-aax-signer.sh`, running `bundle/sign-aax.sh`) or the Sign AAX app. It signs with wraptool, uploads `<Name>-<version>-macOS-AAX-unnotarized.zip` and starts `notarize-aax.yml`, which publishes `<Name>-<version>-macOS-AAX.zip`.
- [ ] On the PC: `sign-aax` or the Sign AAX shortcut (installed by `bundle/install-aax-signer-windows.ps1`, running `bundle/sign-aax-windows.ps1`), which publishes `<Name>-<version>-Windows-AAX.zip`. That stage only runs while the repository variable `AAX_WINDOWS_SIGNING` is `true`. One PC click signs only runs whose PC stage is already open: click again if a Mac stage finished moments later.
- [ ] PACE account details live in local settings files on each machine (`~/.config/sammyj/pace.env`, `%APPDATA%\SammyJ\pace.json`), never in the repository.

### Docs gate

- [ ] Before tagging run `bundle/check-release-docs.sh <id> <version>`. It needs: the version mentioned in `<id>/CHANGELOG.md`, the version history in `<id>/README.md`, or `<id>/RELEASE_NOTES.md`; `RELEASE_NOTES.md` (where there is one) headed with this version; and a `## <Name>` section on the landing page `README.md`. The `Release docs` workflow (`.github/workflows/release-docs.yml`) reruns it on every release tag and fails (email) if something is missing.

### Adding a plug-in to the line-up

- [ ] `bundle/plugins.txt`: `id|tag prefix|display name|bundle name|app name`. Until its first full release use a `#test ` line, which only `sign-aax` reads (no installer, page or docs check). A sixth field names a private repository it is built in; a bundle field can hold several bundles `A;B` and a PACE product name `A=Name`.
- [ ] `bundle/installer.iss`: `<Name>Version` and `<Name>AAX` defines with `#ifdef` guards, components, files, `InstallDelete`/`UninstallDelete` for old and user-folder copies, and its own installer's AppId in `PrepareToInstall` if it ever had one.
- [ ] `bundle/userdata.txt` (macOS) and `RemoveUserData` in `bundle/installer.iss` (Windows): every settings file, preset folder and log the plug-in writes.
- [ ] Both `workflow_run` lists: `.github/workflows/build-release_bundle.yml` and `.github/workflows/aax-signing.yml` - names must match the workflow's `name:` line exactly.
- [ ] The tag prefix list under "Making a release" in `README.md`.
- [ ] A `THEMES` entry in `.github/pages/manuals.py` (section 7).
- [ ] The tooltip check (section 8, "Tooltips"): run `bundle/check-tooltips.py` on its sources and read what it flags. This is done once, before a new plug-in's first release, not on every build.

## 6. Installers, uninstallers and user data

- [ ] macOS install locations: VST3 `/Library/Audio/Plug-Ins/VST3`, AU `/Library/Audio/Plug-Ins/Components`, AAX `/Library/Application Support/Avid/Audio/Plug-Ins`, apps `/Applications`. Package ids `com.samueljustice.<id>.<kind>` in a plug-in's own installer, `com.samueljustice.sammyj.<id>.<kind>` in the combined one (`bundle/build-macos.sh`).
- [ ] Windows install locations: VST3 `{commoncf64}\VST3`, AAX `{commoncf64}\Avid\Audio\Plug-Ins`, apps `{autopf}\Sammy J\<App>`. `AppPublisher` is `Sammy J` (every installer except Stretch Armstrong's).
- [ ] The combined installer offers each plug-in with its formats as separate choices (App, VST3, AU, "AAX plug-in (Pro Tools)"), removes the old copy and any copy in the user's own plug-in folder first, and on Windows runs the plug-in's old stand-alone uninstaller - so upgrades leave no duplicates.
- [ ] Uninstall: on macOS the disk image carries "Uninstall Sammy J's Plugins" (`bundle/uninstall-macos.sh`, `bundle/uninstaller.applescript`); on Windows the installer's own uninstaller. Both remove user data only when the user says yes (Windows asks "Also remove your settings and saved presets?", default No), and only what `bundle/userdata.txt` / `RemoveUserData` list.
- [ ] Presets: `~/Library/Audio/Presets/SammyJs/<Name>` on macOS, `%APPDATA%\SammyJs\<Name>\Presets` on Windows - Subbertone, Roarschach and DOOM EQ.
- [ ] Settings: a `juce::PropertiesFile` with `folderName = "Sammy J"`, `applicationName = "<Name>"`, suffix `settings`, `osxLibrarySubFolder = "Application Support"`, giving `~/Library/Application Support/Sammy J/<Name>.settings` - Roarschach and the shared update cache.
- [ ] Logs, if any: `~/Library/Logs/SammyJ/<Name>.log`, `%APPDATA%\SammyJ\Logs` (Pitch Flattener, Tonal Recall).
- [ ] Three spellings are in use (`SammyJs` presets, `Sammy J` settings, `SammyJ` logs). Follow the table above for a new plug-in; **Sam to confirm** whether new plug-ins should use one name throughout.
- [ ] Wrong for a new plug-in: `Sweet Justice` or `Sweet Justice Sound` (public plug-ins are not branded Sweet Justice; Swooshbuckler and Sound Advice still keep settings there only so users don't lose them), `Sammy J Plugins`, a top-level folder named after the plug-in (Stretch Armstrong), or the Documents folder.
- [ ] Use `processLock` on any settings file a plug-in shares between instances or hosts - the update cache and Roarschach do.

## 7. Website and docs

- [ ] Each plug-in has `<id>/README.md`; it is also its manual page at `https://sammyjplugins.com/<id>/`, built by `.github/pages/manuals.py`. Add a `THEMES` entry in the plug-in's own colours and fonts, or the page gets the plain look. Preview with `MANUAL_CACHE=<dir> python3 .github/pages/manuals.py <out> samueljustice/plugins`.
- [ ] The landing page is `README.md`, published as https://sammyjplugins.com/ by the Pages workflow on every README change. A plug-in's section: `## <Name>`, a screenshot, one or two plain paragraphs, a formats line, then `[Get it in the installer](https://github.com/samueljustice/plugins/releases/latest) · [Read the manual →](https://sammyjplugins.com/<id>/)`. Toys go under `## Toys` with their own download.
- [ ] Download links in READMEs point only to the combined installer (`releases/latest`), never a plug-in's own release - so they never need editing. The plug-in README says it "comes in [Sammy J's Plugins](https://github.com/samueljustice/plugins/releases/latest)".
- [ ] Never edit the block between the `get-them-all` markers by hand - `build-release_bundle.yml` rewrites it.
- [ ] Docs with every update: the plug-in's CHANGELOG / README version history / RELEASE_NOTES, its README tour and screenshots where anything looks or works differently, and its landing-page section, in the same change (Sam, 2026-11-15).
- [ ] README screenshots: render the editor headlessly with `createComponentSnapshot(area, true, 2.0f)` and embed with `<img ... width="<half the pixel width>">` so they stay sharp on high-resolution screens. Menus and tooltips need a parent component to land in the snapshot.
- [ ] Plain writing: short factual paragraphs in Sam's voice. No one-line pitch under a heading, no bullet lists opening with bold catchphrases, no sales adjectives, no catchy headings or chatty asides. Manuals may keep reference lists of controls.
- [ ] No version history in the UI or feature descriptions: tooltips, labels, menus and READMEs explain a control on its own terms, never "the 1.2.0 sound" or an internal mode name like "Classic". History belongs in release notes and code comments.
- [ ] Credit Samuel Justice in READMEs, release notes and pages; never title anything "Sweet Justice …".

### Writing a manual

The manual is for a sound designer who has just opened the plug-in, not for someone reading a specification. Roarschach's (`roarschach/README.md`, https://sammyjplugins.com/roarschach/) is the model for a manual built from a README; Justex's (`justex/manual/`, https://sammyjplugins.com/justex/) for one made by hand.

- [ ] **Order.** Two or three sentences on what it is and what it is for. Then `## Start here`: five or so numbered steps to a first sound, and a short list of starting points by result ("Gravelly throat: ..."). Then how the window is laid out, then the controls in the order they sit in the window, then presets, the visualiser, About and updates. Host and reference matter (`## In the host`, `## System requirements`) comes last. A fact appears once, where a reader would look for it; no overview that repeats the chapters.
- [ ] **Each chapter opens with what the thing is for.** One or two plain sentences: what it does to the sound and what you would make with it. Then the picture and the control table. Then which factory presets lean on it and how ("Rattle is the bark: Hellhound uses it at 60% with Grind"), checked against the preset definitions in the source.
- [ ] **Creative, not technical.** Say what the user sees, hears or can do. Leave out how it is built or drawn: graphics APIs, algorithm names, crossfade times, band counts and filter orders nobody chooses, oversampling, look-ahead, "phase-matched", sample counts, test measurements. Keep a number only where the user sets it or needs it to choose (a knob's range, a mode's name, "two octaves down"). In a control table, a cell says what turning the control does to the sound, not the mechanism. (Sam, 2026-12-18: "why do we need to mention OpenGL etc, just ... make it about the creative stuff".)
- [ ] **Nothing invented.** Every explanation comes from the plug-in itself: tooltips and labels, preset definitions and descriptions, the About window's quick start, the landing page walkthrough. If nothing says when you would reach for a control, say what the presets do with it and stop there. Ask Sam for the rest; do not make up advice or figures.
- [ ] **Short blocks.** No paragraph over about five lines on a desktop page. Split by idea; use a list where the text is a list. Tables stay.
- [ ] **The few host facts people need** stay, once, in plain words at the end: the latency and that it is constant and compensated, mono and stereo, automation names, formats, requirements, where presets are kept. Building from source goes under `## Building`; the site folds it into a closed "For developers" box, GitHub shows it as usual.
- [ ] The README is read on GitHub too, where scripts and most HTML attributes are stripped. Everything interactive must fall back to a normal picture and a normal list there.
- [ ] The rules in the list above still hold: plain writing, no version history, credit Samuel Justice. No names of people, clients, projects or sound libraries.

### The reference manual (PDF)

The manual on the site is the creative one. The in-depth one, with every control, figure and edge case, is kept as a PDF reference manual, so nothing is lost when the web manual is kept short (Sam, 2026-12-18).

- [ ] Each plug-in with a manual built from its README has `<id>/docs/reference-manual.md` (the in-depth text) and `<id>/docs/<Name>-Reference-Manual.pdf` made from it. Technical detail that the web manual leaves out goes here, not in the bin.
- [ ] The manual page links it as "Reference manual (PDF)"; `manuals.py` copies the PDF to `https://sammyjplugins.com/<id>/`.
- [ ] It ships with the plug-in: the installers put the PDF on the user's machine, and the About window has a "Reference manual" link that opens that copy, or the one on the site if the file is not there. A plug-in gains this at its next release; do not cut a release only for it.
- [ ] When a release changes how something works, the reference manual changes in the same pull request as the README, and the PDF is made again. It follows the same writing rules (plain, no version history, credit Samuel Justice, no names of clients, projects or sound libraries) but may be as technical as it needs to be.

### What the manual page does for you

`.github/pages/manuals.py` adds these to every manual it builds from a README, so write the README to suit them:

- [ ] A chapter titled `Start here` or `Quick start` is set in a box. If it is not one of the first two chapters, a "New here? Quick start" link goes above the first.
- [ ] The first paragraph under each `##` and `###` is set a little larger as its lead, so make it the sentence that says what the chapter is for.
- [ ] A long chapter ends with a link to the next. The contents column marks where you are.
- [ ] Chapters titled `Building`, `Building from source`, `Build` or `For developers` fold into one closed box at the end.
- [ ] **The numbered picture.** `<id>/docs/manual-map.json` turns one still of the whole window into a picture with a mark on each area. Hovering, focusing or tapping a mark shows a card and lights its line in the list beside the picture; a click goes to the chapter. The file gives `picture` (a still used once in the README, not an animation) and `spots`: for each, `mark` (a number or letter; use the numbers printed in the window itself if it has them), `label`, `anchor` (the chapter's heading id), `x` and `y` as fractions of the picture, and optionally `lead` (otherwise the card shows the chapter's first sentence). Under the picture the README needs a plain linked list of the same parts for GitHub readers. Measure the positions on the picture and check them by rendering at desktop and phone width; marks must not cover the names they point at.
- [ ] A manual made by hand (an entry in `HANDMADE` in `manuals.py`, copied to the site as it is) follows the same rules: one scrolling page, not sheets of paper; a contents column that marks the place; numbered marks on its pictures with cards on hover, tap and keyboard; readable with JavaScript off; no libraries; nothing that moves by itself; `prefers-reduced-motion` respected. Its facts are then in two places (page and README), so both change together.
- [ ] Check before publishing: build with `.github/pages/preview.sh`, look at the page at 1440 and 390 pixels wide in a headless browser (never a window on screen), try every mark by mouse, keyboard and tap, check every link and contents anchor, and run `bundle/check-release-docs.sh <id> <version>`. Show Sam a local preview before a manual's shape changes.
- [ ] A change to a manual, its pictures or other Markdown alone should not start a plug-in build. The workflow's `pull_request` paths need `'!<id>/manual/**'`, `'!<id>/docs/**'` and `'!<id>/**/*.md'` after `'<id>/**'` (Justex has this; the older plug-ins do not yet).

### The landing page walkthrough

Each plug-in's picture on the landing page peels back to a step-by-step walkthrough (`.github/pages/explainers/`: the words in `explainers.json`, the drawing in `<id>.js` on the small frame in `core.js`, joined by `explainers.py`). Justex's (`justex.js`) is a recent one to copy from.

- [ ] **Silent and drawn.** No audio. Design it as an illustrated scene from the start (a door slammed in front of a microphone, a car passing one), not a signal plot that assumes you can hear something.
- [ ] **Four to six steps**, each with a short title, a few sentences, one drawing and one or two things to press or drag. Each step teaches one idea behind the plug-in and why it was built that way.
- [ ] **Words in Sam's first person** ("Ben Minto and I spent three days measuring..."), for professionals: do not explain basics, explain the design decisions. Reasons come from the README and the code; no invented backstory. Read each step aloud before showing it.
- [ ] **True to the plug-in.** Use its real control names, presets and figures; if the drawing simulates the sound, use the model's own numbers and say in a comment where they come from.
- [ ] It wears the plug-in's manual theme (the `THEMES` entry's colours and fonts); use `x.col('a1')` and friends, not fixed colours.
- [ ] Anything animated varies from one run to the next, stops by itself, and is still for people who ask for less motion (`x.reduced`). Chain timed movement from one clock: a `tween`'s `done` callback cannot start another tween.
- [ ] Works at phone width (the stage is narrower than 520 pixels there: drop labels that do not fit) and by keyboard. Look at every step on screen, at both widths, before showing it.
- [ ] Not every plug-in gets one: ask before adding one to something that is not an effect (Sound Advice has none, on purpose).
- [ ] Sam sees a local preview (`.github/pages/preview.sh <port>`) before a walkthrough is published. The hero picture loads from `main`, so it is missing in a preview until the pull request is merged.

### The quick start video

- [ ] A plug-in's video is a quick start: 3 to 5 minutes that get someone going, not a full tour. It follows the video guide and its kit, which are kept privately, not in this repository; ask Sam or the release manager for them.

## 8. Code, tests and process

### UI

- [ ] Every control has a tooltip in plain words saying what it does (Swooshbuckler's tests check that its newest parameters each have one, with no "new", "now", "classic", "today" or "Sweet Justice" in it).
- [ ] A `TooltipWindow` with a parent component is an opaque child: call `setOpaque(false)` if its tips have rounded corners.

### Tooltips

A tooltip names the control. The manual explains it. Check these once for every new plug-in, before its first release (and again after its window is reworked); existing plug-ins are brought in line when they are next touched.

- [ ] One short sentence saying what the control is or does, about 90 characters at most.
- [ ] A second short sentence only for a state the user cannot otherwise see ("A dot means it has been changed.").
- [ ] Anything that could be in the manual goes in the manual: how-to steps, conditions and exceptions, caveats, why it works that way, which other controls it affects, and mouse or keyboard instructions (drag, click to type, double-click to reset).
- [ ] No version history, no method, no product names (as for all window text, section 7).
- [ ] Two-sided: whatever a shortened tooltip dropped is in the manual. Check the manual when you cut a tooltip.
- [ ] How to check: `python3 bundle/check-tooltips.py <plug-in>/Source` lists every tooltip it finds and flags the ones over the limit, over two sentences, or using manual words (drag, double-click, unless, because, for example...). It reads the source text, so a tooltip built at run time shows as its pieces joined: read each flagged line yourself. The release manager runs it before a new plug-in's first tag.
- [ ] Editors are resizable in most plug-ins (`setResizable(true, true)`; Tonal Recall is not). About windows are not.
- [ ] A face rendered in Blender (Justex's panel): follow the Blender interface guide before starting. It is kept privately, not in this repository; ask Sam or the release manager for it.

### Parameters and state

- [ ] Save state by parameter ID, never by index.
- [ ] Once a plug-in has users, don't remove or reorder parameters, and give new ones a higher version hint - Logic and GarageBand address AU parameters by index, and JUCE orders the AU list by version hint, then by a hash of the ID, so adding or removing parameters shifts automation lanes in those hosts even though state still loads.
- [ ] Before the first public release, compatibility work is not needed (Sam's decision for Swooshbuckler); ask Sam before assuming that still holds once a plug-in is announced.
- [ ] `reset()` must be safe to call from the UI thread while the audio thread is rendering - JUCE's AU wrapper calls it every time host bypass is switched on, on the host's UI thread, with no lock. If the plug-in keeps running in `processBlockBypassed`, have `reset()` set an atomic flag and let the audio thread clear its state (Reversinator).

### Tests

- [ ] UI and window tests open nothing on screen (no PopupMenu, CallOutBox, tooltip or top-level windows, no OpenGL contexts) and run one test process at a time - a parallel click-everything sweep overloaded the window server and logged Sam out (2026-12-03). Have such tests assert that the desktop's component count does not change.
- [ ] Tests that build an editor must not start the update check (section 2).

### Pull requests and merging

- [ ] Work on one plug-in at a time: its folder, its workflow and its own entries in shared files. Do not change other plug-ins, or propose changes to them, unless asked.
- [ ] A PR must pass its plug-in's workflow (build, tests, signing and packaging on macOS and Windows) before merging. "Merge when green" means `gh pr checks <n>` lists those checks as passed; "no checks reported" is not green. Merge with `gh pr merge --merge`, never `--auto` - with no required checks on the branch GitHub merges at once.
- [ ] Before merging a stacked PR's base with `--delete-branch`, retarget the stacked PR to main - otherwise GitHub closes it.

### Private material

- [ ] Never write the name of the studio's sound library, its volume, or any client, project, session, track or music name from it in this repository: files, commit messages, branch names, PR text or release notes. Use neutral ids, and grep before pushing.
- [ ] No secrets, certificates, account or customer numbers in the repository. Workflows refer to secrets by name only.
