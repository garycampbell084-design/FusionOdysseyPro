# FusionDAW — S6L / Pro Tools User Guide Capability Audit

**Audit type:** read-only source audit. No Source files were edited, no build was run, and no commit was made for this report.

**Benchmark:** Avid VENUE S6L concepts plus the core workflows named in the Pro Tools User Guide: session setup and I/O, recording audio, recording MIDI, editing, mixing, and exporting/bounce.

**Scope note:** The I/O Setup job was in progress in the same tree during this audit. `IOConfiguration` and `IOSetupDialog` were visible and CMake-registered when read, but this audit does not certify that job's final build, tests, or MainComponent entry point. I/O is therefore rated as **PARTIAL / in progress**, not missing.

## Rating method

- **HAVE** — the capability is available end to end at the benchmark scope in the current application path.
- **PARTIAL** — a real engine, model, or narrower workflow exists, but an important part is not connected to the live app, not persisted, not exposed in the UI, or materially narrower than the benchmark.
- **MISSING** — no meaningful implementation of the named capability was found.

This is deliberately strict. A tested module is not counted as a finished app capability when the running root component does not use it.

## Central finding

`Main.cpp` still creates `MainComponent`. `FusionMainInterface` explicitly says it is delivered alongside `MainComponent` and does **not** replace it. The live `MainComponent` owns the older `Mixer`, `Arrangement`, `MidiEngine`, `AudioPlaybackEngine`, `RecordingEngine`, `PluginHost`, and `RenderEngine`. It does not own `ProfessionalMixer`, `MixerEngine`, `ProjectManager`, `MasteringExportEngine`, `MIDIInstrumentIntegration`, `RecordingArrangementIntegration`, `AutomationEngine`, `FusionSynth`, or `TimelineClipArrangement`.

Consequently, Fusion's engine coverage is much broader than the current first-screen workflow. Most gaps below are connection, persistence, and interface-adoption gaps rather than missing DSP.

At the audit snapshot, `Source/` contained 54 `.cpp` files and 54 `.h` files, including the in-progress I/O files.

---

# A. Avid VENUE S6L concepts

## A summary

| Status | Count |
|---|---:|
| HAVE | 0 |
| PARTIAL | 4 |
| MISSING | 3 |

| S6L concept | Status | Evidence in Fusion today | Gap | Smallest closing step |
|---|---|---|---|---|
| Snapshots — full mixer/session state recall | **PARTIAL** | `ProjectManager` serializes project name, tempo/time signature, `TrackManager` tracks, `TimelineClipManager` clips, and `MixerEngine` track volume/pan/mute/solo/output bus/send levels/master. It also provides autosave/recovery. | This is project save/load, not a named snapshot list with in-session capture, ordering, preview, and one-press recall. It does not cover `ProfessionalMixer` insert chains/effect parameters, automation, I/O assignments, synth/sampler state, or hosted-plugin instances/state. `ProjectManager` is also not owned by the live `MainComponent`. Plugins are saved as descriptions and explicitly are **not** re-instantiated on load. | Add a `SnapshotManager` that stores named `ValueTree` snapshots inside the project, expands state capture to the live mixer/effects/I/O/automation state, and applies a snapshot without a file round-trip. |
| Events — custom one-press actions/macros | **MISSING** | No `ApplicationCommandManager`, command registry, macro model, key-press handling, function-key binding, or custom-action system was found in `Source/`. Individual buttons use local `onClick` lambdas. | There is no reusable command layer for an event to trigger, and no event definitions, triggers, ordering, enable state, or persistence. | First expose DAW operations through a small command registry; then add an `EventMacroEngine` that stores named sequences of command IDs/arguments and executes them from one action. |
| Layouts — custom strip layouts saved with the project | **MISSING** | `FusionMainInterface` has a fixed array of eight `MixerStrip` components with fixed names and proportional placement. `TrackManager` stores track identity/order-related data and colours, and `ProjectManager` saves tracks. | There is no layout object: no user-defined strip order independent of track order, visibility, grouping, layout names, multiple layouts, recall, or layout data in `ProjectManager`. A fixed UI layout is not an S6L-style saved layout. | Add a `MixerLayoutManager` model for named layouts containing ordered/visible/grouped channel IDs, persist it in `ProjectManager`, and make the adopted strip host apply it. |
| Patchbay routing — any source to any channel | **PARTIAL** | `AudioRoutingEngine` supports 128 track routes to 32 buses or master, bus gain/mute, `routeTrack`, and `addToBus`. `MixerEngine` supports per-track output bus and eight sends. `ProfessionalMixer` combines insert chains, track gain/pan/mute/solo, post-fader sends, bus returns, and master. | Routing is track-buffer-to-bus/master, not a general patch graph. There is no endpoint model for device inputs, track outputs, bus outputs, external outputs, sidechains, or arbitrary destination selection; no patchbay UI; no automatic delay compensation; and named I/O paths are not consumed by the audio callback. The live `MainComponent` callback uses the older `Mixer`, whose `processBlock` is essentially a master-gain stage, not `ProfessionalMixer`. | Add a `PatchbayGraph` with typed source/destination endpoints and validated connections, initially covering device inputs, track channels, buses, sends, and master/hardware outputs; resolve it into `ProfessionalMixer`/`AudioRoutingEngine` calls. |
| Virtual Soundcheck — recorded tracks replace live inputs for mix preparation | **PARTIAL** | `AudioPlaybackEngine` and `ArrangementPlaybackBridge` can play recorded audio clips. `RecordingArrangementIntegration` can turn finished takes into timeline clips and rebuild playback. `AudioEngine` recording is not gated by playback, so capture and playback are separate paths. | There is no per-track Live/Playback source mode, no soundcheck session mode, and no mapping that substitutes each track's recorded take for its assigned live input while preserving the channel strip and mix. The live `MainComponent` does not own `RecordingArrangementIntegration`. | Add a per-track `SourceMode` and a `VirtualSoundcheckController` that routes the selected take/clip for each armed track into its mixer channel and suppresses that track's live input while soundcheck is enabled. |
| High-channel-count recording | **PARTIAL** | `RecordingEngine` writes a threaded WAV with a caller-supplied channel count and strong write-error reporting. `MainComponent::startRecording` passes the number of active device input channels. `AudioEngine` meters up to 64 channels. `MixerEngine` supports 64 tracks; `ProfessionalMixer` supports 32 channels; `AudioRoutingEngine` addresses 128 tracks. | This is not S6L-scale 256-channel recording. `AudioEngine::initialize` requests two input and two output channels from `AudioDeviceManager`. The app records all active inputs into one destination WAV rather than discrete files/regions for individually armed tracks with per-track input paths. There is no tested high-channel profile in the current app path. | Add a multitrack record path that requests the configured device channel count, maps active named input paths to armed tracks, and writes one synchronized WAV per armed track while retaining a multichannel safety capture if required. |
| I/O sharing / networked audio | **MISSING** | No AVB, Dante, MADI-network, Milan, SoundGrid, shared-stagebox, multi-system gain-compensation, or network-audio discovery code was found. JUCE can use devices exposed by the operating system or third-party drivers. | Fusion has no native network-audio transport, shared I/O model, remote preamp control, or automatic gain compensation. This is partly an ecosystem/hardware capability, not just a UI feature. A software DAW also cannot become an S6L control surface. | Do the honest compatibility step first: verify and document Dante Virtual Soundcard, AVB endpoints, and other network interfaces when they appear as ordinary JUCE/OS audio devices. Native network-audio support would require a separate SDK/licensing architecture project and is **not** a module-sized step. |

## Hardware-bound honesty for Section A

- Fusion is software; it cannot supply the S6L's physical control surface, stageboxes, preamps, redundant engines, or network hardware.
- Usable channel count is bounded by the user's audio interface, driver, CPU, disk throughput, sample rate, and buffer size. Code limits also matter today: 64 input/output meter channels in `AudioEngine`, 64 tracks in `MixerEngine`, and 32 channels in `ProfessionalMixer`.
- “256 channels” should not be claimed for Fusion until a specific interface/driver path is implemented and measured at a stated sample rate and buffer size.

---

# B. Pro Tools User Guide core workflows

## B summary

| Status | Count |
|---|---:|
| HAVE | 0 |
| PARTIAL | 5 |
| MISSING | 1 |

The zero-HAVE result is a statement about **end-to-end benchmark scope in the live root app**, not a claim that the underlying engines are absent.

| Pro Tools workflow | Status | Evidence in Fusion today | Gap | Smallest closing step |
|---|---|---|---|---|
| Session setup & I/O | **PARTIAL — in progress** | `AudioEngine` owns a JUCE `AudioDeviceManager`. `MainComponent::showAudioSettings` opens JUCE's `AudioDeviceSelectorComponent` with broad channel limits. `Arrangement` stores tempo and time signature. `ProjectManager` can save/load project name, tempo/time signature, tracks, clips, and `MixerEngine` settings, with autosave/recovery. The in-progress `IOConfiguration` provides named input/output/bus paths, mono/stereo format, device-channel mapping, active flags, validation, and XML persistence; `IOSetupDialog` provides Input/Output/Bus tabs and immediate edits. | `IOConfiguration` itself states that nothing in the audio callback reads it yet. Named paths therefore do not determine track inputs, track outputs, monitoring, or recording. `ProjectManager` does not yet persist the I/O configuration as part of the session state it manages, and the parallel I/O job's final app entry point/build status is outside this audit. The live `MainComponent` also does not own `ProjectManager`, so normal project save/load/recovery is not the current root workflow. | After the I/O job lands, add an `IOPathResolver` and consume it in `AudioEngine`, track record-arm/input selection, playback output selection, and `ProjectManager`. Persist per-track path names, not raw list indexes. |
| Recording audio | **PARTIAL** | `RecordingEngine` is a real capture engine: exclusive WAV creation, threaded writer, callback gate, actual copied-sample submission, channel-count validation, and write-error flags. `MainComponent` creates timestamped takes in Documents/FusionDAW/Recordings and passes all active input channels. `AdvancedRecordingManager` provides punch/loop settings and take registration; `CompingEngine` provides comp segments; `RecordingArrangementIntegration` connects finished takes to arrangement lanes/clips and playback rebuilds. | The live record action writes one WAV containing the active input channels. It does not record separately to armed tracks, does not use per-track named input paths, and does not call `RecordingArrangementIntegration` from `MainComponent`, so a completed take is not automatically registered as that track's arrangement clip through the Step 49 path. Punch/loop state exists in the advanced manager, but the live `MainComponent` record path does not own that manager. | Add a `MultitrackRecorder` adapter between `AudioEngine`, `IOConfiguration`, `RecordingEngine`, and `RecordingArrangementIntegration`: one synchronized WAV per armed track, followed by automatic take registration and clip creation. |
| Recording MIDI | **MISSING** | MIDI sequencing and playback are real: `MidiEngine` stores beat-based notes and generates MIDI blocks; `PianoRollEditor` creates/edits notes and produces a beat-timestamped sequence; `AdvancedPianoRollEngine` also creates sequences; `MIDIPlaybackEngine` schedules them; `MIDIInstrumentIntegration` can merge caller-supplied live MIDI with playback and route it to the rack, sampler, synth, and drum sequencer. | No MIDI input device/callback path was found that captures a performance, timestamps it against the transport, and stores it as a new MIDI clip/sequence. `MainComponent` does not own `MIDIInstrumentIntegration` or a MIDI recorder. Manual piano-roll entry is not MIDI recording. | Add a `MidiRecorder` that accepts device/callback MIDI, timestamps events using the transport/sample position, handles loop wrap and note-off completion, and writes the result into a `MidiMessageSequence` attached to the selected track/clip. |
| Editing — cut/copy/paste/trim/fades/clip gain | **PARTIAL** | `TimelineClip` supports selection, move, edge resize, source offset, fades, clip gain, mute, colour, and waveform display. `TimelineClipManager` supports import, move, resize, gain, mute, colour, selection, removal, and project duration. The older `Arrangement` supports region move/resize/mute and audio source offset. `CompingEngine` supports segment move/source/crossfade/mute. Piano-roll notes can be created, moved, resized, and deleted. | No clipboard model or cut/copy/paste/duplicate command was found. No split-at-playhead operation, nudge command, undo/redo manager, or Pro Tools-style edit-mode system was found. The live `MainComponent` paints empty arrangement lanes and does not expose `TimelineClipArrangement`, so the stronger clip editor is not the current root editing workflow. | Add a `ClipEditCommands` layer over `TimelineClipManager`: split at playhead, duplicate, copy/cut/paste through a clipboard of serialized clip data, nudge, and an undo/redo stack. Expose it through the adopted timeline UI and command registry. |
| Mixing — inserts/sends/buses/automation | **PARTIAL** | `ProfessionalMixer` is a genuine connected module: per-channel `EffectsEngine` insert chains, `MixerEngine` gain/constant-power pan/mute/solo/output bus, post-fader sends through `AudioRoutingEngine`, bus returns, and master. `EffectsRack` provides Gate → Saturation → Insert Chain → Modulation → Limiter. `PluginHost` scans and creates VST3/AU instances; `InstrumentEngine` and `VirtualInstrumentRack` host instruments. `AutomationEngine` stores lanes/points and interpolates values over time. `ProjectManager` saves `MixerEngine` settings. | The live callback uses the older `Mixer`, not `ProfessionalMixer`. `MainComponent::showMixer` only sets a status message saying full routing/UI are still being developed. `FusionMainInterface` has eight basic strips for volume/pan/mute/solo but is not the root and does not expose inserts, sends, routing, or plugin editors. No code was found that consumes `AutomationEngine::getValueAtTime` in the mixer, playback path, or renderer, and `ProjectManager` does not save automation lanes. Plugin descriptions are not re-instantiated on project load. | First make `ProfessionalMixer` the live mixer path. Then add an `AutomationPlayer` that evaluates lanes against transport position and applies volume/pan/mute/effect parameters during playback and offline bounce; persist lanes with the project. |
| Exporting / bounce | **PARTIAL** | `ExportEngine` writes WAV and FLAC and honestly refuses MP3 without an encoder. `MasteringExportEngine` can render an `Arrangement`, apply master gain and the lookahead `LimiterEngine`, export WAV/FLAC mix, export stems, export a standard MIDI file at 480 TPQ, and export MP3 only when ffmpeg is found. `MainComponent::renderProject` offers a WAV render through `RenderEngine`. | `RenderEngine` renders audio regions by summing files; its header states MIDI instrument rendering, plugin effects, automation, and master mixer processing are not connected in that engine. `MasteringExportEngine` adds the master section after that render, but the bounce therefore does not yet represent the full `ProfessionalMixer`, hosted effects/instruments, automation, or the Step 48 MIDI path. The live `MainComponent` does not use `MasteringExportEngine`, so its broader format/stem/MIDI options are not the current root export workflow. MP3 remains external-encoder dependent. | Route the app's export action to `MasteringExportEngine`, then replace the audio-region-only render source with an offline render graph that runs arrangement playback, MIDI/instruments, `ProfessionalMixer`, effects, and automation before the master section. |

## Additional benchmark gaps that cut across Section B

1. **Plugin session restore:** `ProjectManager` saves plugin descriptions from the known-plugin list and returns their names after load, but does not create instances or restore plugin state. This affects session setup, snapshots, mixing, and bounce accuracy.
2. **MIDI data in projects:** `ProjectManager` saves clip metadata for `TimelineClipManager`, but the audited save format does not provide a general store for piano-roll note data or `MidiEngine` notes equivalent to the audio clip source-file path.
3. **Interface adoption:** `FusionMainInterface` contains the arrangement, piano roll, transport, input meter, and basic mixer strips, but `Main.cpp` does not use it. Several otherwise-built capabilities remain invisible or unusable in the normal app until this is resolved.
4. **State coverage is fragmented:** the live app uses `Arrangement`/`Mixer`; newer modules use `TimelineClipManager`/`MixerEngine`/`ProfessionalMixer`. Snapshot, layout, project, and bounce work should not be designed until the canonical state owners are chosen.

---

# Recommended build order after the in-progress I/O Setup

The following are module-sized steps, except item 2, which is a necessary adoption gate and is flagged as such.

1. **IOPathResolver + engine consumption**
   - Resolve named input/output/bus paths to device channels.
   - Store per-track input/output path names.
   - Make `AudioEngine` recording/playback and `ProjectManager` use those assignments.
   - This closes the remaining I/O gap and is a prerequisite for patchbay routing, multitrack recording, and Virtual Soundcheck.

2. **FusionMainInterface adoption gate — depends on accepting the interface migration**
   - Make `FusionMainInterface` the root workspace or merge its arrangement/piano-roll/strip components into the live root.
   - Preserve `MainComponent`'s proven device, recording, plugin, and watchdog behaviour during the migration.
   - Add an application command registry and keyboard focus model.
   - **Dependency flag:** usable layouts, events/macros, mixer-strip editing, clip commands, and most workflow UI depend on this gate. Engine-only pieces can be built before it, but they will not become finished user capabilities until it lands.

3. **MultitrackRecorder**
   - Record one synchronized WAV per armed track from resolved input paths.
   - Register every finished file through `RecordingArrangementIntegration`.
   - Include punch/loop behaviour from `AdvancedRecordingManager`.
   - This closes the main Pro Tools audio-recording gap and supplies the takes needed for Virtual Soundcheck.

4. **MidiRecorder**
   - Capture external MIDI against the transport clock.
   - Produce beat-timestamped clips with matched note-offs, loop handling, quantize-on/off, and track/channel selection.
   - Connect the result to `MIDIInstrumentIntegration` and persist note data in the project.

5. **SnapshotManager**
   - Capture named, ordered snapshots inside the project.
   - Include canonical track/clip state, `ProfessionalMixer` channels/inserts/effect parameters, routing, I/O assignments, automation, and master settings.
   - Apply snapshots without closing or reloading the session.
   - Plugin capture should use the plugin-state work in item 6; without it, snapshots must label hosted-plugin state as incomplete.

6. **PluginSessionRestorer**
   - Save which plugin instance belongs to which track/insert/instrument slot, not just the global known-plugin list.
   - Serialize plugin state where the hosted format provides it.
   - Re-instantiate and restore plugins during project and snapshot load, with a clear missing-plugin report.

7. **PatchbayGraph**
   - Model typed endpoints: device inputs, track inputs, track outputs, buses, sends, sidechains, master, and device outputs.
   - Validate cycles, channel-format mismatches, inactive paths, and duplicate destinations where the destination is exclusive.
   - Compile the graph into `ProfessionalMixer`, `AudioRoutingEngine`, and `AudioEngine` routing calls.
   - **UI dependency:** the matrix editor depends on item 2.

8. **AutomationPlayer + automation persistence**
   - Evaluate `AutomationEngine` lanes during live playback and offline rendering.
   - Apply at least volume, pan, mute, and the already-modelled effect parameters.
   - Save lanes and points in `ProjectManager`.
   - **UI dependency:** lane drawing and point editing depend on item 2; playback/render consumption does not.

9. **ClipEditCommands + UndoManager**
   - Implement split at playhead, duplicate, copy/cut/paste, delete, nudge, trim, fade, and clip-gain operations as testable commands.
   - Give every operation an undo/redo inverse.
   - **UI dependency:** menus, keyboard shortcuts, and timeline selection integration depend on items 2 and the command registry.

10. **MixerLayoutManager**
    - Store named layouts with channel order, visibility, grouping, and colour overrides.
    - Persist layouts in the project and apply them to the adopted strip host.
    - **Dependency:** requires item 2. This is the S6L Layouts feature, not merely responsive component sizing.

11. **EventMacroEngine**
    - Store named events as ordered command invocations.
    - Support one-press execution, enable/disable, and optional keyboard/function-key triggers.
    - **Dependency:** requires the command registry from item 2 and should only expose commands that are themselves tested.

12. **VirtualSoundcheckController**
    - Add per-track Live/Playback source selection and a global soundcheck mode.
    - Route each track's selected recorded take through the same mixer channel used for its live input.
    - **Dependencies:** items 1, 3, and 7; the visible toggle depends on item 2.

13. **ChannelCountProfile + high-channel verification**
    - Replace the stereo-first device request with a configured profile based on the selected interface and I/O setup.
    - Allocate recorder, meter, and mixer resources for the configured count.
    - Verify with the largest interface available to Gary and publish the measured sample-rate/buffer/channel result rather than claiming S6L parity.
    - This can overlap item 3, but should remain a separate acceptance step.

14. **NetworkAudioCompatibility pass**
    - Treat Dante Virtual Soundcard, AVB endpoints, and similar systems as external audio devices and verify naming, channel counts, clock behaviour, and persistence.
    - Do **not** schedule native Dante/AVB protocol development as a module; that is a separate platform/SDK project.

## Recommended immediate sequence

If only five steps are scheduled next, use:

1. IOPathResolver + engine consumption.
2. FusionMainInterface adoption + command registry.
3. MultitrackRecorder.
4. SnapshotManager, paired with PluginSessionRestorer.
5. PatchbayGraph.

That sequence first makes the existing engines reachable, then fixes recording, then adds the two S6L features with the widest session value: snapshots and flexible patching.
