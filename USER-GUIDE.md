# FusionOdysseyPro User Guide

## Welcome to FusionOdysseyPro

Welcome to FusionOdysseyPro. This guide explains how to work in FusionOdysseyPro, from setting up your audio interface and I/O paths to recording audio and MIDI, editing, mixing, saving projects, and exporting a finished mix.

FusionOdysseyPro brings three familiar ways of working into one app:

- The **Pro Tools way** for recording, editing, mixing, routing, and session work.
- The **Logic way** for instruments, MIDI, piano-roll editing, and sound creation.
- The **FL Studio way** for patterns, drum sequencing, samples, and fast beat building.

Fusion is its own app and its own code. It does not use Pro Tools' AAX plug-in format. Fusion hosts **VST3** plug-ins on Windows, and **VST3 + AU** in the macOS build from the same codebase.

### How to read this guide

Fusion is still being integrated, so this guide is careful about one thing: the difference between the window you can open today and the engines already built underneath it.

- **In the live window** means you can use it in the main FusionOdysseyPro window now.
- **Built into the system** means the engine or workspace component exists in the code and has been built for Fusion, but it may not have a button in the live window yet.
- **Status** notes name the gap plainly. If a Status note says a piece is not connected yet, do not expect the live window to do that job today.

That honesty is part of the design. Fusion should feel familiar to a Pro Tools user, but it should never pretend a control exists when it does not.

---

## Getting Started

### Launching FusionOdysseyPro

FusionOdysseyPro is currently run from the project in VS Code on Windows.

1. Open the **FusionDAW** project folder in VS Code.
2. Start the app with **Run / F5** using the **Run FusionOdysseyPro** launch setup.
3. Wait for the status line at the bottom of the window. It should say **“Audio device initialized.”**
4. If it says the audio device failed, open **SETTINGS** and check your audio device setup before recording.

The app window sizes itself to fit your screen instead of running off the edges.

**Status:** Windows is the working build today. macOS comes from the same C++/JUCE codebase, with Core Audio and AU support in the platform plan, but this guide's live-window steps describe the current Windows app.

### First setup checklist

Before your first recording:

1. Connect your audio interface or microphone.
2. Launch FusionOdysseyPro.
3. Open **SETTINGS** and choose the device you want to use.
4. Make sure at least one input channel is active.
5. Open **I/O SETUP** and check your input, output, and bus paths.
6. Play or sing a test note and watch the input meter.
7. If the meter's clip light stays on, lower the input gain on your interface, then use **RESET CLIP** on the meter to clear the warning.

### Setting up your audio device

The **SETTINGS** button opens Fusion's audio device selector.

Use it to choose the audio hardware Fusion talks to: your interface, built-in input, or another available device, and the active input and output channels the device offers.

If the status line says no device is available, or no active inputs are enabled, fix that here first. Recording cannot start until Fusion has an open device with at least one active input channel.

---

## Setup → I/O: The I/O Setup Window

Pro Tools users know this as **Setup → I/O**. Fusion uses the same idea and the same words: **inputs**, **outputs**, and **buses** are named **paths**.

In Fusion's live window, click **I/O SETUP** in the left sidebar.

### What a path is

A path is a named route.

- An **Input** path points to one device input channel, or to a stereo pair.
- An **Output** path points to one device output channel, or to a stereo pair.
- A **Bus** path is internal. It does not point to hardware. Buses carry sound inside the session.

Names matter because they are easier to trust than raw channel numbers. “Main Out” is clearer than “device channels 0–1.”

### The three tabs

The I/O Setup window has three tabs:

- **Input**
- **Output**
- **Bus**

Each tab lists the paths for that list. For each path you can change:

- **NAME** — type a new name in the name box.
- **FORMAT** — choose **Mono** or **Stereo**.
- **CHANNEL** — for inputs and outputs, type the first device channel. Fusion counts device channels from **0**, so channel **0** is the first channel on your interface. A stereo path uses that channel and the next one.
- **ACTIVE** — turn a path on or off without deleting it.
- **X** — delete the path.

Use **ADD PATH** to add a path, and **DEFAULT** to put that tab's list back to Fusion's starting setup.

Names must be unique inside their own list. Fusion will not accept an empty name, a duplicate name in the same list, or a negative device channel.

### Fusion's starting I/O setup

A fresh Fusion setup starts with:

**Inputs**

- **In 1-2** — stereo, first device channel 0
- **In 1** — mono, device channel 0
- **In 2** — mono, device channel 1

**Outputs**

- **Out 1-2** — stereo, first device channel 0
- **Main Out** — stereo, first device channel 0

**Buses**

- **Bus 1-2** — stereo, internal
- **Bus 3-4** — stereo, internal

### Saving I/O changes

You do not need to press a separate save button in the I/O Setup window. Edits are applied to the setup as you make them, and the dialog writes the setup back to Fusion's saved I/O file after a change.

Fusion loads that saved setup again the next time it starts. The saved file lives in your Documents folder under **FusionDAW/IOSetup.xml**.

**Status:** The I/O Setup window is real and working, but the audio engine does **not** route by named path yet. Today, recording still uses the active input channels chosen in **SETTINGS**, and playback still uses the current device output. Treat I/O Setup as the session's routing map — built and saved — with named-path routing into the engine still to come. That is a difference from Pro Tools, where tracks already choose these paths in their I/O sections.

---

## The Interface

Fusion's look follows the Pro Tools language: dark charcoal panels, grey controls, coloured track and clip material, and a green position readout in the newer workspace component.

### The live window today

The current main window is one working window with a header, a left control sidebar, an arrangement area, an input meter, and a status line.

**Top header**

- **FUSION DAW** title.
- **PLAY**, **STOP**, and **RECORD** transport buttons.
- **TEMPO** readout and tempo slider. The live tempo range is 40–300 BPM, starting at 120 BPM.
- **Master** volume slider at the right. It runs from 0.0 to 2.0 and starts at 1.0.

**Left sidebar**

- **ADD AUDIO** — adds an audio track.
- **ADD MIDI** — adds a MIDI track.
- **ADD INSTRUMENT** — adds an instrument track.
- **MIXER** — mixer entry point.
- **PLUGINS** — opens the plug-in browser message.
- **SETTINGS** — opens the audio device selector.
- **RENDER** — starts the arrangement render flow.
- **I/O SETUP** — opens the I/O Setup window.

**Centre area**

- The **input meter** shows the level coming into Fusion from your active inputs.
- The **ARRANGEMENT** area draws one row for each track you add, with the track name, its type (AUDIO, MIDI, or INSTRUMENT), and a colour stripe.
- If a track is muted in the track data, the row can show **MUTED**.

**Bottom status line**

The status line is where Fusion talks to you. Read it after you press a button. It reports things like “Audio device initialized,” “RECORDING:” with the take file name, “Recording saved:” with the full file path, and plain error messages when something is wrong.

**Status:** The live window does **not** have a Pro Tools-style menu bar, and it does not yet switch between separate Edit, Instruments, and Mixer workspaces. There is also no bars|beats counter in the live window — tempo is shown in BPM, and the status line reports transport state in words. Those are real differences from Pro Tools today.

### Edit window and Mix window language

This guide uses Pro Tools words on purpose:

- **Edit window** means the place where tracks, clips, waveforms, and MIDI live on a timeline.
- **Mix window** means the place where channel strips, faders, pan, inserts, sends, buses, and the master live.

Fusion's engines are organised around those same two ideas, even while the live window is still catching up.

### The workspace component

Fusion also has a separate professional workspace component, **FusionMainInterface**. It brings together:

- A transport bar with **PLAY**, **STOP**, and **REC** buttons.
- A black position readout with green monospaced digits.
- The timeline clip arrangement.
- The piano roll.
- The input meter.
- Eight mixer strips that drive MixerEngine channels directly, with volume, pan, mute, and solo.

**Status:** FusionMainInterface is built, but it has **not** replaced MainComponent as the app's main window yet. Its green readout is a Pro Tools-style bars|beats|ticks counter. Adopting this workspace as the main window is a separate step.

### About inserts and sends A–E

Pro Tools names five insert slots and five send slots per track: **Inserts A–E** and **Sends A–E**.

Fusion does not copy that A–E naming. In Fusion's connected mixer engine, a channel has an **insert chain** — an ordered list of effects — and send levels to buses. The mixing engine underneath supports up to eight buses.

**Status:** That is a workflow difference to know up front. Fusion's model is “chain + sends,” not five fixed A–E slots.

---

## Recording Audio

Fusion's recording follows the Pro Tools habit: set the device up first, watch your input level, record, stop, and confirm the take file was saved.

### What the live RECORD button records

In the live window, **RECORD** captures the active input channels from your audio device into **one 24-bit WAV file**.

Fusion creates the file for you. Takes are saved in:

**Documents → FusionDAW → Recordings**

File names look like this:

**Fusion_Take_2026-12-07_14-30-00.wav**

If a file with that name already exists, Fusion adds a number so it does not overwrite the earlier take.

### Record a take

1. Connect your microphone or instrument.
2. Open **SETTINGS** and make sure the right device is selected and at least one input is active.
3. Watch the input meter while you play or sing at your loudest point.
4. Lower your interface gain if the meter clips. Use **RESET CLIP** on the meter after you fix the level.
5. Click **RECORD**.
6. Check the status line. It should say **RECORDING:** followed by the take file name.
7. Perform.
8. Click **STOP** when you are done. Stopping the transport stops the recording first.
9. Read the status line again. It should say **Recording saved:** followed by the full path to the WAV file.

If the device stops or a write error happens while recording, Fusion stops the recording and reports the problem in the status line.

### Difference from Pro Tools track recording

In Pro Tools, you normally record-enable a track, choose that track's input path, and the take lands on the track.

Fusion's live window does not work that way yet. The live **RECORD** button is a device capture: it records the active inputs to one WAV file. It does not ask you to arm one track, it does not take its input from the I/O Setup paths yet, and it does not place the finished take on a track in the arrangement for you.

**Status:** Per-track armed recording into the arrangement is not the live window's record path today. The take file is real; the track placement step is still missing.

### Takes, punch-in, loop recording, and comping

Underneath the live window, Fusion has a take system:

- **AdvancedRecordingManager** keeps a registry of takes for each track.
- It holds **punch-in** and **punch-out** points and a **loop range** for recording.
- **RecordingArrangementIntegration** can take a finished recording file, register it as a take, create a comp segment for it, put a clip on that track's lane in the timeline arrangement, and rebuild the playback clip list.
- **CompingEngine** keeps comp segments in timeline order. A segment points back to a take and a source file, has a position in the timeline and a position inside the source, and can carry short fade-in and fade-out times and a mute state.
- Choosing a different take for a track can re-point that track's timeline clip at the chosen take's file.

Think of it like a Pro Tools playlist/comp workflow at the engine level: record more than one pass, keep the passes, choose the pass you want, and build the comp from segments.

**Status:** Punch recording, loop recording, take selection, and comping exist in the recording/arrangement integration layer, but they are **not wired into the live window's RECORD button**. The live button writes the WAV file described above. The take-to-clip path is bookkeeping and file integration; it does not move audio inside the audio callback.

---

## Recording and Editing MIDI

Fusion's MIDI side follows the Logic and FL Studio habit: write notes in a piano roll, build patterns with a step sequencer, route the MIDI, and let an instrument turn it into sound.

### The piano roll

Fusion's **PianoRollEditor** is a piano-roll component with a keyboard down the left side, a beat grid, a ruler, and a velocity lane drawn at the bottom.

In the piano roll:

1. Click an empty place on the grid to add a note. The note snaps to the current quantize value.
2. Drag a note left or right to move it in time.
3. Drag a note up or down to change its pitch.
4. Drag the right edge of a note to change its length.
5. Right-click a note to delete it.
6. Double-click a note to delete it.
7. Use the mouse wheel over the roll to zoom in and out.

The piano roll's starting quantize value is a quarter of a beat. Its notes carry pitch, start beat, length in beats, and velocity. The roll can turn its notes into a beat-timestamped MIDI sequence — the same kind of sequence Fusion's MIDI playback engine plays.

There is also an **AdvancedPianoRollEngine** underneath. It works in beats, supports note move/resize/velocity editing, quantize, select-all, and building a chord from a root note and a set of intervals, then exporting the result as a MIDI sequence.

**Status:** The piano roll is a real component and is part of the newer workspace component, but the live main window does not open it today. Also, the velocity lane in PianoRollEditor is drawn for display; velocity editing is handled in the note data and the advanced note engine rather than by dragging in that lane.

### MIDI clips and playback

**MIDIPlaybackEngine** plays MIDI clips. A clip is a MIDI sequence placed at a start beat with a length in beats. The engine places note events at exact sample positions inside each audio block, can mute a clip, and tracks its position in beats.

**MidiEngine** is the simpler note store: notes with number, velocity, channel, start beat, and duration in beats, plus tempo and an optional loop range in beats. It can generate the MIDI for a block of audio.

**Status:** These MIDI engines are built and connected in the MIDI integration layer described below. They are not presented as a finished MIDI track workflow in the live main window yet.

### The drum sequencer

Fusion's **DrumSequencer** is the FL Studio side of the family.

- It holds up to **16 drum tracks** and patterns up to **64 steps**.
- Each step can be on or off, has a velocity, and can have a probability of playing.
- Each drum track has a name, a MIDI note, and a mute switch. Drum tracks default to MIDI channel 10, the usual drum channel.
- Pattern length can be changed.
- **Swing** can push the feel of the pattern.
- Steps-per-beat and tempo can be set.
- The sequencer generates sample-positioned MIDI for the playback path.

A typical use is simple: make one track the kick, one the snare, one the hats, switch steps on, and let the pattern drive the sampler's drum kit.

**Status:** The drum sequencer is an engine in the MIDI integration layer. The live main window does not show a step-sequencer grid yet.

### MIDI routing

**MIDIRoutingEngine** sits between your notes and your instruments. A route can:

- Listen on one input channel, or on any channel.
- Send to an output channel from 1 to 16.
- Transpose notes by semitones.
- Scale velocity.

There are also global transpose and global velocity scale controls. Routing keeps note-on and note-off messages matched after the transform, so a transposed note does not hang.

### The connected MIDI path

**MIDIInstrumentIntegration** connects the MIDI side into one path:

**Piano roll / advanced piano roll notes → MIDI playback clips → live MIDI input and drum sequencer output join in → MIDI routing → instrument rack, instrument engine, sampler, and built-in synth.**

It also produces the routed MIDI as an output, so the transformed MIDI can be used outside the instrument path.

**Status:** This connected MIDI path is built as a component. It is **not** owned by the live MainComponent window today, so the live window's **ADD MIDI** button creates a MIDI track in the track list but does not open this full MIDI-to-instrument chain.

---

## Instruments and Sounds

Fusion can make sound three ways: its built-in synth, its sampler, and hosted plug-in instruments.

### The built-in synth: FusionSynth

**FusionSynth** is Fusion's own polyphonic synthesizer. It needs no plug-ins and no sample files, so Fusion can make sound straight away.

Each voice has two oscillators, a low-pass filter, and an ADSR envelope — the envelope that shapes how a note starts, settles, holds, and fades. Saw and square waves use PolyBLEP anti-aliasing to keep them cleaner.

FusionSynth has five presets:

- **Keys** — a triangle-and-sine sound with a piano-like decay.
- **Bass** — sine plus square, with a lower filter setting for weight.
- **Pad** — two detuned saws, slow attack and slow release.
- **Lead** — square plus saw, made to cut through.
- **Pluck** — fast decay with no sustain, for short picked-style notes.

Changing preset does not disturb a note that is already sounding; each note takes its preset settings when it starts.

**Status:** FusionSynth is connected as an optional sound source in MIDIInstrumentIntegration. It is not selectable from the live main window yet.

### The starter drum kit

Fusion does not ship with recorded drum samples. Instead, **BuiltinSounds** makes a starter kit in code and writes it as WAV files.

The kit has seven pieces:

- **Kick.wav** — a pitch-swept sine burst with a beater click.
- **Snare.wav** — a noise burst with a body tone.
- **HatClosed.wav** — short high-passed noise.
- **HatOpen.wav** — longer high-passed noise.
- **Clap.wav** — shaped noise bursts.
- **BassNote.wav** — a melodic bass one-shot, root note A1 (MIDI 33).
- **KeysStab.wav** — a C-major keys stab, root note C (MIDI 60).

The five drum pieces load into the sampler on the General MIDI drum map:

- Kick — MIDI **36**
- Snare — MIDI **38**
- Clap — MIDI **39**
- Closed hat — MIDI **42**
- Open hat — MIDI **46**

The bass and keys stab load at their true root notes, so the bass never shadows the kick when the sampler looks for the nearest sample.

**Status:** Kit generation and sampler loading are built and tested as system functions. The live main window does not have a “build the starter kit” button yet.

### The sampler

**SamplerEngine** loads audio files into memory and plays them from MIDI notes.

- A sample has a root note. Play a different note and Fusion plays the nearest loaded sample back faster or slower to reach that pitch.
- It supports up to 64 voices.
- A sample can be set to loop.
- Each sample has its own volume, and the sampler has a master volume and a pitch-bend setting in semitones.
- Removing a sample is handled safely; voices using it are re-indexed.

**Status:** Two honest limits. First, the sampler is an engine, not a live-window browser yet. Second, the sampler starts every voice at the top of an audio block rather than at the exact sample position of the MIDI event inside that block. The MIDI playback and drum sequencer place events accurately; the sampler's voice start is the coarse part, and Fusion's own integration notes say so.

### Hosting plug-in instruments, including Kontakt 8

Fusion's plug-in system is built on JUCE plug-in hosting.

- **PluginHost** keeps Fusion's known plug-in list and can create a plug-in instance from a plug-in description.
- **InstrumentEngine** loads one instrument plug-in, prepares it for playback, sends it MIDI, and can send all-notes-off.
- **VirtualInstrumentRack** does the same job in the MIDI integration layer.
- The build has VST3 hosting switched on, and AU hosting switched on for the platform that supports it.

On Gary's current PC, **Kontakt 8** is installed as a VST3 plug-in. That is exactly the kind of instrument this hosting layer is for: a VST3 instrument such as Kontakt can be created by the plug-in system and fed MIDI by the instrument engines.

To see which plug-ins Fusion already knows about in the live window:

1. Click **PLUGINS**.
2. Read the plug-in browser message. It lists the names in Fusion's known plug-in list, or tells you if none have been discovered yet.

Fusion saves its known plug-in list to a **PluginList.xml** file in Fusion's application data folder, and loads that list again at startup.

**Status:** The live window's **PLUGINS** button only lists known plug-ins. It does not give you a track-by-track “load Kontakt here” workflow yet, and the current MainComponent does not expose the scan function as a button even though PluginHost can scan the default plug-in locations and save the list. Plug-in hosting is real in the engines; the friendly instrument-loading screen is still to come.

---

## Editing

Fusion's editing model follows the Pro Tools Edit window idea: audio and MIDI live as clips on lanes, clips can be moved and trimmed without destroying the source file, and the timeline ruler shows where you are in bars, beats, and time.

### Timeline clips

A **TimelineClip** is one piece of audio or MIDI on the timeline. A clip knows:

- Its name and type: **Audio** or **MIDI**.
- Its source file, for audio clips.
- Its start time and duration, in seconds.
- Its **source offset** — how far into the source file the clip starts playing.
- Its clip gain.
- Its mute state.
- Its colour.
- Its fade-in and fade-out times, in seconds.

Audio clips carry a **WaveformDisplay**, so the clip can show the shape of its audio.

### Moving and trimming clips

In the timeline clip arrangement:

1. Click a clip to select it.
2. Drag the body of the clip to move it. The start time cannot go before zero.
3. Drag the left edge to trim the start. This moves the start, shortens the clip, and moves the source offset with it, so you hear a later part of the same file.
4. Drag the right edge to trim the end. This changes the duration.
5. Use the clip's gain, mute, colour, and fade values where the arrangement workflow sets them.

This is non-destructive editing: trimming a clip changes the clip, not the WAV file on disk.

### Lanes, ruler, zoom, and playhead

**TimelineClipArrangement** is the Edit-window-style view that holds the clips.

- Clips live on **lanes**. A clip's lane is its track association in this view.
- You can add audio lanes and MIDI lanes, add audio or MIDI clips to a lane, and import an audio file as a clip on a lane.
- Importing an audio file names the clip from the file and loads its waveform. If the file cannot be loaded, the clip removes itself rather than leaving a broken clip behind.
- The **TimelineRuler** shows bars and beats from the tempo and time signature, and also shows time markers. Clicking or dragging on the ruler reports a playhead position.
- Zoom changes the pixels-per-second scale. Scrolling moves the ruler's visible window; it does not move your clips.
- The arrangement can report the selected clip and the total project duration from the latest clip end.

**Status:** The timeline clip system is built as components, and the recording integration can place take clips into it. The live MainComponent window, however, draws simple track rows with empty lanes — it does not host TimelineClipArrangement today, and it has no import-audio or add-region control. Separately, Fusion's older **Arrangement** model holds audio and MIDI regions in beats for rendering; that model is not the same thing as the timeline clip view.

### Waveforms

**WaveformDisplay** draws an audio file as peaks, with zoom and horizontal scroll, a playhead position, and a live mode that can show incoming samples as a rolling trace.

In clips, the waveform follows the clip's colour, and a muted clip is drawn dimmed.

**Status:** The live recording path does not feed a growing waveform into a track while you record. The waveform component exists; the live take-to-track waveform workflow is part of the interface work still ahead.

---

## Mixing

Fusion's mixing follows the Pro Tools Mix window idea: channel strips, volume and pan, mute and solo, inserts for effects, sends to buses, buses feeding the master, and a master section at the end.

### The live window's mixer controls today

In the live main window, the mixer control you can rely on is the **Master** volume slider in the header. Moving it sets the master volume of the simple Mixer used by the live audio path.

The **MIXER** button does not open a full Mix window yet. When you click it, Fusion tells you in the status line that mixer channel data is available and that the full channel routing and mixer UI are still being developed.

**Status:** That message is the truth of the live window today. The fuller mixer below is built in the engines and in the workspace component, but it is not the live window's Mix view yet.

### Channel strips in the mixing engines

Fusion has two mixer layers underneath:

- **Mixer** — the simple mixer used by the live audio path. Channels have volume, pan, mute, solo, and an output bus number, and the mixer has a master volume. Its processing applies the master stage to the audio passing through it.
- **MixerEngine** — the fuller mixing engine. It supports up to **64 tracks** and **8 buses**. Each track has volume, pan, mute, solo, an output bus choice, and send levels to the buses. Buses have their own volume and mute. The master has a volume and a peak readout.

In FusionMainInterface, eight on-screen strips drive MixerEngine channels directly. Each strip has a name, a pan control, **M** and **S** buttons, and a volume fader.

### The connected professional mixer

**ProfessionalMixer** is the Step 47 connection of the mixing system. It does not invent new effects. It wires the existing engines into one path for up to 32 channels:

1. The channel's **insert chain** processes the channel audio.
2. **MixerEngine** applies the channel's volume, constant-power pan, mute, and solo, and sums the channel toward the master or its output bus.
3. **Post-fader sends** copy the processed channel sound, scaled by the send level, into routing buses.
4. At the end of the block, the master output is written out and the bus returns are added on top, each with its own bus gain and mute.

That is the Pro Tools shape — inserts, fader, sends, buses, master — expressed in Fusion's own engines.

**Status:** ProfessionalMixer is a connected engine, not a window. Also, because the insert chain uses the EffectsEngine chain lock, add, remove, or bypass insert effects while playback is stopped, not while audio is running.

### Inserts: the effects chain

**EffectsEngine** manages an ordered chain of effects for a channel. An effect in the chain can be added, removed, enabled, or bypassed.

The built-in effect types in the chain are:

- **Equalizer**
- **Compressor**
- **Reverb**
- **Delay**
- **HighPassFilter**
- **LowPassFilter**
- **ThirdPartyPlugin** — a slot type for hosted plug-in effects

For a third-party effect, the chain points you to the plug-in hosting system rather than pretending the chain itself loads the plug-in.

### The effects rack

**EffectsRack** puts the channel or master effects in a fixed, professional order:

**Gate → Saturation → Insert Chain → Modulation → Limiter**

Each stage has its own on/off switch on the rack. The Insert Chain stage is the EffectsEngine chain above — the rack frames it; it does not duplicate it. The limiter sits last, protecting the output.

### The effects, one by one

#### Equalizer

**EqualizerEngine** is a five-band parametric EQ. The bands start at **80 Hz, 250 Hz, 1 kHz, 4 kHz, and 12 kHz**. Each band has its own frequency, gain, Q (width), and on/off switch. There is also an optional low cut, starting at 40 Hz, and an optional high cut, starting at 16 kHz. Both cuts start switched off.

Use it the way you would in Pro Tools: cut the mud, tame the harshness, then add presence only if the sound still needs it.

#### Compressor

**CompressorEngine** controls threshold, ratio, attack, release, makeup gain, and wet/dry mix. It can run fully wet or be blended back for parallel compression. It reports a gain-reduction figure.

**Status:** The compressor's gain-reduction readout is a block-level estimate from input and output peaks, not a true detector envelope. Fusion's compressor also stores a knee value, but the JUCE compressor underneath has no soft-knee control for it to set — so do not treat the knee as an active sound control yet.

#### Reverb

**ReverbEngine** runs its reverb wet-only and blends it with the dry signal itself, which makes the mix control behave predictably. Controls include room size, damping, stereo width, pre-delay, wet/dry mix, and output level. Pre-delay can be set from 0 to 250 milliseconds; the starting value is 20 ms.

Setting a decay time in seconds is an approximation: Fusion maps that time onto the reverb's room size, because the underlying reverb's room size is not a calibrated decay time.

**Status:** Early reflections are not a separate control in this engine.

#### Delay

**DelayEngine** is a stereo delay with separate left and right delay times, feedback, a low-pass filter in the feedback loop, ping-pong mode, wet/dry mix, and output level.

It can also sync to tempo. The note divisions are whole, half, quarter, eighth, sixteenth, dotted eighth, and quarter triplet.

**Status:** Two limits are written into the engine's own notes. With a one-channel (mono) buffer, the delay's right-side tap is read incorrectly, so use it on stereo material. And its prepare step refuses sample rates above 96 kHz, even though Fusion's wider design target goes higher.

#### Filter

**FilterEngine** is a single resonant filter with four types: **HighPass**, **LowPass**, **BandPass**, and **Notch**. It has cutoff frequency, resonance (Q), and an on/off switch. It is a 12 dB-per-octave design; cascading several filters for steeper slopes is not built in.

#### Modulation

**ModulationEngine** gives you **Chorus**, **Flanger**, and **Phaser**, one mode at a time. Controls are rate, depth, feedback, and mix. Chorus and phaser use JUCE DSP units; the flanger is hand-built from a short LFO-swept delay line because the DSP library has no flanger unit.

**Status:** Switching modulation mode while audio runs is not crossfaded, so a short click is possible.

#### Gate and expander

**GateEngine** is a noise gate and downward expander with linked stereo detection, so both channels follow the louder channel and the stereo image stays still. Controls are threshold, ratio, attack, hold, release, and range (the floor — how far down the gate can turn a sound). It reports its current gain reduction in dB.

Use a gentle ratio to push down noise between phrases. Use a high ratio when you want a harder gate.

#### Saturation

**SaturationEngine** adds harmonic colour with three curves:

- **Tape** — smooth, symmetric soft clipping.
- **Tube** — asymmetric soft clipping, which adds even harmonics.
- **Drive** — a brighter, harder soft clip.

Controls are drive, tone, mix, and output level.

**Status:** Saturation has no oversampling yet. Drive it very hard on bright material and it can alias. That limit is stated in the engine rather than hidden.

#### Limiter

**LimiterEngine** is a lookahead brick-wall limiter. It delays the signal slightly — 2 ms by default — watches the incoming peaks, and pulls the gain down before a peak arrives so the output does not pass the ceiling. The default ceiling is **−0.3 dB**. A final safety clamp backs the guarantee up.

**Status:** The limiter detects instantaneous peaks, not inter-sample true peaks. It is a real brick-wall limiter for sample peaks, not a true-peak mastering limiter yet.

#### Metering

**MeteringEngine** is analysis only — it never changes your audio. Feed it the processed sound and it tracks per-channel peak and RMS levels, plus loudness: momentary loudness over a 400 ms window and an integrated loudness figure, both K-weighted in the shape of the ITU-R BS.1770 formula.

The live window also has its own simpler **InputMeter** for input peaks and clip warnings.

**Status:** Integrated loudness here is **ungated**. Broadcast BS.1770 delivery measurement applies gating on top, so treat Fusion's integrated figure as a solid foundation, not a delivery-pass certificate.

### Sends, buses, and routing

**AudioRoutingEngine** is the routing layer. It supports up to 128 tracks and 32 buses in its own tables. A track route has an output bus, a mute state, and a gain. A bus has a gain and a mute.

The working shape is:

1. A track is routed into its bus, or left for the caller to add directly to the master.
2. Buses are summed at the end of the block.
3. Direct-to-master tracks must be added after the bus sum, because the routing finish step clears its master buffer before summing the buses.

In the connected ProfessionalMixer, sends are post-fader: the channel's fader and insert chain shape the sound first, then the send level decides how much of it goes to the bus.

**Status:** Routing is an engine layer. The live window does not show a Pro Tools-style I/O section on each track for choosing these routes, and — as noted in the I/O Setup section — the named paths from I/O Setup are not consumed by the engine yet.

### Automation

**AutomationEngine** holds automation lanes. A lane belongs to a target and one of these parameters:

- Volume
- Pan
- Mute
- Cutoff
- Resonance
- ReverbWet
- DelayWet
- PluginParameter

A lane is a set of points in time. Fusion reads the value at any moment by joining the points with straight lines, and it holds the first or last value outside the points. Points can be added, moved, and removed, and a lane can be switched on or off.

**Status:** Automation exists as an engine. The live window has no automation lanes drawn under tracks, no automation record pass, and the arrangement renderer notes that automation is not connected to its render. Do not expect a mix you automated in data to be heard in the live window or the current render yet.

---

## Saving Projects

Fusion's project system is **ProjectManager**. A project is saved as an XML document with the file extension **.fusionproj**.

### What a Fusion project saves

A saved project captures:

- The project name.
- Tempo and time signature, from the Arrangement.
- The track list: each track's id, name, type, volume, pan, mute, solo, armed state, and colour.
- The clip list: each clip's id, name, type, source file, start, duration, source offset, gain, mute, colour, and fade-in and fade-out.
- Mixer settings from MixerEngine: per-track volume, pan, mute, solo, output bus, all eight send levels, and the master volume.
- The known plug-in list: name, manufacturer, format, and identifier for each scanned plug-in.

Save a project, clear the session, and load the project back, and those saved values come back with it.

### Autosave and recovery

ProjectManager can also write the same project document to a recovery file. The default recovery file is **FusionDAWRecovery.fusionproj** in your temporary folder, and the recovery location can be changed.

The recovery flow the engine provides is:

1. An autosave writes the project document to the recovery file.
2. If the session is interrupted, the recovery file remains.
3. Loading the recovery brings the saved session data back.
4. When the recovery is no longer needed, it can be deleted.

**Status:** ProjectManager provides the autosave and recovery functions, but the live window does not run an autosave timer or expose a recovery prompt today. Treat recovery as an engine capability waiting for its live-window wiring, not as a promise that the current window is silently autosaving while you work.

### Difference from Pro Tools sessions

A Pro Tools session reopens with its plug-ins in place. Fusion is not there yet.

**Status:** ProjectManager is an engine, and the live MainComponent window has **no File menu and no Save or Open buttons** for it today. Separately, plug-in descriptions are saved in the project and read back on load, but the plug-ins themselves are **not re-instantiated** when a project loads. A reopened project remembers which plug-ins were known; it does not rebuild the hosted plug-in instances.

---

## Exporting and Mastering

Fusion has two export layers. Keep them separate in your mind, because the live window only uses one of them today.

### The live RENDER button

In the live window, **RENDER** works like this:

1. Click **RENDER**.
2. If the Arrangement has no regions, the status line says there are no arrangement regions to render, and nothing is written.
3. If there are regions, choose where to save the file. Fusion forces a **.wav** ending.
4. Fusion renders the arrangement and reports “Render completed” with the file name, or “Render failed” with the reason.

The live render uses **RenderEngine**. It positions audio regions on the timeline using the arrangement tempo, applies source offsets, mixes the regions down to a stereo file, and writes WAV or FLAC through ExportEngine depending on the destination the engine is given. The live button's save dialog is set up for WAV.

**Status:** RenderEngine is an audio-region renderer. Its own header says what is not connected to it: MIDI instrument rendering, plug-in effects, automation, and master mixer processing. The live window also has no control for adding arrangement regions or importing audio into the Arrangement model, so the RENDER button can only render regions that already exist in that model.

### The mastering export engine

**MasteringExportEngine** is the fuller offline export path, built for Step 52. It can:

- **Export a mix:** render the arrangement, read the render back, run the master section, and write the final file as WAV or FLAC by the destination file ending.
- **Export stems:** render each track's regions separately and report the files it created. Stems are left unmastered, as stems should be. Tracks with no audio regions to render are skipped and named in the result message.
- **Export a MIDI file:** convert a beat-timestamped MIDI sequence into a standard MIDI file at **480 ticks per quarter note**, writing a tempo event from the supplied BPM.

### The master section

The mastering engine's master section is a gain stage followed by the **LimiterEngine**.

- **Master gain** starts at 0 dB.
- **Ceiling** starts at **−0.3 dB**.
- The limiter is the lookahead brick-wall limiter described in the Mixing chapter, so the mastered mix is held at the ceiling rather than simply clipped.

For a plain-language workflow: get the mix balanced first, then use master gain to feed the limiter, and let the ceiling protect the file from overs.

**Status:** MasteringExportEngine is an engine, not a live-window export screen. The live **RENDER** button does not call it, so stems, MIDI-file export, FLAC-by-extension export, and the limiter master section are not available from that button today.

### MP3

Be careful with MP3 promises, because Fusion has two different answers in two different engines:

- **ExportEngine::exportMP3** refuses. It returns an error saying MP3 export needs a separately configured MP3 encoder.
- **MasteringExportEngine::exportMP3** can convert its mastered WAV through **ffmpeg**, but only when an ffmpeg program is actually available on the system. If ffmpeg is not there, it returns false with a clear error.

**Status:** Do not treat MP3 as a standard Fusion export today. WAV and FLAC are the honest built-in audio exports. MP3 depends on an external encoder being installed and reachable.

---

## Quick Reference

### Live window controls

| Control | What it does |
|---|---|
| PLAY | Starts the live playback path |
| STOP | Stops playback; stops an active recording first |
| RECORD | Records the active device inputs to one 24-bit WAV take |
| ADD AUDIO | Adds an audio track to the track list |
| ADD MIDI | Adds a MIDI track to the track list |
| ADD INSTRUMENT | Adds an instrument track to the track list |
| MIXER | Reports the mixer UI status in the status line |
| PLUGINS | Lists the plug-ins Fusion already knows about |
| SETTINGS | Opens the audio device selector |
| RENDER | Renders existing Arrangement audio regions to WAV |
| I/O SETUP | Opens the Input / Output / Bus path setup |
| TEMPO slider | Sets the MIDI engine and Arrangement tempo, 40–300 BPM |
| Master slider | Sets the live Mixer master volume, 0.0–2.0 |

### Important file locations

| File | Location |
|---|---|
| Recorded takes | Documents → FusionDAW → Recordings |
| Saved I/O setup | Documents → FusionDAW → IOSetup.xml |
| Known plug-in list | Fusion's application data folder → PluginList.xml |
| Project recovery file | Temporary folder → FusionDAWRecovery.fusionproj (default) |

### The short version of Fusion today

FusionOdysseyPro already has the bones of a serious DAW: a real recording engine that writes WAV takes, a working I/O Setup model, MIDI note and pattern engines, a drum sequencer, a sampler, its own synth and starter kit, plug-in hosting, a connected professional mixer engine, a full set of effects, project save/load data with recovery, and a mastering export engine with a real limiter.

The work still ahead is mostly connection and presentation: adopting the professional workspace as the main window, wiring named I/O paths into the engine, placing takes on tracks from the live window, opening the piano roll and timeline from the main window, giving the mixer a full Mix view, exposing project save/open, and re-creating hosted plug-ins when a project loads.

Until those connections land, read the status line, trust the Status notes in this guide, and use Fusion for what is genuinely wired: device setup, I/O setup, track creation, input monitoring, WAV take recording, tempo and master control, plug-in list viewing, and arrangement rendering where regions already exist in the model.
