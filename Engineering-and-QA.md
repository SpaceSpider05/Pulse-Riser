# Pulse Riser 2.0 | Engineering and QA

Windows x64 engineering preview. The evidence here covers the supplied build and the local harness. No independent DAW certification or release qualification is implied.

## Build and dependencies

Keep Source, Pulse-Riser-Guide.md and Windows together. On Windows x64 put Zig 0.13.0 on PATH or set ZIG to its full executable path. Run Source\build.cmd in a writable checkout. For setup packaging also install NSIS 3.11, put makensis.exe on PATH or set MAKENSIS, and run Source\build.cmd installer. Build artifacts and disposable test WAVs are written under build. All three tests run before copying into Windows. The optional installer packages just the two Riser formats, the license and the guide.

The C implementation uses Zig's bundled MinGW headers, Win32, GDI, shell/OLE file objects and the included Steinberg VST3 C API header from https://github.com/steinbergmedia/vst3_c_api. Retain VST3-LICENSE when redistributing. No third-party reverb, stretch engine, sample pack, font or demo vocal is embedded. Review applicable VST2 rights before distributing legacy builds. The only UI font required is Windows Segoe UI.

## Design

- effects.c retains the existing live effects, IDs, parameter order and VST2 ABI. The new Studio reuses the capture structure, Windows drawing helpers, shell drag support and audio sanitation. The new processor has separate IDs so old mixer inserts are not reinterpreted as renderers.
- host.h adapts the engine to a combined component and controller VST3 with a stereo main pair and optional stereo sidechain. The VST2 build uses a stereo pair and state chunks. Both use 32-bit floating point buses. They report zero monitoring latency. Host bypass is smoothed over 128 frames. The last bypass point in a block is used. Render parameters are offline editor settings.
- riser.c owns source, next result, committed render and optional sidechain. Capture waits for non-silent input. The callback takes a nonwaiting try-lock, never writes a file, performs spectral work, allocates or calls UI code. On a contested buffer handoff it passes dry input and can miss that block of capture or preview. Control and worker threads can wait. One background job per instance does analysis, generation, WAV decoding or encoding. The UI commits completed results after checking the worker. Saving state and teardown wait for a pending job. State serialization and restoration are synchronous and assume host lifecycle calls outside the audio callback.
- engine.h detects attacks by block energy change and estimates sustained voiced material from adjacent energy and zero crossings. The selected fragment is trimmed approximately 54 dB below its peak. Raw samples are separate. The room uses 16 fractional-delay paths with a normalized Walsh-Hadamard feedback transform, different decay times by band, input diffusion, early feed and slow delay modulation. Decay is a nominal mid-band estimate. Freeze is a finite near-hold. Room settings define eight characters. The wet buffer is reversed with a programmable crescendo, linked gain and sinusoidal endpoint fades. Extremely short notes use a smaller room. Direct uses stereo-linked waveform-similarity overlap-add. It approximates pitch preservation and can repeat texture on extreme ratios.
- Duration in frames is rounded once after conversion from quarter notes, tempo, meter, feel and end offset. A bar is numerator times four divided by denominator. Tempo and PPQ are sampled at Generate. Position seeds tremolo phase. An existing file is stable across seeks and loops. There is no automatic timeline placement or tempo-map following. VST3 relies on the host supplying valid musical context.
- Tremolo offers sine, triangle, soft square, saw and eight editable steps. Smoothing runs at the audio rate. The remaining chain includes reverse echo, dual-head pitch and octave layers, overlapping grains, chorus, phone band filtering with emphasis, and drive with four interpolated nonlinear evaluations per sample and box averaging. This reduces some aliasing but is not a steep oversampling filter. The Phone and Drive order can be swapped. spectrum.h uses a stereo-linked short-time Fourier transform, log-energy envelope displacement and 75 percent overlap for independent vocal formant changes. Ducking follows a captured key or the source envelope.
- DC removal, feedback bounds, low-level feedback cleanup and finite-value checks protect the result. Above the selected cap one linked gain factor is applied without boosting quiet renders. Below 0 dB a 16-tap windowed-sinc estimator tests three intermediate points per sample interval. This is a conservative rendering aid, not a certified true-peak meter. The visible peak is a sample peak.
- studio.h draws the stored audio peak overview, cursor, settings and hover help. The 2048-bin overview limits zoom detail. VST3 uses proportional resizing and a 2x backing surface. Dedicated per-monitor DPI negotiation and full keyboard accessibility remain incomplete.

## Findings and fixes

The original Bloom path ignored host tempo, and its reverse mode reversed both the input and the result, preserving the direction of the source. Apply ran synchronously and had no editable result or session data. Old renders were based on source plus tail length. The new renderer handles these as separate operations. The legacy Bloom mode remains available for compatibility. The legacy sources now sanitize invalid input, snapshot allocation rate consistently, guard a null capability request and read tempo in Bloom. Legacy Apply still runs synchronously. Existing installed legacy DLLs do not need replacement to use Riser.

## Test results

The standalone Windows tests loaded the actual binaries. The VST3 harness requested the factory, component, processor, controller and Windows view, enabled a stereo key, captured dry and key data, round-tripped state, exercised bypass and checked the audition result. VST2 opened and closed its view and round-tripped chunks. Tests used local host doubles, not a commercial DAW.

- engine_test.c passed 15 non-silent factory renders with finite bounded peaks and endpoint checks, silence rejection and 7/8 half-bar renders at 137.5 BPM for 44.1, 48, 96 and 192 kHz.
- qa.c passed 108 independent duration calculations, 1 to 2048 frame blocks, full 30-second capture, a single-frame source, nonfinite inputs, quiet and elevated signals, bypass ramps, independent instances, truncated-state rejection, dry and edit restoration, and comparison of steady-state audition against the rendered samples.
- Stereo 24-bit and float WAVs round-tripped with absolute sample error below 0.0000002 in the fixtures. Windows exposed each file through an IDataObject offering CF_HDROP. This checks drag-source preparation only. A raised signal with the cap at -12 dB measured 0.2512 in the same four-phase estimator.
- A local uncompressed vocal was used for a second run. A compressed Ogg-in-WAV file was rejected as expected. Vocal and reference media are not distributed. The supplied video has a distinct rising breath-like transition and then a pulsed example. Listening to the generated vocal showed a similar overall rise and separate pulses. The new example has a more prominent late consonant and a different tail. Its peak overview shows successive lobes across the half-bar. Different sources, editing and backing music make sample matching impossible here.

### Measured timings

One local optimized run at 128 BPM, 4/4 and 48 kHz, using the vocal WAV. Timings cover generate and peak analysis, excluding disk access and GUI. These are individual measurements, not guaranteed maximums.

| Render | Frames | Time | Sample peak |
| --- | ---: | ---: | ---: |
| Classic, one bar | 90000 | 20.04 ms | 0.3833 |
| Rhythmic, half bar | 45000 | 9.00 ms | 0.2139 |
| Direct, quarter note | 22500 | 3.52 ms | 0.5799 |

The bypassed-workflow dry callback loop took 23.44 ms total for 20,000 synthetic mixed-size blocks. This is a throughput test without DAW scheduling or real device I/O. It is not an audio dropout or worst-case latency certification.

## Outstanding validation

FL Studio 2026 Plugin Manager 1.8.1.5530 scanned both installed 64-bit formats with Verify plugins enabled and reported OK for both as Pulse FX effects. Only the system-wide VST3 directory worked in this scan. A separate test project verified live capture and outbound WAV drag-and-drop in both formats at 130 BPM, 44.1 kHz and 4/4. VST2 Classic produced 81,415 stereo float frames. VST3 Rhythmic produced 40,708 stereo 24-bit PCM frames. Both runs used the stock VOC_TakeThisOut sample. See README.md for peak measurements. Inbound DAW drag-and-drop, transport suspension, saving and reopening DAW projects, sidechain routing, offline bounce, extended CPU stress, phase cancellation, extreme stereo cases, measured alias rejection, all plugin automation and multi-monitor behavior require further testing. Ableton Live, Logic, Cubase, Studio One and REAPER were not tested. macOS VST3 and AU are not built. The UI and file/worker layers depend on Windows.

The renderer limits files and results to 120 seconds and capture to 30 seconds. Very slow long settings can exceed that limit. Rendering uses multiple full-length buffers, and large project chunks can consume hundreds of MB per instance. Settings, not rendered audio, switch with A/B. Variation changes the modulated room, so Direct and zero-modulation settings may sound unchanged. Preview and export share one quality setting. There is no automatic recovery of unfinished capture. Keep production projects backed up and archive the rendered WAVs.
