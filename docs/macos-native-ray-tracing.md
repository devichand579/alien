# Experimental native Metal ray tracing

The Mac build can use ALIEN's existing hardware ray-query renderer through a
pinned experimental MoltenVK build. This uses Metal acceleration structures and
ray queries instead of the compute hierarchy enabled by `--quality-gui`. Physics
continues to run on the Metal simulation engine. Tissue, fluids, source lighting,
shadows, and anti-aliasing retain ALIEN's existing shading model.

The driver comes from the open upstream [MoltenVK ray-tracing PR #2771](https://github.com/KhronosGroup/MoltenVK/pull/2771).
It is an opt-in experiment, not the stable MoltenVK release. Verification so far
covers an M5 Pro with 24 GiB unified memory on macOS 26.5.1; other Mac models and
OS versions have not been validated here.

## Setup and launch

From the repository root:

```sh
python3 tools/setup_macos_native_rt.py
./tools/test_macos.sh --native-rt-gui
```

The setup requires Python 3.12 or newer and the GitHub CLI (`gh`) with access to
public Actions artifacts. It downloads the macOS artifact from upstream workflow
run `43993323407`, for commit
`c7496b0482c1dcf349001b335207001d647b3308`. Both the tar archive and the dynamic
library must match their pinned SHA-256 digests. Extraction uses Python's data
filter, and installation is staged in a temporary directory before publication.
A local provenance manifest records the pin.

Files stay under `build-agent-deps/moltenvk-rayquery-c7496b0/`. The setup does not
replace system drivers, the stable MoltenVK dependency, or vcpkg. An existing
installation is verified rather than downloaded again. GitHub can expire CI
artifacts; the verified local installation remains usable after that happens.

Launch verifies the pin without downloading, selects the driver for that
process, and requires the renderer to detect native hardware ray-query support.
If the driver files are missing or altered, launch stops. If hardware support is
unavailable, startup reports that error rather than falling back to another
backend. Keep **Hardware ray tracing** enabled in the simulation's rendering
parameters to use the lighting effects.

The native launcher uses the same process guard as `--quality-gui`: a maximum
combined application/encoder footprint of 16 GiB, with earlier stops at elevated
system memory pressure or more than 256 MiB of added swap. Memory pressure can
stop a run below the footprint ceiling. A stop can lose unsaved work. The guard
does not establish protection against experimental GPU-driver faults.

To return to the stable compute-lighting route, start a new process with:

```sh
./tools/test_macos.sh --quality-gui
```

## Validation and current limits

The M5 Pro exposed `VK_KHR_acceleration_structure` and `VK_KHR_ray_query`, and
ALIEN enabled its existing hardware renderer. All 19 rendering tests passed with
Metal API and shader validation after adding refit and command-completion checks. The required-hardware policy rejected the
stable driver, and the launcher rejected a missing installation before starting
its child. The setup also rejected an incorrect archive hash and provenance.

A 215,379-object starting world exported 61 frames at 1920 x 1080 / 60 FPS while
advancing 60 real GPU timesteps. The native recording phase took 6.54 seconds and
peaked at 3,796.9 MiB. A paired compute-path recording took 7.21 seconds and peaked
at 3,392.1 MiB. Both kept normal memory pressure and added no swap. These are
single short offline exports, not live 60 FPS measurements; native ray tracing
used more memory in this comparison.

A paused-world camera flight zoomed from 4x through 10x to 24x to exercise
close-up tissue rendering. Both paths exported all 61 frames without advancing
physics. Native and compute export took 5.40 and 5.82 seconds, with peaks of
2,691.0 and 2,245.5 MiB. The decoded lossy videos measured 55.41 dB average PSNR
across the flight, supporting close visual agreement rather than pixel identity.
The comparison does not establish equivalence for every scene or camera.

A wide-view native-driver recording started with 806,537 objects, exported all 61 frames
at 1920 x 1080 / 60 FPS, and advanced 60 GPU steps in 12.75 seconds. Peak owned
process footprint, including encoding, was 5,919.7 MiB (5.78 GiB). The 8 GiB test
guard did not trigger; pressure stayed normal and swap did not grow. This is
still only a one-second video and a short simulation, not long-run acceptance.
Later instrumentation showed that this wide view needed no acceleration-structure
builds; it is not a hardware ray-query throughput measurement.

## Acceleration-structure updates

On the Mac native backend, the top-level structure now updates its existing
single instance after the preceding GPU build completes. The bottom-level
structure can refit when all three primitive counts and the exact active/inactive
bitmask match the previous build. Close-up activity is derived from existing
CPU upload views, including fluid exclusions and connection/triangle endpoints;
it does not download GPU geometry. Shadows-only views retain full bottom-level
builds because source-range culling can change primitive activity on the GPU.
Missing required host views, nonfinite input positions, count/mask changes, new resources,
and invalidated frames also retain full builds.

At most 31 consecutive bottom-level refits are permitted before a periodic
rebuild, limiting hierarchy degradation as objects move. Scratch allocation
covers both build and update requirements. Command-buffer completion tokens
prevent an aborted or unsubmitted recording from becoming a valid update source.
The active masks use two packed, reused bit vectors proportional to the visible
primitive count. External GPU-only geometry does not require a CPU readback just
to qualify for this optimization. These rules follow the
[Vulkan update restrictions](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBuildAccelerationStructuresKHR.html).

GPU checks compare refitted images with forced fresh builds within one RGB
level. They cover movement, active/inactive transitions, primitive-count changes,
periodic rebuilding, resource growth, empty worlds, fluid-only worlds, aborted
command recordings, and fresh completion tracking when presentation is unavailable.
The stable renderer regression groups also pass; native
refits remain scoped to the Mac backend.

A paired 61-frame paused close-up export took 5.43 seconds with the published
build and 4.18 seconds with refits. Every decoded frame was pixel-identical.
Sampled peaks were 2,524.4 and 2,763.1 MiB: this single comparison shows a speed
benefit, not a memory saving. A separate fixed-camera moving simulation advanced
60 GPU steps while exporting 61 frames. With the same update-capable resources,
forcing all 132 bottom-level and 132 top-level operations to rebuild took
6.45 seconds. The policy used 58 bottom builds / 74 updates and one top build /
131 updates, taking 5.99 seconds. Peaks were 3,356.2 and 3,347.2 MiB. These are
short single comparisons, including normal timing and allocation variation.

An instrumented dense close-up of the 806,537-object world advanced 60 GPU steps
and exported 61 frames. It traced up to 2,672 visible objects, 3,010 connections,
and 690 triangles. The policy used 23 bottom builds / 109 updates and one top
build / 131 updates. Recording took 13.33 seconds and peaked at 5,885.1 MiB.
All these checks used Metal API/shader validation, kept normal memory pressure,
and added no swap. The world population and the visible ray-query workload are
different measurements.

A longer dense-camera recording from that world completed 600 real GPU steps
in 124.53 seconds of recording time and exported 601 frames at 1920 x 1080 /
60 FPS. The policy used 211 bottom builds / 1,001 updates and one top build /
1,211 updates; the visible ray scene reached 2,699 objects, 3,039 connections,
and 690 triangles. Peak combined process footprint was 6,493.2 MiB (6.34 GiB),
with normal pressure and no added swap. This is about two minutes of wall-clock
validation and a ten-second video, not a two-minute video or hour-long
acceptance. Physics advanced throughout, and no biological operators were
disabled for these runs.

After sharing emission scratch, a tiled 1,613,074-object world completed a short
60-step native recording in 23.86 seconds, with a 9,243.7 MiB sampled process peak.
The longer check completed 600 real GPU steps in 225.91 seconds and exported
601 frames at 1920 x 1080 / 60 FPS. Its peak, including the encoder, was
10,353.7 MiB (10.11 GiB); pressure stayed normal and no swap was added. All 601
frames decoded successfully. It traced up to 2,935 visible objects, 3,520
connections, and 1,037 triangles, with 360 bottom-level builds / 852 updates and
one top-level build / 1,211 updates. The fixed dense camera and a window resize
retained the recording dimensions. This is about 3.8 minutes of wall time and
a ten-second video, with a million-object global physics workload and a smaller
visible ray scene.

A subsequent 2,419,611-object short trial did not complete: the memory-pressure
guard stopped it after 15.33 seconds at a sampled peak of 11,586.2 MiB
(11.31 GiB), before the 16 GiB process ceiling. System pressure reached warning;
swap did not grow. This trial is not a validated 2.42-million-object native
recording. Both larger trials and their resource reports are under
`build-agent-tools/local-stability/emission-scratch/`.

After CPU object-cache eviction, the 2,419,611-object short trial completed 60
GPU steps in 33.48 seconds at an 11.25 GiB peak, with normal pressure and no
added swap. The subsequent run completed 600 real GPU steps in 272.13 seconds,
ending with 2,419,080 objects and a 12.22 GiB sampled peak. Its 601-frame
1080p/60 FPS export decoded successfully. The latter run used normal app
validation settings (debug/API and shader validation off), profiling on, and
all simulation operators. It traced up to 3,126 objects, 3,836 connections,
and 1,180 triangles, using 384 bottom-level builds / 828 updates and one top-level
build / 1,211 updates. Pressure remained normal and swap did not grow. This is
4.5 minutes of wall time and a ten-second video, with a smaller visible ray
scene than the global physics population. Cache fidelity and measurements are
documented in [macOS optimization](macos-optimization.md); reports and recordings
are under `build-agent-tools/local-stability/cpu-scene-retention/`.

The following camera-flight soak completed 1,800 GPU steps from the same
2,419,611-object world in 801.72 seconds (13 minutes 22 seconds), ending with
2,415,480 objects. Pan and zoom changes plus a window resize preserved the
1080p/60 FPS export. All 1,801 frames decoded, producing 30.02 seconds of video.
Peak combined footprint was 12.15 GiB, every pressure sample was normal, and
swap did not grow. Summary/per-lineage statistics streamed to disk throughout.
The visible ray workload reached 4,566 objects, 5,604 connections, and 1,724
triangles, with 1,758 bottom-level builds / 1,854 updates and one top-level build /
3,611 updates. The run used normal app validation settings and the original
scene operators. Reports, video, CSV data, and the analysis plot use prefix
`native-2419k-camera-1800steps` in the same directory. Full measurements and
remaining implementation work are in [macOS optimization](macos-optimization.md).

Subsequent compact-workspace and imported-snapshot changes completed a
2.42-million-object native camera run over 17 minutes 19 seconds at an 8.36 GiB
combined peak, with normal pressure and no added swap. All 2,401 exported
1080p/60 FPS frames decoded. A separate matched lighting snapshot produced
SSIM scores of 0.991304 to 0.997427 across three fixed NVIDIA/Mac views.
Scope, measurements, and current artifact locations are in
[macOS optimization](macos-optimization.md#compact-rendering-workspace).

Broader large-world scenes, hour-scale validation, matched motion, and the
remaining pixel differences still need checking. CPU geometry extraction also
remains. Earlier reports and recordings are in
`build-agent-tools/local-stability/ray-refits/` and `unified-geometry/`.
