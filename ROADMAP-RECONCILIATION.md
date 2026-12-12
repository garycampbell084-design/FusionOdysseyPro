# FusionDAW — Roadmap Reconciliation

**Date:** 2026-12-07
**Rule (Gary, 2026-12-07, verbatim):** "if it's the same don't change anything if it's better enhance it if it's different add a different step and add it to our project."

This file reconciles two pasted documents — `FEATURE-CHECKLIST.md` (areas A–H, competitive features, priorities 46–53, fix-first recommendation) and `ADVANCED-ROADMAP.md` (advanced systems, engineering infrastructure, proposed phases 54–80) — against the code as it actually stands at Step 55 + I/O Setup + app-icon adoption.

## Verdict key

- **SAME** — already covered by an existing step/file. No change.
- **BETTER** — an existing step covers it only partly or as an unwired foundation; the work attaches to that step as **"Step N — enhancement"** and gets no new number. Rows judged this way are marked **PARTIAL** with the reason.
- **DIFFERENT** — not in the project; assigned a **new step number** in our sequence (which continues from 55).

**Gate:** Step 56 — the fix-first architecture pass — comes before every new-feature step (57+). Enhancements to Steps 1–55 may be scheduled with or after Step 56 as noted.

**AAX:** excluded once, for everything below — AAX is Avid-proprietary and would require a separate Avid development/licensing path (both documents concede this). Fusion hosts VST3/AU.

---

# Part 1 — FEATURE-CHECKLIST.md

## A. Professional audio engine

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Sample-accurate playback and recording | BETTER (PARTIAL) | AudioPlaybackEngine resamples and positions per-sample and RecordingEngine is a real capture engine, but SamplerEngine starts voices at block top and MIDIPlaybackEngine can drift on lock contention. **Step 48 — enhancement:** sample-accurate sampler voice starts + lock-free MIDI snapshot scheduling. |
| Low-latency monitoring | SAME | AudioEngine device path with live input pass-through and input monitoring, wired in the live window. |
| Multiple audio inputs and outputs | BETTER (PARTIAL) | IOConfiguration/IOSetupDialog model and save named paths, but nothing in the audio callback consumes them and the device request is stereo-first. **I/O Setup — enhancement:** IOPathResolver + engine consumption of named paths (audit step 1). |
| Stable audio-thread processing | BETTER (PARTIAL) | Engines are largely atomic-based, but known real-time hazards remain (EffectsEngine chain lock, EQ coefficient swaps, WaveformDisplay CriticalSection). **Step 56** (fix-first pass) owns the hardening. |
| Automatic plugin delay compensation | DIFFERENT | No latency reporting or compensation exists anywhere (verified: no PDC code in PluginHost/FusionAudioGraph). → **Step 95** (shared with F and the advanced infrastructure list). |
| Reliable playback during editing | BETTER (PARTIAL) | Playback runs during edits, but effect-chain edits are documented "tune while stopped." **Steps 8/35 — enhancement:** real-time-safe chain and coefficient swaps; hardened in **Step 56**. |

## B. Professional audio editing

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Slip, Shuffle, Spot, and Grid editing | DIFFERENT | No edit-mode system exists. → **Step 57**. |
| Smart editing tools | DIFFERENT | No smart-tool layer exists. → **Step 57** (same new system as the edit modes). |
| Clip trimming and splitting | BETTER (PARTIAL) | TimelineClip/TimelineClipManager trim, resize, move, and offset exist (Step 11); split-at-playhead does not. **Step 11 — enhancement:** split at playhead (+ duplicate/nudge commands). |
| Crossfades and batch fades | BETTER (PARTIAL) | Per-clip fades exist (Step 11 / TimelineClip); batch fades do not. **Step 11 — enhancement:** batch fade operations. |
| Clip gain | SAME | TimelineClip clip gain, Step 11. |
| Nondestructive editing | SAME | TimelineClip source-offset/fade/gain model is nondestructive by design, Step 11. |
| Undo and redo history | DIFFERENT | No undo manager exists anywhere. → **Step 58**. |

## C. Professional mixing console

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Individual channel strips | BETTER (PARTIAL) | ProfessionalMixer channels (Step 47) and Step 51/55 strips exist, but FusionMainInterface is not yet the live root window. **Step 51 — enhancement:** interface adoption as the main window. |
| Auxiliary tracks and buses | SAME | MixerEngine buses + AudioRoutingEngine + ProfessionalMixer bus returns, Steps 36/47. |
| Pre-fader and post-fader sends | BETTER (PARTIAL) | ProfessionalMixer sends are post-fader only. **Step 47 — enhancement:** per-send pre/post-fader switch. |
| Sidechain routing | DIFFERENT | No sidechain path exists. → **Step 68** (shared with advanced item 5). |
| VCA groups | DIFFERENT | No VCA system exists. → **Step 61**. |
| Track grouping | DIFFERENT | No track-group model exists. → **Step 61** (same new system as VCA groups). |
| Master bus processing | SAME | ProfessionalMixer master + Step 52 master section with LimiterEngine, Steps 47/52. |

## D. Advanced recording and comping

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Multiple takes per track | BETTER (PARTIAL) | AdvancedRecordingManager registers takes (Step 43), but the live record path writes one WAV of all inputs, not per-armed-track takes. **Step 49 — enhancement:** MultitrackRecorder — one synchronized WAV per armed track, auto-registered as takes/clips. |
| Playlist management | DIFFERENT | No playlist model exists. → **Step 60**. |
| Loop recording | BETTER (PARTIAL) | Loop settings exist in AdvancedRecordingManager (Step 43) but are not wired to the live RECORD path. **Step 49 — enhancement:** wire punch/loop through the multitrack record path. |
| Punch-in and punch-out | BETTER (PARTIAL) | Same as loop recording. **Step 49 — enhancement.** |
| Comping multiple performances | BETTER (PARTIAL) | CompingEngine manages segment metadata (Step 44); it does not render a finished comp. **Steps 44/49 — enhancement:** comp rendering to a finished clip. |
| Input monitoring | SAME | Live input monitoring/pass-through in AudioEngine + MainComponent. |
| Recording recovery | BETTER (PARTIAL) | RecordingEngine has exclusive file creation and write-error flags; ProjectManager has autosave/recovery (Step 50) — but interrupted-take recovery is not a proven workflow. **Step 49 — enhancement:** recover/validate partial takes after a crash. |

## E. Advanced MIDI and instruments

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Sample-accurate MIDI playback | BETTER (PARTIAL) | MIDIPlaybackEngine schedules sample positions, but its ScopedTryLock path can skip a block and drift, and the sampler starts voices at block top. **Step 48 — enhancement** (shared with §A row 1). |
| MIDI track playlists | DIFFERENT | No playlist model for MIDI tracks. → **Step 60** (shared with §D playlists). |
| Velocity and expression editing | BETTER (PARTIAL) | Note velocity lives in the data and AdvancedPianoRollEngine, but the PianoRollEditor velocity lane is display-only. **Step 39 — enhancement:** editable velocity/expression lane. |
| MIDI effects and arpeggiators | DIFFERENT | MIDIRoutingEngine transforms exist, but no MIDI-effect/arpeggiator system. → **Step 84**. |
| Multitimbral instruments | BETTER (PARTIAL) | InstrumentEngine and VirtualInstrumentRack each host a single instrument. **Steps 40/48 — enhancement:** multi-part/multitimbral hosting with per-part channels. |
| Instrument presets | SAME | FusionSynth's 5 presets + BuiltinSounds starter kit, Step 54. |
| Audio-to-MIDI conversion | DIFFERENT | Nothing converts audio to MIDI. → **Step 85**. |

## F. Professional plugin system

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| VST3 hosting on Windows and macOS | SAME | PluginHost scanning/creation with JUCE_PLUGINHOST_VST3; verified on Windows, macOS from the same codebase per PLATFORM.md. |
| AU hosting on macOS | BETTER (PARTIAL) | JUCE_PLUGINHOST_AU is defined and the code path exists, but no Mac build has verified it yet. **PluginHost — enhancement:** verify AU hosting on the first Mac build. |
| Plugin automation | BETTER (PARTIAL) | AutomationEngine lanes exist (Step 37) but are not connected to plugin parameters or playback. **Step 37 — enhancement** (see §G). |
| Plugin state saving | BETTER (PARTIAL) | ProjectManager saves plugin descriptions but does not re-instantiate plugins or restore their state on load. **Step 50 — enhancement:** PluginSessionRestorer (audit step 6). |
| Plugin delay compensation | DIFFERENT | → **Step 95** (same new step as §A). |
| Preset browser | BETTER (PARTIAL) | PluginHost maintains the known-plugin list and the live window can view it, but there is no preset browser. **PluginHost — enhancement:** preset browser over the existing scan/list. |
| Reliable plugin scanning and recovery | SAME | PluginDirectoryScanner + persistent PluginList.xml in PluginHost. |

## G. Automation

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Volume and pan automation | BETTER (PARTIAL) | AutomationEngine stores lanes and interpolates (Step 37), but nothing consumes it in playback/render and lanes are not persisted. **Step 37 — enhancement:** AutomationPlayer (playback + offline render consumption) and project persistence. |
| Plugin parameter automation | BETTER (PARTIAL) | Same foundation, same gap. **Step 37 — enhancement** (shared). |
| Read, Write, Touch, Latch modes | DIFFERENT | No automation modes exist. → **Step 59**. |
| Breakpoints and curves | BETTER (PARTIAL) | Points and linear interpolation exist in AutomationEngine; curve editing UI does not. **Step 37 — enhancement** (shared, with Step 51 adoption for the lane UI). |
| Automation editing and playback | BETTER (PARTIAL) | Same as above. **Step 37 — enhancement** (shared). |

## H. Mastering and delivery

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| WAV, FLAC and MP3 export | BETTER (PARTIAL) | WAV/FLAC are real (ExportEngine, Step 52); MP3 honestly refuses without an external encoder (ffmpeg is not installed on Odyssey). **Step 52 — enhancement:** MP3 via a configured encoder. |
| Multitrack stem export | SAME | MasteringExportEngine.exportStems, Step 52. |
| Loudness and true-peak metering | BETTER (PARTIAL) | MeteringEngine gives peak/RMS and ungated LUFS; the limiter is sample-peak, not true-peak. **Step 34 — enhancement:** true-peak detection + gated BS.1770 integrated loudness. **Step 33 — enhancement:** true-peak limiting in the master section. |
| Dither and sample-rate conversion | BETTER (PARTIAL) | Export writes 16/24/32-bit WAV/FLAC, but no dither or SRC stage is documented. **Step 52 — enhancement:** dither + sample-rate conversion options. |
| Mastering chain | BETTER (PARTIAL) | The master section is gain + LimiterEngine only. **Step 52 — enhancement:** full mastering chain from the Step 35 EffectsRack on the master bus. |
| Export selected timeline ranges | BETTER (PARTIAL) | Export renders the arrangement; range selection is not a documented option. **Step 52 — enhancement:** selected-range export. |

## Competitive features

| Feature | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| Track Freeze and Commit | DIFFERENT | → **Step 62**. |
| Elastic Audio | BETTER (PARTIAL) | This is the pitch-preserving stretch TimePitchEngine honestly refuses today. **Step 45 — enhancement:** real pitch-preserving time-stretch. |
| Beat Detective | DIFFERENT | → **Step 63** (with tempo mapping, shared with advanced §1.3). |
| ARA 2 integration | DIFFERENT | → **Step 92** — conditional: ARA 2 requires Celemony's SDK and a licensing/partnership agreement; it cannot be built from JUCE alone. |
| Video and timecode | DIFFERENT | → **Step 89**. |
| Surround and Dolby Atmos workflows | DIFFERENT | → **Step 90** — conditional in part: generic surround mixing is buildable; the branded Dolby Atmos renderer requires Dolby licensing. |
| Control surface support | DIFFERENT | → **Step 91**. |
| Session templates | DIFFERENT | → **Step 64**. |
| Automatic crash recovery | BETTER (PARTIAL) | ProjectManager provides autosave/recovery files (Step 50), but the live window runs no autosave timer and shows no recovery prompt. **Step 50 — enhancement:** live autosave + recovery prompt. |
| Project interchange | DIFFERENT | → **Step 100** (shared with advanced phase 78–80). |

## Priorities 46–53 (the document's build order)

| Document priority | Verdict | Note |
|---|---|---|
| Step 46 — Unified Audio Engine | BETTER (PARTIAL) | FusionAudioGraph exists but does not connect the existing engines, and `setProcessor` refuses while playing **or prepared**, which can block normal processor installation. Corrected in **Step 56**. |
| Step 47 — Professional Mixer | SAME | ProfessionalMixer built as specified. |
| Step 48 — MIDI and Instrument System | SAME | MIDIInstrumentIntegration built as specified (sample-accuracy caveats are §A/§E enhancements, above). |
| Step 49 — Recording and Editing System | SAME | RecordingArrangementIntegration built as specified (multitrack/comp-render gaps are §D enhancements, above). |
| Step 50 — Project Management | BETTER (PARTIAL) | Built, except plugin state restoration. **Step 50 — enhancement** (see §F). |
| Step 51 — Professional Interface | BETTER (PARTIAL) | FusionMainInterface built but not adopted as the root window. **Step 51 — enhancement:** adoption + command registry. |
| Step 52 — Mastering and Export | BETTER (PARTIAL) | Built, except the §H enhancements (MP3, dither/SRC, range export, full chain). |
| Step 53 — Performance and Quality Assurance | SAME | Integration + recording test suites built and passing. |

## Fix-first recommendation (the document's §4)

| Recommendation item | Verdict | Disposition |
|---|---|---|
| Correct Step 46's processor-setup restriction | BETTER | **Step 56** — fix `setProcessor` so preparation state no longer blocks normal processor installation. |
| Connect the existing engines into the graph | BETTER | **Step 56** — FusionAudioGraph becomes the real audio path (or is merged into it). |
| Safer audio-thread integration for playback/effects | BETTER | **Step 56** — thread-safety hardening (chain swaps, coefficient updates, lock-free waveform handoff). |
| Time-stretch does not preserve pitch | BETTER | **Step 45 — enhancement** (same item as Elastic Audio, above). |
| Comping manages metadata, not rendered comps | BETTER | **Steps 44/49 — enhancement** (see §D). |

**Step 56 is the gate:** no step 57+ starts until 56 is built and verified.

---

# Part 2 — ADVANCED-ROADMAP.md

## §1 Advanced audio production

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| 1. Spectral Audio Editing (visualize frequencies, remove sounds, isolate ranges, repair clicks/pops/noise) | DIFFERENT | No spectral editor exists. → **Step 65**. |
| 2. AI Audio Restoration (noise/hum/hiss removal, click/crackle repair, vocal isolation, dialogue enhancement) | DIFFERENT | No restoration system exists; needs trained models (see Flags). → **Step 66**. |
| 3a. Independent time stretching | BETTER (PARTIAL) | **Step 45 — enhancement** (same item as Elastic Audio). |
| 3b. Pitch correction | DIFFERENT | No pitch correction exists in the DAW. → **Step 67** (inside the Vocal Production Suite). |
| 3c. Transient detection | DIFFERENT | → **Step 63** (Beat Detective system). |
| 3d. Beat alignment | DIFFERENT | → **Step 63** (shared). |
| 3e. Tempo mapping | DIFFERENT | → **Step 63** (shared). |
| 4. Vocal Production Suite (graphical pitch correction, formant, vibrato, doubling, harmony generation) | DIFFERENT | No vocal suite exists in the DAW. → **Step 67**. |

## §2 Professional studio capabilities

| # | System | Verdict | Disposition |
|---|---|---|---|
| 5 | Advanced sidechain engine | DIFFERENT | → **Step 68** (shared with checklist §C). |
| 6 | Parallel processing | DIFFERENT | No dry/processed blend framework exists. → **Step 69**. |
| 7 | Multiband processing | DIFFERENT | EqualizerEngine is multiband EQ only; no multiband dynamics framework. → **Step 70**. |
| 8 | Master bus analyzer (frequency, phase, stereo, loudness) | DIFFERENT | MeteringEngine (Step 34) covers level/loudness foundations only; the analyzer is a new system. → **Step 71**. |
| 9 | Reference track comparison | DIFFERENT | → **Step 72**. |
| 10 | Hardware insert support | DIFFERENT | → **Step 86**. |
| 11 | MIDI clock synchronization | DIFFERENT | → **Step 87**. |
| 12 | External instrument routing | DIFFERENT | → **Step 88**. |

## §3 Advanced composition and production

| # | System | Verdict | Disposition |
|---|---|---|---|
| 13 | Intelligent Drum Programming (pattern generation, swing, groove templates, humanization) | BETTER (PARTIAL) | DrumSequencer (Step 42) already has 16×64 patterns, swing, and probability; pattern generation, groove templates, and humanization do not exist. **Step 42 — enhancement.** |
| 14 | AI Composition Assistant | DIFFERENT | → **Step 73**. (SPEC's AI mixing assistant / AI Audio Lab are Fusion's own earlier direction; this step is the composition system.) |
| 15 | Advanced Sample Library (tags, auditioning, search, tempo detection) | DIFFERENT | SamplerEngine loads samples; no library system exists. → **Step 82**. |
| 16 | Orchestration Engine | DIFFERENT | → **Step 83**. |

## §4 Features that could make Fusion different

| # | Feature | Verdict | New step |
|---|---|---|---|
| 17 | AI Mixing Engineer | DIFFERENT | → **Step 74**. |
| 18 | AI Mastering Engineer | DIFFERENT | → **Step 75**. |
| 19 | Automatic Track Separation (vocals/drums/bass/instruments) | DIFFERENT | → **Step 76** — model-dependent (see Flags). |
| 20 | Intelligent Session Assistant | DIFFERENT | → **Step 78**. |
| 21 | Mix Translation Analyzer | DIFFERENT | → **Step 79**. |
| 22 | Arrangement Intelligence | DIFFERENT | → **Step 80**. |
| 23 | Automatic Session Documentation | DIFFERENT | → **Step 81**. |
| 24 | AI Sound Designer | DIFFERENT | → **Step 77**. |

## §5 Professional engineering infrastructure

| Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|
| 64-bit audio processing | BETTER (PARTIAL) | The application is a 64-bit build; the audio pipeline is 32-bit float by SPEC design. **Step 56 — verification item:** document the distinction in the engine; sample format stays float except where Step 99 applies. |
| Double-precision processing options | DIFFERENT | → **Step 99**. |
| Multi-core plugin processing | DIFFERENT | → **Step 94**. |
| Plugin sandboxing | DIFFERENT | → **Step 93**. |
| Automatic plugin delay compensation | DIFFERENT | → **Step 95** (same step as checklist §A/§F). |
| Oversampling and aliasing control | BETTER (PARTIAL) | SaturationEngine's own header states it has no oversampling and can alias. **Step 32 — enhancement:** oversampling for saturation (and a shared oversampling utility for the Step 35 rack). |
| High-quality resampling | BETTER (PARTIAL) | AudioPlaybackEngine resamples with linear interpolation only. **Step 1 — enhancement:** high-quality resampling. |
| Sample-accurate automation | BETTER (PARTIAL) | Depends on the Step 37 AutomationPlayer landing first. **Step 37 — enhancement** (shared with §G). |
| Audio drop-out detection | DIFFERENT | No dropout detector exists (Step 53 tests performance but does not detect dropouts in the running app). → **Step 96**. |
| Session version history | DIFFERENT | Distinct from undo (Step 58): saved version history of the session file. → **Step 98**. |
| Media relinking and missing-file recovery | DIFFERENT | → **Step 97**. |
| Cross-platform project compatibility | BETTER (PARTIAL) | .fusionproj is ValueTree XML (platform-neutral by design, Step 50), but no Mac build has verified a round-trip yet. **Step 50 — enhancement:** verify on the Mac build. |

## §6 The document's proposed phases 54–80 — renumbered

The document's phase numbers **collide with steps already used** (our 54 = FusionSynth + BuiltinSounds, 55 = Pro Tools graphics pass). Nothing is dropped; the phases are re-expressed in our numbering:

| Document phase | Content | Verdict | Our numbering |
|---|---|---|---|
| 54–57 | Spectral editing, restoration, vocal suite, pitch correction | DIFFERENT | Steps **65–67** |
| 58–61 | Advanced mixing, mastering, analysis, reference comparison | DIFFERENT | Steps **68–72** (mastering itself is the Step 52 enhancement, §H) |
| 62–65 | AI composition, mixing, mastering, sound design | DIFFERENT | Steps **73–81** |
| 66–69 | Advanced MIDI, orchestration, drum programming, sample management | DIFFERENT | Steps **82–85** (drum programming is the Step 42 enhancement, §3.13) |
| 70–73 | Hardware integration, synchronization, video, surround audio | DIFFERENT | Steps **86–92** |
| 74–77 | Plugin sandboxing, multicore engine, session recovery, performance testing | DIFFERENT | Steps **93–99** (performance testing foundation is Step 53, SAME) |
| 78–80 | Studio collaboration, project interchange, professional release testing | DIFFERENT | Steps **100–102** |

The document's closing recommendation — build connected systems on one audio engine, one project format, one automation system, one plugin architecture, and finish the core workflow before the AI features — is **SAME** as Fusion's standing integration rule and SPEC direction. No change; Step 56 enforces it.

---

# Flags — duplicates, conditionals, and model-dependent items

1. **Duplicates across the two documents (merged, not double-built):** plugin delay compensation appears three times (checklist §A, §F, advanced §5) → one step, **95**. Pitch-preserving time-stretch appears three times (checklist §4, competitive "Elastic Audio," advanced §1.3) → one enhancement, **Step 45**. Comping (checklist §D/§4) → one enhancement, **Steps 44/49**. Sidechain appears in both documents → one step, **68**. Playlists cover audio and MIDI → one step, **60**.
2. **Numbering collision:** the advanced document's "Steps 54–57" etc. reuse numbers already spent in our sequence (54, 55). Renumbered as above; no content dropped.
3. **ARA 2 (Step 92)** requires Celemony's SDK under a licensing/partnership agreement — it is not buildable from JUCE or public code alone. Scheduled, but gated on that agreement.
4. **Dolby Atmos (Step 90):** generic surround mixing is buildable in-house; the Atmos renderer/branding requires Dolby licensing. The step delivers surround first and Atmos only under licence.
5. **Model-dependent AI steps:** AI Audio Restoration (66), Automatic Track Separation (76), and vocal isolation inside 66 need trained audio models that do not exist in this codebase. The steps stand, but each begins with a model selection/integration decision — they cannot be delivered as pure JUCE DSP.
6. **AAX:** excluded (see the note under the verdict key). Nothing in either document changes that; the checklist itself concedes the point.

---

# Part 3 — FINAL-FEATURES.md (added 2026-12-07)

This section reconciles `FINAL-FEATURES.md` — 15 features in that document's own numbering (81–95), the four-workspace end-state (EDIT / MIX / MIDI / STUDIO), and the Integration and Completion Phase milestone — under the same rule and verdict key as Parts 1–2.

**Numbering collision, handled by meaning:** the document's numbers 81–95 collide with steps already assigned in our sequence (our 81 = Automatic Session Documentation, 82 = Advanced Sample Library, 90 = Surround & Dolby Atmos, etc.). Every item below is mapped by what it *is*, never by its number in the document. Nothing is dropped and nothing is double-built.

## The 15 features (document numbering 81–95)

| Doc # | Feature | Verdict | Existing coverage / enhancement / new step |
|---|---|---|---|
| 81 | Audio Engine Intelligence (automatic latency and buffer optimization) | DIFFERENT | No adaptive latency/buffer system exists; AudioEngine takes the device settings it is given. → **Step 103**. |
| 82 | Advanced Vocal Alignment (align multiple vocal recordings) | DIFFERENT | No alignment system exists; distinct from the Step 67 vocal suite (pitch/formant/harmony) and from Step 63 beat alignment (tempo/transients, not vocal takes). → **Step 104**. |
| 83 | Dolby Atmos Workflow (immersive mixing and monitoring) | SAME | Already **Step 90** — Surround & Dolby Atmos Workflows. No change. The Step 90 licensing flag stands: generic surround is buildable in-house; the branded Atmos renderer requires Dolby licensing. |
| 84 | Film Scoring (video synchronization and timecode) | SAME | The capability as specified — video sync + timecode — is already **Step 89** — Video & Timecode Support. No change. |
| 85 | Live Performance Mode (low-latency live instrument performance) | DIFFERENT | Live input pass-through exists (checklist §A, SAME), but a dedicated low-latency performance mode — its own buffer/monitoring configuration for playing instruments live — does not. → **Step 105**. |
| 86 | Collaboration Studio (multiple producers working on sessions) | SAME | Already **Step 101** — Studio Collaboration. No change. |
| 87 | Cloud Project Backup (secure project backup and restoration) | DIFFERENT | ProjectManager saves locally with autosave/recovery (Step 50); no cloud backup or off-device restore exists. → **Step 106**. Distinct from Step 97 (media relinking) and Step 98 (version history), which are local. |
| 88 | AI Audio Assistant (natural-language production commands) | DIFFERENT | A conversational command layer over the DAW does not exist. Distinct from the analysis/suggestion features already assigned — AI Composition Assistant (73), AI Mixing Engineer (74), AI Mastering Engineer (75), AI Sound Designer (77), Intelligent Session Assistant (78): those produce suggestions and content; this step is the natural-language front-end that drives the app itself. → **Step 107**. It is also the assistant surface surfaced in the STUDIO workspace (Step 111). |
| 89 | Advanced Plugin Manager (plugin scanning, validation and compatibility) | BETTER (PARTIAL) | PluginHost already scans, lists, creates, and recovers (checklist §F: scanning/recovery SAME; preset browser already a PluginHost enhancement). What the existing coverage lacks is **validation and compatibility checking** — loading/verifying each plugin and reporting which are broken or incompatible before they reach a session. **PluginHost — enhancement:** plugin validation + compatibility reporting, on top of the existing scan/list. No new number. |
| 90 | Studio Control Surface (external hardware mixer control) | SAME | Already **Step 91** — Control Surface Support. No change. |
| 91 | Sound Library Marketplace (manage and distribute sounds and presets) | DIFFERENT | No marketplace or distribution system exists. Builds on the Step 82 Advanced Sample Library (the library it distributes from), but selling/distributing sounds and presets is a new system. → **Step 108**. Flag: a marketplace needs account/storefront infrastructure and a distribution decision before it can ship; the step covers the in-app system. |
| 92 | Project Interchange (import and export compatible session formats) | SAME | Already **Step 100** — Project Interchange. No change. |
| 93 | Accessibility System (keyboard shortcuts, screen-reader support) | DIFFERENT | No accessibility system exists — no screen-reader support, and keyboard control is not implemented as a system. → **Step 109**. |
| 94 | License Management (product activation and subscription management) | DIFFERENT | No activation or subscription system exists. → **Step 110**. Flag: this step is infrastructure for a product/pricing decision Gary has not made yet; it is scheduled, but what it activates and charges for is decided when the product decision is made. |
| 95 | Automated Quality Testing (regression tests for the entire DAW) | BETTER (PARTIAL) | Test suites exist and pass (Step 53, SAME in Part 1), and Step 102 covers professional release testing — but a full regression suite across the *entire* DAW, run as a standing gate, is broader than either. **Step 53 — enhancement:** expand the existing integration/recording suites into full regression coverage of the DAW, feeding Step 102's release testing. No new number. |

**Part 3 feature counts: SAME 5 · BETTER 2 · DIFFERENT 8** — the 8 DIFFERENT features take new steps **103–110**.

## The four workspaces (EDIT / MIX / MIDI / STUDIO)

Fusion's current interface spec has three workspaces — Edit, Instruments, Mixer (Step 51, with the adoption + command-registry enhancement). The document's end-state has four. Mapping:

| Workspace | Verdict | Disposition |
|---|---|---|
| EDIT — recording, waveforms, editing, comping, arrangement | SAME | The existing Edit workspace (Step 51 + Step 55 graphics). No change. |
| MIX — channel strips, plugins, buses, automation, mastering | SAME | The existing Mixer workspace over ProfessionalMixer (Steps 47/51). No change. |
| MIDI — piano roll, instruments, drum sequencing, composition | BETTER (PARTIAL) | This is our **Instruments workspace renamed and extended**, not a new system: the piano roll (Step 39), instruments (Steps 40/54), and drum sequencer (Step 42) already live there. **Step 51 — enhancement (extends the adoption item):** on adoption, the Instruments workspace becomes the MIDI workspace, with the composition systems (Steps 73/84) surfaced in it. Stated plainly: same workspace, grown — no new number. |
| STUDIO — samples, presets, plugins, projects, AI production assistant | DIFFERENT | No hub workspace exists for library/projects/assistant. → **Step 111** — STUDIO Workspace: the home for the Advanced Sample Library (82), presets and the plugin browser (PluginHost), project management (Step 50), and the AI Audio Assistant front-end (107). |

## Integration and Completion Phase — the ACTIVE PHASE

The document's recommended next milestone is recorded here as the **active phase** of the project, gated on Step 56 (nothing in it bypasses the gate; its second item *is* the Step 46 correction Step 56 performs):

> Stop adding isolated algorithms and start the Fusion DAW Integration and Completion Phase.

Its order, preserved verbatim:

- Verify all existing code compiles.
- Fix Step 46 audio integration.
- Complete Steps 47–53.
- Test real recording and playback.
- Test VST3 and AU plugins.
- Finish the professional interface.
- Test full-length sessions.
- Package Windows and Mac applications.

**Honest platform note:** the packaging item delivers a **Windows package from Odyssey** and a **Mac-ready project** — a Mac application cannot be produced on Odyssey/Windows; the Mac build itself needs a Mac with Xcode (the same constraint PLATFORM.md already records). The AU-plugin test item is likewise verified on that first Mac build (see the PluginHost AU enhancement, Part 1 §F).

**The document's own distinction, recorded verbatim:**

> "One important distinction: Steps 1–95 are a development roadmap, not 95 completed features. Fusion is not yet a verified Pro Tools replacement."

That applies to this whole file: Steps 1–55 are built as foundations and engines, with the Part 1 audit caveats (unwired systems, PARTIAL verdicts) standing until the Integration and Completion Phase verifies them end-to-end. The roadmap — now Steps 1–111 — is a plan, not a completion claim.

## Part 3 flags

1. **Numbering collision (second one):** FINAL-FEATURES.md's 81–95 reuse numbers already assigned in our sequence, exactly as ADVANCED-ROADMAP.md's 54–80 did. Mapped by meaning; no content dropped, nothing double-built.
2. **Dolby Atmos (doc 83 → our Step 90):** inherits the Part 2 licensing flag — surround buildable, Atmos branding/renderer only under Dolby licence.
3. **Sound Library Marketplace (Step 108)** depends on Step 82 and on account/storefront infrastructure that does not exist yet.
4. **License Management (Step 110)** depends on a product/pricing decision not yet made; the step builds the mechanism, not the business terms.
5. **AI Audio Assistant (Step 107)** is a control front-end, not another analysis model — it depends on the engines and the command registry (Step 51 enhancement) existing to be driven, so it sequences after interface adoption.

---

# Part 4 — COMMERCIAL-PHASE.md (added 2026-12-07)

This section reconciles `COMMERCIAL-PHASE.md` — the commercial-grade development and expansion phase, 55 items in that document's own numbering (96–150 across six phases) — under the same rule and verdict key as Parts 1–3, plus one additional verdict used only where Gary's standing platform decision applies:

- **DEFERRED** — a real, distinct item that is assigned a step number but is **not active**, because Gary's 2026-12-07 decision ("just PC for now") defers all Mac work until he says otherwise.

**Numbering collision, handled by meaning (third one):** the document's 96–150 numbering collides with our assigned steps throughout (its 103 is not our Step 103, its 106 AI mixing engineer is our Step 74, and so on). Every item below is mapped by what it *is*, never by its number in the document. Nothing is dropped and nothing is double-built.

## Phase 1 — Professional studio engineering (doc 96–105)

| Doc # | Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|---|
| 96 | Advanced audio engine optimization | BETTER (PARTIAL) | Step 56 owns the engine's architecture, graph connection, and thread-safety, but a dedicated performance-optimization pass (buffer/thread/cache tuning against measured bottlenecks) is not in its scope as written. **Step 56 — enhancement:** engine performance optimization, measured by the Step 53 suites. No new number. |
| 97 | Distributed audio processing | DIFFERENT | Processing spread across machines on a network does not exist; distinct from Step 94 (multi-core plugin processing on one machine). → **Step 112**. |
| 98 | Professional plugin sandboxing | SAME | Already **Step 93** — Plugin Sandboxing. No change. |
| 99 | Automatic latency compensation validation | BETTER (PARTIAL) | Step 95 builds plugin delay compensation; nothing *validates* it. **Step 95 — enhancement:** automated validation — measure real hosted-plugin latencies and verify the compensation lands sample-accurately. No new number. |
| 100 | Advanced sample-rate conversion | BETTER (PARTIAL) | SRC already attaches twice: **Step 1 — enhancement** (high-quality resampling in the engine) and **Step 52 — enhancement** (dither + SRC options on export). This item raises both to a specified advanced converter (polyphase, alias-controlled) rather than adding a third SRC system. **Steps 1/52 — enhancement (extends the existing items).** No new number. |
| 101 | High-resolution audio processing | BETTER (PARTIAL) | SPEC targets 44.1–192 kHz, but the chain is not verified end-to-end at the top rates — DelayEngine's `prepare()` still refuses sample rates above 96 kHz (flagged 2026-12-06, unfixed). **Step 56 — verification item (extends §5's 64-bit item):** raise the 96 kHz caps and verify the full chain at 176.4/192 kHz. No new number. |
| 102 | Advanced phase alignment | DIFFERENT | No phase-alignment system exists (Step 95 compensates plugin latency; it does not align phase between tracks/signals). → **Step 113**. |
| 103 | Multichannel audio routing | DIFFERENT | MixerEngine routes tracks to buses and master in a stereo-first model; general multichannel routing (per-channel paths beyond stereo pairs) does not exist. Distinct from Step 90, which is the surround *mixing* workflow built on top of routing. → **Step 114**. |
| 104 | Audio engine diagnostics | DIFFERENT | No engine diagnostics system exists (Step 53 tests run outside the app; Step 96 detects dropouts only). → **Step 115**. |
| 105 | Real-time performance monitoring | DIFFERENT | No live in-app performance monitoring exists — no running CPU/thread/load readouts in the product. Distinct from Step 96 (dropout events) and Step 115 (diagnostics). → **Step 116**. |

**Phase 1 counts: SAME 1 · BETTER 4 · DIFFERENT 5**

## Phase 2 — AI production intelligence (doc 106–115)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 106 | AI mixing engineer | SAME | Already **Step 74**. No change. |
| 107 | AI mastering engineer | SAME | Already **Step 75**. No change. |
| 108 | AI vocal production | BETTER (PARTIAL) | Step 67 (Vocal Production Suite) builds the tools — pitch correction, formant, vibrato, doubling, harmony — as engineer-operated DSP. The *AI-driven* layer that makes those decisions automatically does not exist. **Step 67 — enhancement:** AI automation of the suite (analysis-driven settings and harmony choices). No new number. |
| 109 | AI arrangement assistant | SAME | Already **Step 73** — the AI Composition Assistant's own spec includes suggesting arrangements; Step 80 (Arrangement Intelligence) covers the analysis side. No change. |
| 110 | AI chord and melody assistant | SAME | Already **Step 73** — chords, melodies, and harmonies are its stated spec. No change. |
| 111 | AI drum and rhythm generation | BETTER (PARTIAL) | The same capability as ADVANCED-ROADMAP §13, already assigned as the **Step 42 — enhancement** (pattern generation, groove templates, humanization in the Drum Sequencer). The AI generation layer extends that enhancement; it is not a second drum system. No new number. |
| 112 | AI sound design | SAME | Already **Step 77** — AI Sound Designer. No change. |
| 113 | AI audio restoration | SAME | Already **Step 66** — AI Audio Restoration (model-dependent flag from Part 2 stands). No change. |
| 114 | AI session analysis | SAME | Already **Step 78** — Intelligent Session Assistant (missing tracks, clipping, routing problems = session analysis). No change. |
| 115 | Natural-language studio control | SAME | Already **Step 107** — AI Audio Assistant (natural-language production commands). No change. |

**Phase 2 counts: SAME 8 · BETTER 2**

## Phase 3 — Advanced recording and editing (doc 116–125)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 116 | Advanced comping | BETTER (PARTIAL) | Comp rendering is already the **Steps 44/49 — enhancement**; "advanced" comping is the full workflow (playlist-driven comping, comp lanes in the live window) built on that rendering. **Steps 44/49 — enhancement (extends the existing item).** No new number. |
| 117 | Multitrack vocal alignment | SAME | Already **Step 104** — Advanced Vocal Alignment. No change. |
| 118 | Spectral repair | SAME | Already inside **Step 65** — Spectral Audio Editing's own spec includes repairing clicks, pops, and noise. No change. |
| 119 | Advanced pitch correction | SAME | Already **Step 67** — graphical pitch correction is the Vocal Production Suite's core. No change. |
| 120 | Formant manipulation | SAME | Already **Step 67** — formant adjustment is in its spec. No change. |
| 121 | Advanced time stretching | BETTER (PARTIAL) | Real pitch-preserving stretch is already the **Step 45 — enhancement** (Elastic Audio); the advanced item extends it (quality modes, transient preservation). **Step 45 — enhancement (extends the existing item).** No new number. |
| 122 | Transient shaping | DIFFERENT | Transient *detection* is Step 63; *shaping* (attack/sustain dynamics processing) is a different system and does not exist. → **Step 117**. |
| 123 | Automatic beat detection | SAME | Already **Step 63** — Beat Detective & Tempo Mapping (transient detection, beat alignment, tempo mapping). No change. |
| 124 | Intelligent audio separation | SAME | Already **Step 76** — Automatic Track Separation (model-dependent flag stands). No change. |
| 125 | Nonlinear audio editing | DIFFERENT | No nonlinear editing system exists; the timeline model (Steps 11/57) is linear clip editing. → **Step 118**. |

**Phase 3 counts: SAME 6 · BETTER 2 · DIFFERENT 2**

## Phase 4 — Professional studio expansion (doc 126–135)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 126 | Dolby Atmos workflow | SAME | Already **Step 90** (Dolby licensing flag stands). No change. |
| 127 | Surround mixing | SAME | Already **Step 90** — generic surround mixing is the buildable part of that same step. No change. |
| 128 | Film and television scoring | SAME | Already **Step 89** — mapped SAME in Part 3 (doc FINAL-FEATURES 84). No change. |
| 129 | Video editing integration | BETTER (PARTIAL) | Step 89 covers video sync, playback, and timecode — not *editing* integration. **Step 89 — enhancement:** video editing integration (conform / round-trip with video editors) on top of sync and playback. No new number. |
| 130 | SMPTE timecode | SAME | Already **Step 89** — timecode is in its title and spec. No change. |
| 131 | External hardware integration | SAME | Covered by the union of **Step 86** (Hardware Insert Support) and **Step 88** (External Instrument Routing). No new system. |
| 132 | MIDI hardware synchronization | SAME | Already **Step 87** — MIDI Clock Synchronization. No change. |
| 133 | Control surface support | SAME | Already **Step 91**. No change. |
| 134 | Live performance mode | SAME | Already **Step 105** (ours, from Part 3). No change. |
| 135 | Multi-studio synchronization | DIFFERENT | Synchronizing sessions across multiple studios does not exist; distinct from Step 101 (collaboration on a session) and Step 87 (MIDI clock). → **Step 119**. |

**Phase 4 counts: SAME 8 · BETTER 1 · DIFFERENT 1**

## Phase 5 — Commercial platform (doc 136–145)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 136 | Cloud project collaboration | BETTER (PARTIAL) | Step 101 (Studio Collaboration) is specified as multiple producers working on sessions; the *cloud-hosted* delivery of that collaboration is not specified anywhere, and Step 106 is backup only, not collaboration. **Step 101 — enhancement:** cloud-hosted collaboration, built on Step 106's cloud infrastructure. No new number. |
| 137 | Secure project sharing | DIFFERENT | No secure sharing system (permissions, expiring links, encrypted transfer) exists; distinct from Step 101 collaboration and Step 106 backup. → **Step 120**. |
| 138 | Studio team management | DIFFERENT | No team/role/seat management exists. → **Step 121**. |
| 139 | Preset marketplace | SAME | Already inside **Step 108** — the Sound Library Marketplace's Part 3 scope explicitly covers sounds **and presets**. No change; the document's split into two marketplace items maps to the one step. |
| 140 | Sample marketplace | SAME | Already **Step 108** (samples are its core). No change. |
| 141 | Plugin marketplace integration | DIFFERENT | Step 108 distributes sounds/presets; integrating third-party *plugin* marketplaces does not exist. → **Step 122**. Flag: depends on external marketplace/storefront infrastructure, like Step 108. |
| 142 | Licensing and activation | SAME | Already **Step 110** — License Management (product activation and subscription management). No change. |
| 143 | Subscription management | SAME | Already **Step 110** — subscription management is in its title. No change. |
| 144 | Studio account management | DIFFERENT | Step 110 covers individual product licensing/activation; managing *studio* accounts (organisations, seats, members) is a different system, paired with Step 121 team management. → **Step 123**. |
| 145 | Customer support diagnostics | DIFFERENT | No support-diagnostics system (collecting logs/state into a support bundle) exists; distinct from Step 115 (engine diagnostics for the engineer). → **Step 124**. |

**Phase 5 counts: SAME 4 · BETTER 1 · DIFFERENT 5**

## Phase 6 — Release and certification (doc 146–150)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 146 | Windows release engineering | BETTER (PARTIAL) | Step 102 is professional release *testing*, and the active Integration and Completion Phase already includes Windows packaging — but release *engineering* (installer, code signing, update pipeline) is not specified in either. **Step 102 — enhancement:** Windows release engineering, delivering the active phase's packaging item. No new number. |
| 147 | macOS release engineering | DEFERRED | A distinct capability not covered elsewhere — but Gary's standing decision (2026-12-07) is **"just PC for now"**: the Mac build is deferred until he says otherwise. → **Step 125 — DEFERRED**: assigned, not active; it activates only when Gary lifts the PC-only decision. The codebase stays cross-platform so nothing is lost by waiting. |
| 148 | Automated compatibility testing | BETTER (PARTIAL) | The **Step 53 — enhancement** (Part 3, doc FINAL-FEATURES 95) already expands the suites into full regression coverage feeding Step 102. Compatibility-matrix testing (Windows versions, hardware, plugin sets) extends that enhancement rather than adding a parallel test system. **Step 53 — enhancement (extends the existing item).** No new number. |
| 149 | Security and stability certification | DIFFERENT | No certification process/system exists; Step 102 tests releases, it does not certify security and stability against a standard. → **Step 126**. |
| 150 | Professional studio release candidate | DIFFERENT | The culminating deliverable of the whole roadmap — a release candidate validated with real studio sessions — is not any existing step (Step 102 is release testing along the way). → **Step 127**, the final step of the roadmap. |

**Phase 6 counts: BETTER 2 · DIFFERENT 2 · DEFERRED 1**

**Part 4 totals (55 items): SAME 27 · BETTER 12 · DIFFERENT 15 · DEFERRED 1** — the 15 DIFFERENT items and the 1 DEFERRED item take new steps **112–127**.

## Part 4 flags

1. **Numbering collision (third one):** COMMERCIAL-PHASE.md's 96–150 reuse numbers already assigned in our sequence, exactly as the earlier documents did. Mapped by meaning; no content dropped, nothing double-built.
2. **Mac deferred (doc 147 → Step 125):** assigned but inactive under Gary's "just PC for now" decision. Windows release engineering (doc 146) is unaffected and proceeds through the Step 102 enhancement.
3. **Dolby Atmos (doc 126 → our Step 90):** inherits the Part 2 licensing flag — surround buildable, Atmos branding/renderer only under Dolby licence.
4. **Marketplace dependencies (Step 122):** like Step 108, plugin marketplace integration depends on account/storefront infrastructure that does not exist yet.
5. **Model-dependent items restated, not new:** doc 113 (restoration) and doc 124 (separation) map to Steps 66/76 and inherit their Part 2 model flags.

## The roadmap is CLOSED — the baseline rule

COMMERCIAL-PHASE.md's own recommendation is recorded here and in SPEC.md as the closing rule of this roadmap:

> "After Step 150, don't automatically create Steps 151–200. Establish a release-quality baseline, test it with real studio sessions, fix problems, and then develop new capabilities based on what producers actually need."

Applied to our numbering: **the roadmap ends at Step 127. There is no automatic extension past it.** After Step 127, the work is the baseline — real studio sessions, fixes, and only then new capabilities driven by what producers actually need, added by Gary's word under the same rule.

And the document's closing line, recorded verbatim, is the milestone the whole roadmap is judged by:

> "The real milestone is not reaching 150. It's having a DAW that reliably records, edits, mixes, saves, restores, and exports professional projects."

---

# Part 5 — WINDOWS-SPEC.md (added 2026-12-07)

This section reconciles `WINDOWS-SPEC.md` — the Windows PC platform specification (Windows 10/11 64-bit; C++/JUCE/CMake/VS Code; ASIO + WASAPI; VST3; WAV/FLAC/MP3), ten Windows-specific steps in that document's own numbering (151–160), and its version architecture (V1 Windows PC · V2 macOS · V3 collaboration + AI) — under the same rule and verdict key as Parts 1–4.

**Numbering collision, handled by meaning (fourth one):** the document's 151–160 numbering sits past the end of our assigned sequence and collides with nothing directly, but the items are still mapped by what they *are* against existing steps and enhancements — most of them turn out to sharpen the existing Windows device/release layer rather than start new systems. Nothing is dropped and nothing is double-built.

**Gary confirmed the version architecture in chat on 2026-12-07 — "just version for PC": V1 (Windows PC) is the active product.** Recorded in full under "Version architecture" below.

## Platform specification (the document's component table)

Verified row by row against the project as it stands:

| Document row | Verdict | Note |
|---|---|---|
| Primary platform: Windows 10 and Windows 11, 64-bit | SAME | The build target is Windows x64 (VS 2022, Release); Gary's standing decision is PC-first (Part 4, Step 125 DEFERRED). No change. |
| Programming: C++ | SAME | The codebase is C++. No change. |
| Framework: JUCE | SAME | JUCE 9.0.6. No change. |
| Build system: CMake | SAME | CMake with the `windows-release` preset. No change. |
| IDE: Visual Studio / VS Code | SAME | VS 2022 Community + VS Code on Odyssey; all work happens in VS Code by Gary's rule. No change. |
| Audio drivers: ASIO, WASAPI | BETTER (PARTIAL) | WASAPI is the live Windows driver path (JUCE's Windows device type, via AudioEngine's device manager). **ASIO is not compiled into the build today** — there is no `JUCE_ASIO` define and the Steinberg ASIO SDK is not installed on Odyssey (it needs Gary's Steinberg account; a long-standing setup note). **AudioEngine — enhancement** (doc item 152, below). |
| Plugin hosting: VST3 | SAME | PluginHost, VST3 on Windows (Part 1 §F). No change. |
| Audio processing: 64-bit floating point | BETTER (PARTIAL) | The application is a 64-bit build, but the audio pipeline is 32-bit float by SPEC design, with the 64-bit precision *option* assigned as **Step 99** (Part 2 §5, with the Step 56 verification item). The row is covered by that step, not by the pipeline as it runs today. No new number. |
| Interface: Native Windows desktop | SAME | JUCE native Windows window. No change. |
| Export: WAV, FLAC, MP3 | BETTER (PARTIAL) | WAV/FLAC are real; MP3 honestly refuses without a configured encoder — already the **Step 52 — enhancement** (Part 1 §H). No new number. |
| Project storage: Local SSD | SAME | Projects and media are local files (`.fusionproj`, Documents/FusionDAW). Cloud backup is a separate assigned step (106), not the storage model. No change. |

**Platform table counts: SAME 8 · BETTER 3** — every BETTER row attaches to an enhancement or step already on the roadmap.

## The ten Windows steps (document numbering 151–160)

| Doc # | Windows feature | Verdict | Existing coverage / enhancement / new step |
|---|---|---|---|
| 151 | Windows audio-device manager | BETTER (PARTIAL) | AudioEngine owns a JUCE `AudioDeviceManager` and the live window exposes JUCE's device-settings dialog, but there is no **Fusion-owned** device manager — named devices, per-device sample-rate/buffer persistence, and driver-type management in Fusion's own face. **AudioEngine — enhancement:** Fusion-owned Windows audio-device management on the existing device layer (same named-enhancement pattern as PluginHost / I/O Setup in Part 1). No new number. |
| 152 | ASIO driver optimization | BETTER (PARTIAL) | ASIO is not in the build at all today (see the drivers row above): enabling it is gated on the Steinberg ASIO SDK, and optimizing its buffer/latency behaviour is work on the device layer that already carries WASAPI. **AudioEngine — enhancement:** enable ASIO once the SDK is present, then ASIO buffer/latency optimization. No new number. SDK-gated (see Flags). |
| 153 | WASAPI shared and exclusive modes | BETTER (PARTIAL) | JUCE's WASAPI device type is the live Windows path, but Fusion never exposes or manages shared vs exclusive mode — and exclusive mode's device-rate takeover matters for clean monitoring and playback. **AudioEngine — enhancement:** explicit WASAPI shared/exclusive mode selection in the device layer. No new number. |
| 154 | Focusrite Scarlett integration | DIFFERENT | No Focusrite-specific integration exists. → **Step 128**. **HARDWARE-GATED:** today **no Focusrite device or driver exists on Odyssey** (verified during setup and unchanged since) — this step cannot be built or tested until Gary plugs his Scarlett in and installs its driver. It also rides on the doc-152 ASIO enhancement: on Windows, Focusrite interfaces run on ASIO (PLATFORM.md). |
| 155 | Windows MIDI device management | DIFFERENT | No MIDI device management exists — there is no MIDI input/output device enumeration anywhere in `Source/` (verified: no `MidiInput`/`MidiOutput` device code). Step 38 is internal MIDI routing transforms and Step 87 is MIDI clock sync; neither discovers, hot-plugs, or persists external MIDI devices. → **Step 129**. |
| 156 | Windows multi-core optimization | BETTER (PARTIAL) | **Step 94** already covers multi-core *plugin* processing. Windows-specific engine thread optimization — MMCSS "Pro Audio" thread characteristics, priority and core assignment for the audio thread vs worker threads — is not in Step 94's scope as written. **Step 94 — enhancement:** Windows multi-core thread optimization (MMCSS + thread assignment) alongside plugin processing. No new number. |
| 157 | GPU-accelerated visual rendering | DIFFERENT | All rendering today is JUCE software rendering; no OpenGL/Direct2D path exists anywhere in the project (verified). → **Step 130**. |
| 158 | Windows plugin compatibility testing | SAME | Already covered, twice over: the **Step 53 — enhancement** (Part 4, doc COMMERCIAL-PHASE 148) expands the suites into compatibility-matrix testing across Windows versions, hardware, and plugin sets, and the **PluginHost — enhancement** (Part 3, doc FINAL-FEATURES 89) adds per-plugin validation + compatibility reporting. Windows plugin compatibility testing is exactly that intersection. No change. |
| 159 | Windows crash reporting and recovery | BETTER (PARTIAL) | Recovery exists as a foundation — ProjectManager autosave/recovery file (**Step 50**), with live autosave + recovery prompt already the **Step 50 — enhancement** (Part 1). Windows crash *reporting* — capturing a minidump when the app goes down — does not exist. **Step 50 — enhancement (extends the existing item):** Windows minidump capture on crash, feeding the support bundles of Step 124. No new number. |
| 160 | Windows installer and application packaging | BETTER (PARTIAL) | Already named inside the **Step 102 — enhancement** (Part 4, doc COMMERCIAL-PHASE 146): Windows release engineering — installer, code signing, update pipeline — delivering the Integration and Completion Phase's packaging item. This item extends that enhancement with the Windows-specific packaging detail; it is not a second packaging system. **Step 102 — enhancement (extends the existing item).** No new number. |

**Part 5 counts (10 steps): SAME 1 · BETTER 6 · DIFFERENT 3** — the 3 DIFFERENT items take new steps **128–130**.

## Version architecture (the document's "one important decision")

| Version | Content | Status |
|---|---|---|
| **V1 — Windows PC** | The Windows application: this whole roadmap through the release candidate, PC package from the Integration and Completion Phase. | **ACTIVE** — Gary confirmed it in chat on 2026-12-07 ("just version for PC"), matching his standing "just PC for now" platform decision. |
| **V2 — macOS** | The same C++/JUCE core built for macOS (VST3 + AU, Core Audio). | **DEFERRED** — activating V2 switches on **Step 125** (macOS Release Engineering) and the **PluginHost — enhancement** (AU verification on the first Mac build, Part 1 §F). The codebase stays cross-platform so nothing is lost by waiting. |
| **V3 — Collaboration + AI production** | Advanced studio collaboration and AI production features. | **Already assigned** — Steps 101 (Studio Collaboration), 106 (Cloud Project Backup), 107 (AI Audio Assistant), 119–123 (multi-studio sync, sharing, teams, accounts), and the AI production steps 66/73–81. V3 is the tail of this roadmap, not a new programme. |

The document's closing line is recorded as the current state of work: *"Our immediate next coding task remains Step 46: connect the audio engines into one working Windows audio application."* In our numbering that is **Step 56 — the fix-first architecture pass — which is in progress** and gates everything after it.

## Closure amendment — read this before citing the Step 127 closure

Part 4 closed this roadmap at Step 127 under the rule "no automatic extension." **That closure happened and stands as written.** This Part 5 extension is **not** automatic and does not rewrite it: Gary himself sent WINDOWS-SPEC.md and confirmed the PC version in chat on 2026-12-07, which makes this a **Gary-directed extension** under his own closure rule ("…added by Gary's word"). The three DIFFERENT items therefore take steps **128–130**, and the closure is amended to read:

**The roadmap is CLOSED at Step 130. No extension past it without Gary's word.** The baseline rule is otherwise unchanged: after the final step, establish the release-quality baseline, test with real studio sessions, fix problems, and develop new capabilities only from what producers actually need.

## Part 5 flags

1. **Numbering collision (fourth one):** WINDOWS-SPEC.md's 151–160 are its own numbering, mapped here by meaning. No content dropped, nothing double-built.
2. **Step 128 is hardware-gated:** no Focusrite device or driver exists on Odyssey today. The step waits on Gary plugging in his Scarlett and installing its driver — and on the doc-152 ASIO enhancement beneath it.
3. **The ASIO enhancement is SDK-gated:** JUCE ASIO support requires the Steinberg ASIO SDK, which needs Gary's Steinberg account. Until then WASAPI is the Windows driver path, and the platform table's ASIO row is a target, not a current fact.
4. **No Mac items in this document** — nothing new is DEFERRED by Part 5; the V2 record reinforces Step 125's existing DEFERRED status rather than adding to it.

---

# Part 6 — WINDOWS-STEPS-2.md (added 2026-12-07)

This section reconciles `WINDOWS-STEPS-2.md` — ten Windows systems in that document's own numbering (161–170), a 15-item "additional professional capabilities" list, a three-layers recommendation, and a closing priority — under the same rule and verdict key as Parts 1–5.

**Numbering collision, handled by meaning (fifth one):** the document's 161–170 numbering is its own; every item below is mapped by what it *is* against existing steps and enhancements. Most of it sharpens the Windows device/interface layer Parts 3–5 already established. Nothing is dropped and nothing is double-built.

## The ten Windows systems (document numbering 161–170)

| Doc # | System | Verdict | Existing coverage / enhancement / new step |
|---|---|---|---|
| 161 | Windows ASIO Control Panel (configure professional audio hardware) | BETTER (PARTIAL) | Part 5 already attaches the Fusion-owned device manager and ASIO enable + optimization to the **AudioEngine device layer** (doc WINDOWS-SPEC 151/152). Opening and driving the ASIO driver's own control panel from inside Fusion is a specific piece of that same layer, not a new system. **AudioEngine — enhancement (extends the Part 5 device-layer items):** ASIO control-panel access from Fusion's device settings. No new number. SDK-gated, like the ASIO enhancement beneath it (Part 5 flags). |
| 162 | Multi-interface Audio Support (manage multiple audio devices) | DIFFERENT | Nothing runs or aggregates more than one audio interface: AudioEngine's device manager drives one device type at a time, and Step 114 is multichannel *routing* inside one device, not multi-device operation. → **Step 131**. |
| 163 | Advanced Audio Driver Switching (switch devices without losing sessions) | BETTER (PARTIAL) | The session state (ProjectManager, Step 50; TrackManager) already lives independently of the audio device — what does not exist is device-layer re-initialisation that swaps the live device while that state stays loaded. That is behaviour of the same layer Part 5 already enhances. **AudioEngine — enhancement (extends the Part 5 device-manager item):** session-preserving driver/device switching. No new number. |
| 164 | GPU Waveform Rendering (smooth timeline display) | SAME | Already **Step 130** — GPU-Accelerated Visual Rendering; waveform rendering is its headline timeline case. No change. |
| 165 | Large Project Management (hundreds of tracks and clips) | DIFFERENT | No scale-management system exists: Step 53 tests performance and Step 116 monitors it live, but project-scale architecture — memory-efficient clip/waveform storage, lazy loading, hundreds of tracks staying responsive — is not any step's scope. → **Step 132**. |
| 166 | Background Audio Rendering (export without freezing the interface) | BETTER (PARTIAL) | MasteringExportEngine (Step 52) renders offline files, but no background render queue — renders running on worker threads with progress while the UI stays live — is documented anywhere. **Step 52 — enhancement:** background rendering with progress reporting, on top of the existing export engine. No new number. |
| 167 | Plugin Compatibility Database (track tested plugin versions) | BETTER (PARTIAL) | Part 3 already gives **PluginHost — enhancement:** validation + compatibility reporting, and PluginHost already persists its plugin list (PluginList.xml). The *database* — the persistent record of which plugin versions were tested and passed, consulted by the scanner — is the durable form of that same enhancement, not a second plugin system. **PluginHost — enhancement (extends the Part 3 item):** tested-version compatibility database. No new number. |
| 168 | Windows Keyboard Shortcut Manager (customizable professional workflows) | BETTER (PARTIAL) | Keyboard shortcuts are already assigned — inside **Step 109** (Accessibility System: "keyboard shortcuts, screen-reader support") — and the bindings need targets, which are the commands of the **Step 51 command registry** (enhancement). What neither specifies is user *customization* (remapping). **Step 109 — enhancement:** the shortcut system is built as a customizable manager over the Step 51 command registry. No new number. |
| 169 | Session Backup Manager (automatic backup and recovery) | BETTER (PARTIAL) | Autosave + recovery is already the **Step 50 — enhancement** (live autosave, recovery prompt, crash recovery); version history is Step 98 and cloud copies are Step 106 — all local/adjacent pieces of this same system. A managed backup rotation (scheduled session backups with retention) extends the Step 50 item rather than starting a parallel one. **Step 50 — enhancement (extends the crash-recovery item):** automatic session backup rotation and retention. No new number. |
| 170 | Hardware Performance Monitor (CPU, RAM, disk, audio dropouts) | SAME | Already **Step 116** — Real-Time Performance Monitoring (live in-app CPU/thread/load readouts), with **Step 96** (Audio Dropout Detection) feeding it the dropout side. No change. |

**Systems counts: SAME 2 · BETTER 6 · DIFFERENT 2** — the 2 DIFFERENT systems take new steps **131–132**.

## Additional professional capabilities (the document's 15-item list)

| Capability | Verdict | Disposition |
|---|---|---|
| Multiple monitor support | DIFFERENT | The interface (Steps 51/55/111) is a single-window design; detachable windows spread across monitors are a new windowing capability. → **Step 133**. |
| High-DPI display scaling | BETTER (PARTIAL) | JUCE supplies DPI-aware foundations, but Fusion's custom-drawn UI has never been configured or verified for per-monitor high-DPI scaling on Windows. **Step 130 — enhancement:** high-DPI configuration and verification rides with the GPU rendering step, which owns display rendering quality. No new number. |
| Touchscreen support | DIFFERENT | No touch input system exists — no multi-touch faders or gesture control; JUCE mouse-event fallbacks are not a touch system. → **Step 134**. |
| Customizable workspace layouts | DIFFERENT | The S6L audit flagged saved layouts as missing, and no step covers user-arranged, persisted workspace layouts (the Step 51 enhancement is adoption + command registry + the MIDI workspace rename). → **Step 135**. |
| Drag-and-drop audio imports | BETTER (PARTIAL) | File import exists (Step 49's `importAudioFile` path; SPEC addendum 2's file workflow), but importing by dropping files onto the timeline is not a documented workflow. **Step 49 — enhancement:** drag-and-drop import onto timeline lanes. No new number. |
| File browser with sample previews | SAME | Already **Step 82** — Advanced Sample Library, whose own spec is tags, *auditioning* (= previews), search, and tempo detection, surfaced in the Step 111 STUDIO workspace. No change. |
| External MIDI controller mapping | BETTER (PARTIAL) | Step 91 covers dedicated control-surface support and Step 129 gives the devices to map from, but generic MIDI-learn mapping of arbitrary controllers to app parameters is not specified in either. **Step 91 — enhancement:** generic MIDI controller mapping / MIDI-learn alongside the dedicated surface protocols. No new number. |
| Custom keyboard shortcuts | BETTER (PARTIAL) | The capabilities-list restatement of doc item 168 — same disposition: **Step 109 — enhancement** (customizable shortcut manager over the Step 51 command registry). No new number, not double-counted. |
| Plugin preset management | BETTER (PARTIAL) | Part 1 §F already gives **PluginHost — enhancement:** a preset browser. Managing presets (save/recall/organise) extends browsing. **PluginHost — enhancement (extends the preset-browser item):** plugin preset management. No new number. |
| Automatic project media collection | BETTER (PARTIAL) | ProjectManager (Step 50) saves the project but does not consolidate its media; Step 97 relinks media that went missing — collection is the preventive counterpart, on the save side. **Step 50 — enhancement:** automatic media collection (consolidate) into the project. No new number. |
| Audio interface loopback | BETTER (PARTIAL) | Loopback paths are named I/O paths like any other; they belong with the **I/O Setup — enhancement** (IOPathResolver + engine consumption of named paths, Part 1 §A), which is where the engine learns to consume paths beyond the factory set. No new number. |
| Background waveform generation | BETTER (PARTIAL) | WaveformDisplay and its peak buckets exist in the timeline system (Steps 17–28), but peaks for imported audio are not generated as a background service with the UI staying live. **Timeline/Waveform — enhancement:** background peak generation for imported audio. No new number. Sibling of the Step 52 background-rendering enhancement (doc 166), not the same item. |
| Windows power-management optimization | BETTER (PARTIAL) | Part 5 already gives **Step 94 — enhancement:** Windows multi-core thread optimization (MMCSS + thread assignment). Keeping Windows power management from sleeping/throttling the machine mid-session is the same Windows platform-tuning family. **Step 94 — enhancement (extends the Windows item):** power-management optimization. No new number. |
| Large sample-library indexing | SAME | Already inside **Step 82** — indexing is how its tags/search/auditioning work at library scale. No change. |
| Portable project backups | BETTER (PARTIAL) | Step 106 backs projects up to the cloud and the Step 50 media-collection item (above) makes a project self-contained; a *portable* backup bundle — project + collected media in one restorable package — is the combination, owned by the backup step. **Step 106 — enhancement:** portable, self-contained backup bundles. No new number. |

**Capabilities counts: SAME 2 · BETTER 10 · DIFFERENT 3** — the 3 DIFFERENT capabilities take new steps **133–135**.

**Part 6 totals (25 items): SAME 4 · BETTER 16 · DIFFERENT 5** — the 5 DIFFERENT items take new steps **131–135**.

## The three layers (the document's recommendation)

The document's organising frame is recorded here as the roadmap's own frame:

> 1. Audio production engine: Recording, playback, editing, MIDI, plugins, mixing and mastering.
> 2. Professional desktop experience: Windows interface, hardware support, workflow customization and performance.
> 3. Intelligent studio platform: AI assistance, sound design, collaboration and production automation.

Mapped onto the version architecture recorded in Part 5: **Layers 1 and 2 are V1** — Layer 1 is the engine/editing/mixing core (Steps 1–102, gated by Step 56); Layer 2 is the Windows desktop layer (Step 51/55/111 interface work, the Part 5 AudioEngine/Step 94/Step 102 enhancements and Steps 128–130, and this part's Steps 131–135). **Layer 3 is V3** — the AI steps (66, 73–81, 107), collaboration (101, 119–121, 123), and the marketplaces (108, 122). **V2 (macOS, deferred)** is Layers 1–2 rebuilt on the same core for Mac. The document's judgement is also recorded: *"I would consider the feature roadmap sufficiently broad once these are accounted for"* — which reinforces the closure rule below rather than extending past it.

## Closing priority — recorded verbatim, and it reinforces the ACTIVE PHASE

> "The next priority is no longer Step 171. It's making Steps 46–53 work together, compiling the Windows application, and testing it with actual audio hardware."

This is the same priority as the **Integration and Completion Phase recorded as ACTIVE in Part 3**, stated from the Windows side: "Steps 46–53 work together" is Step 56 (the Step 46 correction + graph connection) plus the verification of Steps 47–53; "compiling the Windows application" is the phase's build/packaging work; "testing it with actual audio hardware" is the phase's real recording/playback testing. **Standing caveat:** no Focusrite is connected to Odyssey yet (Step 128 is hardware-gated on Gary plugging in his Scarlett and installing its driver), so hardware testing starts on the PC's built-in audio device and moves to the Scarlett when it exists. Nothing in this part reorders or bypasses the active phase.

## Closure amendment (Part 6)

Part 5 closed this roadmap at Step 130. As with Part 5, this extension is **not** automatic: Gary sent WINDOWS-STEPS-2.md himself, which makes it a **Gary-directed extension** under his own closure rule. The five DIFFERENT items therefore take steps **131–135**, and the closure is amended to read:

**The roadmap is CLOSED at Step 135. No extension past it without Gary's word.** The baseline rule is otherwise unchanged: after the final step, establish the release-quality baseline, test with real studio sessions, fix problems, and develop new capabilities only from what producers actually need.

## Part 6 flags

1. **Numbering collision (fifth one):** WINDOWS-STEPS-2.md's 161–170 are its own numbering, mapped here by meaning. No content dropped, nothing double-built. The document's "Step 171" is its own numbering too — in ours, the roadmap's final step is now 135.
2. **ASIO items stay SDK-gated:** doc 161 (ASIO control panel) rides on the Part 5 ASIO enhancement, which waits on the Steinberg ASIO SDK (Gary's Steinberg account). WASAPI remains the live Windows driver path until then.
3. **Hardware testing caveat:** the closing priority's "actual audio hardware" starts on Odyssey's built-in device — no Focusrite is connected yet (see Part 5, Step 128 flag).

---

# Part 7 — ADVANCED-SYSTEMS.md (added 2026-12-07)

This section reconciles `ADVANCED-SYSTEMS.md` — 35 items in that document's own numbering (171–205): four advanced audio technology items (171–174), ten AI production systems (175–184), ten professional studio systems (185–194), four distinguishing features (195–198), and seven "final additions" (199–205) — plus its nine-departments organisation, its stop-expanding recommendation, and its closing milestone — under the same rule and verdict key as Parts 1–6.

**Numbering collision, handled by meaning (sixth one):** the document's 171–205 numbering is its own; every item below is mapped by what it *is* against existing steps and enhancements. This document overlaps the earlier ones more heavily than any before it — most of its AI systems are the already-assigned AI steps restated at a finer grain. Nothing is dropped and nothing is double-built.

## §1 Advanced audio technology (doc 171–174)

All four are *intelligence layers* — automatic analysis over DSP/analysis steps that already exist — so all four attach as enhancements rather than starting parallel systems:

| Doc # | Item | Verdict | Existing coverage / enhancement |
|---|---|---|---|
| 171 | AI Phase Alignment (analyze and suggest phase corrections between microphones and tracks) | BETTER (PARTIAL) | **Step 113** builds advanced phase alignment; the AI layer that automatically analyzes multi-microphone/track phase and *suggests* the corrections is not in its scope as written. **Step 113 — enhancement:** AI phase analysis + suggested corrections. No new number. |
| 172 | Intelligent Loudness Engine (LUFS, true peak, dynamic range, loudness consistency) | BETTER (PARTIAL) | The measurements attach twice already: **Step 34 — enhancement** (true-peak + gated LUFS) and **Step 71** (Master Bus Analyzer, loudness in its spec). What neither specifies is a project-wide loudness *engine* — consistency analysis across tracks and sections, not just the master bus at a moment. **Step 71 — enhancement:** project-wide loudness analysis (LUFS/true-peak/dynamic-range consistency reporting) on the Step 34 measurement foundation. No new number. |
| 173 | Transient Intelligence (detect attacks, sustain, drum hits, timing variations) | BETTER (PARTIAL) | **Step 63** detects transients and aligns beats; **Step 117** shapes transients once found. *Classifying* them — attack/sustain segmentation, drum-hit identification, timing-variation analysis — is an analysis layer over Step 63's detection, feeding Steps 63 and 117. **Step 63 — enhancement:** transient classification and timing analysis. No new number. |
| 174 | Spectral Intelligence (identify frequency conflicts and unwanted resonances) | BETTER (PARTIAL) | **Step 65** is the spectral *editor* (manual work on the spectrum); **Step 71** displays frequency content. Automatically *identifying* conflicts and resonances is a detection layer neither specifies. **Step 65 — enhancement:** automatic frequency-conflict and resonance detection inside the spectral editor, its findings feeding Step 74's AI mixing suggestions. No new number. |

**§1 counts: BETTER 4**

## §2 Advanced AI production (doc 175–184)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 175 | AI Mix Balancer (suggest track volume adjustments) | SAME | Already **Step 74** — the AI Mixing Engineer's own spec is suggesting EQ, compression, and **levels**. Volume balancing is its core, not a new system. No change. |
| 176 | AI EQ Assistant (identify frequency masking) | SAME | Already **Step 74** — identifying masking is the analysis its EQ suggestions are made from (with doc 174's detection layer, §1 above, feeding it). No change. |
| 177 | AI Compressor Assistant (suggest compression settings) | SAME | Already **Step 74** — compression settings are in its stated spec. No change. |
| 178 | AI Vocal Producer (suggest vocal processing chains) | SAME | Already covered by **Step 67 + its AI enhancement** (Part 4, doc COMMERCIAL-PHASE 108: AI automation of the vocal suite — analysis-driven settings and choices). Suggesting vocal chains is exactly that layer. No change. |
| 179 | AI Beat Generator (generate original rhythmic patterns) | SAME | Already the **Step 42 — enhancement** (pattern generation, groove templates, humanization — Part 2 §3.13, extended in Part 4 by doc 111 as its AI generation layer). No change. |
| 180 | AI Arrangement Analyst (analyze song structure) | SAME | Already **Step 80** — Arrangement Intelligence detects sections/repetition and suggests changes; structure analysis is its input side. No change. |
| 181 | AI Harmony Engine (suggest harmonies and chord voicings) | SAME | Already **Step 73** — chords, melodies, and harmonies are the AI Composition Assistant's stated spec (Part 4, doc 110 mapped SAME on the same ground). Vocal harmony generation also lives in Step 67. No change. |
| 182 | AI Sound Matching (find similar sounds in your library) | DIFFERENT | Step 82's library searches by tags and metadata; *content-based* similarity — analyzing a sound and finding the ones that sound like it — does not exist anywhere. → **Step 136**. Model-dependent (see Flags). |
| 183 | AI Genre Analyzer (analyze musical characteristics) | DIFFERENT | No genre/style classification exists; Step 78's session analysis is technical (missing tracks, clipping, routing), not musical. → **Step 137**. Model-dependent (see Flags). |
| 184 | AI Production Coach (explain production techniques) | BETTER (PARTIAL) | **Step 107** is the natural-language front-end, but it is specified as *commands* — driving the app. Explaining techniques (teaching from the analysis the AI steps produce) is a mode of that same assistant, not a second conversational system. **Step 107 — enhancement:** explain/teach mode, drawing on Steps 74/75/78 analysis. No new number. |

**§2 counts: SAME 7 · BETTER 1 · DIFFERENT 2** — the 2 DIFFERENT items take new steps **136–137**.

## §3 Advanced professional studio systems (doc 185–194)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 185 | Advanced Track Groups (manage large recording sessions) | SAME | Already **Step 61** — VCA Groups & Track Grouping; the large-session scale underneath it is **Step 132** (Large Project Management). No change. |
| 186 | Intelligent Bus Routing (automatically suggest routing) | DIFFERENT | Routing exists (Steps 36/47) as a manual system, and Step 78 *finds routing problems* — but nothing *suggests* routing (which tracks belong on which bus, what the bus structure should be). → **Step 138**. |
| 187 | Dynamic Plugin Chains (save and recall processing chains) | DIFFERENT | EffectsEngine/Step 35 run chains and PluginHost manages per-plugin presets (Part 6 enhancement), but saving and recalling a whole multi-plugin chain as one recallable unit — across the Step 47 insert slots — is not specified anywhere. → **Step 139**. |
| 188 | Reference Mixing (compare mixes with reference audio) | SAME | Already **Step 72** — Reference Track Comparison. No change. |
| 189 | Mastering Quality Control (detect clipping and loudness problems) | BETTER (PARTIAL) | **Step 75** analyzes a mix and suggests mastering adjustments, and Step 34 measures — but an explicit QC *gate* (pass/fail checks for clipping, true-peak and loudness violations before delivery) is not specified in either. **Step 75 — enhancement:** mastering QC checks as a pre-export gate, consumed by Step 52's export path. No new number. |
| 190 | Studio Recall System (restore complete studio configurations) | DIFFERENT | The pieces exist separately — **Step 50 — enhancement** restores hosted plugins (PluginSessionRestorer), Step 135 persists workspace layouts — but one system that snapshots and recalls the *complete* studio configuration (session state, mixer, layouts, plugin states together, the S6L-snapshot concept the capability audit flagged as missing) is not any step's scope. → **Step 140**. It consumes the Step 50/135 pieces at recall time rather than duplicating them (see Flags). |
| 191 | Advanced Take Management (organize hundreds of takes) | BETTER (PARTIAL) | Takes are registered (Step 43) and comped (Steps 44/49 + their rendering enhancement), but *organizing* hundreds of takes — tagging, rating, filtering, searching the take pool — is not specified. **Step 49 — enhancement:** large-scale take organization on the existing take registration. No new number. |
| 192 | Audio Fingerprinting (identify duplicate audio files) | DIFFERENT | No content fingerprinting or duplicate detection exists; Step 82 indexes by metadata/tags, Step 97 relinks files by path/name. → **Step 141**. |
| 193 | Session Health Monitor (find missing files and broken routing) | SAME | Already **Step 78** — the Intelligent Session Assistant's own spec is identifying missing material, clipping, and routing problems; the missing-*file* recovery side is Step 97. No change. |
| 194 | Project Compatibility Checker (identify unsupported session elements) | DIFFERENT | Step 100 imports/exports session formats and PluginHost validates plugins, but nothing scans a session — ours or an incoming one — and reports which elements it cannot support before the fact. → **Step 142**. |

**§3 counts: SAME 3 · BETTER 2 · DIFFERENT 5** — the 5 DIFFERENT items take new steps **138–142**.

## §4 Features that could distinguish FusionDAW (doc 195–198)

| Doc # | Feature | Verdict | Disposition |
|---|---|---|---|
| 195 | Multi-Monitor Studio (mixer, arrangement, instruments, plugins across displays) | SAME | Already **Step 133** — Multiple Monitor Support (detachable windows across displays, Part 6). This is that capability named as a studio layout. No change. |
| 196 | Intelligent Controller Mapping (automatically map MIDI controllers to compatible parameters) | BETTER (PARTIAL) | Part 6 already gives **Step 91 — enhancement:** generic MIDI-learn mapping — which is *manual* (touch a control, move a knob). *Automatic* mapping (detect the controller, map it to compatible parameters without manual learn) extends that item. **Step 91 — enhancement (extends the MIDI-learn item):** intelligent/automatic controller mapping. No new number. |
| 197 | Universal Sound Browser (search samples, presets, instruments and plugins together) | DIFFERENT | Step 82 searches the sample library; Step 111's STUDIO workspace *houses* samples, presets, plugins, and projects side by side — but one unified search across all four types is a system of its own, not specified in either. → **Step 143**, built on Steps 82/111 and Step 136's similarity results. |
| 198 | Remote Studio Collaboration (share sessions, exchange revisions with other producers) | SAME | Already **Step 101** — Studio Collaboration, with its Part 4 cloud-hosted enhancement — delivered remotely through **Step 120** (Secure Project Sharing). No change. |

**§4 counts: SAME 2 · BETTER 1 · DIFFERENT 1** — the DIFFERENT item takes new step **143**.

## §5 My final additions (doc 199–205)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 199 | AI Studio Workflow Automation | DIFFERENT | Step 107 takes natural-language commands and Step 81 documents sessions automatically, but automating multi-step studio *workflows* (chained actions, event-triggered routines — the S6L "Events" concept the audit flagged) does not exist. → **Step 144**, driving the Step 51 command registry. |
| 200 | Universal Production Session Manager | DIFFERENT | Step 50's ProjectManager saves and loads *a* session; a manager across productions — every session's lifecycle, cross-project assets and state in one place — is a broader system that does not exist. → **Step 145**, built on Steps 50/98/106. |
| 201 | Advanced Audio Quality Benchmarking | DIFFERENT | Step 53 tests function and performance; Step 115 diagnoses the running engine. Objective *audio-quality* benchmarking — measured fidelity of the engine's own processing (render comparisons, converter/resampling quality, null-style tests) — is not any step's scope. → **Step 146**, feeding Step 126's certification. |
| 202 | Automated Plugin Regression Testing | SAME | Already inside the **Step 53 — enhancement** (full regression coverage, Part 3) as extended by Part 4's compatibility-matrix item (Windows versions, hardware, and **plugin sets**), plus PluginHost's per-plugin validation. Plugin regression is that intersection. No change. |
| 203 | Professional Studio Template Library | BETTER (PARTIAL) | **Step 64** builds session templates (the mechanism); a curated *library* of professional studio templates shipped with the product is content on top of that mechanism. **Step 64 — enhancement:** professional template library. No new number. |
| 204 | Advanced Windows Audio Diagnostics | BETTER (PARTIAL) | **Step 115** is engine diagnostics generally; the *Windows-specific* depth — ASIO/WASAPI driver and device-level diagnosis on the Part 5/6 device layer — extends it rather than starting a second diagnostics system. **Step 115 — enhancement:** Windows audio diagnostics (driver/device level), riding the AudioEngine device layer. No new number. |
| 205 | Intelligent Project Optimization | DIFFERENT | Step 103 optimizes the *engine's* latency/buffers and Step 132 is scale architecture; analyzing a *project* and intelligently optimizing it (resource hotspots, freeze/commit candidates beyond Step 62's manual action, redundant media) does not exist. → **Step 147**. |

**§5 counts: SAME 1 · BETTER 2 · DIFFERENT 4** — the 4 DIFFERENT items take new steps **144–147**.

**Part 7 totals (35 items): SAME 13 · BETTER 10 · DIFFERENT 12** — the 12 DIFFERENT items take new steps **136–147**.

## The nine core departments — the roadmap's department frame

The document's organisation is recorded verbatim:

> 1. Audio engine. 2. Recording and editing. 3. Mixing and mastering. 4. MIDI and virtual instruments. 5. AI production. 6. Plugin and hardware integration. 7. Project management. 8. Windows desktop experience. 9. Quality assurance and commercial release.

**How the departments nest with the three layers (Part 6) — the layers are not replaced.** The three layers are the *version* frame (what ships when: V1 = Layers 1–2, V2 = Layers 1–2 on macOS, V3 = Layer 3); the nine departments are a finer *discipline* cut inside them:

- **Layer 1 (audio production engine)** ≈ Departments 1 (audio engine), 2 (recording and editing), 3 (mixing and mastering), 4 (MIDI and virtual instruments).
- **Layer 2 (professional desktop experience)** ≈ Department 8 (Windows desktop experience), with the desktop halves of Department 6 (hardware integration) and Department 7 (project management as the user meets it).
- **Layer 3 (intelligent studio platform)** ≈ Department 5 (AI production), with collaboration sitting in Department 7's systems (Steps 101/119–121/145).
- **Department 9 (quality assurance and commercial release)** spans all three layers — it is the release discipline every layer passes through (Steps 53/102/126/127/146), not a layer of its own. Department 6 likewise spans Layers 1–2 (plugins are engine, hardware is desktop).

Both frames stand: layers decide *when*, departments decide *whose desk it lands on*.

## Stop-expanding — the document's own recommendation, and the closure reaffirmed

The document states: *"I would stop expanding the numbered list after Step 205"* — and calls items 199–205 "My final additions." Recorded and applied: **in our numbering the list now ends at Step 147, and this Part is the last extension.** The roadmap has been extended past its original Step 127 closure three times (Parts 5, 6, and now 7) — every time by Gary sending the document himself, which is the closure rule's own exception ("added by Gary's word"). This document is Gary using that exception *and* recommending it now stop being used: **the closure is reaffirmed at Step 147 — no extension past it without Gary's explicit word, and the expectation from here is the baseline rule, not more lists.**

## Closing milestone — recorded, and it reinforces the ACTIVE PHASE

The document's final word:

> "The next real development milestone should be compiling FusionDAW and integrating Steps 46–53. All these new systems need that foundation before they can function together."

This is the **Integration and Completion Phase recorded as ACTIVE in Part 3**, restated once more: Step 56 (the Step 46 correction + graph connection) gates everything, Steps 47–53 get verified working together, the Windows application compiles. Every system in this Part — like every system in Parts 3–6 — sits behind that foundation. Nothing here reorders or bypasses the active phase.

## Part 7 flags

1. **Numbering collision (sixth one):** ADVANCED-SYSTEMS.md's 171–205 are its own numbering, mapped here by meaning. Its "Step 205" is not our Step 205 — in ours, the roadmap's final step is now 147.
2. **Model-dependent new steps:** AI Sound Matching (136) and AI Genre Analyzer (137) need trained audio models/classifiers that do not exist in this codebase — the same flag family as Steps 66/76 (Part 2). Each begins with a model decision, not pure DSP. The §1 intelligence enhancements (Steps 63/65/71/113) are analysis layers whose quality rides on the engines beneath them.
3. **Step 140 boundaries:** Studio Recall consumes the Step 50 PluginSessionRestorer enhancement (plugin states) and Step 135 (workspace layouts) at recall time — it is the whole-configuration system over those pieces, not a second implementation of either.
4. **Step 147 boundaries:** Intelligent Project Optimization analyzes the *project*; Step 103 optimizes the *engine*, Step 132 is scale architecture, Step 62 is the manual freeze/commit action it may recommend. No overlap of scope.
5. **Closure discipline:** this is the third Gary-directed extension past Step 127. The document itself recommends stopping here; the closure at 147 is recorded as reaffirmed, with the baseline rule (real sessions, fixes, producer-driven needs) as the expected mode from here on.

---

# Part 8 — EXPANSION-206-250.md (added 2026-12-07)

This section reconciles `EXPANSION-206-250.md` — 45 items in that document's own numbering (206–250): ten next-generation audio intelligence systems (206–215), ten advanced sound design systems (216–225, including five synthesis engines), ten professional audio engineering systems (226–235), ten AI-powered production studio systems (236–245), and five commercial studio ecosystem items (246–250) — plus its five long-term goals and its closing advice — under the same rule and verdict key as Parts 1–7.

**Numbering collision, handled by meaning (seventh one):** the document's 206–250 numbering is its own; every item below is mapped by what it *is* against existing steps and enhancements. Its "Step 250" is not our Step 250 — in our numbering this Part ends the roadmap at **Step 171**.

**Closure note, stated plainly:** Part 7 reaffirmed the roadmap CLOSED at Step 147 and recorded ADVANCED-SYSTEMS.md's own recommendation to stop expanding. Gary then sent this document himself — the closure rule's own exception ("added by Gary's word") — so the roadmap is extended once more, by his word, and the closure is amended to Step 171 (see the closure section below). The pattern is unchanged: extensions happen only when Gary sends them.

## §1 Next-generation audio intelligence (doc 206–215)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 206 | AI Audio Forensics (analyze recordings for audio defects) | DIFFERENT | Step 66 *repairs* defects and Step 78 flags session problems, but a forensic analyzer — systematic defect detection and reporting on a recording as evidence — does not exist. → **Step 148**. Model-dependent (see Flags). |
| 207 | Intelligent Noise Classification (identify different noise sources) | DIFFERENT | Step 66 removes noise; nothing *classifies* what the noise is (hum, hiss, traffic, handling, room tone). The classifier is the front-end that tells restoration what it is fighting. → **Step 149**, feeding Step 66. Model-dependent (see Flags). |
| 208 | Automatic Microphone Analysis (evaluate recording characteristics) | DIFFERENT | No system infers microphone/recording characteristics from audio. → **Step 150**. Model-dependent (see Flags). |
| 209 | Acoustic Room Analysis (analyze room-response measurements) | DIFFERENT | No room-measurement analysis exists (sweeps/impulse responses, decay times, modal problems). Measurement DSP, not a trained-model item. → **Step 151**. |
| 210 | AI Microphone Placement Assistant (suggest microphone placement) | DIFFERENT | The advisory layer over Steps 150/151 — placement suggestions from measured/analyzed characteristics. No counterpart exists. → **Step 152**. Model-dependent (see Flags). |
| 211 | Intelligent Phase Correction (analyze phase relationships) | SAME | Already **Step 113** (Advanced Phase Alignment) with its Part 7 enhancement — AI phase analysis + suggested corrections is exactly that item (ADVANCED-SYSTEMS doc 171). Analysis and correction both live there. No change. |
| 212 | Automatic Resonance Detection (identify problematic frequencies) | SAME | Already the **Step 65 — enhancement** (Part 7, doc 174: automatic frequency-conflict and resonance detection inside the spectral editor). This is that item restated. No change. |
| 213 | Audio Clarity Analyzer (identify masking and congestion) | BETTER (PARTIAL) | Masking *identification* exists as the analysis under Step 74's EQ suggestions (Part 7, doc 176) and Step 65's detection enhancement — but a standalone clarity *analyzer* (a masking/congestion readout as its own instrument) is not specified in either. **Step 71 — enhancement:** clarity analysis view (masking/congestion) in the Master Bus Analyzer, on Step 74's analysis. No new number. |
| 214 | Dynamic Range Intelligence (analyze compression and dynamics) | SAME | Already covered by the **Step 71 — enhancement** (Part 7, doc 172: project-wide LUFS/true-peak/**dynamic-range** consistency reporting) on the Step 34 measurement foundation. Dynamics analysis is that item. No change. |
| 215 | Mix Translation Prediction (estimate how mixes may translate across systems) | SAME | Already **Step 79** — the Mix Translation Analyzer's own spec is estimating how a mix translates across speakers/systems. Prediction is the step, not a new one. No change. |

**§1 counts: SAME 4 · BETTER 1 · DIFFERENT 5** — the 5 DIFFERENT items take new steps **148–152**.

## §2 Advanced sound design (doc 216–225)

FusionSynth (Step 54) is one subtractive synth voice architecture. Each synthesis *engine* below is a distinct sound-generation architecture — the same treatment Part 2 gave new instrument systems (the Orchestration Engine took its own step, Step 83, rather than attaching to the instrument hosts). All of them plug into the existing instrument path (Steps 40/48/54) and the Step 82 library; none replaces FusionSynth.

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 216 | Modular Synthesizer Engine | DIFFERENT | A patchable modular architecture (free routing of oscillators/filters/modulators) is a different instrument system from FusionSynth's fixed voice. → **Step 153**. |
| 217 | Granular Synthesis | DIFFERENT | Grain-based resynthesis of audio into textures — a new engine. → **Step 154**. |
| 218 | Wavetable Synthesis | DIFFERENT | Wavetable scanning oscillators are a different oscillator architecture from Step 54's PolyBLEP pair. → **Step 155**. |
| 219 | FM Synthesis | DIFFERENT | Operator/carrier-modulator synthesis — a new engine. → **Step 156**. |
| 220 | Physical Modeling Synthesis | DIFFERENT | Modeled resonators/strings/bodies — a new engine. → **Step 157**. |
| 221 | Spectral Synthesis | DIFFERENT | Additive/resynthesis in the frequency domain — a new engine; distinct from Step 65 (spectral *editing* of recordings). → **Step 158**. |
| 222 | Advanced Sampling Engine | BETTER (PARTIAL) | SamplerEngine (Step 41) is a working 64-voice sampler with nearest-root selection, but it is a foundation: no velocity layers, round-robin, or per-zone envelopes/filtering. The advanced engine is that sampler grown up, not a second sampler beside it. **Step 41 — enhancement:** advanced sampling engine (velocity layers, round-robin, per-zone envelope/filter, key/velocity mapping consumed from Step 159). No new number. |
| 223 | Multisample Instrument Designer | DIFFERENT | The *authoring* tool — mapping samples across keys and velocities into playable instruments — does not exist; today BuiltinSounds hardcodes its two mappings in code. → **Step 159**, writing instruments for the Step 41 engine and the Step 82 library. |
| 224 | Procedural Sound Generation | DIFFERENT | Parameterized algorithmic generation of sounds/textures as a production system. BuiltinSounds generates one fixed starter kit in code; a general procedural generator is a different thing. → **Step 160**. Boundary: Steps 153–158 are playable synthesis *instruments*; this is generative sound production, and Step 77's AI designer works over both. |
| 225 | AI Preset Designer (create original sound presets and textures) | SAME | Already **Step 77** — the AI Sound Designer's own spec (ADVANCED-ROADMAP §4.24) is creating original sound presets and textures. No change. |

**§2 counts: SAME 1 · BETTER 1 · DIFFERENT 8** — the 8 DIFFERENT items take new steps **153–160**.

## §3 Professional audio engineering (doc 226–235)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 226 | Multichannel Audio Engine (advanced channel configurations) | BETTER (PARTIAL) | **Step 114** builds multichannel *routing* (per-channel paths beyond stereo pairs), but the engine core is still stereo-first — the graph and mixer do not yet *operate* in those configurations end-to-end. **Step 114 — enhancement:** engine-level channel configurations (graph, mixer, and meters work in the routed configuration, not stereo with multichannel bolted on). No new number. |
| 227 | Immersive Audio Renderer (spatial audio rendering) | DIFFERENT | Step 90 is the immersive *workflow* (mixing and monitoring); the rendering engine underneath it — rendering objects/channels to speaker layouts with downmix — is a distinct system and does not exist. → **Step 161**, serving Step 90 and fed by Steps 114/162. |
| 228 | Object-Based Audio Routing (position individual sound objects) | DIFFERENT | Step 114 routes *channels*; routing sounds as positioned *objects* (the immersive paradigm) is a different routing model. → **Step 162**, feeding the Step 161 renderer; Step 90's workflow consumes both. |
| 229 | Binaural Monitoring (headphone spatial monitoring) | DIFFERENT | No binaural/HRTF headphone rendering of spatial mixes exists. → **Step 163**, the headphone output side of Step 161. |
| 230 | Advanced Surround Panning (multispeaker placement) | BETTER (PARTIAL) | Step 90's workflow mixes in surround, but dedicated surround panning tooling (multispeaker placement/panner over the routing) is not specified in it. **Step 90 — enhancement:** advanced surround panning, operating over Steps 114/162 paths. No new number. |
| 231 | Audio Network Integration (networked audio workflows) | DIFFERENT | Step 112 distributes *processing* across machines; moving *audio streams* between devices/rooms over a network is a different system and the foundation the Dante item rides on. → **Step 164**. |
| 232 | Dante Integration (compatible network-audio workflows) | DIFFERENT | → **Step 165** — **with the licensing flag stated in Flags:** Dante is Audinate's proprietary technology; this step integrates Dante-equipped hardware through Audinate's own supported paths only (see Flags). Rides on Step 164. |
| 233 | MIDI 2.0 Support (advanced MIDI controller communication) | DIFFERENT | No MIDI 2.0/UMP support exists (Steps 38/87/129 are MIDI 1.0). → **Step 166** — **standards-dependent (see Flags):** JUCE's MIDI 2.0 support is limited and evolving. Extends Steps 129/38. |
| 234 | OSC Integration (control external production software) | DIFFERENT | No Open Sound Control support exists. Distinct from Step 91 (inbound hardware control surfaces): OSC is software-to-software control, and gives Steps 107/144 an external surface. → **Step 167**. |
| 235 | SMPTE Synchronization (professional timecode workflows) | SAME | Already **Step 89** — timecode is in its title and spec (COMMERCIAL-PHASE doc 130 mapped SAME on the same ground). No change. |

**§3 counts: SAME 1 · BETTER 2 · DIFFERENT 7** — the 7 DIFFERENT items take new steps **161–167**.

## §4 AI-powered production studio (doc 236–245)

| Doc # | System | Verdict | Disposition |
|---|---|---|---|
| 236 | AI Song Structure Analyzer (analyze musical sections) | SAME | Already **Step 80** — Arrangement Intelligence; Part 7 (doc 180) mapped structure analysis SAME there as its input side. No change. |
| 237 | AI Instrument Recognition (identify instruments in recordings) | DIFFERENT | Step 76 separates a mix into stems but does not *label* what instruments they are; Step 137 classifies genre, not instruments. Recognition is its own system. → **Step 168**. Model-dependent (see Flags). |
| 238 | AI Arrangement Generator (suggest musical arrangements) | SAME | Already **Step 73** — suggesting arrangements is in the AI Composition Assistant's stated spec (COMMERCIAL-PHASE doc 109 mapped SAME on the same ground). No change. |
| 239 | AI Mixing Automation (suggest mix changes) | SAME | The document's own function text is "suggest mix changes" — that is **Step 74**'s spec (the AI Mixing Engineer suggests EQ, compression, and levels). Writing accepted suggestions as automation rides the existing Step 37 automation system. No change. |
| 240 | AI Mastering Analysis (evaluate mastering quality) | SAME | Already **Step 75** — the AI Mastering Engineer analyzes a mix and suggests mastering adjustments, with the Part 7 QC-gate enhancement (doc 189) covering the pass/fail evaluation side. No change. |
| 241 | AI Sound Replacement (suggest replacement sounds) | DIFFERENT | A replacement *workflow* — detect a sound in a track, suggest a better one, swap it in (the drum-replacement pattern) — does not exist. It consumes Step 136's similarity search and the Step 82 library but is its own system. → **Step 169**. Model-dependent on its detection side (see Flags). |
| 242 | AI Vocal Harmony Designer (create harmony arrangements) | SAME | Already **Step 67** — harmony generation is in the Vocal Production Suite's spec, and its Part 4 AI enhancement (COMMERCIAL-PHASE doc 108) is the AI layer making the harmony choices. No change. |
| 243 | AI Drum Humanization (create natural rhythmic variation) | SAME | Already the **Step 42 — enhancement** — humanization is named in it (Part 2 §3.13, extended in Part 4 by doc 111). No change. |
| 244 | AI Music Theory Assistant (explain and suggest musical ideas) | BETTER (PARTIAL) | Part 7 gave **Step 107** an explain/teach mode (doc 184, the AI Production Coach) drawing on Steps 74/75/78 — production technique, not music theory. Theory explanation and idea suggestion is that same teaching mode fed by a different source. **Step 107 — enhancement (extends the teach-mode item):** music-theory explanation and idea suggestion, drawing on Step 73. No new number. |
| 245 | AI Studio Agent (execute approved production workflows) | BETTER (PARTIAL) | Judged carefully against both neighbours: **Step 107** is the conversational front-end (it takes commands; it is not an execution system), and **Step 144** is the execution system (chained actions and event-triggered routines over the Step 51 command registry). An agent that *proposes* a production workflow and executes it **only after the user's approval** is Step 144's execution grown an AI planning layer — not a second execution system beside it, and not part of the front-end. **Step 144 — enhancement:** agentic execution (AI-proposed workflows over the command registry, executed only after explicit user approval; the approval gate is part of the enhancement's definition, not an option). No new number. |

**§4 counts: SAME 6 · BETTER 2 · DIFFERENT 2** — the 2 DIFFERENT items take new steps **168–169**.

## §5 Commercial studio ecosystem (doc 246–250)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 246 | Studio licensing and activation | SAME | Already **Step 110** — License Management (product activation and subscription management; COMMERCIAL-PHASE docs 142/143 mapped SAME on the same ground). The "studio" tiering is account scope, handled by Step 123. No change. |
| 247 | Professional sample and preset marketplace | SAME | Already **Step 108** — the Sound Library Marketplace's scope covers samples **and presets** (COMMERCIAL-PHASE docs 139/140 mapped SAME on the same ground). No change. |
| 248 | Collaborative production workspace | SAME | Already **Step 101** — Studio Collaboration with its cloud-hosted enhancement, delivered remotely through Step 120 (Part 7, doc 198 mapped SAME on the same ground). No change. |
| 249 | Studio hardware compatibility database | DIFFERENT | Part 6 gave PluginHost a *plugin* compatibility database; a *hardware* one — tested interfaces, controllers, and surfaces with known-good configurations — does not exist. → **Step 170**, feeding Steps 91/128/129 setup and Step 124's support bundles. |
| 250 | Enterprise studio deployment and administration | DIFFERENT | Step 123 manages studio *accounts* (organisations, seats, members) and Step 121 manages teams; enterprise *deployment* — bulk installation, central administration, policy across a facility — is beyond both. → **Step 171**, built on Steps 110/121/123. |

**§5 counts: SAME 3 · DIFFERENT 2** — the 2 DIFFERENT items take new steps **170–171**.

**Part 8 totals (45 items): SAME 15 · BETTER 6 · DIFFERENT 24** — the 24 DIFFERENT items take new steps **148–171**.

## The five long-term goals — recorded as the roadmap's VISION (no steps created)

The document closes its list with five long-term goals, recorded verbatim:

> 1. A complete professional audio workstation. 2. An intelligent AI production environment. 3. A complete virtual instrument and sound-design platform. 4. A collaborative professional studio network. 5. A commercial Windows desktop product.

**These are goals, not systems — no step numbers are created for them.** They restate the standing version architecture rather than adding to it: goal 5 *is* V1 (the commercial Windows desktop product, active now); goal 1 is the workstation the whole V1 roadmap builds; goals 2 and 4 are V3's territory (the AI production steps 66/73–81/107/136–137/144/148–152/168–169 and the collaboration steps 101/119–121); goal 3 is the instrument platform (Steps 40/41/48/54/82/83, now extended by Steps 153–160). The vision stands above the roadmap as what the roadmap is *for*; the steps stay the unit of work.

## Closing advice — recorded, and it reinforces the ACTIVE PHASE

The document's final word, verbatim:

> "We have enough ideas to define a very ambitious product. The next challenge is engineering execution: getting the Windows application to compile, connecting the audio systems, and proving that recording, playback, mixing, saving, and exporting all work reliably."

This is the **Integration and Completion Phase recorded as ACTIVE in Part 3**, restated for the fifth time across these documents: Step 56 gates everything, Steps 47–53 get verified working together, the Windows application compiles and proves the core workflow. Every system in this Part — like every system in Parts 3–7 — sits behind that foundation. Nothing here reorders or bypasses the active phase.

## Closure amendment (Part 8)

Part 7 reaffirmed the roadmap CLOSED at Step 147, on ADVANCED-SYSTEMS.md's own recommendation to stop. Gary then sent EXPANSION-206-250.md himself — a Gary-directed extension under the closure rule's own exception, the fourth past the original Step 127 closure (Parts 5, 6, 7, 8). The closure is therefore amended, in the open: **the roadmap is CLOSED at Step 171 — no extension past it without Gary's word** — and this document's own closing advice (execution over more lists) is the strongest statement yet that the baseline mode, not further expansion, is the expected path from here.

## Part 8 flags

1. **Numbering collision (seventh one):** EXPANSION-206-250.md's 206–250 are its own numbering, mapped here by meaning. Its "Step 250" is not our Step 250 — in ours, the roadmap's final step is now 171.
2. **Dante (Step 165) — proprietary, stated plainly:** Dante is Audinate's licensed technology. Fusion does **not** implement the Dante protocol and does not reverse-engineer it. Step 165 integrates Dante-equipped hardware through Audinate's own supported paths — Dante Virtual Soundcard and device drivers presenting as ordinary audio devices to Step 164's network layer and the AudioEngine device layer — and is gated on whatever Audinate licensing/compatibility terms apply to those paths.
3. **MIDI 2.0 (Step 166) — standards/JUCE-dependent:** JUCE's support for MIDI 2.0 (UMP, MIDI-CI, profiles) is limited and still evolving. The step is assigned, but its delivery depends on JUCE's roadmap or on building a dedicated UMP/CI layer — flagged at assignment, not discovered mid-build.
4. **Model-dependent new steps:** AI Audio Forensics (148), Intelligent Noise Classification (149), Automatic Microphone Analysis (150), AI Microphone Placement Assistant (152), and AI Instrument Recognition (168) need trained audio models/classifiers that do not exist in this codebase — the same flag family as Steps 66/76/136/137. AI Sound Replacement (169) inherits the flag on its detection side. Each begins with a model decision, not pure DSP. Acoustic Room Analysis (151) is measurement DSP and does not carry the flag.
5. **Atmos adjacency (Steps 161–163):** the immersive renderer, object routing, and binaural monitoring strengthen the *buildable generic surround* side of Step 90. The Part 2 Dolby flag on Step 90 is unchanged — nothing in this Part delivers the Atmos renderer or branding, which still require Dolby licensing.
6. **Step 245 boundary (recorded so it is not re-litigated):** the AI Studio Agent was judged an enhancement of Step 144, not a new step and not part of Step 107 — execution stays in exactly one system (144), 107 remains its conversational front-end, and the user-approval gate is definitional: the agent proposes, the user approves, then it executes.
7. **Synthesis-engine treatment (recorded for consistency):** Steps 153–158 are separate engines because each is a distinct sound-generation architecture — the same ground on which Part 2 gave the Orchestration Engine its own step (83) instead of attaching it to the instrument hosts. They share the instrument path (Steps 40/48/54); they do not fork it.

---

# Part 9 — RESEARCH-251-300.md (added 2026-12-07) — THE RESEARCH TIER

This section reconciles `RESEARCH-251-300.md` — 50 items in that document's own numbering (251–300): advanced audio research (251–260), advanced music intelligence (261–270), advanced studio technology (271–280), advanced AI engineering (281–290), and advanced commercial capabilities (291–300) — under the same rule and verdict key as Parts 1–8.

**Numbering collision, handled by meaning (eighth one):** the document's 251–300 numbering is its own; every item below is mapped by what it *is* against existing steps and enhancements. Nothing is dropped and nothing is double-built.

**RESEARCH TIER — read this first.** Every verdict in this Part is a coverage judgement only. As *work*, the whole Part is the research tier: it sits **after the release baseline** in priority — after Step 127's release candidate and the real-studio-session baseline the closure rule establishes — and **nothing in it reorders, accelerates, or bypasses the standing milestone**: Step 56 (in progress) gates the roadmap, and the Integration and Completion Phase recorded as ACTIVE in Part 3 (compile FusionDAW, integrate Steps 46–53, verify recording/playback/mixing/saving/exporting) is untouched by this list. Enhancements assigned in this Part attach to their steps as research-tier extensions — they are scheduled after the baseline even where the step they extend is not.

**Sequencing note on EXPANSION-206-250.md:** that document's reconciliation (Part 8, Steps 148–171) landed in this file *while this Part was being written*. Per the shared-file protocol, this Part was re-read and re-applied on top of it: it is Part 9, its new steps run 172–183, and the verdicts below are given against the full roadmap including Part 8's steps — doc 274 maps SAME to Part 8's Step 164, doc 277 builds on Part 8's Step 151, and doc 300 attaches to Part 8's Step 171, none of which existed when this Part was first drafted.

## §1 Advanced audio research (doc 251–260)

| Doc # | Item | Verdict | Existing coverage / enhancement / new step |
|---|---|---|---|
| 251 | Neural audio processing engine | DIFFERENT | No neural inference runtime or model-hosting layer exists anywhere in the codebase — every model-dependent step (66, 76, 136, 137…) currently begins with "a model decision" and has nowhere to run one. This is the platform those steps ride on. → **Step 172**. Model-dependent by definition (see Flags): the engine itself is engineering, the models it hosts are not in the codebase. |
| 252 | Real-time source separation | BETTER (PARTIAL) | **Step 76** is Automatic Track Separation — offline/whole-track separation. Running separation *live*, at monitoring latency, is a mode that step does not specify. **Step 76 — enhancement (research tier):** real-time separation mode, on Step 172's neural engine. No new number. Model-dependent. |
| 253 | Neural audio restoration | SAME | Already **Step 66** — AI Audio Restoration; "neural" names the technique that step's own Part 2 flag already assumes (it needs trained models, it is not pure DSP). No change. |
| 254 | Advanced phase-coherence analysis | SAME | Already **Step 113** — Advanced Phase Alignment, with its Part 7 AI enhancement (automatic phase analysis + suggested corrections, doc 171). Phase-coherence analysis is that system's measurement side. No change. |
| 255 | Intelligent acoustic fingerprinting | SAME | Already **Step 141** — Audio Fingerprinting & Duplicate Detection; content fingerprinting is the system, duplicate detection its first application. No change. Model-dependent flag from Part 7's family applies to the "intelligent" matching quality. |
| 256 | Adaptive audio quality optimization | BETTER (PARTIAL) | **Step 147** optimizes a project by one-shot analysis; **Step 146** benchmarks quality. Continuously *adapting* quality decisions from those measurements is neither's scope. **Step 147 — enhancement (research tier):** adaptive, ongoing optimization driven by Step 146 benchmarks. No new number. |
| 257 | Neural reverberation modeling | DIFFERENT | The effects line has a conventional algorithmic reverb (ReverbEngine, Steps 29–35 family); *learned* reverb — modeling a real space or device from recordings — does not exist. → **Step 173**. Model-dependent. Distinct from Step 174: this learns reverb behaviour; that simulates physical spaces. |
| 258 | Physical acoustic simulation | DIFFERENT | Simulating the acoustics of physical spaces (geometry/materials) as an analysis and design tool does not exist; distinct from physical-*modeling synthesis* (Step 157, an instrument technique). → **Step 174**. Algorithmic — buildable without trained models (see Flags). |
| 259 | Advanced psychoacoustic analysis | BETTER (PARTIAL) | Metering (Step 34) and the Master Bus Analyzer (Step 71) measure levels and spectra; a psychoacoustic layer — masking curves, perceptual weighting, perceived-quality metrics — is not specified in either. **Step 71 — enhancement (research tier):** psychoacoustic analysis, feeding Steps 74/79. No new number. Mathematical models, not trained ones. |
| 260 | Perceptual loudness optimization | BETTER (PARTIAL) | Loudness *measurement* attaches to Steps 34/71 (Part 7, doc 172); *optimizing* a master to a perceptual loudness target is an action, and actions on the master belong to mastering. **Step 75 — enhancement (research tier):** perceptual loudness optimization in the AI Mastering Engineer, using Step 71's loudness engine. No new number. |

**§1 counts: SAME 3 · BETTER 4 · DIFFERENT 3** — the 3 DIFFERENT items take new steps **172–174**.

## §2 Advanced music intelligence (doc 261–270)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 261 | Musical pattern recognition | BETTER (PARTIAL) | **Step 80** detects arrangement sections/repetition and **Step 63** detects beats/transients; recognizing *musical* patterns (motifs, recurring figures) in MIDI/audio is the shared analysis layer under both. **Step 80 — enhancement (research tier):** musical pattern recognition, feeding Steps 73/80. No new number. Model-dependent for audio input. |
| 262 | Harmonic structure analysis | SAME | Already **Step 73** — chords and harmonies are the AI Composition Assistant's stated spec (Part 4, doc 110 mapped SAME on the same ground). No change. |
| 263 | Melody recognition from recordings | BETTER (PARTIAL) | **Step 85** converts audio to MIDI as a conversion utility; *recognizing* the melody line in a recording (picking it out of a polyphonic mix) is an analysis capability it does not specify. **Step 85 — enhancement (research tier):** melody recognition/extraction from recordings. No new number. Model-dependent. |
| 264 | Rhythmic pattern learning | BETTER (PARTIAL) | The **Step 42 — enhancement** already generates patterns and builds groove templates; *learning* rhythmic patterns from existing recordings/MIDI is how those templates would be sourced from real material, and is not in its scope as written. **Step 42 — enhancement (research tier, extends the existing item):** rhythmic pattern learning from source material. No new number. |
| 265 | Intelligent tempo detection | SAME | Already **Step 63** — Beat Detective & Tempo Mapping (transient detection, beat alignment, tempo mapping); tempo detection also lives inside Step 82's library spec. No change. |
| 266 | Automatic instrument transcription | BETTER (PARTIAL) | Transcription — per-instrument note parts recovered from a recording — is the application layer over polyphonic conversion (doc 267, below) plus instrument recognition (Step 168, Part 8); the transcription layer itself exists nowhere, so this attaches to the step this Part creates for the conversion core. **Step 175 — enhancement (research tier):** automatic multi-instrument transcription over the polyphonic conversion engine, consuming Step 168's recognition. No new number. Model-dependent. |
| 267 | Polyphonic audio-to-MIDI conversion | DIFFERENT | **Step 85** is audio-to-MIDI conversion as a utility — the basic/pitch-tracked case. Reliable *polyphonic* conversion (many simultaneous notes, held chords, overlapping partials) is the research-grade problem and a system of its own. → **Step 175**, with Step 85 remaining the basic conversion. Model-dependent. |
| 268 | Chord progression analysis | SAME | Already **Step 73** — chord work is its stated spec (same ground as doc 262 above and Part 4 doc 110). No change. |
| 269 | Musical arrangement intelligence | SAME | Already **Step 80** — Arrangement Intelligence, with arrangement *suggestions* in Step 73 (Part 4, doc 109 mapped SAME across both). No change. |
| 270 | Adaptive composition assistant | BETTER (PARTIAL) | **Step 73** suggests chords/melodies/arrangements generically; an *adaptive* assistant that learns the user's own style from their projects is a personalization layer it does not specify. **Step 73 — enhancement (research tier):** adaptive composition (style learning from the user's material). No new number. Model-dependent. Composition-scoped counterpart of doc 286. |

**§2 counts: SAME 4 · BETTER 5 · DIFFERENT 1** — the DIFFERENT item takes new step **175**.

## §3 Advanced studio technology (doc 271–280)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 271 | Plugin network processing | DIFFERENT | **Step 112** distributes Fusion's *own engine* processing across machines, and **Step 164** (Part 8) moves audio *streams* over the network; running *hosted third-party plugins* on network nodes (remote plugin servers feeding the local session) is a different system — it lives in the plugin architecture, not the engine graph or the streaming layer. → **Step 176**. Pure engineering; no trained models. |
| 272 | External DSP hardware support | DIFFERENT | **Step 86** passes *audio* through outboard gear (hardware inserts); external *DSP* hardware — accelerator cards/boxes that run processing (UAD-style) — is a different integration: the hardware computes, Fusion hosts. → **Step 177**. Boundary with Step 86 stated in Flags. Pure engineering, vendor-driver dependent. |
| 273 | Distributed rendering | BETTER (PARTIAL) | Rendering is Step 52's (with its Part 6 background-rendering enhancement); distribution across machines is Step 112's territory, specified there for real-time processing. **Step 112 — enhancement (research tier):** distributed *offline* rendering alongside distributed processing, consumed by Step 52's render path. No new number. |
| 274 | Advanced audio networking | SAME | Already **Step 164** — Audio Network Integration (Part 8, EXPANSION-206-250 doc 231: networked audio workflows), with Dante as Step 165 riding on it. This is that system restated in this document's vocabulary. No change. |
| 275 | Multi-room studio synchronization | BETTER (PARTIAL) | **Step 119** synchronizes sessions across *studios* (separate sites); synchronizing *rooms inside one facility* (tracking room ↔ control room ↔ booth, sample-aligned) is the same system at a scope it does not name. **Step 119 — enhancement (research tier):** multi-room (single-facility) synchronization. No new number. |
| 276 | Remote recording sessions | DIFFERENT | Collaboration (101), sharing (120), and sync (119) move *sessions and files* between people; capturing a *live remote performance into the local session* (the Source-Connect workflow) does not exist. → **Step 178**, built on Steps 119/120. Pure engineering (streaming + latency management). |
| 277 | Automated studio calibration | DIFFERENT | No calibration system exists: Step 115 diagnoses the engine and **Step 151** (Part 8) analyzes room-response measurements — but *automatically correcting* the monitoring chain from those measurements (speaker/room calibration) is its own system, consuming Step 151's analysis. → **Step 179**. Measurement DSP — buildable without trained models. |
| 278 | Advanced control-surface protocols | BETTER (PARTIAL) | **Step 91** covers control-surface support with Part 6/7 mapping enhancements; deep proprietary *protocols* (full MCU/HUI-class integration, beyond mapping) extend it rather than starting a second surface system. **Step 91 — enhancement (research tier):** advanced control-surface protocol support. No new number. Flag: individual protocols may carry their own licensing (e.g. Avid's EuCon), judged per protocol when reached. |
| 279 | Hardware synthesizer integration | BETTER (PARTIAL) | **Step 88** routes external instruments (audio/MIDI in and out); *integration* — patch management, parameter control, and total recall of a hardware synth inside the session — goes beyond routing. **Step 88 — enhancement (research tier):** hardware synthesizer integration (patch/parameter management + session recall). No new number. |
| 280 | Professional broadcast audio workflows | DIFFERENT | Broadcast delivery — broadcast loudness standards as a workflow, broadcast file/deliverable formats, station-style QC and handoff — is a distinct professional workflow; it *consumes* Step 71's loudness engine and Step 52's export but is not specified in either. → **Step 180**. Standards/DSP work — buildable without trained models. |

**§3 counts: SAME 1 · BETTER 4 · DIFFERENT 5** — the 5 DIFFERENT items take new steps **176–180**.

## §4 Advanced AI engineering (doc 281–290)

All ten are intelligence layers over AI/analysis steps that already exist, so this section creates no new steps — the pattern Part 7 §1 established, at larger scale. The standing model-dependent flag (Flags) covers the whole section.

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 281 | AI mixing diagnostics | BETTER (PARTIAL) | **Step 74** suggests fixes; **Step 78** finds *session* problems. A dedicated *mix* diagnostic report (what is wrong with this mix, separated from the suggestions that follow) is a layer Step 74 does not specify. **Step 74 — enhancement (research tier):** mixing diagnostics reporting. No new number. |
| 282 | AI mastering quality prediction | BETTER (PARTIAL) | **Step 75** suggests mastering adjustments and carries Part 7's QC-gate enhancement (pass/fail checks); *predicting* the resulting quality (scoring a master before/after, forecasting problems) extends it. **Step 75 — enhancement (research tier, extends the QC item; shared step with doc 260).** No new number. |
| 283 | AI vocal performance analysis | BETTER (PARTIAL) | **Step 67** *processes* vocals (with its AI enhancement making the processing decisions) and **Step 104** aligns takes; analyzing the *performance itself* (pitch/timing/expression quality of the singing) is the input layer both would consume. **Step 67 — enhancement (research tier):** AI vocal performance analysis, feeding Steps 67/104. No new number. |
| 284 | Intelligent arrangement correction | BETTER (PARTIAL) | **Step 80** *suggests* arrangement changes (and doc 261 above adds its pattern recognition); *correcting* — applying the fix, with the user's approval — is the step from advice to action that its scope does not include. **Step 80 — enhancement (research tier):** arrangement correction (approved, applied fixes). No new number. |
| 285 | AI sound-design generation | SAME | Already **Step 77** — AI Sound Designer: "create original sound presets and textures" is its Part 2 spec. Generation *is* the step. No change. |
| 286 | Personalized production assistant | BETTER (PARTIAL) | **Step 107** is the natural-language front-end with Part 7's explain/teach enhancement; a *personalized* assistant — one that learns this user's preferences, habits, and history across the whole production — is a user-model layer over it. **Step 107 — enhancement (research tier):** personalization (user model) for the assistant. No new number. Production-wide counterpart of doc 270. |
| 287 | Automated session cleanup | BETTER (PARTIAL) | **Step 78** *finds* the problems (missing material, clipping, routing); automatically *cleaning* — removing unused material, consolidating, reclaiming the session, with approval — is action on those findings, and pairs with Step 50's media-collection enhancement. **Step 78 — enhancement (research tier):** automated session cleanup actions. No new number. Largely rules-based; the least model-dependent item in this section. |
| 288 | AI workflow recommendation engine | BETTER (PARTIAL) | **Step 144** *executes* automated workflows; *recommending* which workflows a user should automate (from observing their work) is the advisory layer over it. **Step 144 — enhancement (research tier):** workflow recommendation engine. No new number. |
| 289 | Natural-language audio editing | BETTER (PARTIAL) | **Step 107** takes natural-language *commands* that drive the app; editing *audio itself* by description ("take the hum out of the second verse") routes language to the editing/restoration tools (Steps 57/65/66), which is a deeper integration than command execution. **Step 107 — enhancement (research tier, extends the command item):** natural-language audio editing. No new number. |
| 290 | AI production quality assurance | BETTER (PARTIAL) | **Step 146** benchmarks the engine's audio quality objectively and **Step 126** certifies; AI *evaluation of production output* (does this finished production meet the bar, and why not) is a judgement layer over those measurements. **Step 146 — enhancement (research tier):** AI production QA evaluation. No new number. |

**§4 counts: SAME 1 · BETTER 9**

## §5 Advanced commercial capabilities (doc 291–300)

| Doc # | Item | Verdict | Disposition |
|---|---|---|---|
| 291 | Professional studio management | BETTER (PARTIAL) | **Step 123** manages studio *accounts* and **Step 121** manages *teams*; running the studio as a business (the management layer over accounts/teams) is broader than either but is an extension of that pair, not a separate commercial platform. **Step 123 — enhancement (research tier):** professional studio management scope, paired with Step 121. No new number. |
| 292 | Multi-user licensing | SAME | Already **Step 110** — License Management (activation + subscription); multi-user/seat licensing is a licensing model inside it, with the seats themselves administered through Steps 121/123. No change. |
| 293 | Secure project collaboration | SAME | Already covered by **Step 101** (Studio Collaboration, with its Part 4 cloud-hosted enhancement) delivered through **Step 120** (Secure Project Sharing — permissions, expiring links, encrypted transfer). No change. |
| 294 | Studio asset management | DIFFERENT | **Step 82** is the *creative* library (sounds a producer browses) and **Step 145** manages *sessions*; managing a studio's whole asset estate — libraries, presets, projects, and licences as administered inventory across a facility — does not exist. → **Step 181**. Pure engineering. |
| 295 | Cloud rendering | BETTER (PARTIAL) | Rendering distribution is the **Step 112 — enhancement** (doc 273, above); running those render nodes *as a cloud service* is a deployment of that enhancement on **Step 106**'s cloud infrastructure, not a second rendering system. **Step 112 — enhancement (research tier, extends doc 273's item):** cloud-hosted render nodes. No new number. |
| 296 | Sample marketplace infrastructure | SAME | Already **Step 108** — the Sound Library Marketplace's Part 3 scope is sounds **and presets**, infrastructure included (Part 4, doc 140 mapped SAME on the same ground). No change. Its storefront-infrastructure flag stands. |
| 297 | Plugin developer SDK | DIFFERENT | Fusion *hosts* third-party plugins (VST3/AU); an SDK for developers to build *Fusion-native* plugins does not exist and is a platform commitment of its own. → **Step 182**. Pure engineering. Pairs with Step 183: the SDK is the plugin surface, the framework is everything else. |
| 298 | Third-party extension framework | DIFFERENT | No extension system exists beyond plugin hosting: third-party extensions to the app itself (workflows, views, integrations) have no framework to build on. → **Step 183**, consuming Step 182's developer-platform groundwork. Pure engineering. |
| 299 | Professional certification testing | SAME | Already **Step 126** — Security & Stability Certification, fed by Step 53's regression suites and Step 146's benchmarks. Certification *testing* is that step's method. No change. |
| 300 | Enterprise release management | BETTER (PARTIAL) | **Step 171** (Part 8) deploys and administers Fusion across an enterprise — bulk installation, central administration, policy; *release management* at that scale (staged rollouts, release channels, rollback control over those deployments) extends it rather than starting a second enterprise system, and is distinct from Step 102, which engineers releases of the product itself. **Step 171 — enhancement (research tier):** enterprise release management. No new number. This is EXPANSION-206-250 doc 250's item seen from the release side — mapped once: there as the step, here as its extension. |

**§5 counts: SAME 4 · BETTER 3 · DIFFERENT 3** — the 3 DIFFERENT items take new steps **181–183**.

**Part 9 totals (50 items): SAME 13 · BETTER 24 · DIFFERENT 12** — the 12 DIFFERENT items take new steps **172–183**.

## Part 9 flags

1. **Numbering collision (eighth one):** RESEARCH-251-300.md's 251–300 are its own numbering, mapped here by meaning. Its "Step 300" is not our Step 300 — in ours, the roadmap's final step is now 183.
2. **MODEL-DEPENDENT — the standing flag, applied once for the whole Part:** most neural/AI items here cannot be delivered as pure JUCE DSP; they need trained models that do not exist in this codebase, and each begins with a model selection/integration decision (the Part 2 flag on Steps 66/76, extended in Part 7 to 136/137). Model-dependent in this Part: doc 251 (the engine hosts models; the models themselves are external), 252, 253, 255 (matching quality), 257, 261 (audio input), 263, 266, 267, 270, 283, 285 (already Step 77's standing position), 286, 288, 289, 290, and the suggestion quality of 281/282/284. **Buildable without trained models (pure DSP/engineering/standards work):** doc 254, 256 (rules + measurements), 258, 259 (mathematical psychoacoustics), 260, 264 (statistical pattern extraction), 265, 268 (theory analysis over MIDI/converted data), 271–280, 287 (largely rules-based), and 291–300.
3. **Step 172 is the unlock for the model-dependent tier:** the neural engine is scheduled first among this Part's new steps because Steps 66/76/136/137 and most of §1/§2/§4 above have nowhere to run a model until it exists. It does not jump the queue: like everything in this Part it sits behind the release baseline.
4. **Boundaries, stated once:** Step 176 (plugins on network nodes) vs Step 112 (Fusion's own processing distributed) vs Step 164 (audio streams networked) — one distributed-processing step, one streaming step, one plugin-network step. Step 177 (external DSP *computes*) vs Step 86 (external gear *passes audio*). Step 181 (studio asset *estate*) vs Step 82 (creative library) vs Step 145 (sessions). Steps 182/183 (developer platform) vs Step 93 (sandboxing what already runs) — the SDK creates new trust surface, so 182/183 sequence *after* 93's isolation exists.
5. **Research tier ≠ commitment to build in this order:** the closure rule (below) governs. This Part defines what the research tier *contains* if Gary directs work there; the expected mode after Step 183 remains the baseline — real sessions, fixes, producer-driven needs.

---

# Master roadmap (full ordered sequence)

**Existing steps 1–55 stand as-is.** Enhancements attach inline; new steps follow the Step 56 gate.

- Steps 1–16 — core completion sequence (playback, transport, tracks, mixer, MIDI playback, piano roll, instruments, plugins, effects, automation, clip editing, projects, export, mastering, interface, build config). *Enhancements: Step 1 high-quality resampling; Step 11 split-at-playhead + batch fades.*
- Steps 17–28 — production engines (routing, filter, metering foundations, timeline system, recording hardening, integration adoption).
- Steps 29–35 — effects: 29 Filter · 30 Modulation · 31 Gate & Expander · 32 Saturation *(enhancement: oversampling)* · 33 Limiter *(enhancement: true-peak)* · 34 Metering *(enhancement: true-peak + gated LUFS)* · 35 Effects Rack *(enhancement: thread-safe swaps, with Steps 8/56)*.
- Steps 36–45 — 36 Audio Routing · 37 Automation *(enhancement: AutomationPlayer, plugin-parameter lanes, modes UI support, persistence, sample-accurate playback)* · 38 MIDI Routing · 39 Piano Roll Advanced *(enhancement: editable velocity/expression lane)* · 40 Virtual Instrument Rack *(enhancement: multitimbral hosting, with Step 48)* · 41 Sampler · 42 Drum Sequencer *(enhancement: pattern generation, groove templates, humanization)* · 43 Advanced Recording · 44 Comping *(enhancement: comp rendering, with Step 49)* · 45 Time Stretch & Pitch *(enhancement: real pitch-preserving stretch — "Elastic Audio")*.
- Steps 46–53 — integration phase. *Enhancements: Step 47 pre/post-fader sends; Step 49 MultitrackRecorder + punch/loop wiring + interrupted-take recovery; Step 50 PluginSessionRestorer + live crash recovery + cross-platform verification; Step 51 interface adoption + command registry; Step 52 MP3 encoder, dither + sample-rate conversion, selected-range export, full mastering chain.*
- Step 54 — FusionSynth + BuiltinSounds (instruments & starter kit). Step 55 — Pro Tools graphics pass.
- I/O Setup (IOConfiguration + IOSetupDialog, post-53). *Enhancement: IOPathResolver + engine consumption of named paths.*
- **Step 56 — Fix-first architecture pass (GATE).** Correct FusionAudioGraph's `setProcessor` restriction; connect the existing engines into the graph / make it the real audio path; thread-safety hardening (real-time-safe effect-chain and coefficient swaps, lock-free waveform handoff, MIDI scheduling drift fix). Nothing below starts until 56 is verified.
- Step 57 — Edit Modes & Smart Tool System (Slip / Shuffle / Spot / Grid).
- Step 58 — Undo/Redo History System.
- Step 59 — Automation Modes (Read / Write / Touch / Latch).
- Step 60 — Playlist Management (audio + MIDI track playlists).
- Step 61 — VCA Groups & Track Grouping.
- Step 62 — Track Freeze and Commit.
- Step 63 — Beat Detective & Tempo Mapping (transient detection, beat alignment).
- Step 64 — Session Templates.
- Step 65 — Spectral Audio Editing.
- Step 66 — AI Audio Restoration.
- Step 67 — Vocal Production Suite (graphical pitch correction, formant, vibrato, doubling, harmony generation).
- Step 68 — Advanced Sidechain Engine.
- Step 69 — Parallel Processing Framework.
- Step 70 — Multiband Processing Framework.
- Step 71 — Master Bus Analyzer (frequency / phase / stereo / loudness).
- Step 72 — Reference Track Comparison.
- Step 73 — AI Composition Assistant.
- Step 74 — AI Mixing Engineer.
- Step 75 — AI Mastering Engineer.
- Step 76 — Automatic Track Separation.
- Step 77 — AI Sound Designer.
- Step 78 — Intelligent Session Assistant.
- Step 79 — Mix Translation Analyzer.
- Step 80 — Arrangement Intelligence.
- Step 81 — Automatic Session Documentation.
- Step 82 — Advanced Sample Library (tags, auditioning, search, tempo detection).
- Step 83 — Orchestration Engine.
- Step 84 — MIDI Effects & Arpeggiator System.
- Step 85 — Audio-to-MIDI Conversion.
- Step 86 — Hardware Insert Support.
- Step 87 — MIDI Clock Synchronization.
- Step 88 — External Instrument Routing.
- Step 89 — Video & Timecode Support.
- Step 90 — Surround & Dolby Atmos Workflows (Atmos conditional on Dolby licensing).
- Step 91 — Control Surface Support.
- Step 92 — ARA 2 Integration (conditional on Celemony SDK agreement).
- Step 93 — Plugin Sandboxing.
- Step 94 — Multi-Core Plugin Processing.
- Step 95 — Plugin Delay Compensation.
- Step 96 — Audio Dropout Detection.
- Step 97 — Media Relinking & Missing-File Recovery.
- Step 98 — Session Version History.
- Step 99 — Double-Precision Processing Option.
- Step 100 — Project Interchange.
- Step 101 — Studio Collaboration.
- Step 102 — Professional Release Testing.
- Step 103 — Audio Engine Intelligence (automatic latency and buffer optimization).
- Step 104 — Advanced Vocal Alignment.
- Step 105 — Live Performance Mode.
- Step 106 — Cloud Project Backup.
- Step 107 — AI Audio Assistant (natural-language production commands).
- Step 108 — Sound Library Marketplace (depends on Step 82; needs an account/storefront decision).
- Step 109 — Accessibility System (keyboard shortcuts, screen-reader support).
- Step 110 — License Management (product activation and subscription management; depends on a product/pricing decision not yet made).
- Step 111 — STUDIO Workspace (samples / presets / plugins / projects hub + AI production assistant front-end; see Part 3 workspace mapping).
- Step 112 — Distributed Audio Processing (networked processing across machines; distinct from Step 94's on-machine multi-core).
- Step 113 — Advanced Phase Alignment.
- Step 114 — Multichannel Audio Routing (general multichannel paths; the routing foundation under Step 90's surround workflow).
- Step 115 — Audio Engine Diagnostics.
- Step 116 — Real-Time Performance Monitoring (live in-app CPU/thread/load readouts).
- Step 117 — Transient Shaping (attack/sustain dynamics; detection stays Step 63).
- Step 118 — Nonlinear Audio Editing.
- Step 119 — Multi-Studio Synchronization.
- Step 120 — Secure Project Sharing (permissions, expiring links, encrypted transfer).
- Step 121 — Studio Team Management (teams, roles, seats).
- Step 122 — Plugin Marketplace Integration (depends on storefront infrastructure, like Step 108).
- Step 123 — Studio Account Management (organisation accounts; pairs with Step 121).
- Step 124 — Customer Support Diagnostics (support bundles from logs/state).
- Step 125 — macOS Release Engineering — **DEFERRED** under Gary's "just PC for now" decision (2026-12-07); assigned, not active, until he lifts it.
- Step 126 — Security & Stability Certification.
- Step 127 — Professional Studio Release Candidate (a release candidate validated with real studio sessions).
- Part 5 (Windows) enhancements, no new numbers: **AudioEngine device layer** (Fusion-owned Windows audio-device manager; ASIO enable + optimization — SDK-gated; WASAPI shared/exclusive modes); **Step 50** (Windows minidump crash reporting, extending the crash-recovery enhancement, feeding Step 124); **Step 94** (Windows multi-core thread optimization — MMCSS + thread assignment); **Step 102** (Windows installer & packaging detail, extending the release-engineering enhancement). Windows plugin compatibility testing is SAME (Step 53 + PluginHost enhancements).
- Step 128 — Focusrite Scarlett Integration (Windows; **HARDWARE-GATED** — no Focusrite device or driver exists on Odyssey yet; rides on the AudioEngine ASIO enhancement).
- Step 129 — Windows MIDI Device Management (device discovery, hot-plug handling, per-device persistence).
- Step 130 — GPU-Accelerated Visual Rendering.
- Part 6 (Windows systems + capabilities) enhancements, no new numbers: **AudioEngine device layer** (ASIO control-panel access; session-preserving driver/device switching — both extending Part 5's device items; ASIO stays SDK-gated); **Step 50** (automatic session backup rotation/retention; automatic project media collection); **Step 52** (background rendering with progress); **PluginHost** (tested-version compatibility database; plugin preset management); **Step 91** (generic MIDI controller mapping / MIDI-learn); **Step 94** (Windows power-management optimization, extending the MMCSS item); **Step 106** (portable, self-contained backup bundles); **Step 109** (customizable keyboard shortcut manager, over the Step 51 command registry); **Step 130** (high-DPI configuration/verification); **Step 49** (drag-and-drop import); **I/O Setup** (loopback paths, inside the named-path consumption enhancement); **Timeline/Waveform** (background peak generation). SAME in Part 6: GPU waveform rendering (Step 130), hardware performance monitor (Steps 116 + 96), file browser with previews and large library indexing (Step 82).
- Step 131 — Multi-Interface Audio Support (manage multiple audio devices).
- Step 132 — Large Project Management (hundreds of tracks and clips staying responsive).
- Step 133 — Multiple Monitor Support (detachable windows across displays).
- Step 134 — Touchscreen Support (touch input system, multi-touch faders/gestures).
- Step 135 — Customizable Workspace Layouts (user-arranged, persisted layouts).
- Part 7 (advanced systems) enhancements, no new numbers: **Step 113** (AI phase analysis + suggested corrections); **Step 71** (project-wide loudness consistency analysis, on Step 34's measurement foundation); **Step 63** (transient classification + timing analysis); **Step 65** (automatic frequency-conflict/resonance detection); **Step 107** (explain/teach mode — the AI Production Coach); **Step 75** (mastering QC gate, consumed by Step 52's export); **Step 49** (large-scale take organization); **Step 91** (intelligent/automatic controller mapping, extending the MIDI-learn item); **Step 64** (professional studio template library); **Step 115** (Windows driver/device-level diagnostics, on the AudioEngine device layer). SAME in Part 7: AI mix/EQ/compressor assistants, beat generation, harmony engine (Steps 74/42/73), AI vocal producer (Step 67 + its AI enhancement), arrangement analyst (Step 80), track groups (Steps 61/132), reference mixing (Step 72), session health monitor (Steps 78/97), multi-monitor studio (Step 133), remote collaboration (Steps 101/120), plugin regression testing (Step 53 enhancement).
- Step 136 — AI Sound Matching (content-based similarity search over the Step 82 library; model-dependent).
- Step 137 — AI Genre Analyzer (musical-characteristic classification; model-dependent).
- Step 138 — Intelligent Bus Routing (automatic routing suggestions).
- Step 139 — Dynamic Plugin Chains (save/recall whole processing chains as one unit).
- Step 140 — Studio Recall System (snapshot/recall of the complete studio configuration; consumes the Step 50 plugin restoration and Step 135 layouts).
- Step 141 — Audio Fingerprinting & Duplicate Detection.
- Step 142 — Project Compatibility Checker (reports unsupported session elements before the fact).
- Step 143 — Universal Sound Browser (one search across samples, presets, instruments, plugins; on Steps 82/111/136).
- Step 144 — AI Studio Workflow Automation (chained actions and event-triggered routines over the Step 51 command registry).
- Step 145 — Universal Production Session Manager (session lifecycle across productions; on Steps 50/98/106).
- Step 146 — Advanced Audio Quality Benchmarking (measured fidelity of the engine's own processing; feeds Step 126 certification).
- Step 147 — Intelligent Project Optimization (project-level analysis and optimization; engine-side optimization stays Step 103).
- Part 8 (advanced expansion) enhancements, no new numbers: **Step 71** (clarity analysis view — masking/congestion — on Step 74's masking analysis); **Step 41** (advanced sampling engine: velocity layers, round-robin, per-zone envelope/filter, mappings consumed from Step 159); **Step 114** (engine-level channel configurations — graph, mixer, and meters operate in the routed configuration end-to-end); **Step 90** (advanced surround panning over Steps 114/162 paths); **Step 107** (music-theory explanation and idea suggestion in the teach mode, drawing on Step 73 — extends the Part 7 teach-mode item); **Step 144** (agentic execution: AI-proposed workflows over the Step 51 command registry, executed only after explicit user approval). SAME in Part 8: intelligent phase correction (Step 113 + its Part 7 enhancement), automatic resonance detection (Step 65 enhancement), dynamic range intelligence (Steps 34/71 enhancements), mix translation prediction (Step 79), AI preset designer (Step 77), SMPTE synchronization (Step 89), AI song structure analyzer (Step 80), AI arrangement generator (Step 73), AI mixing automation (Step 74), AI mastering analysis (Step 75 + its QC-gate enhancement), AI vocal harmony designer (Step 67 + its AI enhancement), AI drum humanization (Step 42 enhancement), studio licensing and activation (Step 110), professional sample and preset marketplace (Step 108), collaborative production workspace (Steps 101/120).
- Step 148 — AI Audio Forensics (systematic defect detection and forensic reporting on recordings; model-dependent).
- Step 149 — Intelligent Noise Classification (identifies noise sources; feeds Step 66 restoration; model-dependent).
- Step 150 — Automatic Microphone Analysis (evaluates recording/microphone characteristics from audio; model-dependent).
- Step 151 — Acoustic Room Analysis (room-response measurement analysis: decay, modes, problem frequencies).
- Step 152 — AI Microphone Placement Assistant (placement suggestions from Steps 150/151 analysis; model-dependent).
- Step 153 — Modular Synthesizer Engine (patchable modular architecture on the Step 40/48/54 instrument path).
- Step 154 — Granular Synthesis Engine.
- Step 155 — Wavetable Synthesis Engine.
- Step 156 — FM Synthesis Engine.
- Step 157 — Physical Modeling Synthesis.
- Step 158 — Spectral Synthesis (frequency-domain additive/resynthesis; distinct from Step 65 spectral editing).
- Step 159 — Multisample Instrument Designer (authoring tool: key/velocity mapping into playable instruments for the Step 41 engine and Step 82 library).
- Step 160 — Procedural Sound Generation (parameterized algorithmic sound/texture generation; generative production, distinct from the playable synthesis engines 153–158).
- Step 161 — Immersive Audio Renderer (renders objects/channels to speaker layouts with downmix; the engine under Step 90's workflow, fed by Steps 114/162).
- Step 162 — Object-Based Audio Routing (sounds routed as positioned objects; feeds Step 161).
- Step 163 — Binaural Monitoring (HRTF headphone rendering of spatial mixes; the headphone side of Step 161).
- Step 164 — Audio Network Integration (networked audio streams between devices/rooms; the foundation under Step 165; distinct from Step 112's distributed processing).
- Step 165 — Dante Integration (**Audinate-proprietary:** integration through Audinate's supported paths only — Dante Virtual Soundcard / device drivers as ordinary audio devices; the Dante protocol is not implemented).
- Step 166 — MIDI 2.0 Support (**standards/JUCE-dependent:** JUCE's MIDI 2.0/UMP support is limited and evolving; extends Steps 129/38).
- Step 167 — OSC Integration (Open Sound Control for external production software; gives Steps 107/144 an external surface).
- Step 168 — AI Instrument Recognition (identifies instruments in recordings; model-dependent).
- Step 169 — AI Sound Replacement (detect a sound, suggest and swap in a replacement; on Steps 136/82; model-dependent on its detection side).
- Step 170 — Studio Hardware Compatibility Database (tested interfaces/controllers/surfaces with known-good configurations; feeds Steps 91/128/129 and Step 124's support bundles).
- Step 171 — Enterprise Studio Deployment & Administration (bulk installation, central administration, policy; on Steps 110/121/123). *Enhancement (Part 9, research tier): enterprise release management — staged rollouts, release channels, rollback control.*
- Part 9 (RESEARCH TIER — advanced research, doc numbering 251–300) enhancements, no new numbers, all scheduled after the release baseline: **Step 76** (real-time separation mode, on Step 172); **Step 147** (adaptive quality optimization, driven by Step 146); **Step 71** (psychoacoustic analysis); **Step 75** (perceptual loudness optimization; mastering quality prediction); **Step 80** (musical pattern recognition; arrangement correction); **Step 85** (melody recognition from recordings); **Step 42** (rhythmic pattern learning); **Step 175** (automatic multi-instrument transcription, over the step itself, consuming Step 168); **Step 73** (adaptive composition); **Step 112** (distributed offline rendering; cloud-hosted render nodes on Step 106); **Step 119** (multi-room synchronization); **Step 91** (advanced control-surface protocols — per-protocol licensing judged when reached); **Step 88** (hardware synthesizer integration: patch/parameter management + recall); **Step 74** (mixing diagnostics reporting); **Step 67** (AI vocal performance analysis, feeding Steps 67/104); **Step 107** (assistant personalization / user model; natural-language audio editing); **Step 78** (automated session cleanup actions); **Step 144** (workflow recommendation engine); **Step 146** (AI production QA evaluation); **Step 123** (professional studio management scope, paired with Step 121); **Step 171** (enterprise release management, above). SAME in Part 9: neural restoration (Step 66), phase-coherence analysis (Step 113 + its AI enhancement), intelligent fingerprinting (Step 141), harmonic structure + chord progression analysis (Step 73), tempo detection (Step 63), arrangement intelligence (Steps 80/73), AI sound-design generation (Step 77), advanced audio networking (Step 164, with Dante at Step 165), multi-user licensing (Step 110), secure project collaboration (Steps 101/120), sample marketplace infrastructure (Step 108), certification testing (Step 126).
- Step 172 — Neural Audio Processing Engine (the model-hosting platform the model-dependent steps ride on; RESEARCH TIER).
- Step 173 — Neural Reverberation Modeling (learned reverb; model-dependent; RESEARCH TIER).
- Step 174 — Physical Acoustic Simulation (algorithmic space simulation; distinct from Step 157's instrument physical modeling; RESEARCH TIER).
- Step 175 — Polyphonic Audio-to-MIDI Conversion (research-grade conversion; Step 85 remains the basic conversion; model-dependent; RESEARCH TIER).
- Step 176 — Plugin Network Processing (hosted plugins running on network nodes; distinct from Step 112's distributed engine processing and Step 164's audio streaming; RESEARCH TIER).
- Step 177 — External DSP Hardware Support (accelerator hardware computes, Fusion hosts; distinct from Step 86's audio pass-through inserts; RESEARCH TIER).
- Step 178 — Remote Recording Sessions (live remote performance captured into the local session; on Steps 119/120; RESEARCH TIER).
- Step 179 — Automated Studio Calibration (measure and correct the monitoring chain; consumes Step 151's room analysis; RESEARCH TIER).
- Step 180 — Professional Broadcast Audio Workflows (broadcast standards, deliverables, QC; consumes Steps 71/52; RESEARCH TIER).
- Step 181 — Studio Asset Management (the studio's whole asset estate as administered inventory; distinct from Steps 82/145; RESEARCH TIER).
- Step 182 — Plugin Developer SDK (Fusion-native plugin development platform; sequences after Step 93's sandboxing; RESEARCH TIER).
- Step 183 — Third-Party Extension Framework (app extensions beyond plugins; on Step 182; RESEARCH TIER).

**THE ROADMAP IS CLOSED AT STEP 183.** It first closed at Step 127 (Part 4, "The roadmap is CLOSED — the baseline rule"); Steps 128–130 (Part 5), Steps 131–135 (Part 6), Steps 136–147 (Part 7), Steps 148–171 (Part 8), and Steps 172–183 (Part 9) are Gary-directed extensions — he sent WINDOWS-SPEC.md, WINDOWS-STEPS-2.md, ADVANCED-SYSTEMS.md, EXPANSION-206-250.md, and RESEARCH-251-300.md himself — and **no further extension happens without Gary's word**. Part 7 reaffirmed the closure at Step 147 on ADVANCED-SYSTEMS.md's own recommendation to stop; EXPANSION-206-250.md, sent by Gary after that reaffirmation, extends the roadmap once more by his word, and its own closing advice — engineering execution over more lists: compile the Windows application, connect the audio systems, prove recording, playback, mixing, saving, and exporting work reliably — is the strongest statement yet that the baseline is the expected mode from here. Part 9's steps (172–183) are the **research tier**: they sit after the release baseline in priority and displace nothing in the standing milestone (Step 56's gate, the ACTIVE Integration and Completion Phase, the Step 127 release candidate, then the baseline). After Step 183, establish the release-quality baseline, test with real studio sessions, fix problems, and develop new capabilities only from what producers actually need — added by Gary's word under the same/better/different rule. The milestone is a DAW that reliably records, edits, mixes, saves, restores, and exports professional projects. The five long-term goals recorded in Part 8 stand above the roadmap as its **VISION** (a complete professional audio workstation; an intelligent AI production environment; a complete virtual instrument and sound-design platform; a collaborative professional studio network; a commercial Windows desktop product) — goals create no steps; the steps above are the work.
