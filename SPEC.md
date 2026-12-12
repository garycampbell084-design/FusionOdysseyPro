# Professional DAW specifications: Pro Tools vs. Logic Pro vs. FL Studio

(Gary's specification, pasted 2026-12-06 — saved verbatim as the Fusion DAW engineering reference.)

For Fusion DAW, we should study all three products at the engineering level: their audio engines, recording systems, plugin architectures, MIDI capabilities, editing tools, mixers, and workflows.

The goal is not to copy their proprietary code or branding. It's to combine their strongest capabilities into one original application.

## 1. Pro Tools — professional recording and mixing

techradar.com

Primary strength: Studio recording, editing, mixing, and post-production.

| Specification | Pro Tools capabilities |
|---|---|
| Audio tracks | Up to 512 in Studio |
| MIDI tracks | Up to 1,024 |
| Instrument tracks | Up to 512 |
| Audio resolution | Up to 32-bit floating point |
| Sample rate | Up to 192 kHz |
| Plugin format | AAX |
| Recording | Multitrack simultaneous recording |
| Editing | Non-destructive editing |
| Automation | Advanced automation |
| Mixing | Buses, sends, inserts, VCA |
| Surround | Dolby Atmos and other formats, depending on edition |

Additional professional features:
- Waveform editing.
- Beat Detective.
- Elastic Audio.
- Track comping.
- Clip gain.
- Automatic plugin delay compensation.
- Punch recording.
- Take management.
- Timecode synchronization.
- Multi-stem export.
- Advanced metering.

Avid's current comparison and reference documentation describe these capabilities, with limits depending on edition and hardware. Avid+2

What Fusion DAW should learn from Pro Tools: The professional recording workflow, editing precision, track management, routing, and mixing architecture.

## 2. Logic Pro — composition and sound design

artlapinsch.com

Primary strength: Music composition, MIDI, virtual instruments, and production.

| Specification | Logic Pro capabilities |
|---|---|
| Audio resolution | Up to 32-bit/192 kHz files |
| Audio I/O | Up to 24-bit/192 kHz |
| Software instruments | Extensive built-in library |
| MIDI | Advanced MIDI editing |
| Piano roll | Advanced note editing |
| Mixer | Up to 1,000 stereo audio channel strips |
| Instrument channels | Up to 1,000 |
| Auxiliary channels | Up to 1,000 |
| Plugin format | AU |
| Surround | Up to 7.1.4 for supported effects |

Additional features:
- Alchemy synthesizer.
- Sampler and Quick Sampler.
- Drum Machine Designer.
- Live Loops.
- Step Sequencer.
- MIDI effects.
- Arpeggiator.
- Smart Controls.
- Flex Time.
- Flex Pitch.
- Arrangement markers.
- Automation recording.
- Take folders and comping.
- Music notation and score editing.

Apple documents these specifications in its technical specifications and Logic Pro guide. Apple Support (IE)+2

What Fusion DAW should learn from Logic: The MIDI workflow, instrument integration, sound design, composition tools, and advanced automation.

## 3. FL Studio — beat production and sequencing

slant.co

Primary strength: Beat production, electronic music, sampling, and fast musical arrangement.

| Specification | FL Studio capabilities |
|---|---|
| Platforms | Windows and macOS |
| Plugin formats | VST, VST3, AU, CLAP |
| Mixer | Up to 500 tracks |
| Instruments | Extensive instrument collection |
| MIDI | Piano roll and MIDI hardware |
| Sequencing | Step sequencer |
| Arrangement | Playlist |
| Audio recording | Producer Edition and above |
| Sample editing | Edison and related tools |
| Automation | Automation clips |
| Routing | Advanced mixer routing |

Additional features:
- Channel Rack.
- Piano Roll.
- Pattern sequencing.
- Drum programming.
- Audio slicing.
- Time stretching.
- Sample manipulation.
- Patcher modular routing.
- Chord progression tools.
- Stem separation.
- Loop creation.
- Groove and swing controls.
- Customizable workspace.

Image-Line documents its current features and edition differences on its official website. FL Studio+2

What Fusion DAW should learn from FL Studio: The pattern-based workflow, drum sequencing, piano roll, sampling, and rapid beat creation.

## 4. Fusion DAW — combined engineering specifications

This is where we combine the three approaches into one system.

### A. Core audio engine

| Specification | Fusion DAW target |
|---|---|
| Programming | C++ |
| Framework | JUCE |
| Build system | CMake |
| Operating systems | Windows + macOS |
| Audio processing | 32-bit floating point |
| Internal processing | 64-bit precision option |
| Sample rates | 44.1–192 kHz |
| Audio buffer | Configurable |
| Track architecture | 100+ target |
| Audio formats | WAV, AIFF, FLAC |
| Recording | Multitrack |
| Monitoring | Low-latency |
| Processing | Real-time |

### B. Plugin compatibility

Plugin architecture

Windows — VST3
- Instruments
- Effects
- Synthesizers
- Samplers

macOS — VST3 + AU
- Instruments
- Effects
- Synthesizers
- Samplers

Native Instruments integration
- Kontakt
- Maschine
- Massive X
- Battery
- Reaktor
- Guitar Rig
- Komplete

One distinction: Pro Tools uses AAX, not VST3 as its native plugin format. Fusion DAW will use VST3 and AU to support the wider plugin ecosystem and Native Instruments products.

### C. Feature-by-feature development blueprint

| Fusion module | Inspiration |
|---|---|
| Multitrack recording | Pro Tools |
| Waveform editing | Pro Tools |
| Track comping | Pro Tools / Logic |
| Audio time stretching | Pro Tools / Logic / FL |
| Piano roll | Logic / FL |
| Step sequencer | FL Studio |
| Drum machine | FL Studio / Logic |
| Virtual instruments | Logic |
| Plugin browser | All three |
| Mixer and buses | Pro Tools / Logic |
| Pattern playlist | FL Studio |
| Automation | All three |
| Mastering | Pro Tools / Logic |
| Sample browser | FL Studio / Logic |
| AI mixing assistant | Original Fusion feature |

## 5. Additional specifications I recommend

These will help Fusion DAW become more than a combination of existing software.

1. Unified timeline: Switch between audio editing, MIDI, and pattern sequencing without changing projects.
2. Universal plugin rack: Load instruments and effects in the same channel.
3. Advanced routing matrix: Route any track to buses, sends, instruments, and hardware outputs.
4. Smart recording: Automatically preserve previous takes and support comping.
5. AI mixing intelligence: Analyze frequency conflicts, clipping, phase, and loudness.
6. Instrument intelligence: Search Kontakt, Maschine, and other installed instruments from one browser.
7. Project portability: Transfer projects between Mac and Windows with media and plugin-state management.
8. Advanced MIDI: Support MIDI 2.0, MPE, expression, and external hardware.
9. Modular sound design: Connect synthesizers, samplers, effects, and modulation sources.
10. Professional mastering: Loudness analysis, true-peak metering, limiting, dithering, and export profiles.

## 6. Official technical references

These are the specifications to use when helping develop Fusion DAW:
- Avid Pro Tools official comparison
- Avid Pro Tools technical reference
- Apple Logic Pro technical specifications
- Apple Logic Pro user guide
- FL Studio official features
- FL Studio edition comparison

## 7. Copy-and-paste instructions for GitHub Copilot

FUSION DAW — ADVANCED TECHNICAL DEVELOPMENT SPECIFICATION

Develop an original professional DAW combining the recording workflow of Pro Tools, composition and instrument capabilities of Logic Pro, and beat-production workflow of FL Studio.

Platform
- Native Windows application.
- Native macOS application.
- Shared C++ codebase.
- JUCE framework.
- CMake build system.
- VST3 on Windows and macOS.
- AU on macOS.
- ASIO/WASAPI on Windows.
- Core Audio on macOS.

Audio engine
- Real-time multichannel audio processing.
- Multitrack recording and playback.
- Configurable audio buffers.
- Sample rates up to 192 kHz.
- 32-bit floating-point processing.
- Optional 64-bit internal processing.
- Low-latency monitoring.
- Automatic plugin delay compensation.
- Thread-safe audio processing.
- Audio routing and bus management.

Recording and editing
- Waveform editing.
- Non-destructive region editing.
- Punch recording.
- Loop recording.
- Take management.
- Comping.
- Crossfades.
- Time stretching.
- Pitch correction.
- Beat detection.
- Clip gain.
- Undo and redo.

MIDI and instruments
- Advanced piano roll.
- MIDI 1.0 and MIDI 2.0 where supported.
- MPE support.
- Step sequencer.
- Arpeggiator.
- Chord generator.
- Instrument layering.
- MIDI automation.
- Virtual instrument hosting.

Beat production
- Channel Rack-inspired step sequencer.
- Pattern playlist.
- Drum programming.
- Sample browser.
- Sample slicing.
- Groove and swing.
- Loop creation.
- Pattern arrangement.

Plugin architecture
- VST3 hosting on both platforms.
- AU hosting on macOS.
- Native Instruments Kontakt compatibility.
- Maschine compatibility.
- Komplete compatibility.
- Plugin scanning and validation.
- Plugin-state persistence.
- Preset management.
- Plugin sandboxing and crash isolation where feasible.

Mixer and mastering
- Channel strips.
- EQ.
- Compression.
- Limiting.
- Reverb.
- Delay.
- Inserts.
- Sends.
- Returns.
- Sidechains.
- Bus routing.
- VCA controls.
- Surround and immersive mixing architecture.
- Loudness and true-peak metering.
- Mastering export.

Development instructions
- Inspect all existing FusionDAW source files before changing code.
- Maintain compatibility with existing modules.
- Implement each subsystem as working C++ code.
- Do not produce interface-only placeholders when functional implementation is required.
- Build and test Windows and macOS separately.
- Prioritize the audio engine, recording, playback, plugin hosting, and track processing before advanced interface features.
- Provide complete files with exact paths and copy-and-paste-ready code.

## Recommendation (from the spec)

Don't try to build all three DAWs simultaneously. Build the Pro Tools-quality audio engine first, then add Logic's instrument and MIDI architecture, followed by FL Studio's pattern-production system. That gives Fusion DAW a solid technical foundation.

## Gary's addendum — 2026-12-06

**AI audio component (Suno-style), directed by Gary:** Fusion DAW gets an AI component to tweak and edit audio files — MP3, MP4, and WAV.

Scope as engineered:
- **Module name:** AI Audio Lab (Fusion's own AI — Suno's model itself cannot be embedded; this is Fusion's original AI-assist engine, like the blueprint's "AI mixing assistant").
- **Import:** WAV / AIFF / FLAC natively; MP3 decode; MP4 handled as its **audio track** (a DAW edits sound — the video picture is not edited), extracted via FFmpeg, which also covers MP3 export and AAC.
- **AI tweaks/edits:** vocal cleanup and noise reduction, pitch correction, per-instrument/vocal enhancement presets, AI mastering (EQ, compression, limiting, loudness), time and level fixes — applied to imported files and to tracks recorded in Fusion.
- **Export:** WAV and MP3 (MP4 audio re-wrap where feasible).
- **Sequencing:** this module builds on the audio engine + file import/playback rounds; heavier generative features (stem separation, re-synthesis) are later-round candidates via external models, honestly labeled.

## Gary's addendum 2 — 2026-12-06

**Full audio-file workflow is a hard requirement** (Gary: "Make sure you can upload audio files and create audio files, upload, record audio files — the whole thing"):

- **Upload / import** existing audio files into the app (WAV, AIFF, FLAC, MP3; MP4 audio).
- **Record audio to files** — capture from microphone/interface and write real audio files to disk (the RecordingEngine module, for real).
- **Create audio files** — bounce/render the mix or a track out to a finished file (the ExportEngine module, for real): WAV and MP3.
- This is **Round 3**, immediately after the Round 2 engine core, and it is what the AI Audio Lab stands on. Honest state at the time of writing: the app's RECORD button monitors live audio; nothing is written to disk until this round lands.

## UI references (Gary, 2026-12-06)

Gary's direction: "make it look like that" — Fusion's face follows these layout references (our own code and skin; layout language, not copied branding):

1. **FL Studio interface** (ChatGPT share link, 2026-12-06 ~17:32 EST) — browser panel left, Channel Rack/step sequencer centre, piano roll, pattern list + Playlist right, mixer along the bottom, dark skin with bright accents.
2. **Pro Tools Edit window** (ChatGPT share link, 2026-12-06 ~19:52 EST) — track headers down the left (record/solo/mute, meters), light timeline grid with colour-coded clips, marker/chord lanes, black counter bar with bright-green digital readout, transport up top. This is the main-window (arrangement) face.
3. **Pro Tools Mix window** (ChatGPT share link, 2026-12-06 ~19:53 EST) — vertical channel strips, colour-coded per track: INSERTS A–E and SENDS A–E slots, I/O selectors, pan knob, record/solo/mute buttons, long vertical fader with dB scale and meter beside it, track name at the bottom. This is the MIXER view's face — and the Round 2 engine already carries everything it needs (per-track gain/pan/mute/solo + metering).

## Gary's interface specification — 2026-12-06

(Pasted by Gary; the interface we build to.)

Pro Tools has several main workspaces:
1. Edit Window – Multitrack audio, waveforms, clips, cutting, trimming, and arranging.
2. Mix Window – Channel strips, faders, EQ, compressors, sends, inserts, buses, and routing.
3. Transport – Play, stop, record, loop, tempo, and timeline controls.
4. MIDI Editor – MIDI notes, piano-roll editing, velocity, and automation.
5. Plugin Windows – Virtual instruments and audio effects.
6. Automation – Volume, pan, plugin parameters, and other automated controls.

Pro Tools technical specifications (reference): up to 32-bit floating point; sample rate up to 192 kHz; audio tracks up to 512 in Studio (higher in Ultimate); MIDI tracks up to 1,024; instrument tracks up to 512; plugin format AAX; multitrack recording; waveform and clip editing; comping (multiple takes and playlists); track and plugin automation; buses, sends, inserts, routing; advanced immersive options in supported editions. Specifications vary by edition and version.

### Fusion DAW — proposed interface

FUSION DAW

Menu bar: File · Edit · Track · Clip · MIDI · Mix · Plugins · View

EDIT / ARRANGEMENT
- Info line: 120 BPM · 4/4 · 48 kHz
- Track lanes: Drums · Bass · Piano · Guitar · Vocals

MIXER (strip row): DRUMS −3 dB · BASS −3 dB · KEYS −3 dB · GTR −3 dB · VOCAL −3 dB · MASTER −3 dB

Transport: Play · Stop · Record

Status line: CPU · RAM · Audio Engine

### Features Fusion should include

| Module | Required capabilities |
|---|---|
| Audio engine | Low-latency recording and playback |
| Edit window | Multitrack waveform editing |
| Mixer | Professional channel strips and routing |
| MIDI | Piano roll and MIDI sequencing |
| Instruments | Synths, samplers, drum machines |
| Plugins | VST3 and AU hosting |
| Native Instruments | Kontakt, Massive X, Maschine, Guitar Rig, Battery |
| Automation | Volume, pan, effects and instruments |
| Recording | Punch-in, loop recording, comping |
| Export | WAV, MP3, FLAC, MIDI and stems |

Important: Pro Tools uses AAX plugins. Fusion should use VST3 on Windows and VST3/AU on macOS to support a broad range of third-party plugins, including compatible Native Instruments products.

**Gary's recommendation (adopted): build the interface around three main workspaces — Edit, Instruments, and Mixer — with a shared transport bar and project browser.**

## Component build order (Gary, 2026-12-06)

After the upgraded PluginHost, TrackManager and Mixer pairs (all received 2026-12-06), the remaining components are built in this order:

| Step | Component | Purpose |
|---|---|---|
| 1 | MidiEngine.h | MIDI data and note management |
| 2 | MidiEngine.cpp | Note creation, editing, and playback scheduling |
| 3 | RecordingEngine.h/.cpp | Actual audio recording |
| 4 | Arrangement.h/.cpp | Timeline, clips, and regions |
| 5 | PluginHost integration | Load and process instruments |
| 6 | ExportEngine.h/.cpp | WAV, MP3, FLAC, and stems |
| 7 | Main interface integration | Connect everything visually and functionally |

Gary's recommendation: build the MIDI Engine next, then the Recording Engine.

**Gary's integration rule: after these components, they must be integrated into ONE real-time audio-processing pipeline — separate modules that don't actually communicate are not acceptable.** The pipeline integration is a first-class stage of the plan, not an afterthought.

## UI references — mixer design (Gary, 2026-12-06, three ChatGPT image shares)
1. Cubase MixConsole (Dom Sigalas Academy screenshot): ~25 colour-coded channels (drums red/orange, bass teal, synths magenta/purple), REF channel + bright-green Stereo master at far right, tall loudness meter panel (K-20 scale, RMS Max / Peak Max readouts). Per strip: name header, routing field, M/S, fader, cyan stereo meter, dB value, R/W automation buttons, numbered colour footer.
2. Bus-processing mixer (MusicRadar screenshot): arrangement on top, mixer below; strip layout top-to-bottom = Inserts (+add), Sends (+add), output-routing box (None / Main or Bus 1), level readout + pan, M/S, fader with dB scale + meter + pan knob, "Auto: Off", coloured name strip at bottom. Drum channels routed to Bus 1, bus feeds Main — the bus-routing pattern the MixerEngine must support.
3. Ardour mixer (German Linux article screenshot): colour-coded group headers (DRUM blue, BASS orange, BUSSE maroon), plugin slots stacked on each strip, fader row with group-coloured fader caps, floating plugin windows (EQ graph with shelf nodes, compressor with transfer curve + gain-reduction meter, limiter on the master with time graph), favourite-plugins browser at left, monitor strip at far right.
Common language across all three: strip = inserts -> sends -> routing -> pan -> M/S -> fader + stereo meter -> name at bottom; colour by group; buses are first-class channels; master at far right with loudness metering; plugin editors float over the mixer.

## Build roadmap — steps 29-45 (Gary, 2026-12-06)
29 Filter · 30 Modulation (chorus/flanger/phaser) · 31 Gate & Expander · 32 Saturation · 33 Limiter · 34 Metering (peak/RMS/LUFS foundation) · 35 Effects Rack (chain management).
36 Audio Routing (tracks/buses/sends/returns/sidechains) · 37 Automation · 38 MIDI Routing · 39 Piano Roll Advanced · 40 Virtual Instrument Rack · 41 Sampler · 42 Drum Sequencer · 43 Advanced Recording (punch/loop/takes) · 44 Comping · 45 Time Stretch & Pitch.
Integration rule (Gary): before adding more modules, the mixer, effects and playback engines must share ONE audio-processing architecture — no more disconnected components. Step 36 is built standalone first, then connected to the audio callback.

## Integration Phase — steps 46-53 (Gary, 2026-12-06)
46 Unified Audio Engine Integration · 47 Mixer/Routing/Effects connection · 48 MIDI/Piano Roll/Instruments/Sampler connection · 49 Arrangement/Recording/Comping connection · 50 Project Save/Load and Recovery · 51 Professional DAW Interface · 52 Export and Mastering · 53 Performance, Stability, Testing.
Gary's order: compile the CURRENT project first and fix errors before Step 46 — the modules have known integration and real-time limitations to correct. FusionDAW is foundations-complete (steps 1-45), not yet a finished working DAW.

## Rename note (Gary, 2026-12-06)
Gary plans to change the DAW name once everything is working. New name not yet chosen — do not rename anything until he gives the word and the name.

## Product name — FusionOdysseyPro (Gary, 2026-12-07)
Gary chose the product name **FusionOdysseyPro** on 2026-12-07, ahead of the earlier "rename once everything works" timing. This supersedes the rename note above. The rename applies to the app/product name, window title, and executable (CMake PRODUCT_NAME "FusionOdysseyPro", bundle ID com.fusionaudio.fusionodysseypro). The internal project folder stays `FusionDAW` (VM ~/workspace/FusionDAW/, PC C:\Users\garyc\FusionDAW), and C++ class/file names are unchanged. Applied in the VM staging copy 2026-12-07; the PC copy picks it up with the pending Completion Items sync.

## Pro Tools reference images (saved 2026-12-07)
Resources/reference/protools-edit-window.webp (Edit window: dark theme, counter, coloured clips, piano roll docked below) - protools-mix-window.png (full Mix window session) - protools-mix-strips.webp (Mix strips: inserts on top, green pan readouts, name at bottom). FusionLookAndFeel + FusionMainInterface follow this language.

## Gary primary Pro Tools reference (uploaded 2026-12-07)
Resources/reference/protools-gary-primary-reference.png — the "Cant Get Enough" demo Edit window Gary chose: counter 26|4|270, colour-coded track headers (Keys/Piano/Synth/Vocals), floating plugin windows over the Edit view (EQ, PlayCell grand piano, GrooveCell pads, 1176-style compressor), MIDI Editor docked full-width at the bottom with keyboard at left and green notes. THIS is the primary face reference for FusionMainInterface adoption.

## Pro Tools Edit-window layout reference (Gary link, 2026-12-07)
Resources/reference/protools-reference-bing.jpg — clean full Edit window: black toolbar, green LED counter 1|1|000, edit modes (Shuffle/Spot/Slip/Grid) top-left, track list far left, headers with COMMENTS / INSERTS A-E / SENDS A-E / I-O columns, vol+pan readouts in green, full-height coloured waveform lanes, CLIPS list at right, MIDI EDITOR / MELODYNE / CLIP EFFECTS tabs at the bottom. Cleanest Edit layout reference on file.

## Avid VENUE S6L reference (Gary link, 2026-12-07)
https://www.avid.com/products/venue-s6l-system — Avid live console system (control surface + E6L engine + I/O racks, records up to 256 channels into Pro Tools). Ideas that translate to Fusion: SNAPSHOTS (store/recall full mixer+session settings per song, triggerable), EVENTS (custom one-press actions), LAYOUTS (custom channel-strip layouts preserved across systems), full patchbay routing with automatic delay compensation, Virtual Soundcheck (play back recorded tracks in place of live inputs to build the mix). Logged as a concept reference; snapshot/scene recall is the natural Fusion add.

## Pro Tools User Guide = Fusion capability benchmark (Gary, 2026-12-07)
Gary pasted the Avid Pro Tools User Guide welcome ("step-by-step help... recording audio and MIDI to editing, mixing, and exporting") right after "make sure our app can do this" (S6L). Standing rule: the Pro Tools User Guide workflows are the capability checklist Fusion is measured against — getting started, recording audio/MIDI, editing, mixing, exporting. Engine coverage is broad already; remaining gaps are tracked in the audit (interface adoption, plugin re-instantiation on load, I/O paths consumed by the engine, S6L-style snapshots).

## Look requirement (Gary, 2026-12-07)
"it must work similiar to protool — and look very similiar too." Both halves are standing requirements: workflow AND face. The FusionMainInterface adoption step is judged against Gary primary reference (Resources/reference/protools-gary-primary-reference.png) and the Edit-window layout reference (protools-reference-bing.jpg): charcoal palette, green LED counter, coloured track headers and clips, inserts/sends columns, mixer strips with name at bottom, MIDI editor docked below.

## Pro Tools 9 Mix wallpaper reference (Gary link, 2026-12-07)
Resources/reference/protools-wallpaper.jpg — classic Pro Tools 9 Mix window wall of strips: IA-E insert slots (EQ4/CL3), SA-E sends (Hdph/Rvrb/Dely/Chrs), I/O selectors, AUTO read, pan knobs with green arcs, red record-enable, S/M buttons, long faders with green/yellow meters, green dB readouts, name plates at bottom (incl. FX returns Revrb/Delay/Chors at right, Mastr far right), floating transport with green timecode + bars|beats. Strip-anatomy reference; the modern dark skin of Gary primary reference still governs colours.

## Pro Tools Mix strip close-up reference (Gary link, 2026-12-07)
Resources/reference/protools-wallpaper-hd.jpg — close-up of modern Mix strips: INSERTS A-E header + plugin name slots, SENDS A-E with mini send faders and green level readouts, I/O block, AUTO read in green, twin pan knobs with green <100 100> values, record/solo/mute row, tall green meters with dB scale, silver fader caps, green numeric readouts, track name at bottom, VCA MASTER strip, System Usage window, meter-type menu (Peak / Digital PPM / K-12 / K-14 / K-20). Best strip-detail reference on file for the graphics pass.

## Two more Mix references (Gary links, 2026-12-07)
Resources/reference/protools-wallpaper-2.jpg — angled close-up of strips: twin pan knobs with green <100 100> values, S/M (mute lit red), silver fader caps, green/yellow meters with dB scale, black vol readout plates in green text, name plates (SumVrbStr/SmVrbBGV/SumLVox...), purple MASTER 1 strip, transport bar with green play button and green LED counter 34|4|623.
Resources/reference/protools-wallpaper-3.png — Pro Tools 11 Mix window: strips colour-grouped (green/purple/grey), INSERTS A-E plus a second bank INSERTS F-J, SENDS A-E, I/O selectors, AUTO touch/read, pan knobs, orange-lit mutes, value readouts in green, names at bottom (Audio 1-22), GROUPS list at left, colourful control row along the bottom with green PLAY / red REC and the counter in green.

## Pro Tools Edit window (classic skin) reference (Gary link, 2026-12-07)
Resources/reference/protools-wallpaper-4.jpg — Edit window, light-grey era skin: green Main counter 11|2|133 with Sub 0:34.764, Start/End/Length in green, Grid/Nudge block, Count Off/Meter/Tempo readout (71.0000), SHUFFLE/SPOT/SLIP/GRID modes, ruler stack (Bars|Beats, Min:Secs, Tempo, Chords, Markers), track headers with COLLAB / INSERTS A-E / I-O columns and green vol/pan plates, coloured clips with fade lines and clip-gain badges (0 dB / -2.5 dB), volume automation line drawn over the lead vocal track. Edit-view detail reference.

## Pro Tools full-session Edit reference (Gary link, 2026-12-07)
Resources/reference/protools-wallpaper-5.jpg — full Edit window ("The Hammer Of Dreamland"): compact headers (name, record/S/M, INSERTS A-E / SENDS A-E mini slots, I/O), green counter 26|1|535, Pre-roll/Post-roll and Count Off/Meter/Tempo blocks in green, every drum piece on its own colour-coded track (Kc/GtKc/Sn/HghH/HghT/MdT/LwT/Ride/Crsh) with MIDI-style lanes, master track (Mstr1) at the bottom. Edit-view density + per-track colour reference.

## Pro Tools HD 8 strip close-up (Gary upload, 2026-12-07)
Resources/reference/protools-hd8-strips.png — angled close-up of the lower strip: I/O selectors (no input / Analog 1-2 / no output), AUTO read in green, group selector, pan knobs (single mono + twin stereo) with green readouts (<38, 38>, <100 100>), red record-enable, S/M buttons, silver fader caps, meters with printed dB scale, green vol plates at the bottom (+1.4 / +0.7 / -7.7 / 0.0), one olive-green strip among blue-grey ones. Pan/vol readout detail reference.

## Pro Tools dark Mix window (Gary upload, 2026-12-07)
Resources/reference/protools-mix-dark.png — modern dark Mix window: each strip INSERTS A-E header tinted its own colour, plugin name slots filled (Phoenix etc.), SENDS A-E, I/O, AUTO, pan knobs, S/M, green/yellow meters, faders, dB readouts, names at bottom (Drums / BASS DI / Gtr / Organ / FX AUD...), Master at far right. Closest reference to the retuned charcoal theme; coloured insert headers noted for the strips.

## Pro Tools logo reference (Gary search, 2026-12-07)
Resources/reference/protools-logo-reference.png — Avid Pro Tools app icon: dark purple-to-black rounded square, metallic silver circular wave mark. REFERENCE ONLY: the Pro Tools name/logo are Avid trademarks and never ship in Fusion. When Gary renames the app (his plan: rename once everything works), Fusion gets its OWN mark in this spirit — dark rounded icon, metallic wave/arc device, no Avid artwork or name.

## Fusion icon v1 (made 2026-12-07)
Resources/fusion-icon-v1.webp — OUR OWN mark, generated at Gary word ("make our own"): a chrome waveform bent into the letter F inside a silver ring, charcoal rounded square, steel-blue and counter-green glows. Original artwork; no Avid assets. Candidate icon for the app; final adoption pairs with the rename Gary planned once everything works.

## App icon adopted (2026-12-07)
Fusion icon v1 (Resources/fusion-icon-v1.webp) APPROVED by Gary 2026-12-07 and wired as the app icon: Resources/fusion-icon.png (1600x1600) + Resources/fusion-icon.ico (16-256, 7 sizes); CMakeLists juce_add_gui_app carries ICON_BIG / ICON_SMALL pointing at the PNG (JUCE generates the platform icon resources from it).

## Roadmap reconciliation (2026-12-07)

Gary's rule for merging new roadmap documents, verbatim: "if it's the same don't change anything if it's better enhance it if it's different add a different step and add it to our project."

Applied to FEATURE-CHECKLIST.md and ADVANCED-ROADMAP.md in **ROADMAP-RECONCILIATION.md** (per-item SAME / BETTER / DIFFERENT mapping, master roadmap to Step 102). **Gate: Step 56 — the fix-first architecture pass (Step 46 correction + graph connection + thread-safety hardening) — comes before every new-feature step (57+).** Enhancements attach to their existing steps and get no new numbers. AAX stays excluded (Avid-proprietary).

**FINAL-FEATURES.md reconciled the same way (Part 3 of ROADMAP-RECONCILIATION.md):** its 15 features mapped by meaning, not by its colliding 81–95 numbering — SAME 5 · BETTER 2 · DIFFERENT 8, new Steps 103–110; its four workspaces map EDIT/MIX to the existing ones, MIDI is the Instruments workspace renamed and extended (Step 51 enhancement), and STUDIO is new as Step 111 — master roadmap now runs to **Step 111**. The document's **Integration and Completion Phase is recorded as the ACTIVE PHASE**, gated on Step 56, order preserved verbatim in Part 3; its packaging item delivers a Windows package plus a Mac-ready project (a Mac build needs a Mac with Xcode). Its own distinction stands in the file verbatim: the roadmap is not a list of completed features, and Fusion is not yet a verified Pro Tools replacement.

**COMMERCIAL-PHASE.md reconciled the same way (Part 4 of ROADMAP-RECONCILIATION.md):** its 55 items (its own 96–150 numbering) mapped by meaning — SAME 27 · BETTER 12 · DIFFERENT 15 · DEFERRED 1, new Steps 112–127; its macOS release engineering is Step 125, assigned but **DEFERRED** under the PC-only decision below. **The roadmap is CLOSED at Step 127 — no automatic extension past it:** establish a release-quality baseline, test with real studio sessions, fix problems, then develop from what producers actually need. The document's closing line stands as the milestone: a DAW that reliably records, edits, mixes, saves, restores, and exports professional projects.

## Platform decision (Gary, 2026-12-07)
"just PC for now" — the Integration and Completion Phase targets the Windows PC package only. The Mac build is deferred until Gary says otherwise; the codebase stays cross-platform (JUCE, VST3/AU defines in place) so the Mac build remains possible later from the same source, but no Mac packaging, AU verification, or Mac-specific work is in the active phase.

**Version architecture (Gary, confirmed in chat 2026-12-07 — "just version for PC"): V1 = Windows PC (the active product), V2 = macOS on the same C++/JUCE core (deferred; activating it switches on Step 125 and AU verification), V3 = collaboration + AI production (the later steps already assigned).** WINDOWS-SPEC.md is reconciled in Part 5 of ROADMAP-RECONCILIATION.md: platform table SAME 8 · BETTER 3; its ten Windows steps SAME 1 · BETTER 6 · DIFFERENT 3 — new Steps 128–130 (Focusrite Scarlett integration, hardware-gated: no Focusrite device/driver on Odyssey yet; Windows MIDI device management; GPU-accelerated rendering), with the device-layer work attaching as AudioEngine / Step 50 / Step 94 / Step 102 enhancements. **The roadmap closure is amended by this Gary-directed extension: CLOSED at Step 130 — no extension past it without Gary's word.**

**WINDOWS-STEPS-2.md reconciled the same way (Part 6 of ROADMAP-RECONCILIATION.md):** its ten Windows systems (its own 161–170 numbering) SAME 2 · BETTER 6 · DIFFERENT 2 and its 15 professional capabilities SAME 2 · BETTER 10 · DIFFERENT 3 — five new Steps 131–135 (multi-interface audio support, large project management, multiple monitor support, touchscreen support, customizable workspace layouts); the rest attach as enhancements (AudioEngine device layer, Steps 49/50/52/91/94/106/109/130, PluginHost, I/O Setup, Timeline/Waveform). Its three-layers frame (audio production engine / professional desktop experience / intelligent studio platform) is recorded in Part 6, mapped to V1 (layers 1–2) and V3 (layer 3). Its closing priority — not more steps, but Steps 46–53 working together, the Windows app compiled, tested on real audio hardware — is recorded verbatim and reinforces the ACTIVE Integration and Completion Phase; hardware testing starts on Odyssey's built-in device (no Focusrite connected yet). **Closure amended again by this Gary-directed extension: CLOSED at Step 135 — no extension past it without Gary's word.**

**ADVANCED-SYSTEMS.md reconciled the same way (Part 7 of ROADMAP-RECONCILIATION.md):** its 35 items (its own 171–205 numbering) mapped by meaning — SAME 13 · BETTER 10 · DIFFERENT 12, new Steps 136–147 (AI sound matching and genre analysis — both model-dependent — intelligent bus routing, dynamic plugin chains, studio recall, audio fingerprinting, compatibility checker, universal sound browser, workflow automation, universal session manager, audio quality benchmarking, intelligent project optimization); the rest attach as enhancements (Steps 49/63/64/65/71/75/91/107/113/115) or were already covered (the fine-grained AI assistants are Steps 73/74/80 and Step 67's AI layer restated). Its nine core departments are recorded in Part 7 as the discipline frame nesting inside Part 6's three layers (layers decide when, departments decide whose desk) — the layers are not replaced. The document itself recommends stopping the expansion and calls its last items final additions, so **the closure is REAFFIRMED at Step 147 — no extension past it without Gary's word** — and its closing milestone (compile FusionDAW, integrate Steps 46–53 first) is recorded as another reinforcement of the ACTIVE Integration and Completion Phase.

**EXPANSION-206-250.md reconciled the same way (Part 8 of ROADMAP-RECONCILIATION.md):** its 45 items (its own 206–250 numbering) mapped by meaning — SAME 15 · BETTER 6 · DIFFERENT 24, new Steps 148–171 (AI audio forensics, noise classification, microphone analysis/placement, room analysis; six synthesis engines plus the multisample designer and procedural generation; the immersive renderer, object routing, binaural monitoring, network audio, Dante, MIDI 2.0, OSC; AI instrument recognition and sound replacement; the hardware compatibility database and enterprise deployment); the rest attach as enhancements (Steps 41/71/90/107/114/144) or were already covered (phase correction, resonance detection, translation prediction, SMPTE, most of the fine-grained AI studio items, licensing, marketplace, collaboration). **Flags recorded in Part 8: Dante (Step 165) is Audinate-proprietary — integration only through Audinate's supported paths (Virtual Soundcard/device drivers), the protocol is not implemented; MIDI 2.0 (Step 166) is standards/JUCE-dependent; Steps 148/149/150/152/168 (and 169's detection side) are model-dependent.** The document's five long-term goals are recorded in Part 8 as the roadmap's **VISION** (they restate V1/V3 and create no steps), and its closing advice — engineering execution first: compile, connect, prove record/play/mix/save/export — is recorded as another reinforcement of the ACTIVE Integration and Completion Phase. Gary sent this document after Part 7's reaffirmation, so **the closure is amended by this Gary-directed extension: CLOSED at Step 171 — no extension past it without Gary's word.**

**RESEARCH-251-300.md reconciled the same way (Part 9 of ROADMAP-RECONCILIATION.md) — the RESEARCH TIER:** its 50 items (its own 251–300 numbering) mapped by meaning — SAME 13 · BETTER 24 · DIFFERENT 12, new Steps 172–183 (neural audio processing engine, neural reverb modeling, physical acoustic simulation, polyphonic audio-to-MIDI, plugin network processing, external DSP hardware, remote recording sessions, automated studio calibration, broadcast workflows, studio asset management, plugin developer SDK, third-party extension framework); the rest attach as research-tier enhancements (Steps 42/67/71/73/75/76/78/80/85/88/91/107/112/119/123/144/146/147/171/175) or were already covered (restoration, phase coherence, fingerprinting, harmonic/chord analysis, tempo detection, arrangement intelligence, sound-design generation, audio networking, licensing, collaboration, marketplace, certification). **Flags recorded in Part 9: the standing model-dependent flag applies once to most neural/AI items (each begins with a model decision; the pure-DSP/engineering items are named as buildable without models); Step 172 (the neural engine) is the unlock the model-dependent tier rides on.** The whole tier sits **after the release baseline** in priority — it does not touch the Step 56 gate or the ACTIVE Integration and Completion Phase. Part 8's reconciliation landed while Part 9 was being written; Part 9 was re-applied on top of it (verdicts for docs 274/277/300 changed against Part 8's Steps 164/151/171). **Closure amended by this Gary-directed extension: CLOSED at Step 183 — no extension past it without Gary's word.**

## Definition of done (Gary, 2026-12-07)
"We are not finished until FusionDAW can reliably record, play, edit, mix, save, and export audio." This is the acceptance bar for Version 1, above every roadmap step: the six verbs, reliably, in the one connected application. The Core Integration milestone + Integration and Completion Phase are judged against it; no feature step counts for more than progress toward it.
