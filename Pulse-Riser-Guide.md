# Pulse Riser 2.0 | Windows preview

Pulse Riser is a separate mixer effect. Existing Bloom Reverb and Slice Stutter projects keep their original names and IDs. Pulse Riser passes input through until you audition a take. It does not automatically insert clips into the Playlist.

## Install

Run Pulse-Riser-Setup.exe with your DAW closed. Both formats are selected by default. The installer is unsigned. If the shared VST3 folder is protected, run Setup as administrator or choose VST2 alone. Choose Windows Settings > Apps > Pulse Riser to uninstall. Your WAVs stay in Documents.

In FL Studio 2026, open Options > Manage plugins. Check these folders and click Find installed plugins. Use one instance of Pulse Riser on the insert receiving the vocal. VST3 supports a resizable editor and an optional stereo key input.

- VST3 goes in %CommonProgramFiles%\VST3
- VST2 goes in %LOCALAPPDATA%\Programs\Pulse FX\Plugins

If you build from source and use the Windows folder instead, use one copy per format. Keep VST3-LICENSE with it. Only PulseRiser.dll and PulseRiser.vst3 are needed for the new plugin.

## Make a vocal transition

1. Click Capture, play the isolated vocal and click Stop in Pulse Riser. Capture waits for signal, then records up to 30 seconds. Alternatively, use Import or drop a WAV onto the editor. File import accepts up to 120 seconds of mono or stereo PCM 16/24/32 or float32 WAV. Compressed WAV, MP3 and Ogg are unsupported.
2. In Raw, drag across a syllable or try Auto, Attack or Vowel. All restores the full range. Zoom magnifies the selection. Turn Zoom off before drawing a different range. Detection uses signal energy, positive energy changes and zero crossings. It can pick a breath or an instrument on mixed material.
3. Choose Classic Vocal Reverse or Half-Bar Tremolo in the top menu. Classic reverses diffuse room audio. Rhythmic adds tempo-synced modulation. Direct stretches the selected vocal and reverses it without the room. The selection is preserved across preset changes.
4. Drag the duration dial vertically or right-click for choices. The button next to the mode selects straight, dotted or triplet length. Timing uses the tempo, meter and musical position at Generate. If tempo is missing the Timing page provides manual BPM. Meter fallback is 4/4. End offset in milliseconds lengthens or shortens the clip. Regenerate after tempo changes. Tempo ramps are not mapped inside a clip.
5. Select a reverb or open a control page. Click a slider label to restore its default. Right-click a slider to lock it against Dice randomization. Aqua labels show locks. Hide controls to drag the crescendo curve or edit eight rhythm steps. The steps select custom tremolo. Set a module's mix or amount to zero to bypass it. The Phone / Drive button swaps their order. Set 4x peak cap below 0 dB for intersample estimation.
6. Choose the file format, then Generate riser. Use Listen, Loop, Mono and Raw/Edit to check the result. Playback needs a running DAW audio callback. Keep the insert active if the host suspends it on silence. Audition replaces live input on that insert. Stop listening before bouncing a project. With editor focus, Space toggles audition, L toggles looping and Enter generates if the host passes keys through.
7. Drag WAV into the Playlist. Align the right edge to the vocal entrance. Save WAV provides a normal file dialog if dragging is intercepted. Route the clip to a clean mixer track. Regenerate after changing settings. The drag target is always the last saved render. Existing automatic renders are retained in Documents\Pulse FX Renders. Back up any files used in projects.

## Recall and comparisons

Fav moves the current preset to the top of the list. A/B swaps settings. Press Generate after swapping. Undo/Redo cover settings and region edits, excluding replacement of audio. Variation +/- changes room modulation phase and is most audible with modulation enabled. Dice varies active controls within bounds. Locks apply to Dice only. The preview, float WAV and PCM encoder all use one result buffer. PCM adds triangular dither. Audition has short switching ramps, and Mono affects monitoring only.

A session state stores finished dry and rendered audio, the captured key if present, settings, A/B alternate, locks, favorites and format. Stop capture before saving. Drag paths are intentionally not trusted on restore. Use Save WAV or Generate to create a fresh drag target. Large audio chunks may exceed host limits. Save important WAVs separately.

For keyed ducking in VST3, activate the auxiliary stereo input, route a key signal before capturing and raise Ducking under Timing. Without a captured key the selected dry source controls ducking. Key timing scales to the generated duration. VST2 uses the source envelope.
