#!/bin/bash
# FusionDAW - Mac build (Xcode, Release)
# Requires: Xcode, CMake, and JUCE findable by CMake
# (find_package(JUCE CONFIG REQUIRED)).

cmake -B Builds/Mac -S . -G Xcode

cmake --build Builds/Mac --config Release
