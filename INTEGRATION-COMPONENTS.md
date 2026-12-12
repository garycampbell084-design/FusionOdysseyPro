File / component	Purpose
FusionAudioGraph	Master audio processing
AudioEngine integration	Connects to the audio hardware
AudioPlaybackEngine integration	Plays timeline clips
RecordingEngine integration	Records live audio
Mixer integration	Combines tracks and buses
PluginHost integration	Processes VST3 instruments and effects
AutomationEngine integration	Controls parameters over time
TransportController integration	Controls playback position and timing

We also need matching CMake entries and testing.
