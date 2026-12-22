# Pulse Riser

![Pulse FX · Pulse Riser 2.0 Preview](docs/images/header.svg)

Turn a syllable into a reverse swell that lands on the next beat. Capture a vocal from your mixer, choose a musical length, then drag the finished WAV into your arrangement.

**Windows x64** · **VST3 & VST2** · **15 factory presets** · **Tested in FL Studio 2026**

**[Try Pulse Riser in your browser](https://spacespider05.github.io/Pulse-Riser/#demo)**

## ⬇️ Download for Windows

**[Download Pulse Riser 2.0 Preview (.exe)](https://github.com/SpaceSpider05/Pulse-Riser/releases/download/v2.0.0-preview/Pulse-Riser-Setup.exe)** &nbsp; · &nbsp; [Release notes](https://github.com/SpaceSpider05/Pulse-Riser/releases/tag/v2.0.0-preview) &nbsp; · &nbsp; [SHA-256 checksum](SHA256SUMS)

The installer is unsigned. Choose VST3, VST2, or both. Existing Bloom Reverb and Slice Stutter installations stay in place.

> [!TIP]
> For a first take, try **Half-Bar Tremolo** on the last vowel of a vocal phrase. At 130 BPM in 4/4, the rendered clip lasts 0.923 seconds. Line up its right edge with the incoming vocal.

## 🎛️ Inside the plugin

| Select a vocal fragment | Shape the transition |
| :---: | :---: |
| [![Raw waveform with a vowel selected in mint and the one-bar duration dial](docs/images/selection.png)](docs/images/selection.png) | [![Half-Bar Tremolo rendered waveform with eighth-note sine modulation and 83 percent depth](docs/images/rhythmic.png)](docs/images/rhythmic.png) |
| Select by hand or try **Attack**, **Vowel**, or **Auto**. | Adjust the pulse, audition the render, and drag the WAV. |

### Three ways to build a riser

| Mode | Sound | Start with |
| --- | --- | --- |
| **Classic** | A reversed reverb tail that grows toward the cut | Classic Vocal Reverse |
| **Rhythmic** | A swell with tempo-synced pulses or an eight-step pattern | Half-Bar Tremolo |
| **Direct** | The vocal itself, stretched to length and played backward | Short Rap Transition |

Choose from eight reverb characters, then add chorus, drive, phone filtering, shimmer, pitch or formant shifts. Use **Raw/Edit** to hear the change and **A/B** to compare settings. Regenerate after editing to update the audio.

## 🚀 Install in FL Studio

1. Close your DAW and run **Pulse-Riser-Setup.exe**. VST3 may require administrator access to the system folder.
2. In FL Studio, open **Options → Manage plugins**. Check the search paths below, then click **Find installed plugins**.
3. Open a Mixer effect slot and select **Pulse Riser**. If both versions appear, choose VST3 for the resizable editor and optional stereo sidechain.

| Format | Installation folder |
| --- | --- |
| VST3 | `%CommonProgramFiles%\VST3` |
| VST2 | `%LOCALAPPDATA%\Programs\Pulse FX\Plugins` |

## 🎙️ From capture to Playlist

1. **Capture** — Route the vocal to the insert, click **Capture**, and play the phrase. Click **Stop inside Pulse Riser** when it ends. Stopping the DAW alone keeps capture armed. You can also import a WAV.
2. **Select** — In **Raw**, drag over a syllable. Set the duration from a 1/32 note to eight bars, with straight, dotted, or triplet timing.
3. **Generate** — Pick 24-bit PCM or 32-bit float and click **Generate riser**. Use **Listen**, **Loop**, and **Mono** to check the result.
4. **Drop** — Drag **Drag WAV** onto a clean Playlist track. Use **Save WAV** for a different destination. Keep the files in `Documents\Pulse FX Renders` with your project backups.

Capture lasts up to 30 seconds. Import and render lengths are limited to 120 seconds. The plugin samples tempo and meter when you generate, so regenerate after changing tempo. [Read the full workflow guide](Pulse-Riser-Guide.md).

## 🧪 Tested in FL Studio 2026

Both formats captured a stock vocal from playback and dropped a generated stereo WAV directly into the Playlist in a separate test session at **130 BPM, 44.1 kHz, 4/4**.

| Plugin | Render | Export | Frames | Peak |
| --- | --- | --- | ---: | ---: |
| VST2 | Classic · 1 bar | 32-bit float | 81,415 | −5.03 dBFS |
| VST3 | Rhythmic · ½ bar | 24-bit PCM | 40,708 | −14.23 dBFS |

The project is a **Windows preview**. Other DAWs, macOS, and AU remain unverified or unsupported. See [engineering notes, benchmarks, and known limits](Engineering-and-QA.md).

## Interactive browser preview

The website runs the same render engine in a WebAssembly worker. Start a loop, switch modes and adjust the controls. Edits re-render the sound locally and crossfade into playback. Imports use the first five seconds of a file up to 10 MB. No audio is uploaded.

To rebuild the preview from the repository root with Zig 0.13.0 and compare it with the desktop reference renders using Node 22 or later, run

```sh
zig cc -target wasm32-wasi -mexec-model=reactor -O3 Source/web.c -o docs/pulse.wasm
node Source/web_test.cjs
```

## 🛠️ Build from source

Use Windows x64 with **Zig 0.13.0** on your PATH. For the installer, also install **NSIS 3.11** and put `makensis.exe` on your PATH. You can instead set `ZIG` and `MAKENSIS` to the executable paths.

```bat
git clone https://github.com/SpaceSpider05/Pulse-Riser.git
cd Pulse-Riser
Source\build.cmd
```

The build runs the DSP, WAV, and host tests before copying binaries to `Windows\`. Run `Source\build.cmd installer` to build the setup executable as well.

- [Render engine and factory presets](Source/engine.h) · [Spectral processing](Source/spectrum.h)
- [Editor](Source/studio.h) · [Capture and export](Source/riser.c) · [Host interfaces](Source/host.h)

## 📝 Feedback and credits

[Report an issue](https://github.com/SpaceSpider05/Pulse-Riser/issues) with your DAW version, plugin format, sample rate, tempo, and steps to reproduce. A short description of what you expected to hear is especially useful.

Built by [SpaceSpider05](https://github.com/SpaceSpider05). The included Steinberg VST3 C API header is covered by the [Steinberg license](Source/VST3-LICENSE). No separate reuse license has been granted for the original project code.
