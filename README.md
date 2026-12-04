# XR Saturate

Open-source, zero-latency multiband saturation plugin.
Windows VST3, built with JUCE 8 and CMake.

## Build in the cloud (no local compiler)

1. Create a free account at https://github.com
2. Create a new PUBLIC repository named XR-Saturate.
3. Do not add a README, licence or gitignore on GitHub.
4. On the empty repository page, click "uploading an existing file".
5. Upload everything inside this folder, including the hidden
   .github folder (enable View > Show > Hidden items in Explorer).
6. Commit the files.
7. Open the Actions tab.
8. Open "Build XR Saturate for Windows" and click Run workflow
   if it has not started.
9. When the build shows a green check, open it.
10. Download XR-Saturate-Windows-VST3 from the Artifacts section.

## Install

Extract the downloaded ZIP and copy the complete

    XR Saturate.vst3

folder into

    C:\Program Files\Common Files\VST3\

Then rescan VST3 plugins in your DAW.

## Design notes

XR Saturate is deliberately not oversampled. It reports zero latency
and retains high-frequency aliasing by design. The default Warm Tape
model uses an odd-dominant polynomial curve.

This is an original, measurement-inspired plugin. It is not a copy of
any other product and contains no proprietary source code.

## Licence

AGPL-3.0-or-later. JUCE has its own licensing terms; review them
before distributing compiled binaries.
