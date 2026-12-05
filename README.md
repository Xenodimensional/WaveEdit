# WaveEdit (Ferry Island Modular fork)

A maintained fork of [Synthesis Technology WaveEdit](https://github.com/AndrewBelt/WaveEdit),
the wavetable and bank editor originally written for the
[E370](http://synthtech.com/eurorack/E370/) and
[E352](http://synthtech.com/eurorack/E352/) Eurorack modules.

Upstream has not seen a release since 2018. This fork keeps the tool
building and running on current systems, and extends it so it can author
wavetables for hardware beyond the E370 and E352, including Ferry Island
Modular's [Four Seas](https://ferryislandmodular.com).

## Xenodimensional Audio edition

This fork of the Ferry Island Modular fork adds the changes below. It is an
experimental, unofficial build based on upstream commit `4693817`
(1.3.0-beta.3). It is not an upstream release, it has not been fully
acceptance-tested, and it stays under the GPL like the original.

![WaveEdit Xenodimensional Audio edition with the Toxic Sludge theme](doc/images/xenodimensional-edition.png)

### Download

- **Windows 10/11 (x64):** [WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-win-x64.zip](https://github.com/Xenodimensional/WaveEdit/releases/download/v1.3.0-beta.3-xeno.1/WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-win-x64.zip)
- **macOS 15 or newer (Apple Silicon):** [WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-macos-arm64.zip](https://github.com/Xenodimensional/WaveEdit/releases/download/v1.3.0-beta.3-xeno.1/WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-macos-arm64.zip)
- **Linux x86-64:** [AppImage](https://github.com/Xenodimensional/WaveEdit/releases/download/v1.3.0-beta.3-xeno.1/WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-linux-x86_64.AppImage) or [folder .zip](https://github.com/Xenodimensional/WaveEdit/releases/download/v1.3.0-beta.3-xeno.1/WaveEdit-Xenodimensional-1.3.0-beta.3-xeno.1-linux-x86_64.zip)

See the [release notes](https://github.com/Xenodimensional/WaveEdit/releases/tag/v1.3.0-beta.3-xeno.1)
for install steps on each system. None of the builds are code-signed:

- **Windows:** unzip anywhere and run `WaveEdit.exe`; if SmartScreen warns,
  choose More info > Run anyway. Settings and the autosaved bank are stored
  next to the exe.
- **macOS:** move `WaveEdit.app` to Applications first, then allow it once
  in System Settings > Privacy & Security > Open Anyway.
- **Linux:** `chmod +x` the AppImage and run it; it keeps settings and the
  autosaved bank in `~/.config/WaveEdit`. The folder build (run
  `./WaveEdit.sh`) keeps them in its own folder. Both need `zenity` for
  file dialogs.

All three are built by GitHub Actions (`.github/workflows/build.yml`) from
this branch.

### Editing and randomisation
- **Randomise Incremental.** Walks from the current wave across the
  selected range, blending each wave's effect values from the previous
  one by an Amount (default 0.069). With every wave selected it walks
  outward from the current wave in both directions.
- **Randomisation settings.** Pick which of the 12 effects take part.
  Default: Phase Shift, Harmonic Shift and Comb Filter only. Cycle,
  Normalize, Randomise, Reset and Bake now sit above the waveform display.
- **Select all waves button** in the sidebar and on Grid XY View (also
  Ctrl+A). The current wave stays put. While everything is selected,
  every wave glows softly and the current wave keeps a brighter highlight.
- **Bank > Reorder waves:** waveform or spectral similarity, RMS, peak,
  brightness, zero crossings, reverse and shuffle, for the whole bank or
  the selected range.
- **32 procedural shapes** in the Extended Shapes catalog.
- **Copy Multiple / Paste Multiple from here.** Right-click a selection to
  copy all of its waves, then right-click any slot to paste them from
  there onwards (stopping at wave 63).
- Bulk randomise, reorder, import and multi-paste each create their own
  undo step.

### Import and files
- **Multi-file WAV import.** Drag in a group of files, use Append WAV, or
  paste a list of paths. Files are joined in order into one stream.
- **Remembered folders.** The bank folder (open/save bank, save waves)
  and the wave-file folder (import, open/save single wave) are remembered
  separately between sessions.
- **File > Reopen Last Bank** (on by default). On launch, reopens the
  last bank, saved or unsaved, along with its file name. Untick it to
  start with a new bank instead.
- Truncated WAVs no longer hang the loader. Open Wave no longer changes
  the file that Save Bank writes to.

### XY view
- Independent X and Y scan (Play), Morph switches and 0-10 Hz speeds per
  axis. The master Play button still turns audio on and off.

### Look
- Xenodimensional Audio wordmark and X emblem in the menu bar, the exe
  and the window/taskbar icon (`packaging/xeno_branding.py` regenerates them).
  The window title reads "Xenodimensional Audio WaveEdit" and Help > Webpage
  opens this repository.
- The interface starts at 125% UI scale on a fresh install.
- The user manual (Help > Manual PDF, F1) is rewritten for this edition,
  with a dark green layout, new screenshots and every new feature.
- **Nine new dark themes:** Xenodimensional Toxic Sludge (the new
  default: dark grey and muted lime, with a darker green outline around
  buttons and checkboxes), Xenodimensional Nebula, Abyss and Ember,
  Monokai, Gruvbox Dark Hard, Rose Pine, Everforest Dark and Kanagawa.
  Theme files accept an optional `frameBorder:` colour.
- The active wave in the sidebar and XY grid has a theme-coloured glow.

### Building on Windows
Same as upstream (MSYS2 MINGW64, `make ARCH=win`). On current MSYS2,
`make ARCH=win dist` now also copies `SDL3.dll` (the MSYS2 `SDL2.dll` is
a compatibility layer that loads it at runtime) and `libsamplerate-0.dll`,
which `ldd` doesn't list. Run `rm -rf dist` first so no settings or
autosave files are packaged.

## Download (Ferry Island Modular builds)

The Xenodimensional Audio edition download is [above](#download).
Ferry Island Modular's own prebuilt beta packages, without the changes in
this edition, for macOS (Apple Silicon), Windows (x64), and Linux (x86-64
AppImage and folder), are on
[their releases page](https://github.com/Ferry-Island-Modular/WaveEdit/releases).
The builds are not code-signed yet; the release notes explain how to get
past the first-launch warning on each platform.

## What the fork adds

- **Configurable wave width.** Banks can be 256, 512, 1024, or 2048
  samples per wave (`Bank > Samples per Wave`). Changing the width
  resamples all 64 waves, and opening a mono bank WAV with 64 waves of a
  supported width selects that width automatically. Catalog waves are
  resampled to the active width when inserted.
- **HiDPI support** with a UI scale setting.
- **Themes and fonts.** Eight base16 colour schemes, Inter and JetBrains
  Mono rendered through FreeType, and a decluttered grid at wide sample
  counts.
- **Native ImGui page tabs** and assorted layout and focus fixes.
- **Modern builds.** Dear ImGui updated from a 2017 snapshot to v1.92,
  the other vendored dependencies moved to their current upstreams, an
  Apple Silicon build with a self-contained app bundle, a Windows build
  that bundles its full DLL closure, a Linux AppImage, and CI that
  produces all of them from a tag.
- Fixes for the playback-frequency slider feedback from the audio thread
  and for native file dialogs on Linux (via `zenity`).

## Using it with Four Seas

Four Seas reads wavetables from an SD card as `/<bank 1-12>/<page 1-8>.wav`,
where each page is 64 single-cycle waves of 2048 samples laid out as an
8 x 8 grid. That is exactly one WaveEdit bank at 2048 samples per wave:

1. Set `Bank > Samples per Wave` to 2048.
2. Build your 64 waves. Wave 1 is the top-left cell of the page; waves
   run left to right along X, then down along Y.
3. Save the bank as a WAV and copy it to the card as `<page>.wav` inside
   the bank folder you want it in.

Eight such banks make one Four Seas bank folder, with the Z axis morphing
between pages. For turning existing audio into whole banks automatically,
see [Harbor](https://github.com/Ferry-Island-Modular/Harbor).

### Building

Make dependencies with

	cd dep
	make

Clone the in-source dependencies.

	cd ..
	git submodule update --init --recursive

Compile the program. The Makefile will automatically detect your operating system.

	make

Launch the program.

	./WaveEdit

On Linux, native file dialogs require `zenity` to be available on `PATH`.

Linux releases also provide a portable AppImage with the application libraries
bundled. Make it executable and launch it directly:

	chmod +x WaveEdit-*-x86_64.AppImage
	./WaveEdit-*-x86_64.AppImage

You can even try your luck with building the polished distributable. Although this method is unsupported, it may work with some tweaks to the Makefile.

	make dist

Linux maintainers can build the AppImage after downloading `linuxdeploy`:

	make appimage LINUXDEPLOY=./linuxdeploy-x86_64.AppImage

## Maintenance notes

Design notes, audits, and the roadmap for the fork live in
[`doc/maintenance/`](doc/maintenance/). Start with
[`future-improvements.md`](doc/maintenance/future-improvements.md).

## Credits and license

WaveEdit was written by Andrew Belt for Synthesis Technology. This fork
is maintained by Ferry Island Modular. See [`LICENSE.txt`](LICENSE.txt)
for the license, which is unchanged from upstream.
