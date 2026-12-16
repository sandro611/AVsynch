# AudioSyncVisualizer (Windows x64 VST3 / Standalone)

A GPU-accelerated, audio-synchronized visualiser plugin built with **JUCE 8** and **OpenGL 3.2 (2-Pass GLSL)** for Windows x64 DAWs.

## Features
- **DAW Channel Selection:** Route Main Mix (L+R), Ch 1 (Left), Ch 2 (Right), Mid, Side, or Sidechain Aux (Mix / Ch 3 / Ch 4) directly into the visual engine without muting track audio.
- **14 Real-Time Audio-Reactive Visual Effects (3 Controls Each):**
  1. **Laser** – Sweeping volumetric beams synced to highs & transients.
  2. **Bezier Curve** – Multi-harmonic glowing audio-modulated waveforms.
  3. **Grains** – Procedural film grain & transient-triggered sparkle particles.
  4. **Light Leaks** – Anamorphic optical color washes pulsing with mid/bass.
  5. **Geometry** – Rotating SDF polygons & kaleidoscopic beat-scaled rings.
  6. **Clouds** – Volumetric FBM nebula animated by spectral energy.
  7. **Uploaded Image** – Load PNG/JPG/BMP images with audio-reactive zoom & UV warp.
  8. **Solarize** – Sabattier tone-curve inversion & audio-driven hue shifts.
  9. **Heat Map** – Thermal infrared palette driven by luminance & live FFT.
  10. **Depth Map DOF** – Synthetic Z-depth bokeh blur & focal shifting on bass hits.
  11. **Wireframe** – 3D perspective terrain grid displaced by live FFT bins.
  12. **Thunder** – Procedural branching lightning bolts triggered by transients.
  13. **Fire** – Rising turbulent procedural flames fueled by bass/RMS amplitude.
  14. **Ripple** – Concentric beat-triggered shockwave distortion across scene & image.

## Building Locally on Windows x64
Prerequisites: **Visual Studio 2022** (Desktop development with C++) and **CMake 3.22+**.

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel