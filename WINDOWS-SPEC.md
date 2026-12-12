Fusion DAW — Windows PC specifications
Fusion DAW for Windows
Primary platform
Windows 10 and Windows 11, 64-bit.
Component	Technology
Programming	C++
Framework	JUCE
Build system	CMake
IDE	Visual Studio / VS Code
Audio drivers	ASIO, WASAPI
Plugin hosting	VST3
Audio processing	64-bit floating point
Interface	Native Windows desktop
Export	WAV, FLAC, MP3
Project storage	Local SSD
Additional Windows-specific development
These are important additions to the roadmap:
Step	Windows feature
151	Windows audio-device manager
152	ASIO driver optimization
153	WASAPI shared and exclusive modes
154	Focusrite Scarlett integration
155	Windows MIDI device management
156	Windows multi-core optimization
157	GPU-accelerated visual rendering
158	Windows plugin compatibility testing
159	Windows crash reporting and recovery
160	Windows installer and application packaging
Windows application layout
12
One important decision
I recommend this architecture:
- Version 1: Windows PC.
- Version 2: macOS, using the same C++ and JUCE core where practical.
- Version 3: Advanced studio collaboration and AI production features.
We'll build the Windows version first, test it with real audio hardware and plugins, and then expand.

Our immediate next coding task remains Step 46: connect the audio engines into one working Windows audio application.
