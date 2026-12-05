# High-quality video recording on macOS

The experimental Mac build can record camera flights as MP4 videos at a fixed
output frame rate. Recording calculates the required simulation steps between
frames, so export can take longer than playback. A 60 FPS file does not mean the
simulation ran at 60 TPS or the desktop displayed 60 FPS.

## Encoder setup

Install a working FFmpeg executable beside the built application:

```sh
./tools/setup_macos_video.sh /absolute/path/to/ffmpeg
```

The setup checks that FFmpeg starts and can encode H.264 before copying it. It
does not change Homebrew packages or system libraries. Alternatively, set
`ALIEN_FFMPEG` to the absolute executable path before launching ALIEN. An explicit
path takes priority; the Mac build then checks beside its executable and finally
searches `PATH`.

## Camera and recording settings

Open **Tools > Recorder** (`Alt+V`). Add at least two waypoints at the desired
positions and zoom levels. Set their durations and the smoothing amount. The
camera pans and zooms through the 2D world.

The recording settings include:

- **Video resolution:** native view pixels, 1920 x 1080, or 3840 x 2160. Native
  pixels include Retina scaling. Fixed presets render at the selected resolution
  rather than enlarging a smaller captured image.
- **Frames per second:** the playback frame rate, independent of display FPS.
- **Bit rate:** higher rates retain more detail but produce larger files. MP4
  export uses lossy H.264 with 4:2:0 color; it is not an archival lossless export.
- **Time steps per second at 1x:** the amount of simulated evolution per second
  of video. The waypoint time-lapse multiplies this value.
- **Run simulation during flight:** advances the actual simulation during the
  recording. Turn it off for a camera flight through a paused checkpoint.

The output dimensions and camera framing remain fixed if the window is resized
during recording. The preview fits the output aspect ratio without stretching.
The encoder queues at most four pending RGB frames; the simulation and rendering
buffers consume additional memory.

## Experimental lighting on Mac

```sh
./tools/test_macos.sh --quality-gui
```

This enables GPU compute ray queries for ALIEN's existing tissue, fluid
illumination, source-light, shadow, and anti-aliasing shaders. The simulation's
**Hardware ray tracing** parameter must also be enabled. This parameter retains
its upstream name even though the experimental backend traverses a hierarchy in
compute shaders rather than using Vulkan hardware ray-query extensions.

In this mode, physics remains on Metal and lighting uses compute traversal.
The hierarchy uses GPU Morton ordering and a balanced bounding tree;
building and traversing it can still be slower than a hardware hierarchy. Its
storage has a 512 MiB limit. If the requested lighting cannot be rendered,
recording stops instead of silently encoding the raster fallback.

The quality launcher monitors its own application and encoder processes. It
stops them at 16 GiB combined footprint, elevated system memory pressure, or more
than 256 MiB of added system swap. A guard stop can lose unsaved work. These checks
reduce memory risk; they do not guarantee protection against GPU or driver faults.
The ordinary `--gui` launcher does not enable this guard or compute lighting.

## Experimental native Metal lighting

```sh
python3 tools/setup_macos_native_rt.py
./tools/test_macos.sh --native-rt-gui
```

This separate opt-in mode uses a pinned experimental MoltenVK build to expose
Metal hardware acceleration structures and ray queries. It runs the existing
hardware lighting shaders. The launcher verifies the local driver and requires
hardware support rather than falling back. The stable `--quality-gui` compute
route remains available. Native setup and validation limits are described in
[native Metal ray tracing](macos-native-ray-tracing.md).

## Reference and validation scope

The upstream [ALIEN 5 beta announcement](https://chrxh.itch.io/alien/devlog/1768096/alien-50-beta-new-genome-model-ray-tracing-and-ai-agents)
identifies tissue, glowing fluids, and light/shadow effects as ray-tracing
features. Their shader calculations are reused here. Matching an unrelated
simulation's palette or adding bloom alone does not establish visual equivalence.

The public catalog contains evolved Vortices snapshots suitable for comparison.
The exact saved world of the supplied reference video has not been identified.
Some public snapshots contain cells and energy particles but no fluid particles;
they cannot reproduce fluid clouds merely by changing the renderer.

Small-scene export and intersection checks do not establish sustained high-quality
rendering of millions of objects. With the compact rendering workspace, the
experimental native Metal backend also completed a short 2,419,611-object
camera export: 120 GPU steps, 121 frames at 1920 x 1080 / 60 FPS, and 54.40 s
recording wall time. Peak app-plus-encoder footprint was 8,210.3 MiB, with normal
memory pressure and no added swap; every frame decoded. This is offline output,
not live 60 FPS. A subsequent native camera run completed 2,400 GPU steps over
17 minutes 19 seconds, with an 8.36 GiB combined peak, normal pressure, and no
added swap. All 2,401 frames decoded, producing 40.02 seconds of 1080p/60 FPS
video. The full 2.42-million-object world evolved while the close-up camera
showed a dense region. Hour-scale runs remain open.
See [optimization measurements](macos-optimization.md#compact-rendering-workspace).

The same saved 215,379-object lighting demo has also been rendered without
advancing on NVIDIA RTX 4500 Ada and M5 Pro hardware. Three fixed 1080p views
(0.4x, 2x, and 10x zoom) produced SSIM scores of 0.993302, 0.991304, and
0.997427 against the NVIDIA images. These uncompressed stills preserve the
visible tissue, fluid glow, and detail in the sample, but differ at some pixels.
Broader scenes and matched motion still need checking. See the
[matched-image scope and metrics](macos-optimization.md#matched-nvidiamac-still-images).

Verified on the M5 Pro: a 215,379-object Vortices-based lighting demo with 8,000
added fluid particles exported 241 frames at 1920 x 1080 / 60 FPS while advancing
240 GPU steps. The recording phase took 47.80 seconds. Peak owned-process
footprint was 3.89 GiB, pressure stayed normal, and swap did not grow. This is an
offline export result, not a claim of live 60 FPS. The demo simulation and its
camera flight are saved locally alongside the MP4.

Separate short recordings verified native Retina output and 3840 x 2160 / 60 FPS,
including a window resize during each recording. All 61 frames decoded and the
simulation advanced exactly 60 steps, paused afterwards, and restored its prior
render synchronization setting. The native app and CLI build; 15 rendering
checks and 23 video checks pass. Rendering checks use Metal API and shader
validation, and include compilation of the native Vulkan hardware-ray variants.
