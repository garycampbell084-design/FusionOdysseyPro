@echo off
REM FusionDAW - Windows build (Visual Studio 2022, x64, Release)
REM Requires: Visual Studio 2022 with C++ workload, CMake, and JUCE
REM findable by CMake (find_package(JUCE CONFIG REQUIRED)).

cmake -B Builds/Windows -S . -G "Visual Studio 17 2022" -A x64

cmake --build Builds/Windows --config Release
