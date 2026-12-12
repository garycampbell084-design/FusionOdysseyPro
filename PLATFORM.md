# Fusion DAW — Platform Matrix and Engine Direction

(Gary's spec, pasted 2026-12-06.)

| Feature | Windows | Mac |
|---|---|---|
| Audio recording | Yes | Yes |
| VST3 | Yes | Yes |
| AU | No | Yes |
| Kontakt | Compatible VST3 | Compatible VST3/AU |
| Maschine | Compatible VST3 | Compatible VST3/AU |
| MIDI | Yes | Yes |
| Focusrite interfaces | ASIO | Core Audio |
| WAV export | Yes | Yes |
| AI production tools | Yes | Yes |

Native Instruments plugin compatibility will depend on the installed plugin version, architecture and licensing.

## Current interface

Record captures the active input channels into one 24-bit WAV file under
`Documents/FusionDAW/Recordings`. Stop flushes the take; recording errors and
device interruptions are reported in the status bar. Takes are not yet added
to tracks or the arrangement, and timeline playback is not connected.

The arrangement model supports region metadata but is not yet connected to
project playback. Build the recording tests with `FUSION_BUILD_TESTS=ON`.

## Engine direction

Build the professional audio engine so it can handle 100+ tracks, multiple simultaneous instruments, low-latency recording, MIDI, automation, and real-time effects. Design the engine for scalable performance rather than promise a fixed track limit.

## Project principle

One Fusion DAW project, one shared interface, and separate Windows and Mac builds.
