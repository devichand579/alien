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

## Editing controls

The application-facing editing controls are now implemented:

| Controls | Execution and memory behavior |
| --- | --- |
| Move/rotate selections, linear/angular velocity | GPU transforms of compact selected-index/position lists; connected topology is flattened before rotation across world boundaries. |
| Dragging | Bounded asynchronous queue feeding GPU force dispatches. Static objects are excluded; paused dragging does not advance simulation time. Segment bounds and energy-particle behavior follow CUDA. |
| Relax, reconnect, glue, cut | Manual topology edits operate directly on shared live particle/connection slots, followed by GPU incoming-edge rebuilding. They preserve reciprocal bonds and cyclic angle sectors without reconstructing the CPU world. |
| Energy-particle inspector | Updates shared position, color, and energy fields while preserving velocity and absorption history, matching CUDA. |
| Creation/paste, cell inspector, genome injection | Incremental uploads and live-plane changes. Creation uploads its delta, the inspector patches one object, and injection uploads one genome for selected creatures. Unrelated random streams and sensor caches are retained; individual buffer growth still requires headroom. |
| Cataclysm | Matches the current upstream CUDA kernel, which contains no active operations. It does not invent a new destructive simulation operator. |

Failed input validation leaves the existing GPU world usable. Pasted content
receives fresh IDs and becomes the direct selection. Genome injection counts
unique directly selected creatures, leaving unselected creatures unchanged.
Cell inspection preserves connections and the existing creature/genome identity.

The new `MetalEditTests` target runs all 27 upstream `EditTests` unchanged against
Metal, plus 12 Mac integration checks. All 39 passed with Metal API/shader
validation, normal pressure, no added swap, and a sampled 316.9 MiB peak. They
cover wrapped-network rotation, tearing/gluing, selected cuts, angular and linear
velocity, creation, inspector updates, empty-world controls, invalid edits,
paused asynchronous dragging, continued GPU stepping, and a stochastic
no-op-inspector trajectory comparison. This is a tested scope rather than a
universal CUDA/Metal trajectory-equivalence claim.

A full 58-group regression passed in 589.74 seconds, including fresh CUDA
reference capture/comparison, with a sampled 6,371.8 MiB peak, normal pressure,
and no added swap. Larger editing then reproduced a split-particle ordering
case: the cached description retains its existing order while GPU splitting
interleaves children. Edit restoration now matches stable energy IDs and retains
the previous GPU order, absorption history, and random state before appending
new particles. A forced-splitting future-trajectory regression brings the focused
target to 40 tests. All six affected facade/worker/selection/CLI groups passed
after that fix in 36.30 seconds, peaking at 736.9 MiB with no elevated pressure
or added swap. The unmodified 27 editing cases also passed on the existing
NVIDIA CUDA baseline.

Sequential real-scene checks each advanced six GPU steps. The common sequence
moves/rotates, drags, relaxes, glues, reconnects, cuts, and then deletes the
selection before continuing. A complex sequence additionally edits a cell,
injects a one-node genome, and creates/selects a connected pair:

| Starting objects | Sequence | Sampled process peak | Interaction time |
| --- | --- | ---: | ---: |
| 215,379 | Common, 120 direct selections | 919.5 MiB | 66.3 ms |
| 215,379 | Common plus complex; 11 creatures injected | 1,489.0 MiB | 76.8 ms common + 1,740.0 ms complex |
| 806,537 | Common, 1,120 direct selections | 2,415.5 MiB | 303.2 ms |
| 806,537 | Common plus complex; 126 creatures injected | 3,208.0 MiB | 300.5 ms common + 4,274.5 ms complex |

All four completed runs used API/shader validation, retained normal memory
pressure, and added no swap. Common sequences did not reconstruct the full CPU
scene. Timings cover multiple public operations and their synchronization, not
isolated GPU kernels, sustained TPS, or live GUI FPS. Evidence uses `editing-*`
under the same local validation directory. A subsequent 2,419,611-object common
attempt stopped during loading/first-step preparation on warning memory pressure
at 5,608.8 MiB, with no added swap. It does not establish that size for these new
controls; no further large retry was started in that memory state.

Creation, cell inspection, and genome injection now use incremental updates.
Saves, checkpoints, undo/flashback, and Metal loads use batched object conversion
and disk-backed replay. See [memory optimization evidence](macos-optimization.md#incremental-editing-and-streamed-persistence)
for measurements and the remaining capacity-growth costs. The packaged resource
guard still applies; source GUI launch modes also use the same 16 GiB, pressure,
and added-swap limits. A guarded 2,419,611-object check completed edits,
checkpoint save/restore, and eight GPU steps at a 6,410.9 MiB sampled peak, with
normal pressure and no added swap. This is a short correctness/memory check.
GPU geometry generation, broader GUI stress, hour-scale runs, more hardware, and
long-term CUDA/Metal biological comparisons also remain open. Packaging does not
establish completion of those tasks.
