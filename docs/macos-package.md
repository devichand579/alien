# Apple Silicon preview package

The Mac build can now produce a self-contained `ALIEN.app`, a drag-to-Applications
DMG, and a ZIP. They include the Metal engine, Vulkan loader, MoltenVK, FFmpeg,
runtime assets, certificates, and third-party notices. End users do not need
Python, Homebrew, CUDA, the repository, or Xcode to run the package.

This remains an experimental port, not a feature-complete Mac release. It has
been checked on the M5 Pro with 24 GiB unified memory. The bundle targets Apple
Silicon and macOS 15 or later; other Mac models and OS versions still need
testing. Intel Macs are not included.

## Build and install

Build the desktop preset and prepare its encoder as described in
[video setup](macos-video.md). A build machine with the downloadable Xcode Metal
toolchain can also precompile the engine library:

```sh
xcodebuild -downloadComponent MetalToolchain
cmake --preset macos-desktop-agent
cmake --build build-agent-macos --parallel 1
python3 tools/package_macos.py
```

Alternatively, `cmake --build build-agent-macos --target macos-package --parallel 1`
rebuilds the package with `--replace`. The standalone script preserves existing
outputs unless `--replace` is explicit. Its default output directory is
`build-agent-macos/package/`:

- `ALIEN.app`
- `ALIEN-macos-arm64-preview.dmg`
- `ALIEN-macos-arm64-preview.zip`
- `SHA256SUMS`

Open the DMG, then drag ALIEN into Applications. Simulation and video files are
not bundled from the development machine. Open your saved `.sim` files through
ALIEN. These local previews use ad-hoc signatures; Developer ID signing,
notarization, and public-release review remain separate release work. The
package is not an App Store build or an Apple-notarized download.

The default package uses the stable MoltenVK driver with compute ray queries.
For the separately tested experimental native Metal ray-query driver:

```sh
python3 tools/setup_macos_native_rt.py
python3 tools/package_macos.py --native-rt --output-dir build-agent-macos/package-native
```

This verifies the pinned driver before copying it. The native variant requires
hardware ray-query support and reports a startup error if it is unavailable.
See [native ray tracing](macos-native-ray-tracing.md).

## Data and resource guard

The launcher keeps writable files under
`~/Library/Application Support/ALIEN/`, including `log.txt`, `launcher.log`,
the default `simulations/` library, and runtime assets. Existing user settings
under `~/.config/alien/` retain their selected library folder. Assets are copied
from the bundle; autosaves are not overwritten. GLFW is configured to keep this
working directory instead of changing into the read-only bundle.

The native launcher monitors its own child process group, including FFmpeg.
It stops on elevated system memory pressure, more than 256 MiB added swap, or
more than 16 GiB combined footprint. The first warning can stop a process below
the ceiling. This reduces memory risk and cannot guarantee protection against
experimental driver faults. A guard stop can lose unsaved changes.

`ALIEN_MACOS_MEMORY_GIB` can lower the ceiling; values above 16 are rejected.
`ALIEN_MACOS_DATA_DIR` selects a separate writable data directory for an
experiment. A lock prevents multiple launchers using the same directory.

The packaged CLI uses the same launcher and guard:

```sh
/Applications/ALIEN.app/Contents/MacOS/ALIEN --cli --help
```

## Validation and remaining features

The `--package-smoke-test` option creates a small hidden GPU-rendered scene,
advances two Metal steps, loads a bundled image, checks lighting, saves and
reloads a checkpoint, encodes three video frames, and shuts down. It writes
its check outputs to `package-smoke/` inside the selected data directory,
in addition to normal runtime assets and logs. This is a
packaging check, not a performance benchmark.

The preview passed that check from a read-only mounted DMG and again after
copying to a path containing spaces, with a minimal system PATH and build-time
loader settings removed. Both videos decoded all three frames and the app's
signature remained valid after running. The native guard also stopped a child
under a deliberately small 64 MiB limit and rejected a 17 GiB setting. The full
57-group Mac regression run passed with Metal API/shader validation, including
CUDA reference comparison and new persistence lifecycle checks; pressure stayed
normal and swap did not increase. Local evidence is under
`build-agent-tools/mac-package-validation/`.

The native-ray-query variant separately passed the same GPU/checkpoint/video
check from a read-only mount whose path contained spaces. It reported hardware
ray tracing, decoded all three video frames, and retained its valid signature.

Six selection controls now operate on compact GPU buffers: recoloring, setting
and clearing stickiness, static flags, detachment, and uniform velocity. They
preserve direct versus cluster selection and energy-particle behavior. They do
not reconstruct the full CPU world. Cached save data now reflects changed
static/sticky flags. Tests cover these operations after GPU stepping, invalid
indices/colors, and continued simulation.

Guarded checks also exercised the controls on 806,537- and 2,419,611-object
starting worlds, advancing four real GPU steps per run. Each selected 1,120
objects and checked their recolor, sticky/static flags, velocity, and continued
stepping. Neither rebuilt the full CPU scene. Sampled peaks were 1,805.1 and
4,982.6 MiB, with normal pressure and no added swap. The complete edit/check/reset
sequences took 227.3 and 537.0 ms; those are short interaction checks with
validation enabled, not sustained GUI FPS or isolated GPU-kernel timings.

Selection deletion now compacts the live GPU object state and connections in
bounded scratch, including static objects and direct versus cluster selection.
Energy particles compact in shared storage without a full CPU world rebuild.
Both normal cell removal and manual deletion remap each energy particle's last
receiver, so a surviving receiver cannot absorb the same beam again merely
because its dense index changed. Focused checks cover empty/reloaded worlds,
invalid indices, connection repair, and receiver identity. The following full
57-group regression passed in 675.12 seconds after these changes, including
fresh GPU reference capture/comparison, with API/shader validation, normal
pressure, no added swap, and a sampled 6,359.2 MiB peak.

Sequential large-scene checks each advanced six real GPU steps, performed all
six controls, deleted 1,120 selected objects, and continued stepping. Starting
worlds of 806,537 and 2,419,611 objects peaked at 2,439.0 and 6,474.6 MiB. The
individual deletion calls took 40.0 and 104.2 ms. Both retained the 16 MiB
compaction scratch bound, avoided full CPU scene materialization, kept normal
pressure, and added no swap. These are short validated interactions, not
sustained FPS or a new long-duration result. Reports use the `delete-*` prefix
under the same local evidence directory.

The precompiled Metal library carries a marker derived from its complete shader
source. If a stale library is left beside a newer executable, the engine logs
the mismatch and compiles its current embedded kernels. Both stale-library
fallback and matching-library startup passed GPU stepping and checkpoint saves.

Object creation and other structural edits, dragging forces, cell/particle
editing, genome injection,
reconnection/gluing/cutting, and cataclysms still require implementation. GPU
geometry generation, broader GUI stress, hour-scale runs, more hardware, and
long-term CUDA/Metal biological comparisons remain open. Packaging does not
establish completion of those tasks.
