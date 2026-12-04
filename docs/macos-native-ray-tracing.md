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
combined application/encoder footprint of 20 GiB, with earlier stops at elevated
system memory pressure or more than 256 MiB of added swap. Memory pressure can
stop a run below the footprint ceiling. A stop can lose unsaved work. The guard
does not establish protection against experimental GPU-driver faults.

To return to the stable compute-lighting route, start a new process with:

```sh
./tools/test_macos.sh --quality-gui
```

## Validation and current limits

The M5 Pro exposed `VK_KHR_acceleration_structure` and `VK_KHR_ray_query`, and
ALIEN enabled its existing hardware renderer. All 17 rendering tests passed with
Metal API and shader validation. The required-hardware policy rejected the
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

A larger native recording started with 806,537 objects, exported all 61 frames
at 1920 x 1080 / 60 FPS, and advanced 60 GPU steps in 12.75 seconds. Peak owned
process footprint, including encoding, was 5,919.7 MiB (5.78 GiB). The 8 GiB test
guard did not trigger; pressure stayed normal and swap did not grow. This is
still only a one-second video and a short simulation, not long-run acceptance.

Current acceleration structures are rebuilt each frame. Efficient updates or
refits, longer large-world camera flights, sustained million-object validation,
and matching against NVIDIA output remain work to complete. CPU geometry
extraction and asynchronous snapshot copies also remain. Local reports and
recordings are in `build-agent-tools/local-stability/unified-geometry/`.
