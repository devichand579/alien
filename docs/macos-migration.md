# macOS migration

The goal is a native Apple Silicon version of the complete ALIEN application,
including its artificial-life engine, scene persistence, CLI, GUI, and rendering.
The CUDA and HIP implementations must remain supported.

The local performance target is a representative artificial-life simulation with
at least two million objects running continuously on the GPU for fifteen minutes
on the M5 Pro MacBook with 24 GiB unified memory. Loading and saving time do not
count toward that duration. Counts and duration must increase gradually while
monitoring memory pressure, swap growth, footprint, throughput, and pause/resume
and GUI responsiveness. Active scene behavior must remain enabled; physics-only
particle probes do not satisfy this target. A controlled native camera recording
has now completed 2,400 GPU steps over 17 minutes 19 seconds from 2,419,611
objects, peaking at 8.36 GiB with normal pressure and no added swap. All 2,401
1080p/60 FPS frames decoded, making a 40.02-second video. This passes the count
and wall-duration checkpoint for that workload; broader interactive GUI
responsiveness and hour-scale acceptance remain open.

The latest optimization status, including compact live rendering, unified
geometry buffers, disk-backed history, streamed recording, and experimental
native Metal ray tracing, is tracked in [macOS scale and memory optimization](macos-optimization.md).
Native ray-tracing setup and its verified limits are in
[experimental native Metal ray tracing](macos-native-ray-tracing.md). The dated
checkpoints below remain historical evidence, not current completion claims.

An ad-hoc Apple Silicon app bundle, DMG, and ZIP can now be built with
`tools/package_macos.py`; [Mac packaging](macos-package.md) records dependencies,
resource guards, verification, and release limitations. Recoloring, sticky/static
flags, detachment, and uniform velocity now use compact GPU edits. Selection
deletion also uses bounded GPU compaction, with energy receiver identity
preserved through both manual and normal cell removal. The remaining public
editing controls now run as described in the packaging guide, including dragging,
transforms, creation, inspectors, genome injection, and topology edits. Creation,
cell inspection, and injection still rebuild scene storage; broader interaction
and memory validation remain open.

## Current implementation

The implementation provides a Metal physics engine, a GPU-independent build of
the shared C++ libraries, and an experimental production CLI using the Metal
worker. This is not yet a complete simulation backend or a supported macOS
release of ALIEN.

Implemented:

- C++/Metal buffer layouts with compile-time size and alignment checks.
- Metal device discovery, runtime shader compilation, buffers, command submission,
  device-dependent threadgroup sizing, and GPU error reporting.
- Periodic world geometry, linear spring forces, angular connection forces,
  velocity Verlet integration, and prescribed motion for static objects.
- SPH density, pressure, viscosity, overlap correction, fluid/boundary reactions,
  and static-object collision forces, using ALIEN's existing force formulas and
  timestep ordering. Particle types and creature construction identities are carried
  into the Metal buffers.
- Global friction and inner friction. Angular forces and inner friction follow the
  every-third-timestep schedule. The clock also advances for empty simulations.
- Circular and rectangular parameter layers with opacity, fadeout, periodic motion,
  and ordered friction blending. Linear, central, radial, and time-varying Perlin
  force fields use the original CUDA formulas, with shared Perlin source code.
- Overstretch bond breaking using the smaller endpoint color threshold. Deletions
  are detected after positions advance and committed after the current timestep's
  forces and friction, preserving cyclic reference angles.
- Force-triggered stochastic bond decay, using raw SPH/collision forces, strict
  color thresholds, and ordered maximum-force layers. Seeded GPU random streams
  preserve reproducibility across step batches.
- Sticky-object fusion with ordered fusion-velocity layers, six reserved connection
  slots per object, two-endpoint rollback, and cyclic reference-angle insertion.
  Growth and pending deletions are committed together before rebuilding incoming
  indices on the GPU.
- Dynamic inner friction for growing graphs. Device-coherent pair locks protect
  velocity updates; conflicting directed edges are retried until all are processed.
- Solid-cluster rigidity with ordered layer blending and squared object stiffness.
  GPU member indexing and reductions handle both small and large clusters.
- Energy-particle motion and reflection from moving solid bonds, including periodic
  boundaries, relative wall velocity, clearance, and the three-bounce limit.
- Energy-particle merging with energy-weighted velocity, device-coherent pair
  locks, persistent IDs, and GPU compaction of deleted particles.
- Absorption into free-cell energy or cell raw energy, with construction/static
  eligibility, absorption history, receiver-color layers, and merge precedence.
- Stochastic energy-particle splitting, GPU population growth, stable child IDs,
  and random streams carried through compaction and resizing.
- Object radiation from usable and raw energy pools, ordered strength layers,
  strict age/energy thresholds, and basic cell/free-cell age advancement.
- Radiation-source routing with circular and rectangular sampling, fixed or outward
  directions, source weights, disabling layers, periodic motion, and source readback.
- External-energy backflow with per-color factors, whole-credit cap rejection,
  a software binary64 GPU ledger, and float rounding between timesteps.
- Source inflow from finite or unlimited external-energy pools, partial grants,
  per-color rates, bounded GPU particle creation, and shared birth ID allocation.
- Energy-particle conversion into free cells, GPU object-buffer growth, stable
  object IDs, newborn defaults, and validated readback of a growing scene.
- Color-transition aging with per-color durations and targets, first-covered-layer
  selection, strict thresholds, age reset/wrap, and scene readback of new colors.
- Cell activation countdowns, staged state transitions, constructor offspring
  confirmation, and periodic creature head updates with connection-angle propagation.
  Cell/creature metadata survives buffer growth and validated scene readback.
- Usable-energy sharing and digestor raw-energy conduction over the current GPU
  connection graph, with constructor priority and layered donor minimum energy.
- Neural signals with quantized weights, memory gating, all activation functions,
  telemetry, highlights, cell-event lifetimes, and digestor raw-to-usable conversion.
- Square/sawtooth generators and delay, integrator, recorder, and storage memory
  cells, including pulse counters, pooled signal entries, and process-state readback.
- Depot energy storage/withdrawal and inter-creature communication with lineage,
  color, direction, range, and distance-priority rules.
- Sensors for energy, solids, free cells, and creatures, with density/occupancy
  snapshots, own-connection and solid blocking, cached-target relocation, output
  channels, and sparse attacker tags. Broader CUDA sensor validation is pending.
- Attacks on free cells and sensor-tagged creatures, passive anti-attacker
  defenders, lineage/offspring/size protections, layered food chains and costs,
  ordered energy-pool withdrawal, events, and cost-particle emission.
- Injector target selection, anti-injector cost multipliers, GPU creature cloning,
  constructor resets, and cost radiation. Twenty-six deterministic, three shared-genome
  contention, and seven randomized-cost CUDA cases cover injection and live readback.
  Heterogeneous competing genomes and mixed construction remain validation work.
- All six muscle modes with CUDA scheduling, original-angle head references,
  reciprocal bond changes, per-cell impulse limits, executed-movement costs,
  source routing/backflow, and shared birth allocation. Construction-time restoration
  and broader concurrent/physically active creature validation remain pending.
- Void energy redistribution, muscle-angle restoration, instant cell removal, and
  stable GPU compaction of surviving objects, state planes, and connection indices.
  General cell/free-cell decay with layered energy thresholds and death probabilities,
  per-color age limits, preview-cell behavior, and retained per-object random streams.
  CUDA checks cover deterministic timing and randomized cell/free-cell survival,
  layered probability, and recycling; mixed death/birth stress and creature/genome
  heap collection remain pending.
- Detonator activation/countdowns, blast impulses, chain activation, and expanding
  shock waves, with event timing and scene readback. Deterministic and isolated
  concurrent CUDA checks cover ready-chain scheduling, probability, and bounded
  overlapping impulses. Larger mixed-scene stress remains a validation gate.
- Initial reconnectors for solids, free cells, and foreign creatures, with color,
  size, lineage, connectivity, and crossing-bond filters, deferred reciprocal graph
  edits, and validated state readback. Forty-four dedicated CUDA cases cover
  selection, capacity ordering, removal, geometric rollback, cadence, and compaction.
- Constructor preparation with trigger and finished-gene gating, transitive
  reserves, proportional external-energy grants, and per-creature inflow claims.
  Thirty-four underfunded CUDA scenes pass. Opt-in construction creates cells from
  genome templates, extends branches and shapes, and clones and separates offspring
  from already mutated parents. The production Metal worker enables this path.
  The genome pool clones
  genome templates, applies neuron, connection-weight, geometry, genome-wide
  customization, cell properties, cell-type mode, cell-type, void, constructor,
  and all twelve structural mutations, and updates accumulated mutations and lineage IDs.
  The GPU also cleans disconnected node components, breaks non-root gene cycles,
  prunes unreachable genes, limits separation targets, and rebuilds transitive
  construction budgets. Meta-mutations update all probability families on the GPU
  before ordinary mutations, as recorded below. Genome pool collection remains pending.
- A live scene export view that retains metadata reachable from current cells,
  shares referenced genomes, and preserves heap history for later readback.
- GPU rebuilding of incoming connection indices using a hierarchical exclusive
  prefix sum and scatter. Small counts decide rebuilding and object compaction;
  graph data stays on the GPU.
- An atomic spatial grid with index-based linked lists and neighbor queries.
- Conversion between ALIEN object IDs and GPU buffer indices. Position and velocity
  readback preserves scene metadata and validates the entire update before applying it.
- Tests covering physical results, exhaustive neighbor comparisons, dense grids,
  resizing, invalid inputs, scene conversion, and JSON serialization of GPU results.
- CPU builds of Base, Data, EngineInterface, Network, McpTools, PersisterInterface,
  and Video, with their GPU-independent test suites.
- macOS executable path discovery and opening links using the system `open` program.
- A portable enumeration adapter and Base64 encoding without unsupported C++ range adapters.

The Metal backend lives under `source/Engine/Impl/Metal`. It currently exposes a
physics prototype, not an implementation of the complete SimulationFacade.

SPH is explicitly enabled through `PhysicsSettings::enableFluidForces`. Its default
is off for the isolated spring probe. The default friction coefficients of the
prototype are zero. `MetalPhysicsSettingsConverter` maps the implemented physics
and layer settings from ALIEN simulation parameters. Complete parameter behavior
and production-facade integration remain pending.

The shared test port also fixes two existing test lifetime/initialization errors
and supplies the missing comparison for quantized neural weights.

### Initial verification

On November 21, 2026, the code was built with Apple Clang 21 on an Apple M5 Pro.
All six shared test executables passed. The 11 standalone Metal physics checks and
six scene integration checks passed, including a run with Metal API validation and
GPU shader validation enabled. Validation caught and helped fix an undersized
placeholder buffer when a scene has no connections.

Three existing video encoding tests were skipped because the host's FFmpeg fails
to start: its `libx265.215.dylib` dependency is missing. Video encoding therefore
initially required a separate working encoder installation.

An illustrative spring-lattice probe used 16,384 particles and 65,024 directed
connections. One run completed 100 timed steps in 0.02065 seconds, approximately
4,842 steps per second. This is a prototype workload, not a full-engine benchmark
or a comparison against CUDA. Windows and HIP validation remain pending; the
later CUDA reference verification is recorded below.

### Extended physics verification

Angular forces have analytic checks for force/torque balance, periodic directions,
degenerate connections, and timestep cadence. SPH has analytic density/pressure and
viscosity cases, collision and boundary reaction checks, and an exhaustive CPU
neighbor reference evaluated across multiple timesteps with density history.
Friction tests cover prescribed static velocities, directed connection processing,
cadence, momentum conservation, and kinetic energy dissipation.

Inner friction uses host-built edge batches with disjoint endpoints, so each batch
can update velocities without simultaneous writes to the same particle. Every
directed connection is processed. CUDA interleaves these operations with atomics;
cross-backend bitwise agreement is not expected. The reference scenes below check
momentum conservation and energy dissipation for this case.

Metal scans complete spatial-grid chains and deterministically chooses the closest
static object. CUDA currently bounds these scans and the fixed-object pool at ten
entries. Dense scenes require dedicated CUDA comparisons before claiming equivalent
behavior for the full simulator.

A fluid probe with 4,096 particles completed 1,000 timed steps in 0.2907 seconds on
the M5 Pro and produced finite particle state. A 16,384-particle probe completed
100 fluid steps in 0.04588 seconds. These are illustrative physics workloads, not
full artificial-life simulation benchmarks.

The extended suite contains 21 Metal motion/angular/friction checks, 11 SPH checks,
and eight ALIEN scene integration checks. All pass with Metal API and GPU shader
validation enabled, alongside the six shared CPU test executables.

Video encoding was subsequently verified using a private, self-contained FFmpeg
9.0 binary supplied by `imageio-ffmpeg==0.8.1` under `build-agent-tools`. All 21 video
tests pass with that encoder on `PATH`, including the three previously skipped
cases. The broken system installation was left unchanged. A working `ffmpeg` on
`PATH` remains necessary to exercise encoding tests and the non-Windows video writer.
That combined run passed all 430 test cases across nine executables, with no skips
and with Metal API/GPU validation enabled.

### Dynamic graph verification

The graph suite adds 13 checks for deferred deletion, post-position stretch
detection, color thresholds, periodic distance, static bonds, cyclic angle merging,
angular-index rebuilding, and friction after deletion. Prefix scans are checked
against the graph's exact incoming-edge structure for partial blocks, high incoming
degree, and a 262,657-particle graph spanning multiple recursive scan levels.

`PhysicsSettings::enableBondBreaking` explicitly enables this prototype feature.
`getConnectionStorage()` returns the allocated buffer, which may contain unused
tail slots after deletion. The live graph is described by each particle's
`connectionStart` and `connectionCount`; `analyzeConnections()` exposes its incoming
index for validation. The graph-aware scene readback overload uses those ranges,
preserves object IDs even after reordering, and rejects invalid updates before
changing the ALIEN description.

At this checkpoint the suite passed all 447 test cases across ten executables with
no skips, using the private encoder and Metal API/GPU validation. Connection
creation through biological processors and object removal remain pending.
The existing friction batches remain valid for deletion-only changes; growing
graphs will need their schedules rebuilt.

## Build the standalone Metal prototype

Requirements: an Apple Silicon Mac, macOS 15 or newer, Xcode command-line tools,
and CMake 3.31 or newer. This build uses Apple's frameworks and has no vcpkg,
CUDA, HIP, or Ninja requirement. Kernels are embedded and compiled by Metal at
runtime; the optional offline Metal compiler is not required.

From the repository root:

```sh
cmake --preset macos-metal-agent
cmake --build --preset macos-metal-agent -j 8
ctest --preset macos-metal-agent
./build-agent-metal/alien-metal-probe 16384 100
./build-agent-metal/alien-metal-probe 16384 100 fluid
```

The probe measures either a connected spring lattice or unconnected fluid
particles. It does not load `.sim` files or measure full ALIEN simulation performance.
Shader compilation and initial upload are excluded from the timed steps;
synchronous CPU submission is included.

After changing shared GPU structs or layouts, rebuild with `--clean-first`.
For API and GPU memory validation:

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 ctest --preset macos-metal-agent
```

GPU tests require an interactive macOS session with access to Metal. A sandbox or
headless runner may return no Metal device. Missing devices and shader compilation
failures are test failures, not successful skips.

## Build shared libraries and integration tests

The shared code requires a recent C++23 compiler/library. The initial port has
been built with Apple Clang 21. Other Xcode versions still need validation.

Use a separate checkout of the pinned vcpkg revision so the repository's submodule
remains unchanged:

```sh
git clone --local external/vcpkg build-agent-deps/vcpkg
./build-agent-deps/vcpkg/bootstrap-vcpkg.sh -disableMetrics
cmake --preset core-tests-agent \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/build-agent-deps/vcpkg/scripts/buildsystems/vcpkg.cmake" \
    -DALIEN_BUILD_METAL_PROTOTYPE=OFF
cmake --build --preset core-tests-agent -j 8
ctest --preset core-tests-agent
```

For the combined shared/Metal build, use the dedicated macOS preset. Its overlay
triplet builds all dependencies with a macOS 15 deployment target; using libraries
built for a newer OS does not establish deployment compatibility:

```sh
cmake --preset macos-core-agent \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/build-agent-deps/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build --preset macos-core-agent -j 8
ctest --preset macos-core-agent
```

The `desktop` vcpkg feature remains enabled by default for existing builds. The
core build disables default features to avoid installing Vulkan, GLFW, and ImPlot.
Core-only and Metal prototype builds do not produce `alien` or `alien-cli`.

To build the experimental production CLI with Metal, enable it explicitly in the
combined macOS build:

```sh
cmake --preset macos-core-agent \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/build-agent-deps/vcpkg/scripts/buildsystems/vcpkg.cmake" \
    -DALIEN_BUILD_METAL_CLI=ON
cmake --build --preset macos-core-agent --target alien-cli -j 8
./build-agent-macos/alien-cli -i input.sim -o output.sim -t 100 --plain --no-count-as-active
```

This uses the production CLI and native simulation file format with the Metal
worker. Unsupported application operations still fail explicitly. The GUI
executable `alien` is not part of this core-only build. Complete
stochastic save/resume equivalence, full-scene engine coverage, and sustained
performance remain migration gates.

## Compare CUDA and Metal physics captures

The shared `PhysicsReferenceCases` library defines 572 scenes covering free
motion, periodic springs, angular forces, SPH pressure and viscosity, fluid/solid
boundaries, static collisions, overlap correction, bond breaking, friction, moving
layers, opacity/fadeout blending, all four force-field types, and stochastic bond
decay, fusion, cyclic insertion, insertion/deletion ordering, and friction after
graph growth. Later cases cover energy particles, radiation and external-energy
budgets, cell states and signals, sensors, communication, attacks, injection, muscles,
void processing, cell/free-cell decay, detonators, reconnectors, and constructor
preparation, same-creature births, offspring, genome copying, neural mutation, geometry, customization, cell-property, cell-type and mode mutations, void mutation, gene pruning, and graph cleanup, as detailed
in the verification sections below.
Both capture applications load those same descriptions and record positions,
velocities, connection targets, distances, and cyclic angles at fixed timesteps.
These scenes exercise a physics subset; they do not establish equivalence of the
full simulation. The source-tree `CudaPhysicsReference.json.gz` includes the original
source revision, GPU, compiler, CUDA version, and fixture source hashes. The baseline
is stored as deterministic gzip; the comparator accepts either plain JSON or gzip
without changing the decoded capture or numerical tolerances.

The combined core/Metal and headless CUDA test builds require Python 3. CTest
captures the active backend and compares it against that original CUDA recording
automatically. CTest fixtures ensure capture runs before comparison, including
when selecting only the comparison test. It also runs the comparator's 390
unit tests. The standalone Metal prototype does not require Python.

On a Linux NVIDIA machine with a CUDA toolkit, C++23 compiler, and the pinned vcpkg
checkout available:

```sh
cmake --preset cuda-tests-agent
cmake --build --preset cuda-tests-agent -j 8
ctest --preset cuda-tests-agent
./build-agent-cuda/alien-cuda-reference cuda-physics-reference.json
```

Set `CUDA_VISIBLE_DEVICES` before configuring, building, and running on a shared
host. Set `CMAKE_CUDA_ARCHITECTURES` explicitly when the build GPU differs from the
target GPU. The headless build excludes Vulkan, GLFW, and the desktop application;
it includes the existing CUDA engine and persistence tests. Use compatible C++
and CUDA host compiler toolchains with a consistent sysroot.

On the Mac, use the combined core/Metal build described above:

```sh
MTL_DEBUG_LAYER=1 MTL_SHADER_VALIDATION=1 \
    ./build-agent-macos/alien-metal-reference metal-physics-reference.json
python3 tools/compare_physics_references.py \
    cuda-physics-reference.json metal-physics-reference.json \
    --report physics-comparison.json
python3 -m unittest discover -s tools/tests -v
```

The comparator requires matching cases, snapshots, object IDs, metadata, and
connection topology. It allows cyclic rotations of connection lists and periodic
position wrapping. Default numeric tolerances are `1e-4` absolute and `1e-5`
relative; the report records these values and every mismatch. Missing cases,
nonfinite values, and topology changes fail comparison. CUDA inner-friction
updates can interleave differently, so that scene compares initial state,
topology, momentum conservation, and kinetic-energy dissipation rather than
requiring identical individual velocities. It must dissipate energy on both
backends to pass.

The force-decay cohort compares trajectories and surviving bond attributes while
allowing different random bond selections. Each backend must delete reciprocal
pairs, preserve a subset of the original graph, and never restore a deleted bond.
For 256 independent collision-driven pairs, the accepted deletion fractions are
`[0.12, 0.28]` after one step and `[0.37, 0.61]` after three steps. Backend fractions
must also differ by at most `0.12`. A separate 4,096-pair GPU test checks the first
step's configured 20-percent event rate within two percentage points.

### CUDA reference verification

On November 21, 2026, an isolated Linux build used the original engine sources
from commit `54a34d5596c1af7f0d1bef12473029de98379b20`, with the headless build
harness and shared capture fixtures added. It used CUDA 12.6.85, GCC 13.3, and
an NVIDIA RTX 4500 Ada GPU. All eight shared/CUDA test executables passed
(2,854 test cases passed, two existing constructor-energy cases were skipped,
and two engine tests were disabled in the original sources);
`EngineTests` took 85.30 seconds and the complete CTest run took 86.51 seconds.
Video tests used a private FFmpeg 9.0.2 binary.

The original CUDA capture and the Apple M5 Pro Metal capture passed all 13 scene
comparisons at the default tolerances: 12 trajectory/topology comparisons and one
inner-friction momentum/dissipation comparison. The largest absolute numeric
difference across the deterministic cases was `4.76837158203125e-7`, in the
fluid/solid boundary scene. This evidence covers the named small fixtures, not
dense-grid behavior, biological processing, or complete simulation parity.

The migration snapshot also completed a separate clean Linux/CUDA build and
regression run. All 11 CTest entries passed in 91.67 seconds, including the
reference capture/comparison and comparator unit tests. The C++ suites passed
2,861 cases, with the same two constructor-energy skips and two disabled engine
tests as the original baseline. The engine suite took 86.16 seconds. The Mac's
combined core/Metal build passed all 13 CTest entries with Metal API and GPU shader
validation enabled, including the automated original-CUDA comparison.

### Layer and force-field verification

The expanded corpus adds 14 CUDA/Metal comparisons for circular and rectangular
friction layers, layer ordering, moving layers across periodic boundaries, linear
and central fields, both radial orientations with drift, time-varying Perlin noise
and its scale clamps, enabled zero-force layers, disabled layers, force/SPH
ordering, and velocity limiting. All 27 scenes pass against the original CUDA
engine at the same tolerances. The largest absolute difference among the new
scenes was `1.043081283569336e-7`.

Eight additional analytic GPU checks cover core/fadeout friction, rectangular
corners, ordered blending, force/friction timestep ordering, prescribed static
motion, empty-world layer movement, negative velocity wrapping, and invalid
layer settings. The combined Mac build passes all 14 CTest entries with Metal API
and GPU shader validation enabled: 455 C++ checks, the capture/comparison, and the
seven Python comparator tests. The standalone prototype also passes its four GPU
test executables after a clean rebuild. The expanded CUDA capture/comparison and
comparator unit tests pass on the migration snapshot on Linux.

### Stochastic decay verification

Force decay adds nine focused checks, bringing the graph suite to 22 checks.
They cover strict/color thresholds, maximum-force layer blending, deferred
deletion, static objects, zero probability, raw force versus field-induced
velocity, seed replay, and the configured event rate across 4,096 collision pairs.
The shared corpus also checks a 256-pair cohort against CUDA while allowing
different random selections. Trajectories, bond attributes, reciprocity, monotonic
deletion, and the documented statistical bounds must all pass.

Metal uses independent seeded PCG32 streams, following the
[PCG reference implementation](https://www.pcg-random.org/using-pcg-c-basic.html),
with a published reference-vector check. This differs from CUDA's shared random
table and atomic draw order; matching seeds do not imply identical trajectories.
Uploading a new particle set initializes new random states. Complete state
persistence and broader biological stochastic validation remain pending. The
adapted code's Apache-2.0 license is included under `external/pcg` and copied into
the Metal build's `licenses/pcg` directory.

### Dynamic graph and deployment verification

Fusion captures candidates from the pre-movement state, creates reciprocal bonds
after the current timestep's forces/friction, and uses the post-movement distance
for the new rest length. Insertion preserves the original first connection and
splits cyclic reference angles. Pending deletion flags move with shifted slots,
so adding a bond cannot redirect a scheduled deletion to a different target.

Twelve GPU checks cover eligibility, layered thresholds from either endpoint,
capacity limits, deferred forces, later tearing, angle insertion, rollback,
simultaneous growth/deletion, dense growth, multi-block incoming prefix rebuilding,
and friction after growth. A high
incoming-degree directed graph verifies that friction retries contended edges
without dropping them. Candidate storage is bounded at `1000 + particleCount / 2`;
overflow is reported through `GraphUpdateStats`. Candidate ordering and contention
are not bitwise equivalent to CUDA, especially when its structural queue saturates.

Seven additional CUDA/Metal scenes exercise the new behavior. All 37 comparisons
pass: 34 trajectory/topology comparisons, two friction invariant comparisons, and
one force-decay statistical comparison. Dense biological scenes still need
dedicated comparisons.

Device-coherent buffers and device-scoped fences use Metal 3.2, as specified in
[Apple's Metal Shading Language specification](https://developer.apple.com/metal/Metal-Shading-Language-Specification.pdf).
The minimum deployment target is macOS 15. The `macos-core-agent` preset builds
matching dependencies with the `arm64-macos15` overlay triplet. The executable and
Boost.JSON archive were inspected and report a macOS 15 minimum, with no linker
warnings about dependencies requiring a newer OS. Runtime validation was performed
on macOS 26.5.1 with an Apple M5 Pro; macOS 15 runtime and older Apple Silicon
hardware validation remain pending.

This deployment build exposed a floating-point `std::from_chars` call requiring
macOS 26. Serialization now uses precise Boost.JSON number parsing while preserving
shortest float decimals, signed zero, and nonfinite values. Three new primitive
serialization checks pass. The combined build passes all 16 CTest entries with
Metal API and GPU shader validation enabled, covering 479 C++ checks, the reference
capture/comparison, and nine comparator unit tests. The clean standalone Metal
build also passes all five GPU executables. The Linux CUDA migration snapshot
passes all 11 CTest entries in 97.82 seconds, including the full engine and
persistence suites and the expanded reference comparison.

### Rigidity and energy motion

Rigidity runs every third timestep after friction and before structural graph
updates. Only solids participate; static solids participate with their prescribed
velocities, while other object types do not connect rigid clusters. The port keeps
CUDA's three propagation passes and bounded walks, rather than assuming those
passes always find complete connected components. In a branching graph, scheduling
can change cluster membership. That reference case therefore checks linear and
angular momentum conservation and energy dissipation, together with unchanged
topology, instead of requiring identical per-object velocities.

Member counts, hierarchical prefix scans, and scatter build cluster membership on
the GPU. Small clusters use a bounded serial reduction per root. Larger clusters
use indirect threadgroup dispatch and parallel reductions without floating-point
atomics or CPU membership readback. Periodic centroids retain the source engine's
integer-third boundary convention. Layer blending and squared stiffness determine
the final velocity blend. Eleven focused rigidity tests cover these behaviors,
including large clusters and membership spanning multiple scan blocks.

Energy particles now have separate Metal buffers and stable-ID scene conversion.
Their motion runs after fluid/field velocity updates and before object positions
advance, matching the source engine. A GPU reduction measures solid connection
reach before acceleration. Each energy thread searches the spatial grid for the
earliest crossing with a solid-to-solid bond, reflects in the interpolated wall
reference frame, and applies the source engine's clearance and three-bounce limit.
Energy motion uses its own velocity without object friction or velocity clamping.
The current Metal grid visits full cell chains; CUDA's ten-record traversal limit
and scheduling-dependent tie breaking remain differences for dense cells.

Ten focused GPU tests cover energy motion, and two additional scene tests cover
stable IDs, validation before readback mutation, and serialization of energy
results. These tests do not establish support for energy merging, absorption,
splitting, transformation, radiation, or sources; those stages remain pending.

The shared recording now includes energy IDs, color, energy, position, and velocity.
All 62 CUDA/Metal comparisons pass: 58 trajectory/topology comparisons, two friction
invariant comparisons, one rigidity invariant comparison, and one force-decay
statistical comparison. The maximum recorded absolute error was approximately
`5.31e-7`. The comparator has eleven unit tests, including failures for changed
energy state and lost angular momentum. The recording includes hashes of the
fixture sources and CUDA capture application for reproducibility.

The combined macOS 15 deployment build passes all eighteen CTest entries with
Metal API and GPU shader validation enabled, covering 502 C++ checks and eleven
Python comparator tests. A clean standalone Metal build passes all seven GPU
test executables. Validation still uses the M5 Pro/macOS 26 host described above;
it does not establish runtime support on macOS 15 or earlier Apple Silicon chips.
The NVIDIA migration snapshot also passes the updated CUDA capture, reference
comparison, and comparator unit-test targets in 17.00 seconds. The earlier complete
CUDA engine regression remains the most recent full-suite run; this increment
changes Metal code and reference tooling, not the CUDA engine implementation.

### Energy merging and compaction

Energy merging uses the pre-movement energy grid and the source engine's strict
squared-distance threshold of `0.5`. Both energies must exceed `1e-4`; zero and
near-zero particles remain present. A successful merge preserves the target's ID
and color, adds energy, sets the energy-weighted velocity, and clears the target's
absorption history. Device-coherent, nonblocking pair locks protect every energy,
velocity, and liveness update. Contended attempts can be dropped, as in CUDA.

The Metal energy grid selects the highest buffer index in each occupied cell.
CUDA's unsynchronized last-writer grid assignment can select a different target.
Metal also separates movement and merging into ordered dispatches, whereas CUDA
can interleave them within each far/near movement kernel. These differences can
change survivor IDs, positions, and later trajectories. The reference comparisons
for merging therefore validate each backend's energy, energy-weighted momentum,
color retention, survivor count, monotonic ID deletion, and subsequent ballistic
motion, rather than requiring identical survivors. Mixed moving/dense biological
scenes still require validation with absorption and the other energy stages.

Deleted energies are compacted on the GPU using hierarchical prefix sums and
scatter. Energy data and stable-ID metadata move together. Energy scans have their
own capacity and work without any simulation objects; unused capacity is zeroed
before scans after the population shrinks. The host reads one live-count value,
then swaps buffers. Scene readback removes only deleted IDs, preserves the order
of surviving ALIEN descriptions, and validates the complete update before mutation.
The uploaded capacity remains reserved until the next energy upload.

Five new GPU checks cover merge eligibility, momentum, IDs, world wrapping,
compaction across scan blocks, resizing, and 1,025 contending particles over eight
timesteps. Two scene checks cover removal and serialization of survivors. Seven
new CUDA reference scenes include a cohort of 300 independent pairs. All 69
comparisons pass: 61 trajectory/topology comparisons and eight comparisons using
physical invariants or decay statistics. Thirteen comparator unit tests include
failures for energy transfer between unrelated pairs and resurrected IDs.

The merge checkpoint passed all eighteen Mac CTest entries with 509 C++ checks and
thirteen Python tests. The clean standalone Metal build passed seven executables.
The NVIDIA migration reference targets passed in 19.17 seconds.

### Energy absorption

Absorption looks up the first object at the energy particle's updated position
plus its full velocity, without multiplying that lookahead by the timestep.
Solids and fluids do not absorb. Static free cells and ordinary static cells do
not absorb; static digestor cells can. Cells under construction are excluded.
The scene converter carries these eligibility flags and the receiver's energy
into separate GPU buffers. Cell-state transitions and digestor processing are
still unported; these flags describe the uploaded scene until that work is done.

Absorption uses the receiver's color and position when blending radiation
absorption layers in order. The port keeps the source's `1e-4` absorption cutoff,
full absorption of particles below `0.01` energy, residual deletion threshold,
and last-receiver history. History survives GPU compaction and is cleared by a
successful merge. A qualifying merge candidate suppresses the source's absorption
attempt even if the merge fails. Separate device-coherent receiver and particle
locks protect transfers without floating-point atomics; contended attempts can
be dropped, as in the CUDA implementation.

Readback updates free-cell energy or cell raw energy, preserves other cell data,
and validates the complete object-energy update before mutation. The reference
capture now records object energy as well as energy-particle state. For cells,
this field records raw energy; it does not claim complete cellular energy behavior.
Absorption comparisons check transferred values, particle deletion, unchanged
physical state, and energy conservation across each complete fixture.

Seven focused GPU tests cover eligibility, partial transfers to successive
receivers, lookahead, thresholds, layers, merge precedence, and 1,025 contending
particles. Two additional scene tests cover energy conversion and serialization.
Thirteen new CUDA reference cases bring the corpus to 82 passing comparisons,
with fourteen comparator unit tests. Splitting, radiation, source behavior,
transformation into free cells, and representative mixed biological scenes remain
pending.

The combined macOS build passes all eighteen CTest entries in 14.33 seconds,
covering 518 C++ checks, the 82-scene capture/comparison, and fourteen Python
comparator tests. The clean standalone Metal build passes seven test executables
in 6.02 seconds. Both runs enable Metal API and GPU shader validation. The updated
NVIDIA migration reference targets pass in 22.50 seconds. The CUDA engine sources
are unchanged by this increment; the earlier complete CUDA regression remains
the latest full-engine run.

### Energy splitting

Splitting runs after energy movement/absorption and the object position update.
Only particles present at the start of the timestep are considered. Each living
particle draws from its random stream, including particles below the threshold.
The default split probability is `0.01`, and the particle's color selects a strict
energy threshold. Splits halve the energy, move parent and child by opposite
`0.2` position offsets, and add opposite velocity perturbations scaled by the
halved energy plus one. Positions wrap independently. Parents retain absorption
history, while children start with no previous receiver.

GPU proposal flags and prefix sums allocate child slots and unique 64-bit IDs.
The caller supplies the first new ID after the uploaded objects and energies.
ID exhaustion reports an error without wrapping IDs or partially halving parents.
The host reserves enough space for every original particle to split, grows buffers
geometrically when needed, and copies live energy, metadata, and random state using
Metal blits. Compaction carries parents and children together. Only small live and
birth counters are read by the host; particle data stays on the GPU.

Per-energy PCG streams are initialized from the simulation seed and stable ID.
Children receive independent seeded streams. GPU tests verify that absorbing an
unrelated particle, compacting the population, resizing buffers, and batching
timesteps leave the surviving population's split outcomes unchanged. This is
in-memory state continuity. Application-wide allocation and complete allocator/RNG
save/load remain part of the unfinished production-backend integration.

Seven new GPU tests cover split formulas, periodic positions, color thresholds,
newborn cadence, repeated growth, scans across multiple blocks, absorption
history, stream continuity, and ID exhaustion. Two scene tests cover child IDs,
serialization, and validation before readback mutation. Readback can explicitly
accept newly created energy IDs, while rejecting duplicates and object-ID collisions.

Two CUDA comparison cohorts start with 4,096 isolated particles each. Children
have energy below the next split threshold and occupy different grid cells, so
merging does not obscure the split probability. One cohort also includes an
ineligible color at the exact threshold. Comparisons check energy and weighted
momentum for every original particle, parent/child IDs within each backend,
position and velocity formulas, later ballistic motion, uniform-angle moments,
and binomial split-rate bounds at steps one and twenty-five. The all-eligible
25-step fractions were `0.22290039` for CUDA and `0.22094727` for Metal.

Both backends accumulate small float position errors over twenty-five updates,
including center drift around `0.0002` at large coordinates. Split center and
radius checks add a per-coordinate half-ULP bound derived from float precision,
coordinate magnitude, and update count. Other trajectory tolerances, energy
checks, and rate bounds are unchanged. The comparator's sixteen unit tests
include rejection of wrong energy, momentum, trajectories, identities, and rates.
All 85 reference comparisons pass. Radiation, source behavior, transformation,
and representative mixed biological scenes remain pending.

The combined macOS build passes all eighteen CTest entries in 14.68 seconds,
covering 527 C++ checks, the 85-scene capture/comparison, and sixteen Python tests.
A clean standalone Metal build passes seven GPU executables in 6.16 seconds.
Both runs enable Metal API and GPU shader validation. The updated NVIDIA
migration reference targets pass in 24.69 seconds. CUDA engine sources remain
unchanged by this increment, and the earlier complete CUDA regression remains
the latest full-engine run.

### Object radiation and basic aging

Object-energy buffers now carry usable energy, raw/free-cell energy, age, and
identity. Dynamic cells and free cells increment an unsigned age counter each
timestep; static objects, solids, and fluids do not. Color transitions, death,
and the rest of the cell-state pipeline remain unported.

Object radiation runs before forces and object movement. It uses the source
engine's `0.03` event probability, strict minimum age, strength layers selected by
emitter color, and separate type-two energy thresholds for each pool. Usable and raw
losses use separate random draws, preserve a one-unit reservoir floor, and combine
into one emitted particle. Static objects, including digestors, do not radiate;
solids and fluids are also excluded. The emitter's velocity and a radial random
perturbation determine the emitted velocity and compensated starting position.

Radiation births use GPU prefix allocation and share the 64-bit ID range with
split births. They are appended after processing the original particle population,
so they cannot move, absorb, merge, or split in their birth timestep. This follows
the CUDA array's saved original count, despite an outdated comment suggesting
same-step movement. Empty energy populations can now grow directly from emitters.
Buffers reserve space for original particles, split children, and one radiation
particle per object. Basic age advancement runs after radiation, preserving the
minimum-age boundary. Separate object radiation random streams are retained across
timesteps; complete application state persistence is still pending.

Eight GPU tests cover both energy pools and emission geometry, exclusions, ages,
thresholds, ordered layers, allocation shared with splits, multi-block growth,
conservation, batching, and ID exhaustion. Two scene tests cover usable/raw energy
and age readback, validation, unsigned age bits, and serialization.

Three comparison cohorts contain 4,096 isolated emitters each: free cells, cells
with usable and raw energy, and a layered strength case. Absorption and splitting
are disabled in these fixtures to isolate radiation; photon merging can still
occur. Comparisons check conservation separately for each emitter, donor floors,
ages, color, IDs, first-frame geometry, later bounds, uniform direction moments,
participation probability, and analytic energy-loss mean/variance bounds. Two
additional cases cover the strict age boundary and excluded types. Captures now
include usable energy and age alongside the previous state. All 90 comparisons
pass, with eighteen comparator unit tests including intentionally incorrect energy
debits, birth timing, ages, and emission distributions.

This stage does not yet route emitted particles through radiation sources or
apply external-energy backflow. The fixtures use no sources and zero backflow.
Source routing, external budgets, function-specific radiation, transformation into
free cells, and complete biological behavior remain migration work.

The combined macOS build passes all nineteen CTest entries in 16.98 seconds,
covering 537 C++ checks, the 90-scene capture/comparison, and eighteen Python tests.
A clean standalone Metal build passes eight GPU executables in 7.44 seconds.
Both runs enable Metal API and GPU shader validation. The updated NVIDIA migration
reference targets pass in 28.27 seconds. This increment leaves CUDA engine sources
unchanged; the earlier complete CUDA regression remains the latest full-engine run.

### Radiation-source routing

Radiation sources now have GPU buffers for their geometry, relative weights,
emission angles, position, and velocity. Source activity is recomputed before
emission. A disabling layer blocks a source only when its weight at the source
center is below `1e-4`; partial opacity usually leaves the source active. Source
positions advance after the timestep, use the same strict velocity epsilon as
layers, and wrap periodically, including worlds with no objects or energy particles.

Routing preserves CUDA's direct cumulative-weight selection. Active weights are
not renormalized. If they sum to less than one, the remaining probability leaves
the particle at its original emitter. All-zero weights or all-disabled sources
skip the selection draw, preserving the radiation stream's next values.

Circular sources clamp radius to at least one and use at most ten rejection
attempts. As in CUDA, the final attempt can rarely remain outside the circle while
inside its bounding square. Circular velocities point outward unless a fixed
angle is enabled. Rectangular sources preserve the source's rounded-corner and
side-normal calculation. Both shapes sample speed in `[0.5, 1]`, support fixed
angles, and wrap final positions. Routing changes neither particle color nor the
sampled amount of emitted energy.

Seven GPU checks cover radius clamping, wrapping, rounded rectangular normals,
fixed angles, speed sampling, unnormalized weights and fallback, disabling-layer
thresholds, random continuity, and moving coverage. Two scene tests verify ALIEN
source-parameter conversion and invalid settings. Five new CUDA/Metal cohorts
cover source geometry, angles, fallback, and deactivation. A sixth case verifies
source motion with an empty particle population. Snapshots include source positions.

The source comparator checks selection fractions, geometry and distribution
moments, direction, speed mean and variance, color-wise energy conservation, and
source clocks. These are birth-timestep cohorts with external inflow disabled;
they do not establish equivalence for complete interacting source-driven scenes.
All 96 comparisons pass, and twenty-one comparator tests include incorrect colors,
source clocks, speed variance, and falsely normalized weights. At this checkpoint,
external-energy backflow, source inflow, and complete source-driven biological
scenes remained pending.

The combined macOS build passes all twenty CTest entries in 19.05 seconds,
covering 546 C++ checks, the 96-scene capture/comparison, and twenty-one Python tests.
A clean standalone Metal build passes nine GPU executables in 8.26 seconds.
Both runs enable Metal API and GPU shader validation. The updated NVIDIA migration
reference targets pass in 32.16 seconds. The CUDA engine implementation is unchanged
by this increment; the earlier complete CUDA regression remains the latest full-engine run.

### External-energy backflow

Radiation now returns a per-color fraction of the combined usable/raw emission
to the external-energy pool. Credits are accepted in full when the updated pool
does not exceed its limit; rejected credits leave the photon energy unchanged.
Full backflow can return energy without creating a photon or consuming an ID.
Positive emissions below the photon creation cutoff still participate in backflow.
The settings converter carries the pool, cap, and ten color factors, and
`getExternalEnergy()` exposes the updated pool.

CUDA accumulates this pool as a double within a timestep and rounds it to float
between timesteps. Metal has no native double arithmetic, so the port implements
the required nonnegative binary64 addition, subtraction, and float conversions
with integer operations and round-to-nearest-even. CPU and Metal checks compare
524,531 cases each against native double arithmetic, including subnormals,
cancellation, exponent gaps, rounding ties, and float conversion boundaries.

The GPU gathers positive radiation events into a compact index list and processes
their credits in a serial ledger, avoiding dropped transactions or GPU spin waits.
CUDA's concurrent transaction order and random streams differ, so the backends
are compared by energy accounting and statistics rather than identical acceptances
in capped cohorts. Rejected credits preserve CUDA's add-then-refund rounding.
Particle ID exhaustion rolls back both the donor debit and the associated credits.
The additional scans and serial ledger still need profiling in full simulations.

Nine budget checks cover both donor pools, color selection, full backflow, exact
cap boundaries, small-credit accumulation, add/refund rounding, tiny emissions,
ID rollback, timestep rounding/batching, and invalid settings. One scene check
verifies parameter conversion. Four new CUDA cohorts cover varying color factors,
full backflow, a partially filled cap, and a blocked pool. Their comparator checks
per-emitter whole-credit behavior, global pool conservation with derived float
rounding bounds, particle geometry, age, and radiation statistics. At this checkpoint,
source inflow and biological use of the pool remained pending.

The combined macOS run passes all twenty-two CTest entries in 21.73 seconds:
558 C++ checks, the 100-scene capture/comparison, and twenty-three Python tests.
A clean standalone build followed by the final incremental update passes eleven
Metal executables in 9.04 seconds. Both runs enable API and GPU shader validation.
The final arithmetic checks also exercise the actual Metal float bit-cast wrappers
and random operands across all finite exponents. The updated NVIDIA migration
reference targets pass in 35.74 seconds. This stage changes no CUDA engine code;
the earlier full-engine regression remains the latest complete CUDA suite run.

### External-energy source inflow

Active sources now request each color's inflow rate multiplied by their relative
strength. These requests are independent; source weights are not normalized.
The implementation preserves the total-rate, per-request, and granted-energy
cutoffs, including debiting a grant that falls below the particle creation cutoff.
A pool equal to the finite `FLT_MAX` sentinel is unlimited and is not debited.
Other pools grant the available amount when a request cannot be fully funded.
The source settings converter carries all ten inflow rates.

The GPU ledger grants at most forty sources times ten colors, then creates
`max(1, min(1000, int(grantedEnergy / 10)))` particles for each eligible grant.
Each particle receives the grant divided by its count. Creation samples the
existing circle/rectangle source geometry and angle rules at the source's old
position; source motion happens afterward. New particles join the population
after the existing particles' movement, merging, absorption, and splitting.
Backflow from the same timestep can fund inflow. Radiation, split children, and
inflow particles share a checked ID range; an exhausted inflow range leaves its
grant unpublished and its pool debit unapplied.

Capacity reservation bounds particle creation before GPU submission. Grant tasks
stay on the GPU, and emission uses their offsets to locate each source/color
range. Only final population/birth counters and the small budget value return to
the host. Source/color transaction order is serial on Metal and concurrent across
sources on CUDA, so competing sources can receive different valid partial grants.
GPU random streams also differ; complete random-state persistence remains pending.

Twelve GPU checks cover finite, empty, partial, and unlimited pools, all forty
sources and ten colors, weights, particle limits, cutoffs, disabling layers,
source motion, same-frame recirculation, newborn exclusion, the shared ID range,
ID exhaustion, growth, batching, and invalid requests. A scene test verifies rate
conversion and readback of new particles into ALIEN descriptions.

Ten new CUDA reference scenes check these source rules, including tiny discarded
grants and double accumulation followed by one float rounding per frame. Their
comparator requires exact counts and final pool values when fully funded,
bounded partial grants, equal energy within each grant, source geometry,
directions, speed/position distributions, and global energy accounting. CUDA's
`-use_fast_math` division produces a measured one-ULP difference for some grants;
the comparator permits one float ULP for particle energy and rejects two ULPs.
Its rounding bounds are local to division and preserve exact budget checks.

All 110 CUDA/Metal scenes pass. The combined macOS run passes twenty-three CTest
entries in 22.19 seconds, covering 571 C++ checks and twenty-seven Python tests.
The standalone Metal build passes twelve executables in 9.92 seconds. Both runs
enable Metal API and GPU shader validation. These results establish source inflow
in the physics prototype; full biological source-driven scenes remain a migration
gate.

The updated NVIDIA migration capture/comparison and comparator targets pass in
38.32 seconds on the authorized remote GPU. CUDA engine implementation files
remain unchanged by this stage, so the earlier complete engine regression is
still the latest full CUDA suite run.

### Particle conversion and object growth

Energy particles can now become free cells when their surviving energy is greater
than or equal to their color's normal-cell threshold. The settings converter maps
the enable flag and all ten thresholds. Conversion runs after movement, merging,
absorption, splitting, and the existing objects' age/friction/graph work. It only
examines surviving particles from the population present at frame start.
Radiation, split children, and source inflow therefore wait until a later frame
before becoming cells. A converted split parent no longer causes compaction to
discard its newborn energy child.

Converted cells keep the moved particle's position, velocity, energy, and color.
They receive a new shared-allocator ID, random stiffness, age zero, density one,
no connections, and clear object/energy flags. Existing-cell updates begin on
the next timestep. The creation range is checked before any candidate is removed;
ID exhaustion leaves the candidates alive.

Object population growth uses geometric buffer capacity and GPU blits, preserving
existing positions, graph ranges, density/history, and random streams. New slots
are initialized on the GPU. Connection reservations, incoming indices, rigidity
storage, radiation buffers, and later grid rebuilds follow the increased object
count. When existing capacity can cover every candidate, creation stays in the
current command buffer. Otherwise the host reads the proposed count and grows
buffers only when necessary. This synchronization and allocation policy still
needs profiling in representative full simulations.

`getObjectIds()` and `getParticleProperties()` expose the growing population.
`MetalSceneConverter::updateScene` validates an entire snapshot before applying it,
preserves existing object metadata, adds new free cells, and removes converted
energy particles. It also handles delayed readback after new free cells have
formed connections. Unknown types, duplicate/colliding IDs, invalid graph data,
or invalid energy/motion values cannot partially update the description.

Eleven GPU checks cover inclusive color thresholds, disabled conversion, newborn
defaults/cadence, periodic motion, split-child retention, source/radiation newborn
exclusion, merge ordering, ID exhaustion, multi-block and repeated growth,
existing physics/graph preservation, batched steps, and an already-advanced
radiation random stream. Three scene checks cover conversion parameters,
serialization, metadata preservation, atomic validation, and delayed graph
readback.

Six additional CUDA scenes cover full and color-filtered cohorts, disabled and
insufficient-energy cases, periodic motion, and growth beside an existing graph.
The comparator matches new cells to moved parents, permits different new IDs and
random stiffness, checks uniform stiffness statistics, and then verifies stable
identity, energy/color/type, zero birth age, later friction/motion, and retained
below-threshold particles. Complete biological behavior remains outside these
physics-reference checks.

All 116 CUDA/Metal scenes pass. The combined macOS run passes twenty-four CTest
entries in 23.55 seconds, covering 585 C++ checks and thirty Python tests. The
standalone Metal build passes thirteen executables in 11.46 seconds. Both runs
enable Metal API and GPU shader validation. The updated NVIDIA migration
capture/comparison and comparator targets pass in 42.32 seconds. This stage
changes no CUDA engine implementation files; the earlier complete CUDA regression
remains the latest full-engine suite run.

### Color-transition aging

The aging kernel now applies ALIEN's color-transition rules to dynamic cells and
free cells. It increments unsigned age first, selects a rule using the original
color, and changes color only when a positive duration has been strictly exceeded.
The transition resets age even when its target is the current color. Zero and
negative durations disable the selected transition. Static objects, solids, and
fluids keep their existing age and color; disabling color transitions still permits
ordinary aging through `enableCellAging`.

Rules use the first enabled layer whose weight is below `1e-4`; they are not
blended. A matching layer with a disabled duration also blocks later layers and
the base rule. Geometry uses periodic circle/rectangle coverage, opacity, and
fadeout. The lookup observes the object's advanced position and each layer's
position before that timestep's layer motion. The settings converter maps the
toggle, ten base rules, and each layer's enable flag/rules.

Radiation and absorption run before aging, so they use the original color in the
transition frame. Later radiation observes both the new color and the reset age.
Converted newborns begin aging on the next frame. Object growth and full scene
readback preserve the resulting age/color while retaining existing cell metadata.

Ten GPU checks cover strict thresholds, single-rule application, all object types,
disabled/nonpositive durations, unsigned overflow and signed-duration boundaries,
same-color resets, first-layer precedence, opacity/fadeout/periodic coverage,
moving coverage, radiation/absorption ordering, newborn exclusion, batching, and
invalid targets. Two scene checks verify parameter conversion, readback,
serialization, and rejection of invalid targets.

Twelve deterministic CUDA reference scenes exercise these rules. The comparator
checks each captured age/color against an independent timestep model as well as
against the other backend. Additional comparator tests reject matching captures
that contain premature transitions, missing age resets, extra transitions, wrong
layer precedence, or a disabled-toggle mismatch. Activation countdowns, cell-state
transitions, creature host confirmation, and head-update propagation are still
pending; this stage does not implement those biological rules.

All 128 CUDA/Metal scenes pass. The combined macOS run passes twenty-five CTest
entries in 21.35 seconds, covering 597 C++ checks and thirty-three Python tests.
The standalone Metal build passes fourteen executables in 5.73 seconds. Both
runs enable Metal API and GPU shader validation and follow clean rebuilds after
the shared layer layout changed. The updated NVIDIA migration reference targets
pass in 45.55 seconds. CUDA engine implementation files remain unchanged; the
earlier complete CUDA regression is still the latest full-engine suite run.

## Cell activation and creature head updates

The next stage adds explicit cell and creature GPU metadata. Converted scenes
enable cell-state processing; direct physics-prototype inputs can opt in through
`PhysicsSettings::enableCellStates`. Upload validates metadata and ownership before
replacing the live scene. Object-buffer growth preserves the metadata, and newly
converted free cells receive empty cell state. Birth ID allocation now includes
creature and genome IDs as well as physical object and energy-particle IDs.

Aging decrements activation time only for nonstatic ready cells. State changes
use the previous state: being-activated cells become ready, and under-construction
cells activate when their first connected cell is being activated. Static cells
become ready. Stale cells and abandoned under-construction heads become dying;
this stage does not remove them. The under-construction flag used by absorption
is synchronized with the resulting state for the following timestep.

Every hundred timesteps, connected constructor offspring are confirmed and each
active creature advances its head-update counter once. On the following frame,
head cells acquire that counter and the genome's front angle. Other cells propagate
newer values one edge per frame within their own creature, preserving connection
order and periodic angles. Their byte-sized stale counters increment, wrap, or reset
when an update arrives. Head propagation also uses the original bending reference
angles of initialized automatic/manual muscles, as detailed below. Structural
restoration of those angles during construction and void processing remains pending. Creature confirmation is runtime state and is not yet persisted in a complete
Metal simulation checkpoint.

Scene conversion and readback preserve cell states, activation/stale counters,
head flags, head-update IDs, optional front angles, and creature counters. Invalid
readback is rejected before modifying the description. Reference fixtures now
canonicalize creature/genome IDs to avoid compiler-dependent argument-evaluation
order when generating shared scene inputs.

Twelve GPU checks cover activation chains across threadgroups, first-neighbor
selection, static states, stale thresholds, abandoned heads, constructor confirmation,
per-creature clocks, angle propagation, creature boundaries, absorption ordering,
growth/batching, and invalid metadata. Three additional scene checks cover roundtrip
serialization, atomic rejection, and the expanded ID namespace. Twelve new CUDA
scenes capture cell and creature metadata. Six additional comparator tests reject
incorrect states, counters, ownership, angles, missing metadata, and duplicate
creatures while accepting wrapped front angles.

All 140 CUDA/Metal scenes pass. The combined macOS run passes twenty-six CTest
entries in 24.17 seconds, covering 612 C++ checks and thirty-nine Python tests.
The standalone Metal build passes fifteen executables in 12.95 seconds. Both
runs enable Metal API and GPU shader validation. The updated NVIDIA migration
reference targets pass in 49.22 seconds. CUDA engine implementation files remain
unchanged. These checks establish parity for the captured state/head-update rules;
energy sharing, neural processing, cell functions, construction, mutation, death,
and object garbage collection remain incomplete.

## Cell energy sharing

Converted scenes now enable `PhysicsSettings::enableCellEnergyFlow`. Each cell
selects one connection using the full 64-bit timestep modulo sixty, then the
connection count. Sharing crosses creature boundaries and excludes non-cell
neighbors. Usable-energy sharing also includes static, under-construction, and
being-activated cells, matching CUDA. Transfers run after positions advance and
before aging, activation, source inflow, and graph deletion are committed.

Usable-energy transfers are capped at two units per directed edge per timestep.
The donor's color selects normal energy and minimum energy; minimum energy uses
ordered parameter-layer blending at the donor's advanced position. The original
balance is checked against that minimum, so an allowed transfer can leave the
donor below it. The low-energy branch uses the donor's balance, as in the current
CUDA implementation. Ready, unfinished constructors receive priority. The GPU
derives completion from the current connection to the last offspring and its
node, concatenation, and branch indices, so breaking or reconnecting that bond
affects the following transfer. Genome-dependent limits are uploaded with the
cell metadata; future construction/mutation processing must keep those limits
current when it changes a genome.

Raw-energy conduction requires both cells to be ready and the recipient to be a
digestor below the strict one-hundred-unit threshold. The threshold is checked
before transfer, so a recipient can finish above it. Color conductivity limits,
the factor of three, conversion-weighted target energies for two digestors, and
the two-pure-conductors fallback follow CUDA's formulas. This stage implements
conduction; digestor conversion of raw energy into usable energy remains pending.

Device-coherent two-object locks protect both energy pools. A completion buffer
and repeated dispatches ensure every selected directed edge finishes without
spinning while holding a conflicting lock. Only the remaining-work count reaches
the CPU. This serializes contending updates; CUDA's float atomics can produce a
different valid distribution. The cohort comparison therefore checks conservation,
finite/nonnegative balances, per-cell debit caps, and decreasing distribution
variance rather than identical intermediate balances. Cell-state, geometry, and
topology checks still apply to that cohort.

Thirteen GPU checks cover usable-energy caps/equalization, original-balance
minimum checks, constructor priority/readiness/completion, static/unready cells,
cross-creature sharing, non-cell exclusion, full-clock connection selection, raw
conductivity and cutoff rules, conversion weights, ordered layers, changed priority
after bond removal, multi-threadgroup contention, and invalid/disabled inputs.
Two scene checks cover parameter conversion, digestor metadata readback and atomic
rejection, and constructor completion across genome/offspring configurations.
Nine deterministic CUDA scenes and one 1,025-cell contention cohort extend the
corpus to 150 scenes. Six additional comparator tests reject matching captures
with lost energy, negative balances, excessive transfers, or failure to equalize.

All 150 CUDA/Metal scenes pass. After clean rebuilds for the shared cell/layer
layout changes, the combined macOS run passes twenty-seven CTest entries in
24.83 seconds, covering 627 C++ checks and forty-five Python tests. The standalone
Metal build passes sixteen executables in 14.21 seconds. Both runs enable Metal
API and GPU shader validation. The updated NVIDIA migration reference targets
pass in 52.29 seconds; CUDA engine implementation files remain unchanged. These
results cover energy sharing and conduction;
the complete cell processors, construction, mutation, cell removal, application
backend, and GUI remain migration work.

## Neural signals and digestor conversion

Converted scenes now enable neural processing, cell-event updates, and digestor
conversion. These stages follow CUDA's six-timestep cell-function schedule, after
aging/state updates and before friction. Direct physics inputs can independently
select `enableNeuralSignals`, `enableCellEvents`, and `enableDigestorConversion`.
`forceCellFunctionExecution` overrides the schedule for future preview integration;
it does not implement the application's complete preview behavior.

Neural networks retain signed eight-bit weights with scale thirty-two, twelve
output rows, sixteen inputs, six connection weights, biases, and per-row activation
functions. Inputs combine weighted neighboring cell signals, four private memory
values, and energy/attack/age/speed telemetry. Non-cell and under-construction
neighbors are excluded. A proposal dispatch reads the old activities, and a second
dispatch applies every result, preserving simultaneous signal propagation.
Under-construction cells retain their activity and clear their highlight; other
states, static cells, and cells with a pending activation countdown still compute
signals, matching CUDA's neural eligibility rule.

The memory gate opens only when accumulated input zero is strictly above `0.1`.
That gate input is excluded from memory-output dot products. A closed gate retains
existing memory, including values outside the normal output clamp. Tanh, binary
step, identity, absolute value, Gaussian, and modulo activations follow CUDA's
formulas and clamp calculated outputs to `[-2, 2]`. The binary step uses `1e-4`.
Energy telemetry observes sharing before digestor conversion, age observes the
current aging update, speed precedes friction, and attack telemetry precedes event
expiration. Highlight intensity uses the signal-zero deviation plus attack state.

Event counters decrement on cell-function ticks. Attacked event positions advance
by six timesteps of the object's velocity and wrap periodically, including their
last active tick. The runtime supports cell and free-cell events; the existing
`FreeCellDesc` does not expose event fields, so free-cell event checkpoint support
remains part of complete persistence integration. Cell event metadata, networks,
signals, and memory upload/readback are supported, with atomic rejection of invalid
snapshots. Networks and activity survive GPU object growth, and newborn free-cell
activity/event buffers are cleared.

Digestors convert the smaller of available raw energy and
`(1 - conductivity) * maxRawEnergyConversion[color] * 6`, preserving total energy.
They run when the current state is neither under construction nor being activated
and activation time is zero. This includes eligible static and dying cells. Their
conversion follows neural processing and event updates, so its usable-energy gain
first appears in subsequent neural telemetry. Raw conduction still runs every
timestep before these stages. Other cell processors remain unimplemented.

Fourteen GPU checks cover signal staging/cadence, weighted quantized matrices,
every activation function, strict memory gates, telemetry/highlight ordering,
state eligibility, event expiration and periodic motion, digestor timing/rates,
growth/batching, multiple threadgroups, forced/disabled execution, connection-table
bounds, and atomic input rejection. Three scene checks cover neural/event upload,
readback and serialization, invalid dimensions/snapshots, and converted digestor
parameters with telemetry ordering. Sixteen CUDA scenes add neural and digestor
coverage, including a 1,025-cell neural cohort.

The reference protocol now captures signals, memory, highlights, events, and
conversion settings. An independent float32 timestep model checks isolated digestor
rates, activation timing, and available-energy limits in both captures. Nine new
Python checks reject wrong neural activity/events, invalid dimensions or numeric
values, altered conversion settings, and matching-but-incorrect conversion timing.
The generated golden is stored as compact JSON, reducing it from 111 MB to 40 MB
without changing its data; capture provenance hashes match the fixture sources.

All 166 CUDA/Metal scenes pass. The combined macOS run passes twenty-eight CTest
entries in 32.19 seconds, covering 644 C++ checks and fifty-four Python tests.
The clean standalone Metal build passes seventeen executables in 15.80 seconds.
Both runs enable Metal API and GPU shader validation. The updated NVIDIA migration
reference targets pass in 57.63 seconds; CUDA engine implementation files remain
unchanged. These checks establish the implemented neural, event-update, and digestor
rules, rather than complete simulation equivalence. The application-facing backend,
other cell processors, construction/mutation, removal/garbage collection, full
persistence, and GUI/rendering remain migration work.

## Signal generators and memory cells

Converted scenes enable `enableSignalCellFunctions`. Generators run after neural
signals/events and before digestor conversion; memory cells run after digestors.
Both use the six-timestep cell-function schedule and require activation time zero
and a state other than under construction or being activated. Eligible static
and dying cells also execute, following CUDA's operation collection rule.

Generators implement square and sawtooth output, signed time offsets combined
with unsigned pulse counters, additive/replacement modes, and output clamping.
Square waves use integer half periods. Nonpositive periods leave the generator
unchanged while preceding neural processing still takes place. After a valid
output, the unsigned pulse counter adds six and subtracts the period at most once;
this intentionally preserves CUDA's behavior for periods smaller than six and
counter overflow. Generator output uses channel zero, and its update follows the
neural highlight calculation.

Memory cells maintain up to thirty-two eight-channel entries in addition to their
private neural memory outputs. All four modes are implemented:

- Integrators initialize one entry from the current signal, then update every
  stored channel with the configured weighted average and expose selected channels.
- Delays reset their ring on a size change, write all channels, and expose the
  oldest selected channels only after warmup. A zero delay leaves state unchanged.
- Recorders support writable/read-only triggering, immediate recording/playback,
  strict positive/negative action thresholds, masked playback, counter correction,
  and transitions back to idle after a recording or playback finishes.
- Storage cells round and clamp the index derived from the absolute action value.
  Read-only mode always reads; otherwise its sign selects reading or writing.
  Writes store every channel, and reads expose the channel mask.

Each object carries a small indexed signal-cell header, and only memory cells
reserve entry blocks in a separate GPU pool. Upload validates storage bounds,
disjoint blocks, modes, channel counts, and finite values before replacing live
state. Object growth preserves headers and the existing pool; newborn free cells
receive empty signal-cell metadata. Readback restores pulse counters, stored
entries, delay indices/initialization, and recorder state/counters. Generator and
all memory modes roundtrip through existing object serialization.

CUDA can leave unwritten delay slots uninitialized during warmup. The import
adapter normalizes non-finite values only in those unused slots, preserving finite
values and initialized history. Non-finite initialized history is rejected.
Reference captures compare every provided initial entry, all written slots during
warmup, and complete history once initialized. Unwritten slots are represented as
`null`; the comparator rejects a `null` that would hide an initialized slot. This
avoids assigning meaning to arbitrary heap contents while preserving checks on
every defined value and all process counters.

Thirteen GPU checks cover waveform/counter boundaries, additive clamping,
readiness and neural ordering, all memory modes, masks, empty/disabled storage,
counter correction, batching/growth, a 1,025-cell memory pool, and atomic rejection
of invalid/overlapping storage. Four scene checks cover configuration/process-state
readback, serialization, malformed snapshots, and safe import of partial delay
history. Seventeen new CUDA cases cover all modes, initialized/cold state, a
generator-delay network, and a mixed 1,025-cell signal cohort. Five new Python
checks validate generator counters/settings, stored entries, metadata presence,
dimensions/numeric values, and the handling of unwritten delay slots.

All 183 CUDA/Metal scenes pass. The final combined macOS run passes twenty-nine
CTest entries in 25.41 seconds, covering 661 C++ checks and fifty-nine Python tests.
The clean standalone Metal build passes eighteen executables in 23.95 seconds.
Both runs enable Metal API and GPU shader validation. The updated NVIDIA migration
reference targets pass in 61.50 seconds; CUDA engine implementation files remain
unchanged. At that checkpoint, remaining cell behavior included depots, sensors, attackers, injectors,
muscles, defenders, reconnectors, detonators, communicators, and void cells, along
with construction/mutation/removal and the application-facing integration gates.

## Depot storage and communication

Converted scenes now enable `enableDepots` and `enableCommunication`. Both follow
the six-timestep cell-function schedule. Depots execute after generators and before
digestors; communication executes after memory cells. A depot or sender must have
activation time zero and a state other than under construction or being activated.
Eligible static/dying cells still execute. Receivers can accept messages while
unready, under construction, or waiting for activation, matching CUDA.

Depots use the absolute channel-zero trigger threshold, including equality at
`0.1`. Positive action stores usable energy above the color's normal energy, up
to two units per function execution. Storage respects the smaller of the configured
limit and the global five-hundred-unit cap. Negative action releases up to two
stored units. CUDA's overfull correction is preserved: shrinking a limit can
return more than two units from storage in one execution. Raw energy is unchanged,
and raw/usable/stored energy is conserved across the reference cases. Neural
telemetry and energy sharing retain their earlier positions in the timestep.

Communication copies eight public signal channels while retaining the receiver's
private neural memory and earlier highlight calculation. Senders require an active
channel-zero signal and initialized front angle. Receivers require an initialized
front, a different creature, an allowed sender color, and a matching lineage rule.
Lineage comparison uses the creature's lineage ID; signed description values retain
their full bit pattern in the GPU representation.

Reference direction comes from the first connection, with north as the unconnected
default and east as the fallback for a coincident connection. The front angle and
encoded channel-one angle determine the source direction. One-way senders transmit
only outside the configured one-hundred-degree facing cone. Channel three uses
the existing reciprocal distance encoding: nonpositive signals mean an infinitely
distant source. Finite messages translate the source direction to the receiver
and encode the original source distance plus sender-to-receiver distance. A message
replaces an infinite or at-least-as-distant current signal; a closer existing
finite signal is retained.

The search preserves CUDA's timing and integer geometry. Receiver grid buckets are
snapshotted before physics; sender scan centers and direction/distance calculations
use positions after movement. Circular integer bucket membership, zero range,
periodic wrapping, and overlapping receivers are covered. Metal rebuilds the
current spatial grid and assigns one thread to each receiver, which queries nearby
senders against its saved bucket. This avoids competing writes to a receiver.
Equal-priority senders can win in a different order from CUDA; the tie comparison
accepts either complete sender payload while checking its route geometry and
rejecting torn or fabricated channel combinations.

The indexed signal-cell header now carries depot and communication data, and
creature metadata carries lineage IDs. Object growth preserves these fields.
Scene conversion/readback supports stored depot energy and signed lineage values,
validates communicator settings, and rejects invalid snapshots atomically. Depot
state and communicator configuration roundtrip through object serialization.

Fifteen GPU checks cover payload/distance translation, filters/lineage, exact
triggers, unready receivers, one-way cones, route priority, periodic/zero ranges,
moving bucket membership, connection/front references, a 1,025-receiver stress
case, scheduling/highlights, depot conservation/caps/recovery, activation/colors,
growth, and invalid uploads. Three scene checks cover storage and serialization,
signed lineage filters, and atomic rejection. Twenty new CUDA cases cover these
behaviors, including a receiver cohort and nondeterministic sender ties. Eight
new comparator tests verify stored-energy conservation, metadata/lineage, and
tie-payload validity.

All 203 CUDA/Metal scenes pass. The combined macOS run passes thirty CTest entries
in 32.65 seconds, covering 679 C++ checks and sixty-seven Python tests. The clean
standalone Metal build passes nineteen executables in 18.96 seconds. Both runs
enable Metal API and GPU shader validation. The updated NVIDIA migration reference
targets pass in 67.01 seconds; CUDA engine implementation files remain unchanged.
Remaining cell-function areas are sensors, attackers, injectors, muscles, defenders,
reconnectors, detonators, and void cells. Construction/mutation/removal, complete
backend/persistence integration, rendering, and distribution remain migration gates.

## Sensor spatial grids

The initial sensor-grid checkpoint added GPU primitives for CUDA's eight-unit
density slots and hierarchical solid occupancy. At that checkpoint, they were
compiled into the shader library but not dispatched by `MetalPhysics::step`.
The detection integration added afterward is recorded below.

Solid occupancy uses eight-by-eight tiles, a thirty-two-unit coarse block level,
and periodic copies of positions near the lower boundaries. Rectangle queries
read paired thirty-two-bit tile words and preserve the original inclusive area
and wrapping rules. Blocks adjacent to a solid are marked, and the last row and
column of blocks remain conservatively occupied, matching CUDA's boundary rule.
Atomic word updates preserve overlapping writes without requiring sixty-four-bit
GPU atomics.

Density accumulation preserves CUDA's truncation and linear-index rules, including
nonmultiples of eight and relocation positions outside the world. Energy uses a
float compare/exchange sum. Free-cell color and total counts accumulate in separate
atomic counters, then reconstruct CUDA's two packed sixty-four-bit sums before
extracting byte counts. This retains byte overflow and carries into adjacent colors
and the total byte; independently saturating or truncating each color would give
different results. Separate fill kernels allow solid occupancy and density to be
captured at their respective physics stages when runtime integration is added.

Eight GPU checks compare the shader queries with a CPU model using the original
packed additions and brute-force occupancy. They cover all 1,024 color masks,
concurrent writes from 65,539 entities, counter carries, populated/empty frame resets,
separate snapshot stages, tile/block boundaries, periodic areas, truncated density
coordinates, and worlds ranging from one unit to 257 by 193 units. The isolated
shader test and the complete engine shader library both compile successfully.

Clean builds pass all thirty-one combined macOS CTest entries in 34.96 seconds and
all twenty standalone Metal executables in 29.12 seconds, with Metal API and GPU
shader validation enabled. The existing 203 CUDA/Metal comparisons remain passing;
this checkpoint adds no sensor detection reference cases and does not establish
sensor equivalence. Next work is the four detection modes, occlusion and own-bond
blocking, relocation, attacker tags, scene state, and CUDA reference comparisons.

## Sensor detection and runtime integration

Converted scenes now enable `enableSensors`; direct `PhysicsSettings` use keeps it
opt-in. Sensors execute on the six-timestep cell-function schedule, after generators
and before depots. Execution requires activation time zero, a state other than
under construction or being activated, and an initialized front angle. Automatic
triggering and the absolute manual threshold of `0.1` follow CUDA, including static
and dying cells that otherwise qualify.

All four detection modes are implemented. Energy and free-cell sensors query the
eight-unit density slots, including color masks and packed-count carries. Creature
sensors filter by identity, color, reported creature cell count, and lineage. Their
seventeen-by-seventeen near scan takes precedence over the sixty-four randomized
rays. Rays advance in eight-unit steps; solid sensing instead follows occupancy
blocks/tiles and refines hits against a solid's three-quarter-unit neighborhood.
Initial scans preserve own-creature connection blocking and solid occlusion.

A separate object grid and solid occupancy snapshot retain pre-physics buckets.
The object list preserves CUDA's capped insertion and traversal rules instead of
using the prototype's unbounded physics lists. Density fills run after fluid
displacements and before energy/object movement. Newly emitted radiation contributes
to the density snapshot. Communication can subsequently rebuild its own current
grid without changing sensor inputs. Cell-function output geometry reads live
positions and connection references, as in the original processor.

Match reduction uses the original packed distance/density/angle/creature ordering.
Quantization, the signed-angle decoding offset, relative front/reference direction,
and reciprocal distance signal encoding are retained. Success writes public
channels zero through three; other public channels and private memory remain
unchanged. Failure clears channel zero and the relocation cache, retaining the
other channels. Solid success retains an existing cache without creating a new
one, matching the original behavior.

Negative channel zero with a cached match selects relocation. Its sixty-four
columns search the original sixty-four-by-sixty-four area, taking the first match
in each column before reducing. Creature relocation uses the cached low sixteen
ID bits rather than the normal color/size/lineage filters. The final quantized
distance uses inclusive range checks and solid occlusion. This intentionally
differs from the strict lower bound in the initial near-creature scan.

Creature detection emits up to four sparse attacker-tag records: the matched
creature and the three nearest additional distinct matching creatures. Records
carry the detecting creature's low ID bits and color mask and reset each sensor
execution, including skipped/unready sensors. They preserve the membership and
color-union information needed by attackers; the attacker processor and an indexed
consumer of these records remain to be implemented. Tags are temporary GPU state,
not serialized creature description fields.

Sensor configuration and cached matches have validated upload/readback planes.
Scene conversion preserves native sixteen-bit settings, creature cell counts,
lineage, and process state; invalid readback leaves the scene unchanged. Object
growth preserves existing sensor buffers and clears newborn free-cell metadata.
The derived sensor index list currently changes on upload; construction and genome
mutation must refresh it when those processors are ported. Per-object random streams
remain reproducible across step batches. Their draws are independent of CUDA's
shared random generator, so randomized hits need geometric/statistical comparison
rather than point-for-point trajectory matching.

Sixteen GPU checks cover all modes, triggers/readiness, filters, near/far scans,
own-bond and solid blocking, relocation's cached-ID and column-order rules, channel
and cache behavior, periodic/old buckets, radiation and moving density sources,
four-target tags, scheduling/batching, invalid uploads, sixty-five concurrent sensor
groups, and object growth. Three scene checks cover all modes and serialization,
creature counts and GPU cache readback, and atomic rejection. Four comparator tests
exercise sensor settings, cached identity/position, missing metadata, and periodic
tolerance. All seventy-one comparator tests pass.

Fourteen new deterministic CUDA cases cover near-creature matches, color/size/lineage
filters, manual triggers, range limits, periodic geometry, empty energy/solid/free
scans, cached-creature relocation, and old-bucket timing. All 217 CUDA/Metal scenes
pass. The largest absolute sensor-case difference is `3.814697265625e-6`.

Clean builds pass all thirty-two combined macOS CTest entries in 39.42 seconds and
all twenty-one standalone Metal executables in 25.61 seconds, with Metal API and
GPU shader validation enabled. The updated NVIDIA reference targets pass in 70.03
seconds. SHA-256 checks of all 184 original engine C++/CUDA source files match the
original revision in both remote snapshots. This is a reference-target regression,
not a new run of the complete legacy engine suite.

At that checkpoint, remaining sensor validation included randomized successful
energy/free-cell/solid and far-creature captures, occlusion/relocation under combined
fluid motion, and CUDA attacker-tag integration. Attackers, injectors, muscles, defenders,
reconnectors, detonators, void cells, construction/mutation/removal, production
backend/persistence integration, rendering, and distribution remain migration work.

## Randomized sensor hits and wall occlusion

Seven new CUDA/Metal cohorts exercise successful randomized hits for all four
sensor modes and solid-wall occlusion for energy, free cells, and creatures. Each
contains 128 sensors in isolated sixty-four-unit regions of a 1,024-by-512 world.
Targets occupy a complete eight-by-eight region beyond the near-creature scan;
energy sensors instead see a stationary 128-unit particle in that density slot.
Free-cell targets use one allowed color. Occluded cohorts place a continuous solid
wall across every path to the target region. Particle splitting, transformation,
radiation, fluid forces, and death are disabled or have zero strength in these
fixtures so the target geometry remains fixed.

The comparator independently validates the fixture layout and each backend's
results. Successful cohorts require every sensor to find a target, report the
expected density/mass, retain unrelated channels, and publish quantized angle and
distance values. Energy/free-cell/creature rays must reach the populated target
slot. Cached positions must reconstruct from their reported rays, and cached
creature bits must identify the target creature. Solid distances are checked
against analytical ray/circle intersections with the original three-quarter-unit
hit radius, including the first surface along the reported ray. Occluded cohorts
require all 128 sensors to report no hit and no cached match.

Random streams differ across backends. For these seven named cohorts, the
comparator checks randomized successful angle/distance/cache outputs geometrically
and compares their distributions instead of requiring identical draws. Other state
and initial conditions retain the existing comparisons; deterministic sensor cases
still compare every output channel and cache position directly. Each capture also
requires at least sixty-four distinct angle bins to reject a repeating short random
sequence.

Two-sample Kolmogorov-Smirnov checks compare distances and angles after restoring
their published quantization bins. This prevents reciprocal/normalized-signal
decoding roundoff from creating artificial distribution differences. Reports retain
sample counts, distinct angles, means, KS statistics, and the threshold. With 128
hits per backend, the configured threshold is `0.2781564`. The eight CUDA/Metal
statistics range from `0.0703125` to `0.1484375`.
Both captures satisfy every geometric and occlusion check. This establishes the
tested distribution agreement, not identical GPU random sequences.

Thirteen additional comparator tests cover independent valid draws, matching but
incorrect rays/caches/masses/identities, incorrect solid surfaces, biased
distributions, missing targets, unrelated neural state, occlusion, quantization,
decoding roundoff, repeating angles, and preservation of strict comparison outside
the named cohorts. All eighty-four comparator tests pass.

The expanded, provenance-checked corpus contains 224 passing CUDA/Metal scenes.
All thirty-two combined macOS CTest entries pass in 35.85 seconds with Metal API and
GPU shader validation enabled. The three updated NVIDIA reference targets pass in
90.38 seconds, including a fresh capture, comparison, and comparator unit tests.
The original engine implementation is unchanged. This remains a reference-target
regression rather than a new run of the complete legacy engine suite.

At that checkpoint, next work was the attacker processor and its consumption of sensor tags. Combined
fluid-motion/occlusion/relocation scenarios, construction-driven sensor creation,
and complete GPU random-state save/load remain integration validation work.

## Attacker transfers, defenses, and costs

Converted scenes now enable attackers; direct `PhysicsSettings` keep the processor
opt-in. It executes after sensors and before depots on the six-timestep function
schedule. Attackers must be nonstatic, ready for cell functions, manually triggered
by channel zero, and below the strict two-unit raw-energy threshold. The layered
usable-energy minimum and attack cost determine affordability. Channel two reports
success; channel zero remains the trigger. Shared channel constants are checked
against the original interface at compile time.

Sensor tags now have a GPU index grouped by target creature. Atomic counts,
hierarchical prefix sums, and scatter retain every live tag without a dense
creature-pair table. Attackers query only their target's records. Repeated records
for a detecting creature retain the union of allowed colors, including the original
low-sixteen-bit detector identity semantics. Indexing resets on each function
execution; tests cover 257 concurrent sensors targeting one creature, multi-level
scans, clearing stale tags, and repeated detector masks.

Attacks query the pre-physics capped object grid and test live positions, detached
flags, static targets, and blocking connection segments. The original unwrapped
distance rule is preserved even when grid buckets wrap. Free-cell attacks apply
the color mask and layered food-chain matrix. Creature attacks require a current
sensor tag, exclude the same creature and direct offspring, and apply passive
defenders, lineage protection, and layered size protection. Defender strength uses
the attacker's color. The victim and connected anti-attacker defenders count even
when those defenders are unready or static, matching the source processor.

Only usable energy, stored depot energy, and constructor reserved energy can be
stolen from creature cells. Withdrawal drains depot storage, constructor reserves,
then usable energy; raw energy remains untouched. Free-cell withdrawal retains
CUDA's strict rollback when the requested amount equals the entire pool, while
creature-pool withdrawal accepts equality within its epsilon. Compare/exchange float
atomics preserve concurrent accounting and rollback behavior. Incoming events select
a complete attacker position in a separate pass, avoiding competing partial event
writes. Successful attackers publish their own attacking event and retain their
earlier event-position metadata.

Eligible attempts pay their cost even without a successful target. Cost radiation
uses the original velocity perturbation, position formula, active-source routing,
and external-energy backflow cap behavior. The usable-energy debit reverts when
the original pool is below one. A separate late-emission stream allocates cost
particle IDs after ordinary radiation, splitting, and source inflow, and before
object transformation. Capacity growth and compaction include that stream. ID
exhaustion restores cost debits and backflow credits while preserving existing
particles. Per-object cost random streams remain reproducible across step batches.

GPU layouts now carry creature ancestry, constructor reserves, attacker/defender
configuration, and the additional layer parameters. Scene conversion/readback
preserves them and validates reserved energy and modes before changing the scene.
Layer conversion keeps attacker/victim matrix orientation. Object growth preserves
the new state. Per-object transfer/cost results are exposed for later statistics
integration; complete production statistics remain pending.

Eighteen attacker GPU checks cover transfers, gates, targets and masks, sensor-tag
requirements, protections, defenders, pool priority, connection blocking, cost
affordability and layer blending, backflow/source routing, mixed birth-ID ordering,
concurrent conservation, scheduling/batching, allocation rollback, and invalid
uploads. Three scene checks cover configuration/ancestry/reserve serialization,
GPU energy/event readback, and matrix/layer settings. The two new sensor-index
checks also pass. A comparator test rejects altered attacker/defender settings,
reserves, ancestry, and creature counts; all eighty-five comparator tests pass.

Fifteen deterministic CUDA cases validate free/creature transfers, exact-withdrawal
differences, color/static/radius/raw-energy gates, sensor tagging, offspring and
lineage protection, size/food-chain factors, depot/constructor priority, passive
defenders, and unaffordable costs. All 239 CUDA/Metal scenes pass. Capture metadata
now includes attacker/defender settings, constructor reserves, ancestry, and
creature cell counts across the complete corpus.

Clean builds pass all thirty-three combined macOS CTest entries in 47.65 seconds
and all twenty-two standalone Metal executables in 29.71 seconds with Metal API and
GPU shader validation enabled. The three updated NVIDIA reference targets pass
in 95.20 seconds. Original CUDA engine implementation files are unchanged; this
does not replace a complete legacy engine regression run.

The following checkpoint validates successful randomized cost emissions and
concurrent attacks against CUDA. Combined moving-grid/budget scenarios remain.
Injectors, anti-injector defenses, muscles, reconnectors, detonators, void cells,
construction/mutation/removal, complete backend/persistence integration, rendering,
and distribution remain migration work.

## Randomized attack costs and concurrent attacks

Nine additional cases bring the reference corpus to 248 scenes. Seven cost
cohorts each contain 512 isolated attackers, disable ordinary radiation, source
inflow, splitting, and transformation, and execute one cell-function timestep.
They cover stationary and moving emitters, fixed-angle source routing, partial
and full backflow, and whole-credit rejection at the external-energy cap.
Every actor must pay exactly five usable-energy units and report no target.
The validator reconstructs each unrouted emitter from the particle's birth
position and velocity, checks its color, rejects duplicate emissions, verifies
consecutive birth IDs, and accounts for every debit and backflow credit.
Source-routed particles must originate at the declared point, point east, and
have speeds in the original range. Unrouted velocity components must lie in the
original Cartesian perturbation square. Five-standard-error moment/covariance
checks and two-sample Kolmogorov-Smirnov checks at a per-axis threshold of
`1e-4` compare independent CUDA/Metal draws without requiring matching random
streams. Capped full backflow leaves 256 particles; unlimited full backflow
leaves none, and its full cost must enter the external-energy pool.

Two contention cases each put 257 attackers against one 10,000-unit free-cell
or creature victim. Each attacker must gain energy, publish a consistent success
signal, and report its attacking event. The creature victim must report an
attacked event identifying a participating attacker. The remaining victim energy
must fall between the all-stale-read and fully sequential subtraction bounds;
transferred raw energy plus victim energy must conserve the initial pool within
`0.15` units, allowing accumulated float32 subtraction rounding. Different GPU
execution orders legitimately transfer different totals. Only these pools,
attacker success values, and the victim event owner bypass direct per-object
comparison; geometry, other channels, cell state, and settings remain compared.

All 248 scenes pass against the original NVIDIA CUDA engine. The 92 comparator
tests include independent synthetic draws and atomic orders, plus matching
corruptions of both captures: incorrect cost debits, birth geometry, particle
counts/IDs/colors/energy, source direction/speed, backflow credits, distributions,
concurrent conservation/signals/events, and impossible victim energy bounds.
Attacker settings are now serialized into every capture and checked before the
specialized oracle accepts a scene.

The combined macOS build passes all 33 CTest entries in 41.02 seconds with Metal
API and shader validation enabled. This checkpoint changes reference fixtures
and validation, with no GPU engine layout or shader changes. The previous clean
standalone Metal result remains 22 passing executables; it was not rerun for
this fixture-only checkpoint. Original CUDA engine sources in both remote
snapshots match all 184 recorded implementation-file hashes. The three updated
CUDA reference targets pass in 103.50 seconds. These targets do not replace a
complete legacy engine regression run.

## Injector metadata and clone readback foundation

The shared GPU state now preserves the metadata required by CUDA's injector
clone operation: genome identity, generation, mutation state, accumulated mutation
counts, next construction ID, and genome resistance to injection. Constructor
state includes the gene index and current offspring counter alongside its last
constructed-cell ID and reserved energy. Injector gene selection is carried in
the signal-cell plane. Layout checks on both host and Metal cover the expanded
80-byte cell, 72-byte creature, and 104-byte signal-cell records.

Scene readback can append new creature records that share an existing genome,
then move a constructor cell into the new creature. It preserves unrelated
constructor settings and reads back the gene, offspring count, last-child ID,
and reserved energy. New records require unique entity IDs, a known shared genome,
and acyclic ancestry rooted in an existing creature. Repeated readback preserves
identity without duplicating creatures or genomes. Ancestry validation caches
resolved paths. Existing creature genome references remain unchanged, and genome
resistance flags must match the CPU genome description. Invalid metadata leaves
the caller's description unchanged. GPU uploads use the same scalar/state
validation before replacing live buffers. Automatic entity ID allocation now also
reserves genome IDs supplied in creature records.

Seven scene tests cover complete metadata preservation through GPU dispatch,
prepared clone readback and constructor resets, shared-genome ancestry chains,
64-bit identities, JSON serialization of the resulting creature, invalid clone
records, transactional upload/readback failures, and automatic ID reservation.
The clone payloads are prepared by the tests: this checkpoint does not execute
an injector kernel or allocate new creatures during a GPU timestep.

Clean builds pass all 33 combined macOS CTest entries in 41.14 seconds and all
22 standalone Metal executables in 25.12 seconds, with Metal API and shader
validation enabled. All 248 CUDA/Metal reference scenes and 92 comparator tests
still pass. CUDA implementation files and the reference fixtures are unchanged
in this checkpoint, so the prior NVIDIA reference result remains applicable;
no new NVIDIA run was performed.

Injector execution still requires growing creature storage during timesteps,
refreshing creature-indexed sensor storage, selecting and protecting targets,
cloning on the GPU, resetting constructor state, and accounting for injection
costs and IDs alongside other births. These operations must then be checked
against CUDA, including concurrent injections and resistant genomes. The full
application/backend, rendering, persistence, and distribution gates remain open.

## Injector runtime and growing creature storage

Converted scenes now enable injectors; direct `PhysicsSettings` retain an opt-in
switch. On the six-timestep cell-function schedule, injectors run before sensors
and attackers, matching CUDA's launch order. A successful injection allocates a
new creature that shares the source genome, increments generation, resets mutation
state, inherits lineage and accumulated mutation metadata, and identifies the
source creature as its ancestor. The constructor moves into that creature, selects
the injector's gene, clears its last constructed-cell ID, and starts its offspring
counter at one. Other constructor progress/configuration and energy reserves stay
intact. An out-of-range gene still permits injection but clears constructor gene
availability instead of retaining node counts from the previous genome.

Scene buffers now include a shared gene-node-count table. Creature records carry
ranges into it, and clones retain those ranges. Callers enabling injectors must
supply that table through the final `setParticles` argument when their creature
records reference genes. The reference application passes the converter's table.
The shared creature record is now 80 bytes; cell and signal records remain 80 and
104 bytes. Host and Metal layout checks cover these records and the new injector
arguments/results.

The processor queries the capped pre-physics object grid, tests current unwrapped
positions and detached flags, and checks blocking connections. Targets must be
nonstatic constructor cells of another creature with a nonresistant genome.
Injectors require manual activation and normal cell-function readiness; CUDA's
static-injector and dying-cell eligibility is retained. Only connected
anti-injector defenders increase cost: the target's own defender function does
not count. Passive static or unready connected defenders still count, and the
multiplier uses the injector's color. Global per-color radius/cost/defense settings
and layered minimum usable energy determine eligibility.

Parallel proposal, prefix-scan allocation, and commit passes retain each successful
injector's clone and cost, while a per-target atomic owner selects one complete
constructor update under contention. Growing creature storage preserves prior
records and extends creature-indexed sensor buffers. A synchronization publishes
the new count before sensors and detection-index dispatches, so those stages use
the new identities in the same timestep. The synchronization and retained unused
creature records require later performance profiling and garbage collection.

Only successful injections pay a cost. Debit rollback below one unit, randomized
radiation velocity, source routing, whole-credit backflow caps, and recycled costs
follow the existing radiation rules. Among the implemented birth stages, IDs follow
ordinary radiation, splitting, source inflow, injector clone/cost births, attacker
cost births, then particle conversion. A clone immediately precedes its cost
particle when that particle survives backflow. Allocation exhaustion rolls back
injection costs and backflow credits and leaves the target's identity unchanged.
The final available 64-bit ID remains usable for a zero-cost clone.

Fifteen injector GPU checks cover target/readiness restrictions, static/dying
eligibility, passive defense costs, connection blocking, radiation and sources,
backflow and minimum-energy layers, low-pool debit rollback, scheduling/batching,
growing buffers, 257 concurrent injectors, invalid genes, inherited resistance,
ID exhaustion, and interaction with particle conversion and attacker costs.
The final interaction check requires sensors to tag the newly cloned creature
and attackers to honor its direct-offspring protection in that same timestep.
Two additional scene tests verify settings conversion and actual GPU injection
readback, including the constructor state and retained genome contents.

The combined macOS suite passes all 34 CTest entries in 61.22 seconds; the clean
standalone build passes all 23 executables in 27.92 seconds. Both use Metal API
and shader validation. The subsequently added sensor/offspring interaction check
also passes in targeted runs of both builds, bringing the injector executable
to fifteen passing checks. All 248 existing CUDA/Metal scenes and 92 comparator
tests remain green. Those scenes do not yet validate injector behavior against
NVIDIA. Dedicated CUDA injector cases, randomized-cost/contention comparisons,
and mixed construction/injection cases remain required. No NVIDIA run was made
for this runtime checkpoint. Full construction/mutation/removal, production backend
integration, rendering, persistence, and distribution remain migration work.

## Deterministic injector CUDA references

Twenty additional scenes bring the CUDA/Metal corpus to 268 passing comparisons.
They verify clone identity and shared-genome references, generation and mutation
metadata, lineage mutation totals, next construction ID, and inherited injection
resistance. Constructor gene selection, offspring count, last-child reset, reserved
energy, and the injector success channel are compared directly. Injection captures
include the additional creature and constructor metadata; previously defined cases
retain their earlier snapshot fields. Per-color injector radius, cost, and defense
strength are serialized into the function settings across the complete corpus.

The cases cover constructor availability, static and resistant targets, same-creature
exclusion, manual-trigger threshold, activation countdown, under-construction
injectors, static injectors, unready targets, independence from attacker raw-energy
gates, affordability, layered minimum energy, and valid/out-of-range genes. Cost
cases route all emitted energy into backflow to isolate deterministic accounting.
They confirm that connected passive anti-injector defenders use the injector's
color and that the target's own defender function does not count. Moving-target
and periodic-boundary cases verify the original capped old grid while measuring
current positions without periodic wrapping. The combined injector/sensor/attacker case verifies that the new
creature is sensed during the same timestep and receives direct-offspring protection.

The comparator requires complete injection metadata and compares the constructor
and injector records without numerical exemptions. Three new test groups reject
altered settings, clone metadata, and constructor process state, including shared
omissions from both captures. All 95 comparator tests pass. Original CUDA engine
implementation files match all 184 recorded hashes in both remote snapshots;
only the headless harness and shared fixtures are used to obtain the baseline.

The updated combined macOS suite passes all 34 CTest entries in 44.29 seconds
with Metal API and shader validation enabled. This checkpoint changes fixtures,
capture fields, and validation, with no GPU engine layout or shader changes. The
previous clean standalone result remains 23 passing executables, including the
subsequent targeted fifteen-check injector run; it was not rerun for this fixture
checkpoint. The three updated NVIDIA reference targets pass in 109.12 seconds. These
reference targets do not replace a complete legacy engine regression run.

Successful unrecycled/partially recycled randomized cost radiation, competing
injectors, repeated injections, active-only creature/genome readback, and mixed
construction/injection remain validation and integration work. The current
single-target cases keep a second original-creature body so that both original
creatures remain represented in the scene. They do not establish garbage-collection
or orphan-record equivalence. Complete legacy engine regressions and the remaining
application/backend, rendering, persistence, and distribution gates remain open.

## Live scene export and repeated injections

`MetalSceneConverter::getLiveScene` now produces the scene view exported by CUDA's
data-access kernels: current objects and energy particles, the creatures referenced
by current cells, and the genomes referenced by those creatures. Static, unready,
and dying cells still retain their metadata while they remain in the object list.
An ancestor ID does not retain an otherwise unreferenced creature or genome.
Shared genomes appear once. Duplicate metadata and missing reachable records are
rejected, and the caller's input is unchanged.

The full readback cache retains earlier heap records for validating later GPU
updates. Keep that cache when calling `updateScene` again; export a separate copy:

```cpp
MetalSceneConverter::updateScene(cachedDescription,
    physics.getParticles(), physics.getConnectionStorage(), physics.getParticleProperties(),
    physics.getObjectEnergies(), physics.getEnergyParticles(), physics.getEnergyIds(),
    physics.getCellStates(), physics.getCreatureStates(), physics.getNeuralStates(),
    physics.getSignalCells(), physics.getSignalEntries(), physics.getSensorCells());
auto exportedDescription = MetalSceneConverter::getLiveScene(cachedDescription);
```

The reference application uses the live view for snapshots. This separates the
externally visible scene from allocation history; it does not reclaim GPU heap
space or implement garbage collection. Four scene tests cover shared genomes,
unreferenced records, static/unready/dying cells, dead ancestors, missing or
duplicate metadata, idempotent export, and repeated GPU injections. The repeated
readback test retains five heap creature records while exporting only the two
current owners and their shared genome.

Six new deterministic CUDA cases bring the corpus to 274 passing comparisons.
A single-target case drops the old creature and genome after injection. Repeated
cases sample timesteps zero, one, seven, and thirteen, checking the latest owner,
constructor resets, and allocation IDs across multiple function executions. Other
cases check inherited resistance stopping later injections, repeated invalid genes,
full-backflow cost accumulation, and insufficient energy stopping the third attempt.

All twenty-six injector scenes now capture live genome IDs, resistance flags,
front angles, and per-gene node counts. The comparator requires exactly the
creatures and genomes reachable from current cells, then compares their fields.
It rejects extra orphan records, missing reachable records, disagreement between
creature and genome resistance, changed genome contents, and missing capture
metadata. All 96 comparator tests pass.

The combined macOS suite passes all 34 CTest entries in 44.30 seconds with Metal
API and shader validation enabled. GPU layouts and shaders are unchanged in this
checkpoint, so the previous clean 23-executable standalone result remains the
applicable GPU-only result; it was not rerun for this CPU export/fixture change.
All 184 recorded CUDA implementation-file hashes still match both remote snapshots.
The three updated NVIDIA reference targets pass in 110.76 seconds.
These reference checks do not replace a complete legacy CUDA engine regression run.

Randomized unrecycled/partial-backflow injector costs and competing injectors still
need CUDA comparisons. Complete construction/mutation/removal, GPU heap collection,
production backend integration, full persistence, rendering, and distribution
remain required for the complete migration.

## Concurrent injector ownership and backflow

Three new contention profiles bring the corpus to 277 passing CUDA/Metal scenes.
Two use 257 ready injectors from one creature competing for a single constructor,
with either no cost or a five-unit cost recycled fully into external energy.
A third uses 128 injectors whose shared genome resists injection. The first
function execution may admit any nonempty successful subset before the resistant
clone becomes visible; subsequent attempts must all fail. Snapshots at zero, one,
and seven verify two function executions and unchanged ownership after resistance.

The independent oracle validates the complete isolated cohort, source genome,
initial metadata, trigger/readiness state, positions, and configured full-backflow
budget. Unresisted profiles require every injector to succeed on both executions.
Each successful actor pays its own cost exactly once per execution, unsuccessful
actors retain energy, and the external pool must receive exactly the total debit.
Target energy and constructor reserves remain unchanged. Total object, reserved,
and external energy must be conserved. No radiation particles may survive these
full-backflow profiles.

The winning live clone ID must lie in the current allocation window inferred
from successful attempts. Clone ancestry, shared genome, generation, mutation
state, lineage, construction counter, and other inherited metadata must match the
source. Constructor progress resets to one offspring and no last-child ID; the
selected gene must belong to a successful injector. A later resisted attempt must
preserve the previous winning ID and gene. Both captures still require exactly
the live creature/genome records, without orphan metadata.

CUDA and Metal can choose different final IDs and genes under a valid execution
order. After validating each raw capture, the comparator maps its one current
clone to a common comparison ID. Only the selected constructor gene, per-actor
success/usable-energy results, and external pool use the independent oracle in
place of direct equality. Geometry, other channels, events, settings, and inherited
metadata remain compared. The report retains raw winning IDs, selected genes,
success counts, expected clone allocations, external energy, and conservation
errors. Source capture objects are never modified by normalization.

Seven new comparator tests accept different valid winners and successful subsets,
including sparse subsets and different valid total debits, then reject invalid allocation
IDs, wrong clone metadata, genes belonging only to unsuccessful actors, missing
attempts, fractional success signals, incorrect debits/credits, invalid events or
geometry, and resumed or owner-changing resisted attempts. The special handling
is restricted to three named nondeterministic profiles. All 103 comparator tests
pass. In the recorded CUDA/Metal captures, both unresisted profiles succeed 257
times per execution; the resistant profile succeeds 128 times initially and zero
times later. Final winners and constructor genes differ while conservation errors
are zero on both GPUs.

The combined macOS suite passes all 34 CTest entries in 46.27 seconds with Metal
API and shader validation enabled. This checkpoint changes fixtures and comparison
logic, with no engine layout or shader changes. The previous clean standalone
result remains 23 passing executables and was not rerun for this validation change.
Both remote snapshots match all 184 recorded original CUDA implementation-file
hashes. The three updated NVIDIA reference targets pass in 115.04 seconds.
These reference checks do not replace a complete legacy CUDA engine regression run.

Randomized unrecycled and partially recycled injector-cost emissions, heterogeneous
competing genomes, and mixed construction/injection still require validation.
GPU collection, the remaining processors, and full backend/application, persistence,
rendering, performance, and distribution work remain open migration gates.

## Randomized injector costs, routing, and joint allocation

Seven new profiles bring the corpus to 284 passing CUDA/Metal comparisons. Each
uses 512 independent source/constructor pairs on a regular grid and executes one
function timestep. Profiles cover stationary and moving emitters, a fixed-angle
point source, partial/full backflow, and whole-credit rejection at the pool cap.
Ordinary radiation, source inflow, particle splitting, and conversion are disabled.
Each source must create one valid clone, report success, and pay exactly five
usable-energy units. Each target must retain its usable/reserved energy while
selecting the source's gene and resetting constructor progress.

The oracle verifies all 512 source-specific clone relationships and shared-genome
references before normalizing allocation IDs. Clones and surviving cost particles
must jointly fill one consecutive birth-ID range without duplicates or gaps.
For unrouted particles, birth geometry identifies the emitter, and its clone ID
must precede its particle ID. Routed particles must admit a one-to-one match to
earlier same-color clone allocations. CUDA may interleave these allocations across
threads, so particle IDs need not immediately follow their own clone IDs globally.
The comparison view maps each validated clone to its logical target; raw input
captures remain unchanged. Other genotype, constructor, neural, geometry, and
energy fields continue to be compared directly.

Attacker and injector cost validation now share the radiation-particle physics
oracle, following their separate biological/debit/allocation checks. Unrouted
particles must reconstruct a unique emitter through the original birth-position
formula, preserve its color, and remain in the Cartesian velocity perturbation
square. Routed particles must start at the point source, point east, and retain
the configured uniform speed range. Moment/covariance checks and two-sample
Kolmogorov-Smirnov tests compare independent random draws. Particle energy/counts,
accepted/rejected backflow credits, external pool values, constructor reserves,
and the complete energy ledger must agree. Full recycling leaves no particles;
its capped profile leaves exactly 256. Partial recycling leaves 512 particles,
with capped acceptance reducing exactly 256 of them.

Seven additional comparator tests exercise all profiles with independent draws,
reversed allocation orders, and reordered snapshots. Matching corruptions of both
captures must still fail: wrong clone lineage/genome, constructor reset, debit or
success; duplicate/gapped or causally reversed birth IDs; incorrect particle
geometry, color, or energy; duplicate emitters; invalid source routing/backflow;
and biased velocity samples. Profile-specific rules cannot be applied to arbitrary
or deterministic cases. All 110 comparator tests pass. In the actual captures,
all seven profiles conserve total energy exactly and their velocity distributions
pass on both GPUs.

The combined macOS suite passes all 34 CTest entries in 51.98 seconds with Metal
API and shader validation enabled. This checkpoint changes fixtures and Python
validation, with no GPU engine layout or shader changes. The previous clean
standalone result remains 23 passing executables and was not rerun for this
validation-only checkpoint. Both remote snapshots match all 184 recorded original
CUDA implementation-file hashes. The three updated NVIDIA reference targets pass
in 142.20 seconds. These reference checks do not replace a complete
legacy CUDA engine regression run.

Remaining work includes the other cell processors, heterogeneous/mixed injector
scenarios, construction/reproduction/mutation/removal and GPU collection, full
backend/application and persistence integration, rendering, performance, CI, and
macOS distribution. The complete migration remains active.

## Muscle state and original bend geometry

The first muscle stage adds a separate 40-byte per-object state plane for all six
modes: automatic/manual bending, angle bending, automatic/manual crawling, and
direct movement. Upload, GPU readback, and scene conversion preserve each mode's
configuration, optional initial angle/distance, direction or last delta, crawling
distance, and rendering movement vector. Invalid counts, modes, direction flags,
and nonfinite state are rejected before replacing live buffers. Scene readback is
transactional and rejects changes to a muscle's mode or fixed configuration.
Object-capacity growth preserves existing state; new energy-derived free cells
receive an unset muscle reference and cleared process data.

Head-direction propagation now matches CUDA's original-angle lookup. A neighboring
automatic/manual bending muscle can replace the current pivot angle with its saved
initial angle. The following connection receives the complementary correction,
keeping the original angular span unchanged. Angle bending, crawling, direct
movement, and uninitialized references continue to use current bond angles. The
Metal lookup checks cell type and reciprocal topology before reading a neighboring
muscle's reference, avoiding undefined union reads or missing-bond indexing.

Nine new reference scenes bring the corpus to 293 passing CUDA/Metal comparisons.
One scene preserves all six modes with both initialized and unset references,
static/inactive cells, nondefault configuration, and nonzero process/rendering
state. Eight scenes check original and complementary angular spans for automatic,
manual, angle, and uninitialized bending. Muscle execution is deliberately held
inactive in these fixtures: they validate state transport and head geometry, not
movement or radiation costs. All eight first-step CUDA head angles also match
independent analytic expectations.

Two additional GPU test groups cover the head-angle rules and transactional upload
validation with energy-to-object capacity growth. The biology executable now passes
14 groups. Scene tests exercise complete mode/state round trips, process-state
updates, and rejection without partial scene mutation. Four additional Python
validator tests cover all six state schemas, floating-point tolerances, every
configuration/process field, missing state, and matching corruptions of both
captures. All 114 comparator tests pass.

Clean builds pass all 23 standalone Metal test executables in 33.31 seconds and all
34 combined macOS targets. After refreshing the reference corpus, the combined
suite passes again in 53.42 seconds with Metal API and shader validation enabled.
Both remote snapshots match all 184 recorded original CUDA implementation-file
hashes. The golden capture records verified fixture/capture source hashes and the
actual NVIDIA capture date. The three updated NVIDIA reference CTest targets pass
in 145.21 seconds; this does not replace a complete legacy CUDA engine regression.

The six movement kernels, six-step scheduling, muscle energy costs, source routing,
backflow, shared birth allocation, and construction/void restoration still need
implementation and execution comparisons. No production muscle execution path is
enabled by this preparatory stage. The following stage implements movement and
costs. The complete migration remains active.

## Muscle movement, executed costs, and shared allocation

All six muscle modes now execute in Metal: automatic/manual bending, angle
bending, automatic/manual crawling, and direct movement. They run after depots and
before digestor conversion, every six timesteps or on forced function execution.
Eligibility matches the existing cell-function collector: unfinished/activating
cells and activation delays are excluded, dying cells remain eligible, and static
muscles return without clearing rendering state. Eligible nonstatic muscles clear
their movement vector even when an unset front angle prevents movement.

Bending preserves the ordered pivot-angle sum, applies left-side/target-angle
rules, initializes and retains reference angles, and clamps movement to the
configured angular interval. Triangular bending connections are rejected. Angle
bending changes the muscle's front angle without applying an impulse. Crawling
changes both reciprocal rest distances, retains its initial/actual distance,
reverses automatic motion at limits, and skips unmatched reciprocal bonds. Direct
movement uses the first bond's direction, or the upward reference for an isolated
cell, rotated by front and target angles.

Impulse behavior follows the current CUDA implementation, including its chain
helper reporting length two even when it traverses farther. Bending/crawling
acceleration is divided between the muscle and its first neighbor, with each
component clamped to 0.3; this includes a static neighbor. Direct movement modifies
only its own velocity and has no muscle-specific component clamp. Shared velocity,
bond-angle, and rest-distance updates use scalar float atomics. Per-object results
expose the actual aggregate velocity change for future statistics integration;
the production lineage-statistics path remains pending.

Costs scale with absolute activation and the fraction of the requested bend or
crawl that was executed. A blocked manual/angle muscle pays nothing; an automatic
muscle can reverse at the boundary and execute a full move instead. Movement has
no minimum-energy affordability gate. Cost radiation debits up to the available
usable energy and reverts the debit when the original pool was below one, while
retaining the movement. Proposals use the existing radiation velocity, source
routing, backflow, and whole-credit cap behavior. Surviving cost particles are
allocated after injector/attacker births and before free-cell conversions. Energy
capacity, compaction, object growth, next-ID accounting, and debit/backflow rollback
on exhausted IDs include the new stream. Converted simulation settings enable
muscles and preserve all four per-color cost/acceleration parameter arrays.

Twenty-eight new CUDA reference cases bring the corpus to 321 passing comparisons.
Each mode has ten independent joint profiles covering positive/negative/zero and
clamped activation, target angles, left-side orientation, static/delayed/unoriented
cells, per-color acceleration, and periodic geometry. Separate cases shift the
execution phase. Six cost cases cover full, partial, and below-one usable pools;
five limit cases cover full/partial movement, blocked movement, and automatic
reversal; three cases reject triangular bending. Snapshots compare motion,
reciprocal distances, ordered angles, front/reference angles, process/rendering
state, energy, and timing. Two shared-pivot regression scenes preserve an existing
muscle's saved angle while a neighboring muscle initializes from its current pivot
angle. Initialization inherits only from the same pivot connection; it does not
apply the adjacent-angle correction used by head propagation. Independent checks
verify these distinct references, captured cost/debit totals, and the different
limit/reversal costs.

The new standalone muscle executable passes thirteen test groups, including shared
injector/muscle and attacker/muscle/transformation ID ordering, source routing,
backflow caps, static-neighbor impulses, invalid topology/settings, and exhausted-ID
rollback. Clean builds and the final checks pass all 24 standalone Metal test executables in
29.58 seconds and all 35 combined macOS targets in 62.15 seconds with Metal API and shader
validation enabled. The comparator's 114 tests pass. Both remote snapshots still
match all 184 recorded original CUDA implementation-file hashes. The refreshed
golden capture retains verified fixture and capture-source hashes. All three
updated NVIDIA reference targets pass in 152.22 seconds. These checks do not
replace a full legacy CUDA engine regression run.

Construction-time restoration of bent reference angles remains tied to the
unported constructor; void restoration is implemented in the following stage. Dense/concurrent muscles, more mixed-function scenes, and
longer physically active creatures remain part of the broader equivalence and
performance gates. Full application integration and the complete migration remain
unfinished.

## Void processing and stable object removal

Void cells now execute at the normal six-timestep function cadence, after
communication. They divide usable/raw energy and any constructor reserve among
connected non-void cells, regardless of creature, state, or static status. Other
voids, free cells, and solids do not receive the donation. With no eligible
recipient, the energy stays on the void for its later death emission. Ready,
activation-delay, and construction-state filtering matches the shared collector.
Static voids still execute and donate, but survive the decay stage.

Connected bending muscles restore their saved initial angles around their actual
first-connection pivot. Restoration handles automatic, manual, and angle bending,
including a void that is itself the pivot. The correction is limited to the
following connection's available angle, retaining the 0.0001-degree space used by
CUDA; the cached reference is then cleared. Crawling references are preserved.
Restoration is grouped by pivot so one GPU thread owns its angle updates. Dense
contention equivalence with CUDA's bounded lock retries remains a stress-test gate.

Nonstatic cells in the instant-dying state are removed every timestep, including
outside function slots. Death emissions include usable/raw energy, constructor
reserves, and depot storage. Their position and velocity come from the object
after friction/rigidity, with the shared source-routing and external-energy
backflow rules and no muscle/attacker velocity perturbation. Death-particle IDs
follow the earlier radiation/split/inflow and cell-function cost streams, before
same-frame energy-to-free-cell conversions. Exhausted allocation batches retain
the objects and their creature counts and undo their backflow credits. Error
reporting follows graph/compaction completion so successful earlier operations do
not leave mismatched object and connection arrays.

Survivors are compacted on the GPU using stable prefix offsets. State-plane word
scatters retain identities, physics properties, creature references, neural
networks/activity, signal and memory-entry ranges, sensor/muscle state, diagnostics,
and per-object random streams. Connections drop dead endpoints, carry angular
space to the next surviving bond, and remap indices. Incoming adjacency is rebuilt.
Per-function counts and the sensor index list are regenerated; dynamic inner
friction uses the surviving graph even when fusion is disabled. Current sensor-tag
and rigidity inspection caches are invalidated after a topology change, while
persistent sensor state remains available for the next query. Same-frame newborn
free cells are retained, and reserved object capacity can be reused afterward.
Only small aggregate counts are read back to decide and finish compaction.

Scene readback continues to reject missing objects by default. Its explicit
removal option accepts missing nonstatic objects transactionally and still rejects
removal of static objects. Removing the last cell updates cached creature counts
to zero even when all per-object planes are empty. Cached genome/creature history
remains available for later updates; live export drops unreachable metadata and
retains emitted energy. This is object compaction, not a complete creature/genome
or memory-entry heap collector.

Twenty-four new CUDA cases bring the verified corpus to 345 scenes. They cover
redistribution, constructor reserves, isolated/zero-energy voids, static and
unfinished/delayed cells, exact execution timing, mixed neighbor types, no eligible
receiver, moving/frictional death, accepted/rejected backflow, depot/reserve death
energy, all bending restoration modes and clamps, crawling-reference preservation,
and removal of a muscle's pivot. The independent validator checks exact removal
frontiers, death-particle IDs/counts, unrouted birth geometry and motion, complete
energy ledgers, live creature counts, and surviving bond endpoints. These cases
retain strict numerical comparisons. Unknown case names cannot acquire removal
exceptions. Six new validator test groups reject matching corruptions of both
captures; all 120 Python tests pass.

The standalone void executable passes eleven groups, including several GPU
workgroups, exhausted IDs, empty-object worlds, source routing, mixed live
functions after leading-row removal, dynamic friction, and same-frame conversion.
Two scene tests verify explicit removal and empty-cache/live-export behavior.
Both remote snapshots still match all 184 recorded original CUDA implementation
file hashes, and the refreshed golden capture verifies its fixture/capture source
hashes. Clean builds and the final checks pass all 36 combined macOS CTest targets
in 85.98 seconds, all 25 standalone Metal targets in 33.62 seconds, and the
three updated NVIDIA reference targets in 165.98 seconds. Mac GPU checks use
Metal API and shader validation. These NVIDIA reference checks do not replace a
complete legacy CUDA engine regression run.

At this checkpoint, general dying-cell probability, minimum-energy/age destruction,
full heap collection, construction/reproduction, and mixed/dense death-routing
stress remained unfinished. The next section records the subsequent decay work. The full application migration remains active.

## General cell and free-cell decay

General decay now runs every timestep. Nonstatic cells already in the dying state
sample their color's layered death probability; preview mode forces their removal.
A low usable-energy pool or an age strictly above a positive age limit marks a
cell as dying after that check. Newly marked cells therefore survive until a later
timestep. Raw energy does not protect a cell below its usable-energy minimum.
Cells leaving the construction state also clear their absorption eligibility flag.

Free cells instead sample the same layered probability when their raw energy is
strictly below the minimum. Their age limit causes immediate removal regardless of
probability. Nonpositive age limits disable age destruction, and preview mode does
not force free-cell removal. Static cells and free cells bypass destruction. The
shared removal path retains stable object compaction, live creature counts, death
energy, source routing, backflow, and joint birth-ID allocation; free-cell deletion
does not dereference a cell's creature index.

Minimum-energy and probability overrides blend independently in layer order using
opacity, fadeout, shape, periodic geometry, and current layer positions. Settings
conversion carries both arrays, their independent enable flags, and both per-color
age limits. Host and shader layer layouts were expanded together and both Mac
build trees were rebuilt cleanly. Probability inputs must be finite and in [0, 1].
Per-object random streams survive deletion and stable compaction. Probability
sampling uses an inclusive 31-bit draw, matching the inclusive endpoint convention
of the Linux CUDA baseline; it does not reproduce CUDA's shared random-array order.

Twenty-two deterministic CUDA cases bring the corpus to 367 scenes. They cover
low/equal energy, existing/new dying states, zero/unit probability, strict cell and
free-cell age timing, disabled age limits, static objects, independent layer
threshold/probability switches, overlapping layer order, rectangular and periodic
coverage, and layer motion. All compare successfully against a fresh original
CUDA capture. Decay configuration is captured alongside the existing function
settings. Independent checks validate expected removal frontiers, age advancement,
dying-state transitions, live creature counts, death-particle identities and
geometry, and complete energy conservation. Five additional comparator tests reject
shared timing/state/age/emission errors, missing or invalid settings, and unknown
case names. All 125 Python tests pass.

The standalone decay executable passes ten groups under Metal API and shader
validation, including preview behavior, construction-to-dying absorption,
512-object probabilistic survival and batch reproducibility, partial-opacity layers,
and invalid probabilities. A scene-conversion test verifies independent overrides
and per-color limits. All 26 standalone Metal CTest targets pass in 35.75 seconds; all 37 combined
macOS targets pass in 80.95 seconds, including a fresh Metal capture/comparison.
The updated NVIDIA migration snapshot passes its three reference CTest targets in
164.56 seconds, including all 125 comparator tests. Both remote snapshots retain
all 184 original engine file hashes. The golden capture records verified hashes
of its current fixture and CUDA capture sources. These reference checks do not
replace a complete legacy CUDA engine regression run.

At this checkpoint, cross-CUDA randomized survival, mixed concurrent
death/birth/source contention, and dense removal stress remained validation gates.
The next section records the randomized survival checks. The complete production
backend and application are still unfinished.

## Randomized cell and free-cell decay

Eight new shared CUDA/Metal cohorts exercise 1,024 objects each at steps 0, 1, 2,
and 5. Cells start dying; free cells start below their energy threshold. Both types
cover uniform probability, all ten color probabilities from zero through one,
a half-opacity probability layer, and complete external-energy recycling. Objects
have no bonds or motion so each death has a unique, known emission location.
All eight cohorts compare successfully against a fresh original CUDA capture,
bringing the corpus to 375 scenes.

An independent validator checks every survivor against its original state plus
the expected age and update clock, including survivors present in only one
backend. It verifies monotonic removal, exact initial identities/geometry/settings,
unchanged neural state, live creature metadata/counts, and a complete energy ledger.
Unrecycled deaths have exactly one stationary 100-energy photon at the original
object's position and color. Birth IDs form a contiguous range and each previously
emitted photon's identity persists. Fully recycled deaths emit no photons and
credit exactly 100 energy per removed object to the external pool.

Each color's cumulative and conditional survival is checked against its binomial
law using five standard deviations plus a one-count continuity allowance. The
effective probability includes the inclusive 31-bit integer draw and float32
rounding, found by an integer boundary search. A configured zero probability
therefore retains the 1-in-2^31 chance of a zero-valued draw; unit probability
removes every eligible object.
Cross-backend survivor-count differences use the corresponding combined sampling
variance. Removed object identities and random photon-to-birth ordering may differ;
those differences cannot bypass the independent state, identity, and energy checks.
Numerical tolerances for the other reference cases remain unchanged. Only the
eight exact cohort names receive this statistical comparison.

Nine additional comparator test groups cover independent valid populations,
state corruption on unshared survivors, missing/duplicate/moved/miscolored death
emissions, identity changes, incorrect recycling, biased survival, probability
endpoints, malformed configuration, and unknown case names. All 134 comparator
tests pass. A fresh Metal capture and the three reference CTest targets pass in
45.24 seconds. After the inclusive-probability refinement, the comparison and
comparator tests pass again in 20.86 seconds against that same fresh capture.
The NVIDIA migration snapshot passes a fresh capture and its three reference
CTest targets in 182.92 seconds. After the same probability-model refinement,
its comparison and all 134 Python tests pass again in 83.66 seconds against that
fresh capture. Both remote snapshots retain all 184 original engine file hashes;
the golden capture verifies its fixture and CUDA capture source hashes. These
reference checks do not replace the complete legacy CUDA engine regression suite.
Both original CUDA and Metal captures compare successfully across all 375 scenes.

This expands cross-backend decay validation; mixed death/birth/source contention,
dense removal, full heap collection, and the remaining simulation
processors still require work. The full application migration remains active.

## Initial detonator processor

Detonators now collect operations at the six-timestep function cadence. Ready
cells require normal cell readiness and an absolute activation signal of at least
0.1. Already activated detonators continue counting down despite construction
state, activation delay, dying state, or static status. Nonnegative countdowns
advance once per function cycle; reaching -1 explodes immediately, resets the
countdown to zero, marks the detonator exploded, and starts a 30-cycle event.
Values below -1 remain unchanged. Exploded cells propagate the first eight shock
rings while that event remains active.

The initial blast affects nonstatic matter within the source color's radius,
excluding the source and objects with a different detached flag. Its impulse is
the corrected displacement divided by squared distance, scaled by twice the
radius, with the original near-zero guard. The initial query preserves CUDA's
unwrapped-distance gate. Shock rings instead use corrected periodic distances,
exclude their inner boundary, and include the outer boundary. They accelerate
radial motion up to 1.2 * sqrt(radius / distance), preserving tangential velocity
and already faster outward motion. Explicit precise length calls keep exact
radius endpoints from being dropped by geometric-function rounding.

A separate object grid is captured before SPH corrections and position updates.
Detonator queries use those original bins but read current object positions,
retain the ten-record-per-grid-cell limit, and reproduce the CUDA ring traversal.
This grid is allocated only when detonators were uploaded. Ephemeral actions and
grid entries grow with object capacity; persistent state/countdown fields travel
with the signal-cell plane through stable compaction. Both host/shader layouts
were expanded together and both Mac trees rebuilt cleanly. Scene conversion and
transactional readback retain countdowns, including signed integer boundaries,
and reject invalid state values. Per-color radii and chain probabilities are
validated and copied from simulation settings.

Chain hits activate nonstatic, nonexploded detonators and reset their countdown to
one, including unfinished or delayed targets. Chain probability uses the original
strict comparison against an inclusive 31-bit draw. A persistent per-emitter stream
seeds independent per-target/visit PCG draws. Velocity additions and concurrent
chain writes use device atomics. At this initial checkpoint, state updates finished before the effects pass.
The next section records the scheduling correction and isolated concurrent CUDA
checks. Larger overlapping shock and mixed-scene stress remain validation gates.

Twelve standalone groups pass under Metal API and shader validation. They cover
thresholds, cadence, readiness bypass, all matter types, static/detached filtering,
radius/near-zero boundaries, periodic differences, shock flow/tangential motion,
chain activation, dense-grid limits, pre-motion bins with live positions, state
preservation through leading-row removal and newborn buffer growth, invalid
settings, signed countdown boundaries, and 256 isolated probabilistic pairs with
batched execution. All 27 standalone Metal CTest targets pass in 49.80 seconds.
Two scene tests cover settings conversion and transactional state readback.

Eighteen new original-CUDA scenes bring the verified corpus to 393. They compare
strictly across the new processor's state, countdown, event, and physical motion,
including detonation after void removal. The independent validator requires exact
detonator identities and valid settings/state schemas and checks fixed activation,
countdown, and event-expiration frontiers. Four negative test groups reject shared
frontier errors, missing/invalid metadata, and malformed settings; all 138 Python
tests pass. All 38 combined Mac CTest targets pass in 86.91 seconds, including
a fresh Metal capture/comparison. The NVIDIA migration capture passes in
105.52 seconds and its 138 comparator tests in 62.04 seconds. The transferred
verification bundle initially contained the preceding 375-scene golden file;
after replacing it with the verified 393-scene capture, its reference comparison
passes in 22.95 seconds without rerunning the already completed capture. The
remote golden hash matches the local file. Both remote snapshots retain all 184
original engine file hashes, and the golden capture verifies its fixture/capture
sources. These checks do not replace the complete legacy CUDA engine test suite.
The complete production facade and application remain unfinished.

## Detonator chain scheduling and overlapping blasts

The global countdown/effects separation has been removed. Each 64-thread Metal
workgroup now updates its own detonator, publishes the action, and immediately
processes its effects, matching CUDA's workgroup-level ordering. Device atomics
coordinate countdown/state access with concurrent chain writes, and a workgroup
barrier publishes the action and device writes before the query lanes run.
Eligibility is still collected before event-counter updates, so a previously
unfinished ready target cannot start processing merely because a concurrent blast
activates it. The persistent-stream batching test now uses such targets to keep
random-state persistence independent of legal ready-cell scheduling variation.

Four new exact-name CUDA cases bring the corpus to 397 scenes. Three use 512
isolated pairs with uniform probability, all ten source-color probabilities, or
alternating static targets. Captures at steps 0, 1, 7, and 13 expose both legal
ready-target outcomes: a countdown of zero when the target updates after the hit,
or one when its update precedes the hit. An independent CPU oracle validates
every pair's resulting countdown, explosion/event time, age/update clocks, neural
state, unchanged energy pools, and position/velocity trajectory using float32
integration. Choice frequencies follow the strict-comparison probability of the
inclusive 31-bit draw, including rounding and the exact impossibility of a hit at
zero probability. Five-sigma checks cover each source color and the total count;
CUDA/Metal timing fractions are reported, not assumed to have the same scheduling
distribution. Normalization occurs only after the complete per-pair state passes
these checks. The other reference cases retain their existing comparisons.

The fourth case uses 256 isolated clusters of four simultaneous corner blasts
around a free cell. CUDA's non-atomic velocity writes can lose contributions,
producing residual velocity even though the four impulses sum to zero. The
reference validator accepts only bounded per-component partial sums in this
one-frame fixture and still checks every other physical and metadata field.
Metal uses atomic additions and a separate standalone test requires every impulse
to accumulate, giving zero net velocity in all 128 test clusters. This is a
recorded concurrency difference; these fixtures do not establish dense, long-lived
mixed-simulation equivalence.

Both reference executables now accept an optional case-name prefix. Empty matches
fail before replacing the output file. This permits focused CUDA/Metal captures
without changing the default complete CTest corpus. The full unfiltered captures
also compare successfully across all 397 scenes.

Ten new comparator test groups check independent legal schedules and random
choices, impossible countdowns, incorrect event timing, per-pair motion/neural/age
corruption, biased and zero-probability chains, static target activation,
out-of-bounds overlap impulses, unrelated state/energy changes, and unknown names.
All 148 Python tests pass. All 27 standalone Metal targets pass in 35.90 seconds,
including thirteen detonator groups under Metal API and shader validation. All
38 combined macOS targets pass in 92.07 seconds, including a fresh complete Metal
capture/comparison. The golden file is written and verified before its transfer
archive is created. The NVIDIA migration snapshot passes its three reference
targets in 218.97 seconds, including the fresh full capture, comparison, and all
148 Python tests. Both remote snapshots retain all 184 original engine file
hashes. The transferred golden hash matches the local file and its recorded
fixture/capture source hashes. These checks do not replace the complete legacy
CUDA engine regression suite.
The following section begins the reconnector port. The full production facade,
application, and remaining migration gates are still unfinished.

## Initial reconnector processor

The Metal reconnector now runs at the cell-function cadence after muscles and
before detonators. Positive signals at or above the manual threshold select the
closest eligible solid, free cell, or foreign-creature cell. Filters preserve
color masks, live creature size limits, lineage restrictions, existing and two-hop
connections, and crossing bonds from the source's own creature or non-cell matter.
As in CUDA, crossing checks use the source color's attacker radius. Search uses
pre-motion grid bins, current positions, the unwrapped range gate, and the
per-cell ten-record traversal limit. Detonators and reconnectors now share the
snapshot grid instead of allocating duplicate grids.

Capacity is checked after selecting the closest eligible target; a full target
does not cause a farther fallback. A queued operation sets success channel 2,
even if the later geometric insertion fails. Negative activation schedules both
directions of external/non-cell bonds for deletion and preserves same-creature
cell bonds, independently of the positive-mode filters. Static and dying sources
remain eligible when their ordinary readiness conditions hold; unfinished,
activation-delayed, and untriggered sources retain their previous success signal.

Additions commit after friction/rigidity and before deletion compaction. The pair
transaction is shared with fusion: it locks both endpoints, builds local copies,
inserts cyclic reference angles at both ends, and publishes neither endpoint if
either insertion fails. Deletion flags travel with inserted connection slots.
Incoming adjacency and live connection counts are rebuilt after changes. Each
object reserves six connection slots when reconnectors are enabled, including
when fusion and instant removal are disabled.

Three additional signal words retain color masks and minimum/maximum creature
sizes; lineage uses the existing restriction field. The 124-byte host/shader
layout was updated together and both Mac trees rebuilt cleanly. Conversion
preserves all three description modes and validates immutable configuration on
transactional readback. Object compaction and newborn buffer growth retain the
new words, query grids, and target capacity. Invalid modes, color/lineage values,
and query radii are rejected without replacing the previous scene.

Fourteen standalone groups pass under Metal API and shader validation, covering
mode/closest-target selection, color and capacity ordering, size/lineage filters,
manual threshold and readiness, reciprocal deletion, two-hop exclusion, crossing
radius behavior, reference angles and queued success, whole-pair rollback,
pre-motion/periodic range, leading-row removal, newborn growth, repeated graph
expansion, 128 independent pairs across workgroups, and invalid inputs. Two scene
tests check conversion and immutable transactional readback.

All 28 standalone Metal targets pass in 45.33 seconds and all 39 combined Mac
targets pass in 99.10 seconds. The fresh Metal capture still passes the existing
397-scene CUDA comparison, and all 148 comparator tests pass. This is regression
coverage for the shared changes, not dedicated CUDA coverage of the new reconnector
behavior. That checkpoint preceded the dedicated CUDA validation described below.
The complete application migration remains active.

## Dedicated reconnector CUDA validation

Forty-four shared deterministic scenes pass direct comparison between the original
CUDA engine on NVIDIA hardware and Metal on the Mac, with Metal API and shader
validation enabled. They cover all three target modes; own-creature exclusion;
color, size, and lineage restrictions; positive/negative trigger thresholds;
static, dying, unfinished, and delayed sources; exact range and color radii;
execution cadence; full source and closest-target capacity; mixed bond removal;
two-hop exclusion; existing bonds; cyclic angle insertion; whole-pair rollback;
crossing blockers and the attacker-radius lookup; unwrapped periodic range;
pre-motion grid membership; repeated graph growth; and leading void removal.

The comparator checks immutable mode/filter metadata and independently checks the
fixed scenes' object identities, exact reciprocal graph changes, six-connection
capacity, rest distances, cyclic angle sums, success-channel timing, creature cell
counts, and total energy. It checks both recordings before accepting their match,
including cases where a queued operation reports success but geometric insertion
rolls back. The void-removal exception is restricted to the named fixture and also
passes the existing removal/emission identity and energy oracle. These scenes use
the normal numerical tolerances without trajectory or topology normalization.

Six new negative-test groups reject shared missing/one-sided/extra bonds, wrong
rest distances and angles, wrong success/cadence, malformed configurations and
settings, energy loss, and incorrect live creature counts. Unknown names do not
inherit removal exceptions. Three gzip tests check lossless loading and graceful
failure on malformed or truncated archives. All 157 comparator tests pass.

The fresh 441-scene raw CUDA/Metal comparison passes before updating the baseline.
The baseline retains the original revision and records matching fixture and capture
source hashes. The three Mac CTest reference targets pass in 59.00 seconds with
Metal API and shader validation enabled. The compressed source fixture is about
4 MB, compared with about 104 MB of decoded JSON. Both remote snapshots retain
all 184 original CUDA engine file hashes; no engine sources were changed for
reference validation.

The portable CUDA snapshot also passes all three CTest reference targets in
236.87 seconds on the selected NVIDIA GPU, including the 441-scene baseline
comparison and all 157 comparator tests. The saved compressed baseline has the
same SHA-256 digest locally and remotely. This completes dedicated validation of
the initial reconnector implementation; concurrent and mixed-scene stress,
construction/reproduction, the application backend, and the other migration gates
remain open.

## Constructor preparation and energy inflow

The first constructor phase is available through the explicit prototype setting
`enableConstructorPreparation`. It runs after neural processing and generators and
before injectors. It prepares readiness and construction-energy requests; it does
not yet create cells, mutate genomes, or clone offspring. The production settings
converter copies constructor inflow parameters but leaves this phase disabled
until the complete construction path is integrated.

The 104-byte cell-state plane now retains the automatic trigger interval,
construction angle, energy mode, separation, readiness, and request flags.
The 96-byte creature-state plane retains a stable 64-bit claimant ID and a coherent
GPU lock for first-offspring inflow. Injector-created creatures reset their claim,
as the CUDA factory does. Existing object growth and compaction preserve the new
state through their generic plane copies; constructor retry storage grows with the
object population.

Flat gene/node budget records retain child constructor references, branch and
concatenation counts, and energy modes. Import computes the original root-first
transitive cell counts, including cycle frontiers, unreachable genes, the million
cell cap, infinite concatenations, and signed concatenation clamping. Readiness
uses the live connected last-child identity and current creature gene table, so
invalid/finished genes and completed branches do not request construction.
Automatic triggers retain the creature-ID phase and preview exception. Manual
activation uses the absolute 0.1 threshold; static and dying sources remain
eligible, while unfinished, activating, and activation-delayed cells do not.

The GPU checks available energy as reserved energy plus the usable surplus above
normal cell energy. Transitive provision includes the next node's child supply.
First-offspring claims occur before threshold checks, matching the original
ordering even when the claimant cannot request energy. Lock contention retries
unfinished work without dropping requesters. Ten per-color request counts return
to the host, where the shared binary64 budget grants the original proportional
allocation and rounds each grant to float. A GPU pass adds grants to the earmarked
reserves. The unlimited-budget sentinel is preserved. This small host budget
calculation is an interim synchronization point to profile and optimize as the
complete constructor path is integrated.

Eleven standalone groups cover readiness/reserves, source filtering and thresholds,
automatic scheduling, finished branches and genes, transitive provision, finite and
unlimited budgets across 512 requesters, 128 competing first-offspring claims,
pre-threshold claims, compaction, newborn buffer growth, and transactional rejection.
Four scene tests cover constructor configuration/readback, root/cycle traversal,
supply caps and signed/infinite counts, and settings conversion. Dedicated CUDA
fixtures for constructor preparation and the cell creation/reproduction path are
still required; these tests do not establish a completed constructor port.

Both Mac trees were rebuilt cleanly after the shared layouts changed. All 29
standalone Metal targets pass in 41.76 seconds, and all 40 combined Mac targets
pass in 99.00 seconds under Metal API and shader validation. The fresh Metal
capture still passes all 441 existing CUDA reference scenes and the 157 comparator
tests. That is regression coverage for the shared changes, not dedicated CUDA
validation of the new constructor preparation behavior.

## Dedicated constructor preparation CUDA validation

Thirty-four shared deterministic scenes pass direct comparison between the original
CUDA engine and Metal. They cover positive/negative manual activation, sub-threshold signals, automatic
creature-ID phases, static/dying/unfinished/activating/delayed sources, earmarked
reserves below normal usable energy, inflow thresholds, zero rates/pools, unlimited
budgets, first versus later offspring, non-root constructors, missing/finished
genes, empty genomes, zero branches and separation, continued branches and
concatenations, disconnected last children, transitive child reserves, the supply
cap, and infinite concatenations. Two 512-constructor scenes cover ten-color
proportional allocation with finite and unlimited budgets.

These fixtures remain underfunded at every construction attempt, so CUDA does not
create cells or mutate the host genome. They validate the preparation/inflow phase
without substituting behavior for the still-missing cell creation path. Only the
named constructor fixtures enable preparation in the Metal capture harness. The
application settings converter still leaves the partial constructor path disabled.

The comparator checks exact-name profiles, immutable constructor configuration and
process metadata, source gene/node tables, fixed entity populations and geometry,
ordinary energy pools, unchanged underfunded signals and genomes, live creature
counts, every earmarked grant, and the shared external-energy debit. Its independent
allocation ledger retains per-grant float rounding and the unlimited sentinel.
Eight new test groups reject shared grant errors even with conserved energy,
color-swapped grants in a 512-cell cohort, wrong budget debits/signals/ordinary
energy/geometry, malformed metadata/settings/genomes, unexpected births, genome
changes, and wrong cell counts. All 165 comparator tests pass.

The fresh complete CUDA/Metal comparison passes all 475 scenes before updating the
compressed baseline. The baseline records matching fixture/capture source hashes
and the original engine revision. Both remote snapshots retain all 184 original
CUDA engine file hashes. No tolerance changes, topology exceptions, or outcome
normalization were added for constructor preparation. The three Mac CTest
reference targets pass in 61.77 seconds with Metal API and shader validation
enabled, covering the full 475-scene comparison and all 165 comparator tests.
The portable CUDA snapshot passes all three reference targets in 247.94 seconds,
including its full 475-scene baseline comparison and the same 165 comparator tests.
The compressed baseline SHA-256 matches locally and remotely. The original CUDA
engine files remain unchanged in both snapshots. This closes dedicated validation
of the underfunded preparation/inflow path; full construction/reproduction and
concurrent or mixed-scene stress remain open.

## Genome node templates for cell creation

The cell factory now has flat gene settings and newborn node templates in Metal
buffers. Each 32-byte gene record retains stiffness, connection distance, shape,
homogeneous typing, and its genome group. Each 704-byte node record retains the
quantized neural network, cell-function settings, sensor and muscle configuration,
constructor state, color, reference angle, first/last/restart flags, and shape
connection requirements. Import uses the shared shape generator, including absolute
node references after a restart. All eight shape kinds are represented.

The genome converter covers all fourteen cell types and all six muscle modes.
Homogeneous genes take their cell type and type-specific properties from the first
node while retaining each node's own color, neural network, and constructor.
Newborn defaults reset generator pulses, sensor matches, depot contents, muscle
references/motion, memory process counters, and constructor progress. Creature
sensor size restrictions use the original birth-time 16-bit clamp. Other encoded
word widths retain the corresponding CUDA casts.

Live cells and templates share the same cell-function and neural encoders. Immutable
genome memory entries have a separate buffer from live-cell memory. Both use their
own validated ranges. Upload checks contiguous, non-overlapping genome groups,
creature ranges, node and constructor-cache associations, newborn defaults,
shape references, and finite neural/configuration values before publishing buffers.
Rejected uploads preserve the active scene. Readback exposes the uploaded template
records for later genome editing and mutation integration.

The former padding word in the unchanged 104-byte cell-state layout now retains the
cell's own gene index, separately from its constructor's selected gene. Conversion,
GPU updates, and scene readback preserve it; compaction and growth already copy the
entire state plane. Host and runtime shader assertions check the new template sizes
and offsets. Both Mac trees were rebuilt cleanly.

Eleven genome test groups cover the fourteen types, sensor clamping and word casts,
six muscle modes, homogeneous typing, restart geometry, all shape kinds and empty
genes, multiple genome groups, separate live/template memory, invalid upload and
input rejection, and phenotype gene-index roundtrip. This completes template
encoding and GPU storage. All 41 combined Mac CTest targets pass in 122.40 seconds,
and all 29 standalone Metal targets pass in 42.20 seconds with Metal API and shader
validation enabled. The fresh capture passes the existing 475-scene CUDA baseline
and all 165 comparator tests. At that checkpoint the constructor birth pass, dynamic cell creation,
offspring/genome allocation, and mutation remained to be integrated.

## Same-creature cell construction

`MetalPhysics::step` now dispatches the constructor birth and initialization passes
when `enableSameCreatureConstruction` is explicitly enabled. The setting also
activates preparation. Upload requires complete validated genome templates and
rejects root-gene and separating constructors; those require offspring creation,
which remains unimplemented. Unsupported constructors activated later also report
an error. The production settings converter does not enable this partial feature.

The GPU creates cells from their node templates, initializes their neural and
function state, withdraws constructor reserve before usable energy, transfers
transitive loans, and inherits free provision under the CUDA rules. It places new
branches, continues and rewires existing branches, preserves concatenation and
construction indices, and activates cells at segment ends. Constructor success
uses channel 4, checked against the shared `Channels::ConstructorSuccess` constant.

Preparation returns bounded object and memory counts. The host grows the GPU
planes before dispatch, preserves existing memory, and reserves all required
six-slot connection rows. Newborns join the population after the current cell
function dispatches, so they receive friction and removal processing in the birth
timestep while their cell functions wait. Their sensor indices, function counts,
random streams, and auxiliary state are initialized. Source emission keeps the
frame's original ID base while constructors advance the later allocation range.
The result is one entity-ID sequence across energy emissions and cell births.
Scene readback reconstructs new cells from their shared genome and applies live
GPU state, including homogeneous types and per-node neural networks.

The first birth kernel processes constructors serially on the GPU. Small counter
readbacks and capacity allocation are still host controlled. Parallel allocation,
large-scene profiling, and complete constructor geometry and conflict coverage
remain migration work; this implementation does not establish production scale.

Construction comparisons exposed a separate energy-flow difference: pair locking
serialized adjacent transfers, whereas CUDA reads transfer amounts before atomic
updates. Metal now computes proposals from a stable pre-transfer state and applies
usable and raw transfers with atomic additions and balance checks. This removes
the former retry loop. A dedicated three-cell test checks both energy planes and
prevents an incoming transfer from being forwarded in that same pass.

Thirteen constructor test groups cover creation and readback, continued chains,
concatenations and branches, delayed inflow, transitive reserve and free provision,
separate live memory, birth-timestep friction, actor auxiliary planes, ID
exhaustion, rejected uploads, source-emission ID ordering, and a batch of 130
constructors growing all object planes, and preservation of nonpivot muscle bend
references while resetting their front angles. The standalone energy-flow executable now
contains fourteen test groups.

Fourteen new shared CUDA/Metal cases cover single and continued births, branches,
concatenations, color-dependent energy, earmarked reserve, starvation, delayed
inflow, nested constructors, free provision, memory, homogeneous genes, restart
nodes, and friction. Captures include newborn genotype and complete neural data.
The comparator checks all newborn trajectories and topology at the existing
numerical tolerances. Independent fixed profiles check population schedules,
genealogy, neural templates, reciprocal bonds, and energy conservation. Nine new
comparator tests reject matching errors in both backends as well as mismatches.

A fresh complete capture from the unchanged NVIDIA engine passes all 489 scenes
against Metal before baseline replacement. All 184 original engine files in both
remote snapshots match their recorded source hashes. Two independent CUDA runs
also agree on all fourteen new cases. That checkpoint
recorded capture date 2026-11-24 and compressed-baseline SHA256
`f6db635af91229e05aa4e598d84e075c1f4f963ed8680f68e8b8c809dcd57826`.
All 174 comparator tests pass. All 42 combined Mac CTest targets pass in 107.28
seconds, and all 29 standalone Metal targets pass in 40.48 seconds with Metal API
and shader validation enabled. The updated migration snapshot on the NVIDIA host
passes capture, the full 489-scene baseline comparison, and all 174 comparator
tests: three CTest targets in 247.62 seconds. These reference tests do not replace
the remaining full engine and application migration gates.

## Construction geometry, local physics, and native replay

Twelve additional shared cases cover all eight shape kinds through 24 nodes, a
full constructor connection row, a crossing bond, a nonpivot bending muscle, and
failed initial pair insertion. Fifteen Metal constructor test groups pass,
including extra bonds, angle sums, and reciprocity across all eight shapes.

Failed initial pair insertion follows the CUDA structural-deletion path. The
newborn receives an ID and construction ID, then is deleted without adding a
creature cell. Its energy is emitted through the existing removal pipeline, which
handles source routing and backflow. The constructor keeps the attempted child ID
and success signal, while the original graph is preserved. Four test variants
cover paid/free provision and enabled/disabled full backflow.

The rollback reference emits three energy particles over three attempts. Its first
two stationary particles merge before the final snapshot; either original particle
can survive. The comparator validates both permitted IDs and exact 100/200 energy
amounts before normalizing that survivor ID. Positions, velocities, constructor
IDs, and other metadata remain strict. Seven comparator tests reject invalid
survivors, changed amounts, positions, construction counters, and bonds, and verify
that normalization preserves its input.

Long growing triangle and tube trajectories showed cumulative cross-backend
coordinate differences despite correct topology. Four native-snapshot replays
restart both backends from identical CUDA states at steps 97 and 145, disable
constructors, and reset the simulation clock. All four match through 24 physics
steps within 7.7e-6. These diagnostic replays use the existing portable content
serializer and preserve positions, velocities, bonds, and other cell metadata.
They do not establish complete production save/load support or random-state
persistence.

The reference applications accept a snapshot directory after the case prefix, or
`--physics-replay` followed by one saved content file. Replay requires a prefix
selecting exactly one fixture and uses that fixture's parameters. For example:

```sh
./alien-cuda-reference capture.json constructor_geometry_shape_4 snapshots
./alien-metal-reference replay.json constructor_geometry_shape_4 \
    --physics-replay snapshots/constructor_geometry_shape_4-97.content
```

Every generated-shape case now records all 242 states from step 0 through 241.
An independent Python model computes linear and angular spring forces, both
Verlet force evaluations, positions, velocities, and newborn placement and
velocity at each step. Position residuals must stay within two float32 ULPs;
velocity residuals must stay within `max(1e-5, 16 float32 ULPs)`. The model also
checks the fixed force profile, clock, and birth cadence. Analytic pair-force and
angular force/torque tests validate the model. Further tests reject shared errors
in velocity, final position, bond distances, birth velocity, and systematic
transport, even when both captures contain the same error.

All eight shape cases use this local-physics comparison consistently. Initial
coordinates and all per-step topology, metadata, population, and energy checks
remain direct comparisons. Reports explicitly record cumulative cross-backend
position and velocity separation in `trajectorySeparation`; passing this method
does not assert identical long-term coordinates. The current tube trace reaches
approximately 0.013 position and velocity separation. All other case families
retain their existing comparison methods and numerical tolerances.

A fresh capture from the unchanged original CUDA engine passes all 501 reference
checks against Metal before baseline replacement. The compressed baseline SHA256
is `5160e9f88f24c9d64b49c01146060b588ad55a5f00e608edc3c30ac8eb94fbb2`,
with capture date 2026-11-24. Provenance includes the fixture sources, CUDA capture
source, native snapshot helper, and capture target configuration. All 184 original
CUDA engine files remain unchanged in both remote snapshots. All 42 combined Mac
CTest targets pass in 111.72 seconds with Metal API and shader validation enabled,
including the full 501-case comparison and all 197 comparator tests.

The NVIDIA migration snapshot also completes a fresh capture. After the added
negative test exposed the missing fixed-distance oracle check, the updated
comparison and all 197 unit tests pass against that capture. The validator-only
rerun excludes automatic fixture setup so it reuses the already completed GPU
capture. Both the initial run and the successful validation rerun are retained in
the build artifacts.

## Unchanged-genome offspring creation and separation

The opt-in `PhysicsSettings::enableOffspringConstruction` path now supports root
constructors and separating non-root constructors. It creates a new GPU creature
before placement, preserves its ancestry, generation, lineage, genome reference,
mutation counters, and construction counter, and resets its inflow claim and
sensor detections. Empty offspring remain cached when placement is blocked.
Connected branches reuse their existing offspring, while a detached completed
branch starts a new creature on its next construction cycle.

First nodes receive the head-cell flag. Completed offspring advance the source's
offspring counter, release the cached creature, and switch free construction to
the normal cell-only energy mode. Separation removes the source bond while
preserving the remaining cyclic connection angles. The kernel adjusts required
angles for additional shape bonds; separating complex shapes still needs
dedicated CUDA coverage.
Preview completion also moves the seed by the original preview displacement.
New creature and cell IDs share the existing allocation sequence, including
source emissions, and exhausted IDs fail before charging an uncreated cell.

The persistent constructor cache is part of `CellStateData`, now 112 bytes;
`GenomeNodeTemplate` is now 712 bytes. Object growth and compaction carry that
cache along with the existing cell state. Injection clears it, and uploads reject
out-of-range or unrelated cached creatures. Both Mac build trees were cleaned
and rebuilt for these shared-layout changes. Creature storage reserves room for
constructor clones as well as injector clones before the cell-function phase.

Twenty-five GPU constructor tests pass with Metal API and shader validation.
They include root ancestry and completion, separating branches, connected branch
reuse, blocked empty-creature reuse, 130 simultaneous root allocations, ID
exhaustion, cache validation, source-index compaction, and preview movement.
All 29 standalone Metal CTest targets pass in 54.17 seconds. All 42 combined Mac
CTest targets pass in 130.30
seconds, including the complete reference comparison and 212 comparator tests.
The final constructor-only rerun passes in 4.37 seconds after adding the compaction
check and verifying that the offspring flag enables its prerequisite processors.

Eight new shared reference scenes cover root construction, branches,
concatenations, repeated separation, single-cell separation, separating non-root
genes, blocked placement, and free-energy completion. An unchanged original CUDA
capture and Metal capture pass all 509 checks. All eight offspring scenes use
direct trajectory, topology, ID, neural-template, energy, and creature-metadata
comparison with the existing numerical tolerances. Their independent validator
also checks fixed birth schedules, clone ancestry, population, energy ledgers,
head flags, construction indices, branch edges, separation, and completion.
Fifteen additional comparator tests verify the profiles and reject shared errors
that would otherwise pass a backend-agreement check. The earlier long-shape local-physics comparison
method and its reported accumulated trajectory differences are unchanged.

The verified compressed CUDA baseline has SHA256
`33ec7c23a554976a0f9e8aaaccfdabe4eba700db5d8db66eb5b876560ea8bf5c`,
with capture date 2026-11-24 and matching fixture/capture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.
The NVIDIA migration snapshot also passes a fresh 509-case capture, baseline
comparison, and all 212 comparator tests in one complete three-target CTest run
lasting 297.61 seconds. The capture takes 138.04 seconds, comparison 42.14 seconds,
and comparator tests 117.42 seconds. The resulting log and JUnit report are retained
as `build-agent-tools/migration-offspring-tests.log` and `.xml`.

At this checkpoint the path requires a parent marked `BIOLOGY_MUTATED`, meaning its genome
mutation stage has already completed. A ready root or separating constructor on
a `BIOLOGY_NOT_MUTATED` parent fails explicitly before cloning or spending birth
energy. Newly cloned offspring correctly start as `BIOLOGY_NOT_MUTATED`; their
own reproduction therefore requires the still-unimplemented genome allocation
and mutation stage. Construction remains disabled in production settings.
Cloning and construction currently execute serially on the GPU, and full-scene
performance, creature/genome garbage collection, and complete persistence remain
migration gates. The following checkpoint adds genome allocation and the first
mutation operators.

## Genome allocation and neural mutation

`PhysicsSettings::enableGenomeMutation` enables genome allocation and its
constructor prerequisites. The GPU clones a not-yet-mutated parent's genome
before offspring creation, assigning the genome its own entity ID. The parent
switches to that new genome; offspring inherit it. Genes, constructor budgets,
node templates, and memory templates occupy separate allocations, with their
indices rebased on the GPU. Simultaneous constructors on one creature request
only one genome copy. Creatures sharing the old genome retain their old reference.
An intermediate mutation state completes without another copy, matching CUDA.

`GenomeStateData` retains all 48 genome mutation settings and the genome's
ancestry ID, flags, front angle, and allocation ranges. The shared layouts are
192 bytes for mutation settings, 248 bytes for genome state, and 56 bytes for the
allocation arguments. Both Mac build trees were cleaned and rebuilt after these
layout additions. Scene readback reconstructs new genome descriptions from their
verified ancestry, preserves authored names and inactive settings, and reads
mutated neural data from the actual GPU node and live-cell network buffers.
Invalid ancestry, colliding IDs, and invalid neural values fail transactionally.

The initial mutation families cover both configured neuron rates and both
connection rates. Neuron mutations use per-neuron selection, Gaussian weight and
bias changes, signed weights quantized at 1/32, clamps to [-2, 2], and activation
selection across all six functions. Connection changes use per-connection
selection and clamps to [-1, 1]. Mutation accounting uses the proposed deltas,
including changes hidden by clamping or quantization, then divides by the total
node count. Crossing the configured lineage threshold allocates a new lineage
ID and resets the lineage mutation accumulator. Lineage IDs use their own counter
and retain unsigned wrap behavior. Seeded mutation streams survive step batching.

All eleven new CUDA/Metal reference scenes pass. Six directly compare genome-copy
identity, copied memory, separation, shared genomes, overdue lineages, and an
intermediate mutation state. Two additional scenes cover construction against an
offspring whose genome differs from its parent's, including different templates,
node counts, connection distances, memory storage, and constructor energy reserves.
Three 256-node cohorts compare neural mutations
statistically. The Gaussian checks use 46,080 off-diagonal weights and 3,072 biases;
connection checks use 1,280 interior weights and the upper-clamp population;
activation checks use 3,072 enum samples after both mutation rates. Independent
checks validate authored settings, initial networks, Gaussian moments and CDFs,
quantization, clamping, activation histograms, mutation counters, inherited
metadata, constructor progress, newborn networks, energy ledgers, and topology.
Only validated stochastic neural fields and their counters are normalized for
the final trajectory/identity comparison. Reports retain the original statistics
and cross-backend CDF errors. CDF limits depend on the sample counts using a
per-group error target of 1e-6; the two-sample check also retains a 0.02 floor.
Initial states and unrelated fields remain strict.

The unchanged original CUDA engine and Metal pass all 520 reference checks before
baseline replacement. The verified compressed CUDA baseline SHA256 is
`a6263b457c6eba9f14df89f492caf66b4de5f53bd1062cb04f8ce5e31829f05e`,
with capture date 2026-11-24 and matching fixture/capture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots. Twenty-two
new comparator tests verify these profiles and reject shared allocation, neural,
quantization, distribution, counter, lineage, inheritance, and metadata errors.

The divergent-genome scenes exposed an important distinction in construction:
the finished check follows the cached offspring's genome, the early energy gate
estimates against the host genome, and cell creation uses the offspring genome.
The GPU now preserves all three rules. Memory-capacity requests use the actual
offspring node, and a construction-time energy shortage can request an external
grant before the grant phase. Cached offspring may retain a different valid
genome from their parent's. A shared GPU index helper keeps preparation and
creation consistent through concatenation and branch boundaries.

All 44 GPU constructor checks pass, including large-noise clamping with unclipped
mutation accounting, per-neuron row selection, second-rate execution, unsigned
lineage wrap, transactional readback, divergent templates, and replacement of a
stale offspring cache with a memory-bearing creature. All 42 combined Mac CTest
targets pass in 139.71 seconds with Metal API and shader validation enabled,
including the full 520-case comparison and all 234 comparator tests. All 29
standalone Metal targets pass in 52.32 seconds.
The NVIDIA migration snapshot also passes all three reference CTest targets in
313.81 seconds: a fresh capture in 141.11 seconds, comparison in 42.65 seconds,
and all 234 comparator tests in 130.04 seconds. This run includes the final
sample-count confidence limits and both divergent-genome regressions. Its log and
JUnit report are retained as `build-agent-tools/migration-divergent-genome-tests.log`
and `.xml`.

At that checkpoint, meta mutations, cell properties, geometry, cell types and
modes, customization, voids, constructors, and structural gene/node operators
failed explicitly when requested. Their operators and complete
genotype representation, collection/compaction, mixed-scene stress, statistics,
and persistence still need to be integrated. Cloning and mutation currently run
serially on the GPU; sustained performance is a remaining gate. Production
constructor settings remain disabled until the complete engine path is verified.

## Geometry and customization mutations

The opt-in GPU genome mutation path now implements both geometry rates and
whole-genome customization. Geometry mutates shapes, eligible restart flags, and
stiffness. Shape selection excludes the current enum, restart selection excludes
the first node, and stiffness uses Gaussian changes clamped to [0.05, 1]. The
connection distance remains unchanged, matching CUDA. Accounting uses proposed
changes before clamps and divides the total by the genome's node count.

The Metal shader embeds the existing `Data/ShapeGenerator.h` implementation.
CMake removes its C++ includes, supplies the eight shape constants, and adds Metal
thread address-space qualifiers to local references. Changes to the shared header
trigger reconfiguration. Regeneration updates each affected node's construction
angle, connection count, and first/last/restart flags. All eight enum values are
checked against the C++ definitions at compile time.

Customization chooses one used color uniformly, then one permitted target other
than itself, and replaces every occurrence throughout the genome. The full 10 by
10 transition matrix is transferred to Metal. Blocked self transitions and rows
for unused colors leave the genome unchanged. The mutation adds one to the raw
accounting total regardless of how many nodes change. Newborns use the changed
color and stiffness while construction energy continues to use the source color.
Readback returns changed geometry, restart flags, and colors transactionally.

All 49 GPU constructor checks pass. New cases verify shape regeneration across
768 nodes and all eight shapes, second-rate stiffness clamping, forced global
color replacement, blocked transitions, and selection from mixed used colors.
Nine additional reference scenes bring the corpus to 529. Geometry cohorts cover
512 or 256 genes, including enum exclusion, two-rate collisions, single-node
restart eligibility, ordinary Gaussian stiffness, and large-noise clamping.
A customization cohort validates 512 independently copied genomes, source/target
frequencies, birth inheritance, counters, ancestry, and the shared ID allocation
range. Deterministic scenes cover forced, blocked, and unused-color transitions.

Both backends pass all 529 comparisons before baseline replacement. Initial
profiles and unrelated fields remain strict. Stochastic shapes, restart flags,
stiffness, and colors are normalized only after independent distribution,
accounting, and inheritance checks. Newborn activation must follow the actual
mutated restart flags before its derived random state is normalized. Reports keep
the original transition tables, sample counts, Gaussian CDF errors, proposed
mutation totals, and cross-backend stiffness CDF errors. Twenty-six new negative
comparator tests reject missing noise, biased shape/color choices, invalid
restarts, clipped accounting, partial or disallowed replacement, changed geometry,
incorrect activation, energy costs, ancestry, and colliding IDs.

The verified compressed CUDA baseline SHA256 is
`253329083890522f81960df1156d7dbfff73d3527fdd5f0dc90ffe24a9d2dc25`,
with capture date 2026-11-24 and matching capture/fixture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.

The initial multi-gene captures exposed a separate cleanup gap: CUDA removes
unreachable genes before construction, while Metal retained them at this
checkpoint. The mutation scenes use constructor chains that make every sampled
gene reachable. The following pruning checkpoint addresses constructor
reachability; genotype pool collection remains open. Meta mutations, cell
properties, cell types and modes, voids, constructor mutations, and structural
operators still fail explicitly when requested. Production constructor settings
remain disabled until the complete engine path is verified.

All 42 combined Mac CTest targets pass in 150.08 seconds with Metal API and shader
validation enabled. This includes a fresh 529-scene capture and comparison, all
260 comparator unit tests, and all 49 constructor checks. All 29 standalone Metal
targets also pass in 43.24 seconds. The combined log and JUnit report are retained
as `build-agent-tools/genome-morph-final-tests.log` and `.xml`.
The NVIDIA migration snapshot passes all three reference targets in 363.65
seconds: fresh capture in 142.53 seconds, comparison in 47.58 seconds, and all 260
comparator tests in 173.53 seconds. Its log and JUnit report are retained as
`build-agent-tools/migration-genome-morph-tests.log` and `.xml`. Both NVIDIA
snapshots still match all 184 original CUDA engine source hashes after the run.

## Unreachable-gene pruning

The opt-in mutation path now removes genes that cannot be reached from gene zero
through node constructor references. This runs after mutation accounting and
before cell creation, matching CUDA's stage ordering. A GPU work queue visits each
reachable gene once; injectors do not contribute reachability. Constructor edges
on void nodes still count. Root cycles remain reachable, while disconnected
cycles are removed. This reachability operation does not repair cycles that avoid
the root; that separate graph operation remains pending.

Survivors retain their original order. The GPU compacts their gene ranges, node
counts, constructor budgets, node templates, and memory entries into the clone's
allocation. Constructor targets are remapped, injector payloads are remapped or
fall back to gene zero, and creature gene counts follow the result. Subsequent
clones allocate directly after the compacted tables. Original genomes shared by
passive creatures stay unchanged. Mutation accounting still uses the pre-cleanup
node count and proposed mutation changes.

Each retained gene carries its index in its immediate ancestor genome. Readback
uses that map to retain the correct gene names, node settings, memory contents,
and neural templates before applying GPU changes. It validates stable ordering,
the root, bounds, and reference mappings transactionally, rejecting malformed
ancestry before updating the scene. The shared gene struct remains 32 bytes; both
Mac build trees were cleaned and rebuilt after replacing its reserved field with
the ancestor index.

All 54 constructor checks pass. Five new checks cover reachability and payload
repair, constructors on void nodes, removal of unused memory entries across two
concurrent clone allocations, accounting across both retained and removed nodes,
and transactional rejection of invalid gene ancestry.
The all-shapes mutation test now explicitly requires all eight sampled genes and
links them through constructors so pruning cannot silently reduce its coverage.
Older copy tests now require the correct removal of their unreferenced second
gene and its memory allocation.

Six new deterministic CUDA/Metal reference scenes validate disconnected cycles,
injector-only references, retained memory contents, an unmodified shared source
genome, constructors on void nodes, and fully reachable graphs. The captures record
raw constructor targets, injector payloads, node cell types, and authored memory
entries. Independent checks bind the initial four-gene profiles, compute the
constructor closure, require the exact stable filtered genome and remapped
references, and check birth identity, inheritance, neural templates, counters, and
energy. Sixteen negative tests reject shared incorrect pruning, reference repair,
memory selection, source-genome edits, accounting, birth templates, and costs.
Nothing in these deterministic cases is normalized.

The original CUDA engine and Metal pass all 535 reference comparisons before
baseline replacement. The compressed baseline SHA256 is
`20627bd5986fe0e6324a2b5b70acbac535ee924817c28210066d74296634bd2a`,
with capture date 2026-11-24 and matching capture/fixture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.

Constructor reachability pruning is implemented for the supported representation.
Full genome garbage collection remained unfinished at this checkpoint. The next
section implements voiding disconnected nodes, removing non-root cycles, enforcing
the separation limit, and recomputing transitive construction budgets. Dead genome
allocation reclamation and sustained pool compaction remain
open, as do the remaining mutation families and full application integration.

All 42 combined Mac CTest targets pass in 164.82 seconds with Metal API and shader
validation enabled, including a fresh 535-scene comparison and all 276 comparator
tests. The constructor target passed 53 checks in this run; after adding the
accounting-order regression, all 54 constructor checks pass separately in 6.512
seconds. All 29 standalone Metal targets pass in 50.28 seconds after the queue
change. Logs and JUnit reports are retained under
`build-agent-tools/genome-pruning-final-tests.*` and
`build-agent-tools/genome-pruning-final-standalone-tests.*`, with the final
constructor run in `build-agent-tools/genome-pruning-final-constructor-tests.log`.

The NVIDIA migration snapshot passes all three reference targets in 367.89
seconds: a fresh capture in 145.53 seconds, comparison in 47.84 seconds, and all
276 comparator tests in 174.51 seconds. Its log and JUnit report are retained as
`build-agent-tools/migration-genome-pruning-tests.log` and `.xml`. All 184 original
CUDA engine source hashes still match in both NVIDIA snapshots after the run.

## Ordered genome graph cleanup

The Metal mutation path now runs all five CUDA gene-graph stages in their original
order, before cell creation: voiding nodes disconnected from a gene's last node,
removing cycles that avoid the root, pruning genes unreachable from the root,
limiting distinct separation targets, and rebuilding transitive construction
budgets. This extends the supported constructor path; full simulation integration
and allocation reclamation remain separate gates.

The node graph uses union-find with predecessor bonds and additional bonds from
the shared shape generator. Void endpoints do not carry connections. Disconnected
nodes become void and lose their constructors; a gene whose first node is void
is removed. If every gene is removed, the first one remains. Homogeneous cell-type
genes and genes with fewer than two nodes retain CUDA's special handling. This
stage can replace gene zero with a later surviving gene. Compaction preserves
ancestor indices, remaps references, and reclaims memory-template entries of nodes
that become void even when the gene itself survives.

A depth-first search over the non-root subgraph disables back-edge constructors
while preserving root cycles and forward/cross edges. Another depth-first search
from the root retains separation for the first two distinct target genes in
construction order. Repeated references to an accepted target stay enabled;
later distinct targets lose separation while retaining their constructors. The
host checks the separation limit against the shared Data constant at compile time.
GPU constructor caches follow the changed flags and branch limits.

Construction budgets are rebuilt after these repairs. They include node counts,
transitive or direct supply, branch multiplicity, the infinite-concatenation
special case, and the one-million-cell cap. Readback accepts disabled constructors,
reduced separation, void conversion, and root replacement while preserving
unrelated authored data. It rejects introduced constructors and unsupported type
changes. All changes remain transactional.

Root replacement exposed a capacity bug: constructor preparation could reserve
live memory entries against the original plain root before cleanup selected a
memory root. A new GPU capacity pass now counts the next birth templates after
mutation and cleanup. Preparation and this pass share the offspring/template
selection helper, including stale-cache replacement rules. The original energy
precheck and actual birth calculation keep CUDA's separate semantics.

All 61 constructor checks pass, including seven new checks for disconnected
triangle components, discarded memory, replacement by a memory root, the one-gene
fallback, homogeneous raw types, non-root cycle repair, depth-first separation,
and recomputed energy reserves. Both Mac build trees were cleaned and rebuilt
for the shared constant change. The final standalone suite passes all 29 targets
in 45.41 seconds.

Ten new deterministic reference scenes bring the corpus to 545. They validate
all of the above graph stages plus capped supply and infinite concatenations.
The new comparator binds fixed initial graphs, shapes, cell types, neural
networks, and memory contents, then requires the exact expected cleanup result,
newborn template, activation state, ancestry, accounting, and energy reserves.
No fields in these deterministic scenes are normalized. Twenty new negative
tests reject incorrect components, missing repairs, wrong root templates,
changed memory, separation order, stale budgets, missing caps, incorrect infinite
concatenations, and shared incorrect initial graphs. All 545 fresh original-CUDA
and Metal comparisons pass before baseline replacement.

The verified compressed baseline SHA256 is
`2df46c25fccf80e9e4b297de7111fba14fea5b18ccc4648a51f344973d2a43a5`,
with capture date 2026-11-24 and matching capture/fixture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.

Remaining genome work includes the unsupported mutation families, complete
genotype editing, reclaiming dead genome allocations, sustained pool compaction,
and stress across mixed construction, mutation, death, and save/load workloads.
These graph stages alone do not establish full engine equivalence.

All 42 combined Mac CTest targets pass in 148.74 seconds with Metal API and shader
validation enabled, including all 61 constructor checks, a fresh 545-scene capture
and comparison, and all 296 comparator tests. The logs and JUnit reports are
retained as `build-agent-tools/genome-graph-final-tests.*` and
`build-agent-tools/genome-graph-final-standalone-tests.*`.

The NVIDIA migration snapshot passes all three reference targets in 374.27
seconds: a fresh capture in 148.83 seconds, comparison in 49.66 seconds, and all
296 comparator tests in 175.77 seconds. The log and JUnit report are retained as
`build-agent-tools/migration-genome-graph-tests.log` and `.xml`. Both NVIDIA
snapshots still match all 184 original CUDA engine source hashes after the run.

## Raw cell types and void mutations

Genome templates now retain each node's authored cell type, parameters, and raw
memory entries. Homogeneous typing is applied when a cell is created: the first
node supplies type-specific data, while the selected node retains its own neural
network, color, construction identity, and constructor. A shared template flag
keeps memory-capacity checks consistent with this selection. Geometry regeneration
preserves the flag, and upload/readback validate it against the gene settings.
Both Mac build trees were cleaned and rebuilt for the shared flag change.

The GPU now implements the void mutation operator after customization and before
graph cleanup. It samples eligible interior nodes using the configured node
probability. The first and last node are protected, including in one- and two-node
genes. A selected non-void node becomes void; a selected void node chooses uniformly
among all thirteen non-void types. Type attributes reset to the shared defaults.
Constructors are removed when an actual non-homogeneous node becomes void, and
are preserved when homogeneous typing makes that raw void unexpressed. Each
selected node contributes one to accounting before cleanup and normalization by
the original total node count. Lineage thresholds and offspring inheritance use
that result.

CMake extracts the required defaults from `Data/CellTypeConstants.h` for the Metal
shader and tracks the header as a configure dependency. Restored types include
sensor, generator, attacker, injector, muscle, defender, reconnector, detonator,
digestor, memory, communicator, depot, and base defaults. CPU readback reconstructs
the selected default descriptor from the Data definitions. Unsupported mutation
families continue to fail explicitly.

Memory packing now happens after mutations. Capacity planning includes eligible
void nodes that might restore as memory. Existing node entries point to the
immutable source pool until packing; new memory nodes request zero-filled storage.
The GPU then packs the actual surviving raw memory types into the clone's pool
before graph cleanup. This preserves old entries when an earlier node gains
memory and a later node already owns storage. Removed memory nodes do not keep
clone storage. Homogeneous memory births receive distinct live allocations, while
unexpressed raw memory remains in the genome without changing a base-cell birth.

All 68 constructor checks pass. Seven new checks cover expressed and unexpressed
homogeneous memory, constructor preservation and clearing, protected boundaries,
short genes, all thirteen restored default types, old-memory preservation after
new allocations, and partial-probability preservation of unselected attributes.
The restoration check inspects GPU attributes and memory blocks directly, alongside
Data descriptor readback. All 29 standalone Metal targets pass in 64.92 seconds.

Eight new reference scenes bring the corpus to 553. Six deterministic scenes
cover void creation, homogeneous raw types, expressed/hidden memory births through
two construction events, short genes, and lineage updates. Two 4,096-node cohorts
check restoration and partial-probability selection. The comparator binds initial
raw graphs, rates, geometry, neural networks, and boundary memory; validates
selection counts, uniform restored-type frequencies, constructors, default
payloads, inherited counters, birth types, and energy ledgers; then normalizes only
validated stochastic raw types and their counters. Reports retain raw counts and
mutation deltas. Frequency limits depend on sample count with a per-group error
target of 1e-6. Twenty negative tests reject incorrect boundaries, constructors,
raw/expressed types, defaults, distributions, accounting, and lineage behavior; a
positive report check requires all 4,096 restoration samples.

All 553 fresh original-CUDA and Metal reference comparisons pass before baseline
replacement. The compressed baseline SHA256 is
`229908e2b6f6b6eb87500d746691791c94825ba817d801dfd75a201d6ed299bf`,
with capture date 2026-11-25 and matching capture/fixture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.

At this checkpoint, the remaining mutation families included meta mutations, cell
properties, cell types and modes, constructors, and structural gene/node operators. Genome
reclamation, pool compaction, full mixed-scene validation, production backend
integration, persistence, GUI/rendering, performance, and packaging remain open.

All 42 combined Mac CTest targets pass in 176.41 seconds with Metal API and shader
validation enabled, including a fresh 553-scene capture and comparison, all 317
comparator tests, and all 68 constructor checks. Logs and JUnit reports are
retained as `build-agent-tools/genome-void-final-tests.*` and
`build-agent-tools/genome-void-standalone-tests.*`.

The NVIDIA migration snapshot passes all three reference targets in 436.30
seconds: a fresh capture in 150.24 seconds, comparison in 55.27 seconds, and all
317 comparator tests in 230.78 seconds. Its log and JUnit report are retained as
`build-agent-tools/migration-genome-void-tests.log` and `.xml`. All 184 original
CUDA engine source hashes still match in both NVIDIA snapshots after the run.

## Cell-type mutations

The GPU now implements CUDA's cell-type mutation family. Each gene independently
samples whether to toggle homogeneous typing; this contributes its full node
count to mutation accounting. Each non-void node independently samples selection
and chooses uniformly among the other twelve non-void types. Authored void nodes
retain their types. Selected type attributes reset to the shared defaults, while
neural networks, colors, and constructors remain attached to their original nodes.
The operator runs after geometry and before customization and void mutations.

Homogeneous-type flags are updated across every node before construction and
capacity planning. Memory capacity now includes non-memory nodes that may change
to memory, as well as void restoration. The existing post-mutation packer preserves
unselected memory contents and zero-fills new memory. Readback recognizes selected
non-void type changes and rebuilds their default Data descriptors. Other
unsupported mutation families still fail explicitly.

All 73 constructor checks pass. Five new checks cover every non-void source type,
exclusion of the current and void choices, homogeneous toggles, unchanged void
nodes, partial selection with unselected parameter/memory preservation, typed
births and memory allocation for 128 concurrent sources, and ordering with void
mutation. The concurrent birth check observes all twelve types allowed from a base
node. All 29 standalone Metal targets pass in 45.41 seconds.

Five new CUDA/Metal scenes bring the corpus to 558. Two cohorts contain one void
root and 512 examples of each of the thirteen non-void source types: 6,657
one-node genes per genome. They test full and partial probabilities, conditional
transition distributions, homogeneous toggles, reset payloads, constructors,
mutation counts, and inheritance. Fixed void-root births keep the physical
trajectory independent of the raw stochastic genotype changes. Two deterministic
scenes verify that authored voids remain void and that homogeneous toggles alone
can update lineages.

A separate 128-source cohort compares actual typed newborns. The independent
checker requires each birth to match its mutated genome, verifies default sensor,
generator, attacker, injector, muscle, defender, reconnector, detonator, memory,
communicator, and depot state, and validates energy, topology, ancestry, and the
shared allocation range. It then canonicalizes validated stochastic IDs and type
fields for comparison. For the two genotype cohorts, only validated homogeneous
flags, raw types, and their inherited counters are normalized; all other genotype
and physical fields remain strict. Reports retain source counts, per-source
transition matrices, selected nodes, homogeneous toggles, and mutation deltas.
All frequency limits use sample counts with a per-group error target of 1e-6.

Twenty negative comparator tests reject wrong initial profiles, changed voids,
invalid type choices, omitted toggles, missing mutations, lost constructors,
non-default payloads, neural changes, wrong accounting or lineages, incorrect
physical types/defaults, ID collisions, bad ancestry, biased conditional choices,
and construction-cost changes. A positive report test requires all source classes
and the full transition population. All 558 fresh original-CUDA and Metal
comparisons pass before baseline replacement.

The compressed baseline SHA256 is
`612f98a1cba44a43c5f2db466de7cb2a71c19a67f14c3ad79782d1b7c6fe35a4`,
with capture date 2026-11-25 and matching capture/fixture source hashes. All 184
original CUDA engine files remain unchanged in both NVIDIA snapshots.

Remaining mutation work includes meta mutations, cell properties, cell-type modes,
constructor mutations, and structural operators. Genome reclamation, sustained
pool compaction, complete mixed-scene physics validation, production backend and
CLI integration, persistence, GUI/rendering, performance, CI, and packaging remain
open.

All 42 combined Mac CTest targets pass in 207.90 seconds with Metal API and shader
validation enabled, including a fresh 558-scene capture and comparison, all 338
comparator tests, and all 73 constructor checks. Logs and JUnit reports are
retained as `build-agent-tools/genome-cell-type-final-tests.*` and
`build-agent-tools/genome-cell-type-standalone-tests.*`.

All three NVIDIA migration CTest targets also pass in 585.54 seconds: fresh CUDA
capture (153.25 seconds), reference comparison (68.05 seconds), and the 338
comparator tests (364.23 seconds). Logs and JUnit reports are retained as
`build-agent-tools/migration-genome-cell-type-tests.*`. A final source-hash check
confirms that all 184 original CUDA engine files remain unchanged in both remote
snapshots.

## Cell-type mode mutations

The Metal mutation pipeline now selects a different mode for sensors, generators,
attackers, muscles, defenders, reconnectors, memory cells, and communicators. It
runs after geometry and before cell-type replacement, matching CUDA's operator
order. Each selected eligible node contributes one mutation; base, depot,
injector, detonator, digestor, and void nodes remain unaffected. Mode-specific
attributes reset to the shared Data defaults, while shared settings, neural
networks, constructors, colors, memory channel masks, and stored entries remain
attached to their source nodes. The generated Metal defaults now include sensor
density, crawling-muscle deviation, angle-muscle ratio, and memory-integrator
weight constants directly from `CellTypeConstants.h`.

Genome readback reconstructs changed mode variants without replacing their common
attributes or memory contents. It rejects invalid modes and mode changes when
the mutation is disabled. Other unsupported mutation families still fail
explicitly. No GPU transfer layout changed in this step.

Six new constructor checks cover all 25 source modes, full and partial selection,
exclusion of the current mode, every allowed target mode, defaults in the actual
GPU templates, preserved shared settings and memory, unaffected cell types,
cell-type replacement ordering, and readback guards. A 120-source construction
cohort additionally checks that actual newborns use their mutated modes and that
all 16 memory newborns retain their stored values. The focused six-check run
passes with Metal API and shader validation enabled. The constructor suite now
contains 79 checks. All 29 standalone Metal CTest targets pass in 46.47 seconds.

All 42 combined Mac CTest targets pass in 234.49 seconds, including the fresh
558-scene capture/comparison and all 338 comparator tests. After the final
formatting rebuild, all 79 constructor checks also pass in 8.134 seconds with
Metal API and shader validation enabled. Logs, JUnit reports, and the comparison
report are retained as `build-agent-tools/genome-mode-regression-tests.*`,
`build-agent-tools/genome-mode-standalone-tests.*`,
`build-agent-tools/genome-mode-constructor-tests.*`, and
`build-agent-tools/genome-mode-regression-comparison.json`.

At that checkpoint, the 558-scene corpus had no active cell-type mode mutation
cases, so passing it established regression coverage but could not establish
CUDA/Metal mode-mutation parity. The fresh CUDA validation is recorded below.
Remaining implementation work still includes
cell properties, meta mutations, constructor and structural mutations, genome
reclamation, and production application integration.

## Cell-type mode CUDA reference validation

Five new shared CUDA/Metal scenes bring the corpus to 563. Full and partial
cohorts each contain 512 examples of all 25 supported source modes: 12,800
eligible one-node genes, plus five unaffected non-void types and an unchanged
void root. Source profiles use non-default sensor ranges and flags, generator
bounds and offsets, muscle parameters, filter settings, memory masks and stored
signals, and sender/receiver parameters. Constructors link every gene into a
reachable graph. Three deterministic scenes check the eight binary source modes,
lineage changes from mode mutations alone, and entirely unaffected types.

Both capture programs now record mode-specific and shared genotype attributes for
these five scenes. The independent checker requires their exact authored source
profiles, graph, neural networks, geometry, memory contents, and metadata. It
checks exclusion of the current mode, resets to the fixed shared defaults,
preservation of common attributes, per-source selection and conditional target
frequencies, combined target frequencies, mutation accounting, lineage changes,
and construction energy. Frequency bounds use sample counts with a per-group
error target of 1e-6. Reports retain all 25 source-mode histograms and counts.

Only validated stochastic mode tables and mutation counters are normalized. The
unchanged void-root births, their topology and physical trajectory, and all other
fields remain strict. These cases isolate genotype mutations; the separate
120-source Metal check covers creation of actual newborns with changed modes and
preserved memory.

Twenty-three negative comparator tests reject shared errors in initial profiles,
invalid or boolean modes, omitted mutations, changed common settings, non-default
sensor/muscle/generator/memory payloads, lost stored memory or constructors,
changed neural networks or homogeneous flags, incorrect counts or lineages,
changed unselected data, skipped partial selection, and cyclic target choices
whose aggregate marginals remain uniform. A positive test requires all 25 source
classes and all 12,800 full-probability transitions. All 24 checks pass against the
fresh Metal capture before baseline replacement.

All 563 fresh original-CUDA/Metal comparisons pass. The CUDA full cohort changes
all 12,800 eligible nodes and its partial cohort changes 6,454. The baseline is
updated only after the full comparison and capture/fixture source-hash checks
pass. Its compressed SHA256 is
`f239b3f0da097f7eeadfbe0725beabc6624814dac632abdcbe3289c5c947cfe3`,
with capture date 2026-11-25. All 184 original CUDA engine files still match in
both NVIDIA snapshots.

All 42 combined Mac CTest targets pass in 266.71 seconds with Metal API and shader
validation enabled. This includes a fresh 563-scene capture and comparison, all
362 comparator tests, and the 79 constructor checks. Logs and JUnit results are
retained as `build-agent-tools/genome-mode-final-tests.*`; the fresh comparison
report and capture provenance are retained as
`build-agent-tools/genome-mode-full-comparison.json` and
`build-agent-tools/genome-mode-cuda-capture-provenance.json`.

The NVIDIA migration snapshot also passes all three reference targets in
829.42 seconds: capture (157.68 seconds), comparison (95.82 seconds), and all
362 comparator tests (575.92 seconds). Logs and JUnit results are retained as
`build-agent-tools/migration-genome-mode-tests.*`. The final source-hash audit
still matches all 184 original CUDA engine files in both remote snapshots.

## Cell-property mutations

The Metal pipeline now implements both cell-property mutation passes, after
neural mutations and before geometry. It visits the attributes of each raw cell
type and its current mode, preserving the type and mode themselves. Numeric
changes use the CUDA operator's Gaussian scaling, rounding, clamping, and mutation
accounting. Boolean changes, masked bit flips, and filter-lineage choices retain
their separate probabilities and costs. Generator bounds are reordered after
mutation. Memory entry counts, stored channels, delay/recorder/storage/integrator
parameters, and channel masks are included.

Each clone first copies its source memory into a private GPU workspace. Property
mutations operate there, then the existing packed genome pool receives the final
memory templates. This keeps parent genomes immutable and avoids overwriting
retained entries when type or void mutations insert new memory before existing
memory. Growth initializes new entries before perturbation; shrinking and later
regrowth discard hidden old values, matching CUDA. Memory allocation remains a
fixed 32-entry block per retained memory node.

Typed readback now transfers mutated common and mode-specific attributes and
stored signals from the GPU. It requires complete, finite memory storage. Raw
sensor-genome creature-size filters preserve their 32-bit values; only newborn
sensor state clamps these counts to 16 bits, matching `EntityFactory`.

Eight new checks pass with Metal API and shader validation. They cover all
supported source modes, per-field enum accounting, numeric attributes, partial
selection with an independently reconstructed mutation cost, memory growth and
clipping, unchanged shared parents, new/retained memory packing under type
mutations, two mutation passes, no-op rates, wide sensor filters at birth, and
missing/nonfinite memory readback. The constructor suite now contains 87 checks.

All 42 combined Mac CTest targets pass in 281.53 seconds, including the fresh
563-scene capture/comparison, all 362 comparator tests, and all 87 constructor
checks. All 29 standalone Metal targets also pass in 44.88 seconds. Both runs
enable Metal API and shader validation. Logs and JUnit reports are retained as
`build-agent-tools/genome-properties-final-tests.*` and
`build-agent-tools/genome-properties-standalone-tests.*`.

At that checkpoint, the 563-scene baseline had no active cell-property mutation
rates, so it established regression coverage. The dedicated CUDA checks are
recorded below. Meta, constructor and structural
mutations, genome reclamation, production backend/CLI integration, persistence,
GUI/rendering, performance, CI, and packaging remain open.

## Cell-property CUDA reference validation

Nine new shared scenes bring the corpus to 572. Four cohorts cover full and
partial node selection, independent per-bit probabilities, and both enum mutation
passes across all 30 non-void source profiles. They check boolean toggles, masked
bits, filter-lineage transitions, untouched numeric attributes and stored memory,
and exact per-field mutation costs. Two-pass flags and masks must return to their
initial values while retaining both costs; lineage filters follow the two-step
transition distribution. Per-bit marginals and binomial flip counts are both
checked, so correlated bit flips cannot pass by preserving only their averages.

The numeric cohort covers 7,680 authored nodes plus an unchanged void root,
including 10,240 scalar Gaussian draws and 1,024 memory nodes. Conditional CDF
intervals account for clipping, integer rounding, sequential sensor bounds,
ordered generator limits, variable recorder bounds, and zero-width ranges.
Separate 2,048-node depot cohorts validate partial selection, the second mutation
pass, source partitions, and exact costs reconstructed from unclipped changes.
Two 2,048-node memory cohorts cover four modes, growth, shrinking, new-entry
perturbations, channel clipping, and the 32-entry limit at sigma 2 and 64.

Numeric cost checks subtract the independently observed stored-signal changes
and bound the remaining cost using folded-Gaussian and rounded-size moments.
Chernoff bounds use a one-sided error target of 1e-6. Attribute and frequency
checks use sample counts with a per-group error target of 1e-6. Reports retain
conditional sample counts, distribution distances, scalar draws, memory counts,
selection partitions, signal costs, and latent-cost bounds.

Only validated attribute tables, stored-memory/injector payloads, and mutation
counters are normalized. Cell types, modes, neural networks, constructors,
geometry, and all other genotype data remain fixed. An unchanged void root keeps
physical births and their trajectories strict while isolating the stochastic
property changes. Typed newborn and immutable-parent behavior remain covered by
the Metal constructor checks.

Twenty-seven negative comparator checks reject shared source/rate corruption,
missing or malformed payloads, type/mode/network/constructor changes, omitted
toggles and passes, out-of-mask bits, correlated flips with correct marginals,
wrong per-mask and numeric costs, omitted numeric fields, changed flags,
unordered bounds, inconsistent injector references, invalid memory capacities
or channels, unperturbed growth, and read-only changes during numeric mutation.
A positive report check requires the full numeric population and cost model.
All 28 checks pass against the fresh Metal recording before baseline replacement.

All 572 fresh original-CUDA/Metal comparisons pass. The full enum cohort costs
3,328 mutations and the double cohort 6,656 before division by node count. CUDA's
partial numeric cohort selects 1,016 of 2,048 depots; the second-pass cohort
selects all 2,048. The verified baseline SHA256 is
`9be969cac7240f6b4ff98a91a20c426d9f65cf5b5bbd682ed8f1663ad0f1afbb`,
with capture date 2026-11-25 and matching capture/fixture source hashes. Both
NVIDIA snapshots still match all 184 original CUDA engine files.

All 42 combined Mac CTest targets pass in 338.07 seconds with Metal API and shader
validation enabled, including a fresh 572-scene capture/comparison, all 390
comparator tests, and all 87 constructor checks. Logs and JUnit results are
retained as `build-agent-tools/genome-property-final-tests.*`. Fresh comparison
reports and capture provenance are retained as
`build-agent-tools/genome-property-full-comparison.json` and
`build-agent-tools/genome-property-cuda-capture-provenance.json`.

The NVIDIA property-mutation checkpoint also passes all three reference targets
in 1,041.73 seconds: capture (162.39 seconds), comparison (140.03 seconds), and
all 390 comparator tests (739.30 seconds). Logs and JUnit results are retained as
`build-agent-tools/migration-genome-property-tests.*`. The original-source hash
check passed for all 184 engine files in both snapshots before the application
boundary refactor below.

## Production worker boundary and CLI sources

The production `SimulationFacadeImpl` now owns an injected `SimulationWorker`
interface instead of embedding the CUDA worker. Its 78 worker operations use
shared C++ types. The common facade and interface headers compile on macOS without
CUDA headers, and rendering transfer has a backend-neutral worker entry point.
The existing public facade API remains compatible with current callers.

`EngineFacade` builds the common lifecycle and forwarding implementation. CUDA's
`EngineImpl` supplies the default worker factory and its existing worker implements
the interface with checked overrides. Application composition still registers the
same facade class. Missing workers are rejected, and the background worker is
joined before its resources are destroyed.

Three new facade checks cover null injection, worker start/shutdown/lifetime,
data and rectangle forwarding, timestep control, original/current settings,
TPS restrictions, real time, and statistics history. All 43 combined Mac CTest
targets pass in 358.05 seconds, including these checks, the 572-scene comparison,
all 390 comparator tests, and the 87 constructor checks.

The CUDA build of the engine, reference program, and facade checks also succeeds.
The full CUDA engine suite reports 2,294 passing tests and two skipped tests in
85.058 seconds, with two additional disabled tests. All three facade checks pass
there too. The pristine baseline still matches all 184 original engine sources;
the migration snapshot matches the expected four CPU worker/facade changes while
the other 180 audited sources remain unchanged. Boundary source/build files are
also checked against the local worktree. No CUDA kernel or GPU layout changes are
part of this refactor.

The production CLI source set is now an `AlienCliCommon` object library that links
shared application components independently of the selected engine. Console UI,
the persistence worker, and all CLI sources compile on macOS. The headless CUDA
build links these same objects into `alien-cli`; its help entry point passes.
This validates source portability and the retained CUDA composition. A concrete
Metal worker and the Mac CLI executable are still required; no Mac CLI runtime
is claimed by this checkpoint.

Logs, JUnit reports, and source checks are retained as
`build-agent-tools/backend-boundary-*`, `build-agent-tools/cli-common-*`, and
`build-agent-tools/migration-genome-property-tests.*`.

## Native Metal worker and production CLI

`EngineMetalWorker` now supplies the shared facade's default worker factory on
macOS. It implements simulation creation, scene replacement and readback, clearing,
stepping, current settings and timestep readback, statistics, TPS restrictions,
background execution, pause, exception propagation, and shutdown. Scene replacement
validates and uploads a candidate before replacing the active engine. Rendering interop and device UUID mapping, editing, and most test-only kernel
operations are still explicit unsupported errors. Live parameter updates and
preview execution are implemented in the following checkpoints.

The worker enables the implemented construction and mutation paths. An active
mutation family that has not been ported rejects execution rather than silently
copying an unchanged genome. Each synchronous step executes Metal kernels; the
worker does not supply a separate CPU simulation.

Metal now optionally accumulates lineage birth, mutation, attack-energy, and muscle
activity events. Mutation totals use the lineage after mutation; only constructor
clones count as created creatures. Attack and muscle events are collected before
cell removal and compaction, so removing an actor does not erase its accumulated
events. This host-side collection is enabled by the worker and disabled by default
for existing engine references. The shared GPU layouts are unchanged.

Object and lineage statistics use the production energy accounting, including
constructor reserves and depot storage. Shared genomes are counted once, live
creatures are counted once, and the representative cell comes from a creature with
the highest generation. The production history sampling and compression algorithm
now lives in backend-independent `StatisticsHistoryService`. The CUDA singleton
inherits this implementation; Metal workers own independent instances.

The production `alien-cli` now links and runs with Metal. Integration checks load
and save native simulation files, exercise zero and nonzero step counts, preserve
genome metadata, update moving source/layer positions, retain statistics history,
and compare a resumed deterministic scene with an uninterrupted run. Missing input
and unsupported debug profiling are tested as failures. The fixture uses inactive
mutation/radiation/death probabilities; it does not establish stochastic resume
equivalence or complete simulation persistence.

GPU random-state and creature-confirmation persistence, exact continuation of
cumulative counters across new sessions, full-scene engine coverage, and GUI
integration remain open. The current worker also reads scene data back on each
step to assemble statistics; large-scene throughput still needs profiling and
optimization. This checkpoint does not make the complete Mac application ready.

All 46 combined Mac CTest targets pass in 373.04 seconds with Metal API and shader
validation enabled, including a fresh 572-scene reference comparison, the 390
comparator tests, and the 87 constructor checks. After tightening rectangular
export to preserve dropped-connection angles and periodic selection behavior,
four focused targets pass in 2.22 seconds, including all nine Metal worker tests,
the CLI help/integration checks, and the shared interface checks. The worker tests
also verify cumulative muscle activity on the frame where its actor is removed.

A clean CUDA rebuild and regression run passes 2,294 engine tests, with two
skipped and two disabled tests, in 85.993 seconds. All five interface tests, three
facade checks, 180 persistence tests (one disabled), and the CUDA CLI help entry
point pass. The pristine snapshot still matches all 184 original engine files.
The migration snapshot has exactly six expected CPU worker/facade/history-service
changes; all other 178 audited engine files and every CUDA kernel remain unchanged.
All 21 audited boundary/build files match the local sources.

Evidence is retained in `build-agent-tools/metal-worker-macos-tests.log`,
`metal-worker-macos-comparison.json`, `metal-worker-final-targeted-tests.*`,
`metal-worker-cuda-*-tests.*`, and `metal-worker-source-verification.log`.

## Live Metal parameter updates

`MetalPhysics::updateSettings` validates a new configuration and allocates any
additional scratch buffers before committing it. Configuration is separate from
live simulation state: updates retain particles, connections, genomes, entity ID
allocation, random streams, current timestep, and accumulated event totals. An
invalid update leaves the previous configuration and scene active. World size,
random seed, and the backend's fixed execution switches cannot change through
this API. The worker's ordinary simulation-parameter controls do not change those
switches.

The Metal worker now applies runtime parameter changes without rebuilding the
engine or compiling its shaders again. The current Metal converter's parameter
coverage applies; unported physics and layer-dependent behavior remain open.
Updates support moving layer/source positions, source additions/removals and
inflow, the external pool, and enabling backflow, rigidity, and energy-to-cell
conversion after scene upload. Scratch storage grows without replacing random
state or live entity buffers. Packed-connection scenes also rebuild their
friction schedule when inner friction is enabled. Energy reservation now handles
conversion becoming active with an existing energy population.

`SimulationParameterChanges` shares parameter merging between CUDA and Metal.
`AllExceptChangingPositions` preserves each currently moving coordinate while
accepting edits to stationary coordinates. Source preservation now uses source
counts rather than layer counts, correcting the previous behavior when they
differ. Invalid layer/source counts are rejected before array access.

Eight dedicated Metal configuration checks cover physical responses, invalid
changes, random-stream continuity against an uninterrupted radiation/splitting
run, backflow conservation, conversion of an existing 512-particle population,
rigidity of 64 connected pairs, packed inner friction, and moving source/layer
growth and removal. Ten worker checks include live changes through the production
facade, unchanged scene metadata, source-position merging with no layers, and
rejection without state loss. The shared interface suite includes three new
parameter-merging cases. The first four targeted test executables pass with Metal
API and shader validation enabled.

All 47 combined Mac CTest targets pass in 365.84 seconds, including the fresh
572-scene comparison, all 390 comparator tests, and all 87 constructor checks.
After the GCC-compatible initialization adjustment in the shared test, its eight
interface checks pass again on Mac. The final four focused targets pass in 2.65
seconds, including the ten worker and eight configuration checks; the mutation
check also updates settings after reproduction and retains its event totals.

The NVIDIA regression passes all 2,294 engine tests in 86.613 seconds, with two
skipped and two disabled tests. Its eight interface checks, three facade checks,
and CLI help entry point pass. Source verification confirms the pristine snapshot
still matches all 184 original engine files. The migration snapshot has seven
expected CPU changes and 177 unchanged audited engine sources; every CUDA kernel
is unchanged. All 25 audited boundary files match the local sources.

Reports and logs are retained as `build-agent-tools/live-settings-macos-tests.*`,
`live-settings-macos-comparison.json`, `live-settings-final-targeted-tests.*`,
`live-settings-macos-interface-tests.*`, `live-settings-cuda-*-tests.*`, and
`live-settings-source-verification.log`.

## Independent Metal preview simulations

The production facade's preview API now has a separate Metal engine, scene,
clock, and error state. Setting or stepping a preview leaves the main simulation's
content, settings, clock, statistics, and execution state alone. Main-simulation
clearing also leaves the preview intact; closing the session releases both.

`PreviewSimulationSettings` supplies the same preview world, friction, velocity
limit, radiation settings, and launch defaults to both backends. Metal follows
CUDA's preview dispatch choices: both modes run the existing physics, cell-state,
construction, and preview decay paths; detailed mode additionally runs cell energy
flow, neural signals, generators, muscles, and void cells. Memory, sensor,
attacker, injector, depot, communicator, reconnector, and detonator processing is
not part of CUDA's preview dispatch. The ordinary Metal simulation remains on its
full dispatch path. The shared GPU layouts are unchanged.

Mode changes retain live preview state. The preview API supports fixed-step and
time-budget execution, explicit clock changes, data replacement, and the forced
cell-function preview test hook. Time-budget calls execute at least once,
including zero or negative budgets, matching CUDA. Invalid replacement data leaves
the old preview active. A failed Metal preview blocks subsequent preview stepping
and readback until replacement, while the main simulation remains usable.

GUI preview seeds previously carried zero cells in their creature metadata despite
containing a seed cell. Fresh seeds now declare one cell, and complete seed
collections recompute member counts for both fresh and cached phenotypes.

The shared `PreviewSimulationTests` cover the actual GUI seed builder and phenotype
extraction, mode switching, independent state, clock/replacement behavior, timed
runs, and corrected member counts. All six common checks pass on NVIDIA hardware,
including a post-preview timestep of the running main simulation with its own
velocity limit. Metal also passes a seventh check for failure isolation and
recovery. These are
behavioral checks, not an exhaustive CUDA/Metal preview snapshot comparison.
Complex genomes, unported mutation families, stochastic replay, and large previews
remain part of the outstanding engine validation.

All 48 combined Mac CTest targets pass in 361.79 seconds with Metal API and shader
validation enabled. This includes a fresh 572-scene comparison, all 390 comparator
tests, and all 87 constructor checks. After extending the shared background-run
check, the five final focused targets pass in 3.43 seconds, including seven Metal
preview checks, ten worker checks, eight configuration checks, Data tests, and the
CLI integration path. The final six shared preview checks also pass on NVIDIA.

The NVIDIA regression also passes 2,294 engine tests in 84.040 seconds, with two
skipped and two disabled tests, plus 248 Data tests, eight interface checks, three
facade checks, and CLI help. The pristine snapshot still matches all 184 original
engine files. The migration snapshot has eight expected CPU changes and 176
unchanged audited engine files; every CUDA kernel is unchanged. All 31 audited
boundary/build files match the final local sources.

Logs, JUnit results, and comparison evidence are retained as
`build-agent-tools/preview-macos-tests.*`, `preview-macos-comparison.json`,
`preview-final-macos-targeted-tests.*`, `preview-cuda-*-tests.*`, and
`preview-source-verification.log`.

## macOS desktop build and geometry-stage adaptation

The experimental `alien` desktop executable now builds with the Metal worker and
the existing Vulkan renderer. The desktop manifest feature supplies GLFW, ImPlot,
glslang, and the Vulkan loader on macOS. The GUI's unsupported C++ range adapters
have been replaced with the shared enumerate adapter and equivalent pixel loops.
Window-icon setup skips Cocoa, whose GLFW backend does not implement it.

The local Apple M5 Pro probe reports Vulkan 1.3, dynamic rendering,
synchronization2, and large points, but no geometry shader support. Vulkan instance
creation now enables portability enumeration when advertised by the loader;
device creation enables the portability subset when advertised by the driver.
Device selection checks the rendering/synchronization features actually required
by the renderer instead of requiring a native geometry stage.

`GeometryShaderExpansion` adapts the eight existing raster geometry shaders into
instanced vertex shaders. It fetches the original packed vertices and optional
indices through storage buffers, evaluates the original vertex/geometry
calculations, and expands emitted strips into triangles. Strip boundaries,
winding, first-vertex flat interpolation, conditional emission, and per-instance
inputs are retained. Unused output triangles are degenerate; unsupported geometry
layouts/builtins fail explicitly. Devices with geometry shader support retain the
native path. The adaptation currently repeats the original calculations per
expanded output vertex; large-scene performance remains unmeasured.

The desktop can be configured and built using the agent preset:

```sh
cmake --preset macos-desktop-agent
cmake --build --preset macos-desktop-agent -j 8
```

A working Vulkan driver is also required at runtime. This workspace uses the
official MoltenVK 1.4.2 macOS release, whose archive SHA-256 is
`f95765a6229cb7b915990a2890ce12ebe36a730b021545d3d52ae69ce4c4024e`.
That driver remains an agent-local dependency; it has not yet been bundled into a
distributable application. When it is not installed in the loader's usual search
paths, set `VK_DRIVER_FILES` to its `MoltenVK_icd.json`. The vcpkg loader's library
directory may also need to be supplied through `DYLD_LIBRARY_PATH`.

`RenderingTests` exercises all eight adapted effects through real Vulkan draws and
image readback. Checks include indexed/nonindexed equivalence, independent
instances, conditional connection arrows, circular/rectangular locations,
integer-state texture-atlas row selection, textured detonations, interpolation,
flat values, winding, strip restarts, and unused triangles. It also builds the
complete raster graph and cell-label atlas. Native-versus-expanded comparisons
are enabled when the test device supports geometry shaders; those comparisons
have not yet run on NVIDIA hardware. The Mac tests use MoltenVK with Metal API
and shader validation enabled.

All 49 combined Mac CTest targets pass in 362.16 seconds, including all nine
renderer checks, a fresh 572-scene CUDA/Metal comparison, the 390 comparator
tests, and the 87 constructor checks. The complete desktop executable also builds.
These results do not establish full CUDA/Metal engine equivalence or an
interactive desktop simulation.

The initial desktop startup reached Vulkan device/swapchain creation, service and
facade initialization, and the main loop. Loading its startup simulation then
failed at `MetalSimulationWorker::tryCopyBuffersToRenderer`. The geometry transfer
and synchronization implementation below addresses that backend boundary. Full
desktop interaction and remaining editor operations still need integration.

Build and runtime evidence is retained in
`build-agent-tools/macos-geometry-full-build.log`,
`build-agent-tools/macos-geometry-full-tests.*`,
`build-agent-tools/macos-geometry-tests.*`,
`build-agent-tools/macos-vulkan-capabilities.log`, and the isolated
`build-agent-tools/macos-gui-smoke/` startup logs.

## Live Metal geometry transfer and rendering

The Metal worker now transfers live simulation geometry into the renderer's
ordinary host-upload buffers. `SimulationGeometryExtractor` implements the CUDA
extraction rules for objects, fluid/energy particles, connection and polygon
indices, selected-object outlines and connection arrows, layer/source overlays,
attack/detonation events, and shadow-grid contributions. It preserves periodic
coordinates, culling margins, four-pass solid-outline smoothing, deterministic
lighting heights, coloring modes, energy-derived brightness, and activity fade.
Render-state tracking initializes new cells during simulation readback and removes
dead cells without resetting existing cells' activity. Physics still executes on
Metal; geometry extraction currently uses host readback and has not been profiled
for large scenes.

Render synchronization now holds background stepping while enabled and advances
the configured number of timesteps after a successful frame transfer. A zero
ratio supports the recorder's manual stepping mode; negative ratios are rejected.
Paused transfers do not advance time. TPS restrictions and switching back to
background stepping are covered by shared CUDA/Metal checks.

Import/readback now accepts existing genome IDs that share a numeric value with
objects, creatures, or energy particles, matching the description format's
separate ID namespaces. New entity allocation still starts above the maximum
imported ID. New-genome readback collision checks and invalid/missing genome
reference validation remain active.

All 27 original geometry tests pass unchanged against the Metal worker. Seven
shared transfer checks also pass on Metal and NVIDIA. They compare exported data
against the native CUDA extractor, including all coloring modes, periodic views,
solid-outline smoothing, layers/sources/events, and shadow grids, and verify
render-driven stepping and activity continuity. The renderer's ten GPU checks
include a live Metal scene through the complete raster/postprocessing graph,
images before and after five real timesteps, and a zoomed cell-label overlay.
The exported PNGs are available under `build-agent-tools/metal-rendered-scenes/`.

The full 51-target Mac regression passes 50 targets in 355.12 seconds, including
the fresh 572-scene comparison and 390 comparator checks. Its one failure was an
older assertion that rejected a valid cross-namespace genome ID. That assertion
now tests a missing genome reference instead; all 87 constructor checks pass,
and CTest's failed-target rerun passes. The final focused transfer and renderer
checks also pass. The NVIDIA regression passes 2,294 engine tests (two skipped,
two disabled), 248 Data checks, eight interface checks, three facade checks, six
preview checks, and CLI help. Final source verification checks 184 original
engine files, the same eight intended CPU changes, and 34 boundary/build files;
every CUDA kernel remains unchanged.

For a quick local test of the current build:

```sh
./tools/test_macos.sh
```

The launcher locates this workspace's Vulkan loader/MoltenVK installation, enables
Metal validation, and runs six groups: CLI integration, original geometry tests,
shared transfer checks, original selection/inspection checks, shared selection
checks, and renderer checks. It also exports rendered images under
`build-agent-macos/metal-rendered-scenes/`. The six-group launcher passed in
9.38 seconds during the startup responsiveness checkpoint. To start the experimental desktop app instead:

```sh
./tools/test_macos.sh --gui
```

Read-only selection and inspection are implemented. Editing, dragging, and other
unfinished worker operations may still fail explicitly. The GUI launcher is not a claim that desktop interaction is
complete. This launcher uses the existing agent build; driver bundling, app-bundle
packaging, signing, and distribution remain outstanding.

Reports are retained as `build-agent-tools/geometry-transfer-macos-tests.*`,
`geometry-transfer-final-retests.*`, `metal-geometry-tests.*`,
`metal-geometry-transfer-tests.*`, `geometry-transfer-final-render-tests.*`,
`geometry-transfer-cuda-*-tests.*`, `geometry-transfer-source-verification.log`,
and `macos-user-test-launcher.log`.

## Read-only selection and inspection

The Metal worker now implements point and area selection, cluster expansion,
selection statistics and bounds, selected-scene export, and one-hop inspection.
Selection IDs survive physics readback and are removed when entities disappear;
scene replacement and shutdown clear the selection. Renderer geometry includes
selection outlines, colors, and connection weights. The GUI uses Command-click
for additive selection when ImGui enables macOS behavior.

Thirteen unchanged original selection/inspection tests and seven shared facade
checks pass on Metal. The seven shared checks also pass on NVIDIA, including
periodic bounds, zero IDs, metadata, inspection limits, and concurrent queries.
An imported genome ID of zero is valid; an additional constructor check brings
that suite to 88 passing tests. New allocation IDs remain distinct.

The shared facade now rejects inspection requests above the 20-entity limit
before dispatching to a backend. This fixes an existing CUDA crash caused by
converting an empty transfer object. Four CPU facade checks pass on both hosts.
The NVIDIA run also passes seven geometry-transfer, six preview, eight interface,
248 data, and 2,294 engine tests, with two skipped and two disabled engine tests.
The source audit verified 184 engine files, eight intended CPU changes, and all
41 boundary files; CUDA kernels remain unchanged.

A full macOS run passed all 53 registered targets in 366.18 seconds with Metal
API/shader validation. The later inspection-limit guard passed focused facade
and selection checks; the GUI Command-click change built successfully. These
results do not establish support for editing or dragging.

Reports: `build-agent-tools/selection-macos-tests.*`,
`selection-final-facade-tests.*`, `selection-cuda-*-tests.*`, and
`selection-source-verification.log`.

## macOS startup responsiveness

A user report from `./tools/test_macos.sh --gui` exposed oversized Retina UI and
expensive paused-scene rendering. A sample of the Galactic Collision startup
scene put 2,177 of 2,383 main-thread samples in geometry update work.

The desktop now keeps layout, mouse positions, and viewport bounds in GLFW
window coordinates. UI scale accounts for the window-to-framebuffer ratio;
simulation rendering converts to framebuffer resolution separately. The actual
window size initializes the viewport, and new Cocoa profiles default to windowed
mode. Existing explicit display preferences are retained.

The Metal worker reuses unchanged geometry for the same renderer buffers and
view request. Physics updates, scene replacement, selection changes, parameter
changes, timestep changes, and camera/shadow requests invalidate it. Rendering
synchronization still advances the simulation after a transferred or reused
frame. A new regression check verifies stable paused frames avoid uploads and
that subsequent changes remain visible.

The FPS controller sleeps until the next frame instead of spinning. Close
requests are handled during loading and fade transitions as well as normal
operation. Closing before a simulation is loaded skips saving an empty scene.

All six groups in `tools/test_macos.sh` passed in 9.38 seconds after these engine
and renderer changes. The desktop built successfully. In an isolated 1100 by
760 point window with the same startup scene and 30 FPS limit, observed CPU use
fell from about 94 percent to about 10 percent. A second sample spent 2,288 of
2,431 main-thread samples sleeping in the frame limiter. Retina layout, the F1
window shortcut, and clean shutdown were checked in the live desktop app.
This is a paused-scene measurement, not a sustained simulation benchmark.

The first launch can still spend time downloading the default cloud scene.
Some other cloud scenes fail current Metal validation; general file compatibility
and sustained large-scene performance remain migration gates. Imported object ID zero also exposed a random-stream identity issue, addressed
in the following validation phase.

Reports: `build-agent-tools/startup-fix-tests.log`, `startup-fix-build.log`,
`startup-final-desktop-build.log`, and the before/after samples under
`build-agent-tools/selection-gui-smoke/`. The isolated test app is a private
harness, not distributable app packaging.

## Empty-world stability and running-frame responsiveness

The December 1 desktop crash was a host-side invalid read in `encodeInjectors`,
not evidence of a system crash or GPU memory exhaustion. Cell functions could
run with no objects but with moving layers, sources, or energy particles. The
injector scan then dereferenced an empty scan-level vector. Empty object sets
now skip cell functions while layer, source, and energy updates still advance.

The Metal worker publishes an immutable status snapshot after completed steps
and control changes. Timestep, parameters, statistics, running state, and error
checks no longer wait for the simulation mutex, which can be held across a GPU
step and its full host readback or across a synchronous batch. Consumers see the
latest completed step; this does not skip simulation work.

On macOS, ordinary running frames extract geometry into host buffers in one
background job. Polling does not wait, overlapping requests are discarded, and
the next frame requests the latest view after the current job completes. One
host buffer set is reused within a simulation session. Vulkan allocation and
uploads remain on the render thread. Results from a previous simulation session
are discarded. Renderer shutdown and still-picture rendering drain pending
work. Paused rendering and rendering-synchronized simulation retain the
synchronous path.

Focused validation used small worlds, including empty worlds, one-object
background transfers, and a hidden 256 by 256 render view. The worker, engine
interface, geometry-transfer, and two focused rendering checks passed (36 tests
total). Each test process reported zero swaps and a peak memory footprint below
0.5 GiB. The desktop and CLI built with two build jobs. The regular desktop app
and large cloud scenes were kept closed during this validation.

These checks establish the crash regression and bounded running-frame transfer
behavior. Full-scene CPU readback remains expensive, interactive large-scene
performance is not yet verified, and unsupported Metal operations remain
migration gates. Screenshot capture and rendering-synchronized stepping can
still wait for simulation work.

Reports: `build-agent-tools/local-stability/{worker,interface,geometry,render}-tests.log`
and the corresponding XML files; builds are logged in the same directory.

## Shared-memory scene readback

The production worker and preview now consume read-only spans over Metal shared
buffers after GPU work completes. Previously each refresh allocated temporary
vectors for 17 state planes and copied their contents before validating and
updating the host description. The owned-vector getters remain available for
callers that need independent storage. Borrowed views must be consumed under the
worker's simulation lock and must not survive a mutating physics call. Buffer
length checks reject an inconsistent readback range.

The per-object planes account for 792 bytes per object per refresh, excluding
connections, energy particles, and genome tables. Removing these temporary raw
copies avoids about 227 MiB of allocation/copy volume for 300,000 objects. This
is a calculation from the buffer layouts, not a measured reduction in process
peak memory or a large-scene throughput result. Standalone host descriptor
conversion copies the description to retain failure atomicity; the worker's
stepping paths now transfer their owned storage as described below. Energy IDs
still require gathering from interleaved metadata.

The full-scene converter also shares its validated destination indices with
position/connection and object-energy updates, avoiding two additional object-ID
hash-table builds per refresh. Standalone converter entry points retain their
own validation, including rejecting duplicate IDs and invalid energy values
before changing the supplied description. Geometry extraction reads object IDs
and neural state from the same borrowed buffers and reserves its state map.

A bounded CLI comparison used 260 objects in a 128 by 128 world for eight steps.
Three baseline runs took 28/25/25 ms; three runs with both changes took 28/26/23 ms.
All saved object data, genomes, parameters, and timesteps matched the baseline,
and each run reported zero swaps with a peak memory footprint below 0.3 GiB.
These timings do not establish a speedup. The allocation reductions are verified;
sustained large-scene performance remains unverified.

The final focused checks passed: 82 scene-conversion tests, 16 worker tests,
nine geometry-transfer tests, seven preview tests, two live rendering checks,
and the CLI load/step/save/resume integration. Native test processes reported
zero swaps and peak memory footprints below 0.6 GiB. The desktop and CLI rebuilt
successfully with two build jobs. ALIEN's regular desktop remained closed.

The workload can be reproduced with `MetalCliFixture write-readback-workload`
followed by an output filename. Comparison artifacts are under
`build-agent-tools/local-stability/readback/`. Focused readback regression reports
and the desktop build log use the `readback-` prefix in the parent directory.

## Host descriptor storage reuse

Production stepping and preview refresh now transfer ownership of their host
description through the converter rather than duplicating it every step.
Object, creature, and genome vector storage is retained when the topology does
not change. All conversions still perform their existing validation.

The standalone `updateScene` entry point continues to copy the input and only
commit after successful validation. The new `updateOwnedScene` entry point takes
its description by value: lvalue callers retain their source on failure, while
callers moving storage must discard the moved source after a failure. Worker
stepping and preview refresh already latch exceptions and reject access to the
failed state. Their ownership transfers occur under the simulation mutex. Scene
replacement validates a separate candidate before installing it.

Regression checks verify storage reuse, lvalue failure atomicity, and unchanged
converted content. Controlled CLI comparisons against `a34faef59` used 260
objects for eight steps and 2,052 objects for 16 steps. Three alternating
baseline/current pairs for each workload produced matching saved scene data,
parameters, and timesteps. Peak memory footprint remained below 0.3 GiB with
zero swaps. The timings did not establish an end-to-end speedup.

A CPU-only comparison, after warmup and with alternating measurement order,
converted 2,052 objects 64 times per measurement. Copying took
16,533/14,934/14,517 microseconds and transferring ownership took
15,430/14,745/13,984 microseconds. This is a small isolated conversion improvement,
not evidence of sustained large-scene speed. The benchmark reported zero swaps
and a peak memory footprint below 20 MiB.

The final regression run passed 117 native checks plus CLI load/step/save/resume
integration. Test processes reported zero swaps and peak footprints below
0.6 GiB. The desktop and CLI rebuilt with two build jobs, and the regular
desktop app remained closed throughout.

`MetalCliFixture write-readback-workload <file> [additional-objects]` accepts at
most 4,096 additional objects. `MetalCliFixture benchmark-readback <file>
[iterations]` runs CPU conversion only and limits the workload to 4,100 total
objects and 128 iterations. Reports and comparisons are under
`build-agent-tools/local-stability/ownership/`; focused regression reports use
the `ownership-` prefix in the parent directory. Large-scene performance and
remaining UI control waits are not yet verified by these checks.

## Selection snapshots and measured TPS

An isolated run of the real desktop exposed a misleading rate counter: with a
15 TPS cap, `get_time_info` reported more than 1,300 TPS. The Metal worker had
reported the inverse of the last step's computation time, excluding its rate
limit wait. Background and rendering-synchronized rates now use completed steps
over wall-clock measurement windows of at least 200 ms. The window includes
time between frames and capped waits. Pause and paused manual stepping report
zero TPS, matching the CUDA worker's behavior. CLI throughput continues to use
the CLI runner's independent timing.

Selection summaries now join the immutable completed-step snapshots. Reading a
summary does not acquire the simulation mutex or rebuild selection indexes on
the UI thread. Physics steps, selection changes, scene replacement, and relevant
parameter changes refresh the summary before publishing it. Empty selections
skip shallow-data traversal. Retaining live selection IDs now copies only the
selected IDs and stops scanning when all have been found, instead of building
sets for every object and energy particle on every step.

The focused checks passed: 11 engine-interface tests, 19 worker tests, seven
selection-facade tests, 13 original selection/inspection tests, nine geometry
transfer tests, and two live rendering checks (61 total), plus CLI integration.
The worker checks include reading selection during a synchronous simulation
batch, rate-limited background execution, and time between synchronized frames.
Test processes reported zero swaps and peak footprints below 0.6 GiB. Desktop
and CLI builds used two jobs.

The actual desktop was also launched with separate settings, local autosave
data, an 800 by 600 point window, 30 FPS limit, and a private MCP port. It loaded
260-object and 2,052-object scenes, ran the larger scene capped at 15 TPS, and
exercised selection, pause, a single step, and undo. Across 52 API/control calls,
status reads had a median latency of 34.3 ms and a maximum of 51.8 ms. The rate
counter reached 14.45 TPS and returned zero after pause and manual stepping.
Sampled resident memory stayed below 214 MiB, and system memory pressure remained
normal. The isolated app was paused and terminated after the check; user settings
and autosave data were not used.

Computer Use reported a locked Mac, so the window's appearance and interactive
visual behavior remain unverified. These small-scene control checks do not prove
large-scene throughput or responsiveness. Reports are under
`build-agent-tools/local-stability/desktop-check/` and the `selection-status-`
logs/XML files in the parent directory.

## Imported object identity and random streams

Metal scene uploads now pass an explicit vector of object IDs into the physics
engine. The five removal, sensor, attacker, muscle, and injector stream
initializers use these IDs directly, including zero. Previously they replaced
zero with the one-based array position, so imported objects zero and one could
share a stream. Explicit IDs also determine the uploaded object identities when
energy descriptors still contain defaults. Count and duplicate validation happen
before changing the live scene.

Low-level physics callers that omit the new optional ID vector retain their
existing initialization behavior. Production worker and preview uploads, the
Metal reference runner, and the relevant full-scene test helpers use explicit
IDs. This fixes initialization identity; it does not implement random-state
serialization or exact stochastic continuation after a save/load cycle.

Eight new GPU checks cover distinct zero/one-ID emission velocities for attackers,
muscles, and injectors; removal across compaction; sensor scans after reordered
uploads; invalid-upload atomicity; and compatibility of omitted IDs. Expected
emission velocities and death draws are checked against the seeded PCG streams.
A production-facade regression additionally verifies that importing IDs zero and
one yields the expected distinct removal outcomes.

The complete desktop build succeeded, and all 54 registered macOS targets passed
in 357.19 seconds with Metal API and shader validation enabled. This includes
11 worker checks, the new eight-check identity suite, 88 constructor checks,
and a fresh CUDA-reference capture/comparison. CUDA sources were not changed in
this phase. Reports are `build-agent-tools/object-identity-full-build.log` and
`object-identity-macos-tests.{log,xml}`.

## Metal readback lifetime and bounded buffer growth

Metal shared-buffer readback now drains its own autorelease pool. The SDK marks
`MTLBuffer.contents` as returning an inner pointer; without a local pool, reads
could retain replaced buffers until the caller's outer pool drained. The worker
owns the buffers throughout use of the borrowed scene view, so draining this
temporary retain does not shorten the documented view lifetime.

A regression check repeatedly replaces and reads a 4,096-object scene without
draining the caller's pool. Before the fix, Metal allocations rose from 5,881,856
to 25,346,048 bytes; afterward they remained at 5,881,856 bytes. In the actual
205,476-object resource-150 GPU run, the first four steps previously added about
169 MiB of retained Metal buffers per step. They now remain at approximately
1,075.5 MiB. Real population and capacity growth can still increase allocations.

Object and energy buffer growth now reserves 25 percent spare capacity rather
than doubling, while always satisfying the complete requested population. This
reduces large allocation peaks during births; it can require more frequent
growth if the population keeps expanding. Owned scene conversion reuses each
object's connection-vector storage. Export transfers the already copied scene
into live-metadata filtering, and the CLI releases its decoded input after the
worker takes ownership.

On the Apple M5 Pro, an eight-step production CLI run of resource 150 completed
and saved in an isolated configuration. Simulation took 1,900 ms (4.2 TPS), saving
took 3,107 ms, and maximum sampled process physical footprint was 3,637.1 MiB.
The monitor checked footprint and macOS memory pressure every 100 ms, with a
4 GiB process limit and a 30-second time limit. All sampled pressure levels in
this final run were normal. An earlier eight-step attempt reached warning-level
pressure after its fifth step and was stopped by the monitor; larger limits
were not used to bypass that result.
The saved eight-step scene also reloaded, advanced one more GPU step to timestep
38,034,647, and saved successfully under the same limits with normal pressure.

Set `ALIEN_METAL_PROFILE=1` to log command-buffer GPU timestamps, submission/wait
time, total physics time, allocated Metal memory, scene conversion, host services,
and total worker-step time to stderr. Profiling is disabled by default. In the
final run, ordinary steps spent approximately 10-18 ms in GPU command buffers,
while readback and host processing generally took 170-180 ms. The birth step
was substantially slower. These short end-to-end GPU runs locate bottlenecks;
they do not establish sustained performance, a controlled speedup, or CUDA parity.

Eleven focused test groups passed, including the readback-memory regression,
physics, energy, radiation, transformations, object identity, worker, geometry
transfer, scene conversion, constructor births, and CLI load/step/save/resume.
The CLI and desktop rebuilt with one build job. A separate isolated desktop run
used 2,052 objects at a 15 TPS cap, advanced approximately 1,000 steps, and
successfully paused, stepped, and undid a step. Its 52 API calls had a median
read latency of 33.4 ms and maximum 81.6 ms; peak sampled RSS was 228.5 MiB with
normal pressure. Computer Use displayed the desktop interface, but its Browser
panel obscured the simulation, so this is not visual proof of smooth simulation
rendering. The disposable process was closed and user autosaves were not used.

Reports are under `build-agent-tools/local-stability/large-metal/` and
`build-agent-tools/local-stability/desktop-check/`. Large-scene interactive
smoothness and sustained throughput remain unverified; full scene conversion
and host services are the main measured performance bottlenecks. Unsupported
active mutation operators remain a separate migration gate.

## Reusing readback indices and rendered activities

Owned scene readback now builds its object-ID lookup once, sharing it with
energy collision validation and original-object tracking. GPU rows record their
destination indices while IDs are validated. A survivor bitmap and stable
compaction remap those indices when objects disappear, retaining the previous
ordering of surviving objects and appending births in GPU order. This avoids
two additional full lookup builds and a separate original-ID set per step.
Position/velocity, duplicate-ID, energy collision, static-removal, and plane-size
checks remain in place. Standalone update entry points retain failure atomicity.

Rendering activity tracking marks live entries in its existing cache instead
of allocating a temporary cell-ID set on every scene refresh and geometry copy.
Activity history survives scene updates and offscreen rendering; removed cells
and cells replaced by other object types lose their cached activity.

Six focused test groups passed: engine interface, Metal worker, geometry,
geometry transfer, scene conversion, and CLI load/step/save/resume. New checks
cover all six GPU orderings of a scene with simultaneous births and removals,
including static-removal, reused energy IDs, duplicate IDs, and nonfinite
positions. Two rendering-activity checks exercise history, offscreen cells,
removal, and replacement.

A separate large correctness check compiled the previous converter from
`b7c807191` alongside the new implementation. Both consumed the same captured
205,470-object state with reversed GPU ordering, three reconstructed biological
cells, three removed objects, and one removed energy particle. All description
fields matched after normalizing unused nonfinite event coordinates; active
event coordinates had to remain finite. Peak sampled footprint was 1,521.4 MiB
with normal pressure. This avoids treating separately evolved GPU runs as a
readback equivalence test: two independent eight-step outputs had matching
counts but 170,219 unequal objects, so determinism remains unproven.

Three before/after production Metal CLI runs used the same resource-150 input
and eight GPU steps, with profiling enabled. The baseline executable was saved
before editing, at `b7c807191`. Median elapsed simulation time fell from 2,018 ms
to 1,584 ms, a 21.5 percent reduction (approximately 4.0 to 5.1 TPS). Baseline
times ranged from 2,001 to 2,079 ms; changed times ranged from 1,500 to 1,645 ms.
Median per-run scene-conversion time fell from 148.3 to 108.9 ms, and median
host-service time from 40.0 to 28.0 ms. These timings include the production GPU
simulation and its host processing, rather than a CPU-only benchmark.

An initial repeat reached warning-level system pressure during saving and was
stopped by the monitor, which cancelled the remaining queued runs. Five timing
diagnostics then deliberately omitted `-o` to avoid that export allocation peak.
The existing CLI completes its simulation before reporting `No output file
given.` and exiting with code 1; the harness accepted only this expected ending
after exactly eight completed step reports. One baseline invocation also saved
successfully after its timed simulation. These diagnostics do not count as
successful save tests. All timing samples had normal pressure under the same
4 GiB process and 30-second limits. Saving still needs its own memory work:
nested serialization scopes buffer size-prefixed descriptions in memory.

The rebuilt desktop also passed a separate 2,052-object probe with 53 API calls,
pause, step, undo, and a 320 by 480 simulation image captured through the actual
renderer. The image was inspected; the low-energy fixture is mostly dark, with
its brighter objects visible. Median read latency was 34.4 ms, maximum 52.8 ms,
peak sampled RSS 221.2 MiB, and memory pressure remained normal. The disposable
process was closed. This does not establish large-scene interactive smoothness.

Reports and reference-comparison artifacts are under
`build-agent-tools/local-stability/readback-index/`; the desktop probe and image
are under `build-agent-tools/local-stability/desktop-check/`. Sustained large
simulation throughput, rendering responsiveness, save-memory peaks, and active
mutation compatibility remain open requirements.

## Chunked buffers for binary saving

Size-prefixed descriptions now accumulate their encoded bytes in a small inline
buffer followed by payload chunks capped at 64 KiB. Growing a description no
longer reallocates and copies its entire existing byte string. The writer emits
the same size prefix followed by those chunks, preserving the existing format.
Nested descriptions still stay buffered until their sizes are known, so total
memory continues to grow with scene size. The reader and compression settings
are unchanged.

New tests compare the previous contiguous encoding byte-for-byte at 17 payload
sizes around chunk boundaries and through nested descriptions. They also check
single-character writes, bulk writes, and decoding. The existing parameterized
serializer suite now runs in the portable build as `PersisterSerializationTests`.
The native serializer suite, Metal scene suite, and CLI load/step/save/resume
integration passed, and both the desktop and CLI rebuilt with one build job.

For a captured 205,470-object state, separate executables using the previous
library from `657582eb0` and the changed writer produced identical uncompressed
content: 359,837,759 bytes. The functional encoding check's peak sampled footprint
fell from 1,523.0 to 1,176.7 MiB, with normal pressure in both runs.

On `apache_proxy`, 75 serialization tests passed with the Linux compiler. The
previous and changed Linux writers produced the same bytes for that captured
state. The previous Linux reader also loaded the new Mac content file and
rewrote it to the same encoded content. The associated shared Base/Data source
files and headers, plus the serializer implementation, matched the local
versions used for these compatibility checks. The unit tests and encoders ran
with GPU visibility disabled.

An initial local GPU attempt was stopped by the resource monitor during its
first step because system memory pressure reached warning level; the writer had
not run. After pressure stayed normal for twenty seconds, the production Metal
CLI loaded resource 150, completed eight steps, and saved successfully. Simulation
took 1,408 ms and saving took 2,678 ms. Peak sampled process footprint was
2,841.1 MiB (2.77 GiB), with every pressure sample normal under the 4 GiB and
30-second limits. Earlier full GPU/save runs with the previous writer recorded
peaks around 3.55 GiB; system memory conditions differed between those runs.
These single-run timings do not establish another simulation speedup.

The previous Metal CLI then loaded the new simulation and advanced to timestep
38,034,647. Its export was deliberately omitted, with the expected missing-output
ending accepted only after the step completed. The updated CLI independently
resumed that checkpoint for one step and saved again, peaking at 2,556.1 MiB
with normal pressure. No old-writer save is claimed by the missing-output check.

Reports and compatibility artifacts are under
`build-agent-tools/local-stability/save-memory/`. This reduces measured save
memory; sustained large-scene throughput, interactive smoothness, and active
mutation compatibility remain open requirements.

## Larger public scenes and longer GPU runs

On December 1, 2026, the production Metal CLI at `69d1a0a35` was tested on an
Apple M5 Pro with 24 GiB unified memory against three public Hanging Garden
snapshots. The public catalog was queried without credentials or an active-user
count request. Original simulation parameters and genomes were retained.

The catalog's particle total includes energy particles. Decoded input contents
were:

| Resource | Snapshot | Main objects | Energy particles | Biological cells | World |
| --- | --- | ---: | ---: | ---: | --- |
| 137 | Hanging Garden/Snapshot2 | 256,763 | 4,733 | 99,213 | 5,000 x 1,500 |
| 138 | Hanging Garden/Snapshot3 | 410,350 | 6,802 | 210,777 | 5,000 x 1,500 |
| 139 | Hanging Garden/Snapshot4 | 806,537 | 14,201 | 407,391 | 10,000 x 1,500 |

These are evolved scenes containing solids, fluids, connected cells, creatures,
and genomes. Object counts alone do not describe their computational or memory
cost. Import conversion and file inspection were preparation checks; simulation
timings below use the actual Apple GPU, with no CPU simulation fallback.

Each run started from its original snapshot. Successful runs include loading,
the requested number of steps, and saving. Simulation TPS excludes loading and
saving. Footprint is the maximum sampled process footprint across the whole run,
including shared Metal allocations; Metal allocation sizes must not be added to
it as if they were separate VRAM.

| Resource | Requested steps | Completed steps | Peak process GiB | Simulation TPS | Result |
| --- | ---: | ---: | ---: | ---: | --- |
| 137 | 8 | 8 | 2.71 | 5.8 | Saved |
| 138 | 8 | 8 | 4.04 | 3.4 | Saved |
| 138 | 16 | 16 | 4.04 | 3.2 | Saved |
| 138 | 32 | 32 | 4.05 | 3.5 | Saved |
| 138 | 64 | 64 | 4.08 | 3.5 | Saved |
| 138 | 128 | 93 | 3.90 | — | Unsupported mutation on step 94; no save |
| 139 | 4 | 4 | 6.49 | 1.6 | Saved |
| 139 | 8 | 4 | 5.55 | — | Unsupported mutation on step 5; no save |

The 64-step resource-138 checkpoint reloaded at timestep 78,210,517 with 410,396
main objects. The four-step resource-139 checkpoint reloaded at timestep
23,786,730 with 806,510 main objects. Both reload inspections completed with
normal memory pressure.

All sampled memory-pressure levels were normal. The monitor sampled process
footprint and system pressure about every 50 ms, terminating only its owned
disposable child on warning pressure, a process budget, or a run deadline.
Process budgets increased sequentially from 4 to 6 to 8 GiB; deadlines were
45-90 seconds. System swap usage was 1,124 MiB before and after the GPU series.
The later checkpoint inspection monitor also sampled swap and would stop on
more than 256 MiB growth. These sampled limits cannot guarantee that every
transient allocation is captured or that the same size fits with other apps open.

For the 128-step attempt, median footprint after completed steps 17-32 was about
3,451 MiB, compared with 3,452 MiB over steps 81-93. Metal allocations settled
near 2.16 GiB after an early capacity increase. This is evidence of a plateau
over this interval, not a long-duration leak test. The failed attempt excludes
the save peak and must not be read as using less memory than a successful run.
No 256-step run was started after the mutation failure, and unsupported
operators were not disabled or skipped.

The successful 64-step run spent about 73% of worker time in scene readback and
host services; median GPU work was 22.1 ms and median readback was 209.5 ms.
For the 806,537-object four-step run, that share was about 83%, with medians of
58.3 ms GPU work and 495.1 ms readback. Construction can also cause substantially
slower individual GPU steps. Simply allocating more RAM does not remove these
costs. Priorities supported by these observations are:

- Implement the missing active mutation operators to enable longer unmodified
  evolved-scene runs, then repeat the gradual duration ladder.
- Reduce or batch full host-scene refreshes while preserving step semantics,
  statistics, rendering, inspection, and pause responsiveness.
- Profile biological state and temporary construction planes, especially arrays
  sized for all objects in mixed fluid/cell scenes, before changing their layout.
- Measure GUI snapshots and save buffers separately from steady simulation.

The [official ALIEN examples](https://www.alien-project.org/) include Hanging
Garden and describe neural networks in each cell. As another scale reference,
[Taichi Elements](https://github.com/taichi-dev/taichi_elements) demonstrates
sparse grids and a billion-particle simulation on an 80 GB GPU using compact
particle data. Its continuum particles have different state and physics from
ALIEN cells, so its counts and bytes per particle are not a Mac capacity estimate.
ALIEN's Metal neural weights are already stored as signed 8-bit values; that
particular compression is already present.

Raw catalog metadata, input hashes, guarded-run logs, per-sample resource data,
saved checkpoints, and `verified-summary.json` are in the ignored directory
`build-agent-tools/local-stability/larger-scenes/`. These are CLI capacity and
short-duration scaling checks, not proof of smooth large-scene GUI rendering,
backend equivalence, or completed Metal migration.

## Constructor mutation execution and readback

Constructor mutations now run on the Metal GPU during private genome cloning.
Both configured passes support node selection, constructor presence toggles,
numeric attributes, gene and energy-mode changes, trigger-mode changes, and
separation changes. Numeric bounds and the infinite-concatenation sentinel follow
the CUDA implementation. Enabling a constructor uses the shared defaults, and
toggles respect a homogeneous gene's effective cell type.

The budget record and newborn cell template stay synchronized. Readback now
borrows the constructor table as another scene-view span, preserving branch
counts even when separation makes the runtime branch limit unlimited. It checks
availability, references, budget fields, and gene caches before reconstructing
the description, and rejects missing or inconsistent records.

Seven new GPU regression cases cover toggles and defaults, newborn inheritance, two enum passes,
numeric bounds and infinite concatenations, homogeneous void types, disabled
or ineffective rates, and adversarial readback. The full clean native build
completed with one build job. All 45 Metal test groups passed, including worker,
scene, CLI load/step/save/resume, readback-memory, constructor birth, and reference
capture/comparison. RenderingTests also passed with the local MoltenVK driver
configured; the first renderer attempt lacked that driver environment.

On `apache_proxy`, the original CUDA constructor-mutation suite passed all six
tests on GPU UUID `GPU-e5b45b3f-b263-45a2-cb86-a428df930559`. Its mutation processor
source hash matched the local CUDA source. This checks the original baseline
and implemented invariants, without claiming identical random sequences across
CUDA and Metal. Logs and the CUDA XML report are under
`build-agent-tools/local-stability/mutation-support/`.

Structural operators and meta-mutations remain explicitly gated. Removing the
constructor restriction alone does not make the unmodified Hanging Garden
snapshots capable of minute-long evolved runs.

## Gene trimming and node deletion

The trim-gene and delete-node operators now execute on the Metal GPU, in the
same order as CUDA. Trimming removes one endpoint of a selected gene; deletion
visits the original nodes in reverse order. Both retain a nonempty gene's final
node. Nodes and constructor records are packed together, shapes and constructor
gene-length caches are rebuilt, and void boundary nodes are restored to valid
non-void types. Allocation reserves bounded storage for a boundary restored as
a memory cell. Mutation totals use the node count after structural mutation and
before graph cleanup, matching CUDA's accounting order.

Readback reconstructs the shortened genes from checked GPU node ordering and
indices. It preserves retained reference angles, cell modes and properties,
neural weights and biases, and memory entries. Existing physical cells keep
their body indices; only the inherited genome changes. Missing constructor
records, inconsistent indices, and removal of a nonempty gene's final node are
rejected. These checks do not relax validation for unimplemented operators.

Five new GPU regression cases cover individual and combined removals, retained
payloads, constructor caches and existing body indices, restored memory-cell
storage, final-node preservation, and malformed readback. The complete native
build and all 46 Metal/rendering test groups passed, with MoltenVK configured.
On `apache_proxy`, the original CUDA trim-gene and delete-node suites passed all
seven tests on the authorized GPU. Reports and the CUDA XML are in
`build-agent-tools/local-stability/mutation-support/`.

At that checkpoint, ten structural operators and active meta-mutations still stopped
explicitly. Their guards were covered individually. These two operators alone
do not yet unblock the full unmodified Hanging Garden duration tests.

## Gene extension and node addition

Extend-gene and add-node mutations now execute on Metal. Extension adds one
endpoint to each selected gene; addition visits the original insertion slots
in reverse order, after extension. Both respect the CUDA 2,000-node mutation
limit while preserving larger imported genes. New nodes inherit neighboring
colors and receive a random non-void cell type and mode. Half retain default
properties and identity networks; half receive sparse random networks and
random properties in the shared value ranges. Memory-cell entries are reserved
before dispatch. Feedback weights reach successor nodes, non-separated
constructors, and concatenated copies in the same cases as CUDA.

Capacity planning uses current gene sizes and the enabled operators. It does
not reserve 2,000 nodes for every small gene. Insertion shifts only the selected
gene, and nodes and constructor records are compacted together before graph
cleanup. Readback validates structural count bounds and reconstructs the
resulting node payloads. Mutation accounting uses the final structural size
before graph cleanup.

Six new GPU regression cases cover payload preservation, insertion order,
sparse/default networks and properties, feedback connections, size limits,
combined growth and removal, and extension of an empty referenced gene. The
original CUDA growth and new-node suites passed all 29 tests on the authorized
NVIDIA GPU. The native build, all 46 Metal/rendering groups, and all 106
constructor-birth cases passed. The largest guarded initial focused
case group peaked at 326 MiB process footprint with normal memory pressure
and no additional swap. The small growth case also passed with Metal API and
shader validation enabled. Reports are under
`build-agent-tools/local-stability/mutation-support/`.

At that checkpoint, eight structural operators and active meta-mutations remained explicitly gated.
Full original-scene duration validation and sustained GUI responsiveness remain
open requirements.

## Copying and moving node sections

Metal now implements copy-node-section and move-node-section mutations after
node growth and removal, in CUDA order. Each source chooses one contiguous
section and a target insertion slot from the pre-phase genome. Sections are
accepted against the target's original size and the 2,000-node mutation limit.
A rejected move keeps its source nodes; accepted moves retain at least one
source node and conserve the total number of nodes before graph cleanup.

The GPU snapshots source nodes and constructor records before rebuilding any
target. Incoming sections are linked by insertion slot, avoiding an all-gene
scan for every emitted node. Scratch storage is reused between phases and
parent creatures and is bounded by the largest selected genome's permitted
size. Allocation respects aggregate gene limits and bounds memory-cell entry
storage by the maximum possible node count. A memory node copied several times
gets distinct packed entry storage for each copy. Shapes, indices, constructor
length caches, and newly exposed void boundaries are refreshed after each
phase. Subsequent graph cleanup may still void a disconnected root prefix.

Readback accepts redistribution between retained genes while checking total
and per-gene size bounds, grouped indices, complete constructor records, and
payload validity. Structural mutation totals are normalized before graph
cleanup, after both section operators.

Seven new GPU regression cases cover payload preservation, independent memory
copies, node ordering and conservation, cap rejection, exposed voids, combined
growth, simultaneous parents, and conflicting source/target genes. The native
app build, all 46 Metal/rendering groups, and all 113 constructor-birth cases
passed. The two original CUDA section-mutation suites passed all six tests on
the authorized NVIDIA GPU. All seven new Metal cases also passed with API and
shader validation enabled, peaking at 664 MiB process footprint with normal
memory pressure and no additional swap. Reports are under
`build-agent-tools/local-stability/mutation-support/`.

At that checkpoint, six structural operators remained gated: roll out gene, compact gene, add gene,
duplicate gene, delete gene, and swap gene. Active meta-mutations remain gated.
Original-scene minute-long runs and sustained GUI responsiveness are still
unverified.

## Gene rollout and compaction

The roll-out-gene and compact-gene operators now run on Metal in CUDA order,
after section copying and moving. Rollout uses the greatest common divisor of
finite constructor concatenation counts, skips injector-referenced and empty
genes, and rejects repetition beyond 2,000 nodes. It divides finite builder
counts and marks the first node of every repeated copy as a construction
restart. Infinite concatenations remain infinite. Compaction retains the prefix
before the first noninitial restart when its size divides the gene length,
multiplies finite builder counts within the shared 100-concatenation limit,
and skips injector-referenced genes. The discarded copies need not have
identical payloads, matching CUDA.

Rollout calculates actual copy counts on the GPU, distributes existing nodes
backward into their final gene blocks, adjusts constructors once, and expands
each selected gene once. This avoids repeatedly shifting the entire remaining
genome. Compaction checks live references after earlier genes are shortened,
so a discarded injector or high-repeat constructor stops constraining later
genes. Shapes, indices, constructor caches, and exposed void boundaries are
refreshed after both operators.

Host allocation derives conservative limits from existing finite constructor
counts and earlier constructor mutations, including retargeting and newly
enabled constructors. Memory-entry bounds account for repeated memory nodes
even when earlier node-capacity reservations already cover the growth. Each
retained memory-node copy gets independent packed storage. Readback applies
the same total-node bound and reconstructs the changed constructor records.
Mutation accounting normalizes the combined structural cost before graph
cleanup.

Twelve new GPU cases cover common divisors, infinite and self-building
constructors, payload preservation, round trips, guards, live-reference order,
earlier constructor mutations, independent memory capacity, combined section
operations, and 1,000 small genes. All twelve passed with Metal API and shader
validation enabled. The final check peaked at 692 MiB process footprint, with normal memory
pressure and no additional swap. The eight original CUDA rollout/compaction
tests passed on the authorized NVIDIA GPU. Reports are under
`build-agent-tools/local-stability/mutation-support/`.

The complete native app and CLI build, all 46 Metal/rendering test groups, and
all 125 constructor-birth cases passed after these changes.

At that checkpoint, four structural operators remained gated: add gene, duplicate gene, delete gene,
and swap gene. Active meta-mutations, original-scene minute-long runs, and
sustained GUI responsiveness remain open.

## Gene deletion and swapping

Delete-gene and swap-gene mutations now run on Metal after rollout and
compaction, in CUDA order. Deletion considers the root as well as other genes;
if every gene is selected, the original root survives. Surviving constructor
and injector references are remapped to the compacted indices. Constructors
referencing deleted genes are disabled; injectors referencing them point to
gene zero. Swapping chooses disjoint exchanges, moves gene contents and names,
and preserves numeric references so they address the content now at each
index. Gene operations do not introduce another void-boundary repair pass.

Deletion packs nodes and constructor records in place. Swapping reuses the
section operators' bounded scratch storage, sized for the largest selected
genome after preceding node growth and rollout. Memory-entry pointers remain
aligned with their node payloads until final packing. Constructor length
caches and node indices are refreshed, while existing physical cells retain
their original body indices.

Readback accepts unique retained-gene permutations only when swapping is
enabled. Duplicate, out-of-range, and unauthorized ancestry is rejected before
committing scene changes. Names and geometry follow ancestry, while full GPU
constructor and injector records supply the resulting references. Retained
gene payloads are moved during ancestry resolution to avoid a second deep
copy. Re-upload preserves the resulting genomes.

Eight new GPU regression cases cover root fallback, partial deletion including
root removal, reference remapping versus swapping, names and payloads,
disjoint exchanges across 64 genes, mutation accounting, existing body
indices, single-gene and disabled controls, malformed readback, prior rollout,
and void handling. All eight passed with Metal API and shader validation,
with peak process footprint below 768 MiB, normal memory pressure, and no
additional swap. The seven original CUDA deletion/swapping tests passed on
the authorized NVIDIA GPU. Reports are under
`build-agent-tools/local-stability/mutation-support/`.

Add-gene and duplicate-gene remain gated, along with active meta-mutations.
Original-scene minute-long GPU runs and sustained GUI responsiveness remain
unverified.

The complete native app and CLI build, all 46 Metal/rendering groups, and all
133 constructor-birth cases passed after these changes.

## Gene addition and duplication

The final two structural mutation families now execute on Metal. Addition
selects an eligible node from each original gene, appends a default one-node
gene with an inherited color, and installs a default constructor pointing to
it. Selection respects homogeneous cell types and skips empty or effectively
void genes. Addition stops at CUDA's 1,000-gene limit and preserves imported
genomes already above that limit. Duplication independently considers each
gene after addition, requires at least two constructor or injector references,
copies all selected payloads before redirecting references, and moves one
chosen reference to each copy. It does not borrow addition's 1,000-gene cap.
The existing backend index and buffer limits still apply.

GPU gene metadata carries a creation ordinal in addition to original ancestry.
Readback derives the lowest unused `Mutation_<number>` names from the original
gene names, including numeric names with leading zeroes. Creation ordinals
preserve naming gaps when earlier additions are later deleted or pruned, and
duplicates retain their source names, including names generated in the same
mutation pass. Original, added, and duplicated genes keep this metadata through
deletion and swapping. Readback rejects invalid ordinals, missing origins, and
unpermitted repeated ancestry. Reconstructed structural genes copy metadata
from immutable ancestors and fill their node payloads from the checked GPU
tables.

Allocation includes possible added and duplicated gene, node, and memory-entry
storage, plus scratch bounds after preceding growth. Copies get independent
packed memory-entry blocks. Constructor availability caches are refreshed when
an added gene makes a previously missing target available; a focused regression
reproduced and fixed the stale-cache failure. Structural mutation accounting
still uses the node count after all operators and before graph cleanup.

Thirteen new GPU regression cases cover default builders, inherited colors,
names and numeric collisions, donor eligibility, independent memory payloads,
copy-before-reference-update ordering, injector references, imported genomes
above the addition cap, duplication beyond 1,000 genes, naming after pruning,
copies of newly added genes, malformed metadata, simultaneous parents, and
all twelve structural rates enabled together. The 28 original CUDA addition,
duplication, new-node, and new-gene feedback tests passed on the authorized
NVIDIA GPU. Reports are under
`build-agent-tools/local-stability/mutation-support/`.

The clean native build passed. The full Metal/rendering run passed 45 of 46
groups, including all 146 constructor-birth cases and the reference comparison.
The remaining preview fixture expected gene addition to be unsupported; it now
uses entity-ID exhaustion to exercise error isolation and recovery. All seven
preview cases passed after rebuilding that target. All thirteen new mutation
cases then passed with Metal API and shader validation on the final binaries,
with a peak process footprint of 808.16 MiB, normal memory pressure, and no
additional swap. The focused preview run peaked at 330.36 MiB under the same
memory guards. These checks do not measure sustained simulation throughput.

All twelve structural operators are implemented. At this checkpoint,
original-scene minute-long GPU runs, sustained memory use, and GUI responsiveness
remained unverified. Later duration checks are recorded below.

## Meta-mutations

Metal carries all 21 meta-mutation sigmas from simulation parameters through
initialization and live settings updates. The GPU applies Gaussian changes to
the 26 mutation probability fields in CUDA's order and clamps them to [0, 1].
The other rate coefficients are preserved. Meta-mutation itself does not add
mutation cost, and genomes with meta-mutation disabled retain their rates.

Each timestep collects a compact job for each eligible parent creature, rather
than reserving a rate record for every simulation object. A GPU preview computes
the effective rates and advanced random state without modifying the source
genome or particle random state. Host allocation uses those effective rates,
including growth operators activated by meta-mutation in the same pass. The
mutation kernel consumes the preview result once, applies the ordinary mutation
families, and commits the final random state. All-zero sigmas skip the preview
dispatch and preserve existing random choices. The shared parent genome remains
unchanged, and the new genome stores its effective rates and active-rate flag.

Focused GPU checks cover every probability family, unchanged coefficients,
both clamp limits, the Gaussian sequence across all families, disabled and
zero-sigma controls, same-pass gene growth, mutation accounting, atomic live
updates, and one random sequence per parent with multiple ready constructors.
Settings checks cover all sigma mappings. All 34 original CUDA meta-mutation
and meta-accounting cases passed on the authorized NVIDIA GPU; the processor
and meta-test sources match the local CUDA originals.

The full clean native build passed, followed by all 44 Metal CTest groups,
including all 152 constructor-birth cases and the new settings mapping check.
All 11 renderer cases passed after supplying the Vulkan loader path explicitly
to the guarded command. A fresh 572-scene reference capture and comparison also
passed. Its output differed from the preceding capture, so the actual comparison
was rerun rather than reusing an earlier result. That comparison peaked at
6,383.63 MiB process footprint, with normal pressure and no additional swap.
The final seven focused meta-mutation cases passed with Metal API and shader
validation, peaking at 771.19 MiB with normal pressure and unchanged swap.
Reports are under `build-agent-tools/local-stability/mutation-support/`, with
the `meta-` and `cuda-meta-` prefixes. These checks do not yet establish sustained
large-scene performance or complete backend equivalence.

## First minute-long original-scene run after mutation support

On the M5 Pro with 24 GiB unified memory, the original Hanging Garden resource
138 scene started with 410,350 objects. After all mutation families were
implemented, guarded GPU runs completed and saved at these durations:

| Steps | Simulation time | Throughput | Peak process footprint |
| --- | ---: | ---: | ---: |
| 8 | 2.25 s | 3.6 TPS | 4,087.28 MiB |
| 128 | 35.84 s | 3.6 TPS | 4,152.14 MiB |
| 256 | 72.49 s | 3.5 TPS | 4,155.00 MiB |

Each run started from the same original input and used its mutation settings.
The 128-step run passed the previous unsupported-mutation failure at step 94.
All pressure samples were normal and system swap did not grow. The process
ceiling was 6 GiB, with pressure, swap-growth, and duration stops. Loading and
saving are excluded from the simulation times above.

Both longer checkpoints reloaded successfully. The 256-step checkpoint contains
410,431 objects at timestep 78,210,709. A complete saved-parameter comparison
found only expected runtime changes: the external-energy pool and four moving
layer x coordinates. All other parameters were preserved.

During the 256-step run, median process footprint increased from 3,304.53 MiB
in steps 1-64 to 3,308.86 MiB in steps 193-256. Saving caused the higher peak
in the table. This short window does not establish indefinite memory stability.
Median GPU time was 21.80 ms, with individual mutation steps reaching 300.21 ms.
Median host readback/scene refresh was 206.02 ms and accounted for 72.1% of
measured worker step time. Host refresh and pause responsiveness remain the next
performance targets; these CLI results do not establish smooth large-scene GUI
operation or full CUDA equivalence.

Logs, checkpoints, resource samples, settings audit, and
`post-mutations-summary.json` are under
`build-agent-tools/local-stability/larger-scenes/`. The executable was built
from `4f04fd28fcb064a7e4d6a274290af1d88e55a402`.

## Bounded refreshes and compact readback indexing

The Metal worker now advances up to four GPU steps before rebuilding the host
scene. A batch ends at the requested timestep, the next ten-step history
boundary, or after at least 40 ms of physics work. Individual GPU steps remain
indivisible and can exceed that budget. Speed-limited execution retains one-step
scheduling, and TPS accounting uses the actual completed step count.

Pause and shutdown signal an atomic request before acquiring the worker mutex.
Background and synchronized-render execution check it between GPU steps, and
the background wait releases the mutex while a pause is pending. Explicit
fixed-step calls still finish their requested count. Object-ID indexing and
duplicate readback-ID checks now use contiguous Boost flat hash containers;
the existing ID, range, type, and payload validation remains enabled.

Three sequential paired GPU runs used the same original 410,350-object scene,
with a frozen executable from before these changes. Loading and saving are
excluded from the simulation times:

| Measurement | Previous worker | Updated worker/readback |
| --- | ---: | ---: |
| 32-step times | 9,247 / 9,267 / 9,224 ms | 5,501 / 5,504 / 5,513 ms |
| Median simulation time | 9,247 ms | 5,504 ms |
| Throughput from median time | 3.46 TPS | 5.81 TPS |
| Host refreshes per 32 steps | 32 | 19 |
| Peak process footprint range | 4,108.94-4,129.83 MiB | 4,170.47-4,172.05 MiB |

This is 40.5% less simulation time and 1.68 times the throughput in these short
runs. Peak process memory was slightly higher; pressure remained normal and
swap did not grow. A six-trial background-worker pause probe measured median
195.31 ms and maximum 545.71 ms before the changes, versus median 190.97 ms and
maximum 343.43 ms afterward. That small sample does not establish general GUI
latency or smooth million-object rendering.

A separate fidelity check fed exactly the same 128-step GPU trajectory into the
previous converter after every step and the updated converter every four steps.
After sorting only energy IDs, all 333,851,895 encoded content bytes matched,
including evolved genomes beyond the former step-94 mutation failure. The check
peaked at 4,993.21 MiB, with normal pressure and no additional swap. Independent
GPU runs were not byte-identical: even two baseline repeats differed in the
last decimal places of the external-energy pool. No independent-run bitwise
equivalence is claimed from the paired timing runs.

All 24 worker cases pass, including births/deaths and complete statistics-history
comparison, timestep-limit handling, fixed synchronized ratios, repeated
pause/resume/manual stepping, and interruption of a 10,000-step synchronized
frame. The final full native app/CLI build and all 46 Metal/rendering CTest groups
passed, including a fresh 572-scene capture and reference comparison. Peak
process-group footprint during that suite was 6,402.08 MiB, with normal pressure
and unchanged swap. All 24 worker cases also passed with Metal API and shader
validation on the final binaries, peaking at 806.08 MiB with normal pressure and
unchanged swap. Reports and private probes use the `dec2-`, `flat-`, and `pause-` prefixes under
`build-agent-tools/local-stability/refresh-batching/`.

The two-million-object, fifteen-minute target remains open. These 410,350-object
checks verify an intermediate optimization, not completion of that target.

## Bounded scene growth and borrowed CLI saves

Large-scene diagnosis identified transient allocation spikes rather than an
unsupported mutation. Metal object growth previously allocated every replacement
buffer together and added 25 percent spare capacity. Replacement buffers are now
copied and adopted in 64 MiB groups; an individual larger buffer is processed
alone. The complete old prefix is preserved and only the new tail is cleared.
Spare capacity remains 25 percent for smaller scenes, capped at 65,536 objects.
The host object vector uses the same spare cap instead of doubling on a birth.
Profiling now reports entity counts, object capacity, and allocation sizes.

Scene tiling transfers rvalue entity payloads and the completed result by move.
The CLI save path can synchronously borrow the current Metal scene under the
worker lock, avoiding a complete scene snapshot copy. The borrowed view contains
only live creature/genome metadata, matching the snapshot export, while the
worker retains its internal genome history after the callback. Metadata and body
storage are restored even if the reader throws. Other workers retain the existing
snapshot fallback. The serializer accepts borrowed content separately from clock,
settings, and history and retains the original file format.

A new 270,000-object GPU growth test verifies every original object across two
steps, including an individual 99.84 MiB replacement larger than the batch budget.
All 12 transformation cases passed, peaking at 487 MiB. All 152 constructor-birth
cases passed. Save tests compare decompressed bytes with the existing writer,
round-trip nondefault content and metadata, and check exception recovery and
unreferenced metadata filtering. A guarded native suite completed its first 53
CTest groups. The unchanged final `PhysicsReferenceComparatorTests` group was
stopped by the predeclared 3 GiB process-group limit at 3,126.68 MiB; normal
pressure and unchanged swap were observed. This is not a complete-suite pass.
The final 25 worker cases and 12 transformation cases also passed with Metal
API and shader validation, peaking at 812.53 MiB with normal pressure and no
added swap. Remote regression checks on the authorized NVIDIA GPU passed 248
data, 181 persistence, 5 facade, and 2,294 engine cases; the existing persistence
disabled case, two engine skips, and two disabled engine cases remain unchanged.
The large reference capture/comparison groups were excluded while RAM headroom
was constrained; the preceding checkpoint's results above remain historical.

The original 806,537-object resource 139 pilot reached GPU step five after bounded
GPU growth, with 806,545 objects and 3,710.41 MiB Metal allocation, but host
readback crossed its 6 GiB process ceiling at 6,225.11 MiB. After bounding the
host vector too, the retry encountered warning system memory pressure at
5,421.85 MiB after the first step, before growth. A further guarded retry after
the RAM-freeing response again stopped on warning pressure after its first GPU
step, at 5,646.55 MiB. All stopped under their resource guards with no added swap. These runs do not establish an eight-step
pass or measure the final combined memory improvement. Larger GPU testing is
held until enough RAM is available; normal pressure after ALIEN exits alone does
not prove sufficient headroom. No user applications were terminated.

The next acceptance stages remain the original roughly 806,000-object scene,
then over one million, then at least two million actual objects throughout a
15-minute continuous GPU run, excluding load/save. Active physics and mutation
settings must remain enabled. Checkpoint reload, resource monitoring, and usable
GUI/pause controls are also required. Millions of objects for 10-15 minutes and
smooth large-scene rendering remain unverified.

## Shared scratch storage for object removal

Object removal now scatters one data plane into a shared GPU scratch buffer,
then copies its surviving prefix back before reusing that scratch for the next
plane. The scratch is sized for the largest surviving plane, rather than
allocating replacements for every plane together. Particles and connections
still use separate output buffers to remap topology safely. The scan, scatter,
copy, and connection remap remain in one command submission; simulation flags,
random streams, validation, and active mutation settings are unchanged.

The worker also releases temporary import planes immediately after upload,
before copying the host description. That copy reserves initial object spare
capacity of 25 percent capped at 65,536 slots, so the first birth does not require
reallocating the entire host object vector. Invalid replacement continues to
preserve the preceding simulation. The final native build and worker, selection,
and CLI integration checks passed with API/shader validation after this import
change, peaking at 767.14 MiB with normal pressure and unchanged swap.

A controlled 270,000-free-cell diagnostic compared a frozen executable from
`4c4d66c2a` with this implementation. Each run advanced eight GPU steps and saved
its output. These synthetic checks isolate removal and are not a substitute for
large original-scene acceptance:

| Measurement | Previous removal | Shared scratch |
| --- | ---: | ---: |
| Simulation times | 325 / 463 / 318 ms | 337 / 290 / 286 ms |
| Peak process footprint | 2,217.38 / 2,209.99 / 2,150.38 MiB | 2,070.27 / 2,070.08 / 2,070.13 MiB |
| Median peak footprint | 2,209.99 MiB | 2,070.13 MiB |

Median process peak fell 6.3 percent. These short timings varied and do not prove
a general throughput improvement. All runs had normal pressure and no added
swap. The first saved-state pair matched exactly for complete content, timestep,
world size, and parameters; wall-clock duration intentionally differed. In this
diagnostic, roughly 255 MiB of replacement planes became at most roughly 80 MiB
of scratch, while other engine, host, and import allocations remained.

A new 270,000-object GPU regression forces every seventeenth free cell to die and
checks every surviving ID/order, position, velocity, color, energy, neural
network, and neural activity, then advances another step. The complete native
app/CLI build and all 53 lightweight CTest groups passed, peaking at 681.86 MiB
with normal pressure and unchanged swap. The three larger reference/comparator
groups were excluded due to current RAM headroom; no fresh full reference pass
is claimed. All 11 decay, 25 worker, and 152 constructor-birth cases also passed
with Metal API and shader validation, peaking at 865.47 MiB with normal pressure
and no added swap. Reports and frozen diagnostic inputs/executables are under
`build-agent-tools/local-stability/compaction-batching/` and the `compaction-`
reports under `mutation-support/`.

The original 806,537-object resource 139 scene then completed an eight-step
production-worker GPU run with its original active settings. It ended with
806,523 objects after 3.885 seconds of simulation-only wall time, peaking at
5,877.14 MiB process footprint under a 6 GiB guard. All pressure samples were
normal and swap did not grow. This no-export worker probe is a short-run
checkpoint, not a save/reload, duration, or GUI acceptance result. Earlier
5.25/5.5 GiB pilot ceilings stopped their owned processes at the budget while
pressure stayed normal; neither was an eight-step pass. The guard's sleep
interval was shortened from 50 ms to 10 ms for these final ceiling checks.

The production CLI also completed all eight simulation steps in 3.973 seconds,
but saving crossed the 6 GiB process ceiling at 6,226.63 MiB. Pressure remained
normal and swap did not grow. The owned process was stopped; its incomplete
output is not a valid checkpoint and no reload success is claimed.
`SerializationScope::addDesc` first encodes each size-prefixed description into a
`SerializationBuffer`. Nested content and object-vector payloads can therefore
coexist in memory even when the worker snapshot is borrowed. Bounded-memory
payload serialization remains necessary before larger save/duration acceptance.

## Bounded temporary payloads during saves

Size-prefixed nested descriptions no longer require an entire encoded payload
in RAM. `SerializationBuffer` keeps up to 8 MiB per payload in memory, then
spools to an exclusively created temporary file and copies it in 64 KiB chunks.
The file has owner-only permissions and is unlinked immediately where supported;
otherwise it is removed on close. Small records keep the existing inline and
chunked path. This preserves the byte format and trades large temporary RAM
allocations for temporary disk space and sequential I/O.

Deferred save errors are now checked by the top-level save context, including
failure to obtain temporary storage. Simulation, genome, and content file writers
close their compressed output explicitly before reporting success. Compressed
stream cleanup does not throw after a reported output error.

All nine buffer tests passed, covering exact memory/spill boundaries, mixed
writes, repeated reads, appending after a failed consumer, temporary-file cleanup,
unavailable storage, deferred failure propagation, compressed-output failure,
and byte-for-byte legacy encoding of a large nested payload. The complete native
app/CLI build passed, followed by all 53 lightweight CTest groups at a 758.69 MiB
peak with normal pressure and unchanged swap. The three heavy reference groups
were excluded; no fresh complete reference comparison is claimed. The authorized
NVIDIA host passed all 190 persistence cases, including the buffer tests, with
one existing disabled test unchanged. Windows runtime behavior was not tested.

The original resource 139 scene started with 806,537 objects and completed four
GPU steps with its original active settings, ending with 806,510 objects at
timestep 23,786,730. Simulation took 1.603 seconds and saving took 5.629 seconds.
The combined process peaked at 5,127.71 MiB, with a 5,081.91 MiB peak during
export; pressure stayed normal and swap did not grow under a 6 GiB guard.
The compressed checkpoint is about 54 MiB.

An older frozen reader loaded that checkpoint successfully at a 2,008.06 MiB
peak. The production GPU CLI then reloaded and re-saved it without advancing the
simulation, peaking at 4,542.38 MiB; saving took 5.468 seconds. A separate content
comparison matched all 719,174,094 encoded content bytes after sorting only
energy IDs. World size, timestep, and simulation parameters also matched. The
comparison peaked at 2,704.99 MiB. All these checks had normal pressure and no
added swap. Reports and checkpoints are under
`build-agent-tools/local-stability/bounded-save/`, with `bounded-save-` resource
reports under `larger-scenes/` and `mutation-support/`.

This does not establish an eight-step combined pass on the final binary. Its
original-scene eight-step attempt was stopped by the 6 GiB process guard at
6,224.82 MiB during the sixth GPU step, before export; pressure remained normal
and swap did not grow. The earlier eight-step no-export worker result remains a
separate historical checkpoint. GPU reservation of worst-case energy births
remains a memory and throughput target. More than one million objects, at least
two million objects throughout 15 minutes, and usable large-scene GUI controls
are still required for the end goal.

## Reserve energy storage from actual emissions

The Metal backend previously reserved energy slots for every possible emitter on
an object step, including operators that emitted no particles. On original cloud
resource 139 this reserved approximately 8.09 million slots for about 14,000 live
energy particles. Replacing those planes together and scanning reserved slots
created unnecessary memory peaks and GPU work.

Energy compaction now completes the producer phase when the conservative bound
exceeds available capacity, reads the actual GPU emission counters, and reserves
space for the existing particles plus those emissions. No operator, emission, or
particle is discarded. Growth spare is capped at 65,536 slots, replacement planes
are adopted in 64 MiB groups (a larger individual plane is copied alone), and live
particle, metadata, random, and already-produced split-child prefixes survive
growth. Disabled splitting does not allocate full child planes. Split,
transformation, and compaction scans cover the current input count independently
of the reserved capacity. Enabling transformation on an already-uploaded energy
population also provisions its input and scratch before dispatch.

The complete native app/CLI build and all 53 lightweight CTest groups passed,
peaking at 745.11 MiB with normal pressure and unchanged swap. The final 12 energy,
emission-producer, worker, settings, and constructor groups passed with Metal API
and shader validation, peaking at 921.17 MiB with normal pressure and no added swap.
The three heavy reference/comparator groups were excluded. New regressions check
131,072 split families growing to 524,288 particles, including every original
parent's random stream, and late attacker-cost reservation after an existing
energy population was uploaded without attackers.

Original resource 139 retained its active physics and mutations for these GPU
runs on the M5 Pro with 24 GiB unified RAM. Loading and saving are excluded from
the simulation times; peak process footprint includes them:

| Run | GPU steps | Simulation wall time | Final objects | Peak process footprint |
| --- | ---: | ---: | ---: | ---: |
| CLI eight steps and save | 8 | 3.786 s | 806,523 | 4,541.60 MiB |
| CLI 32 steps and save | 32 | 15.420 s | 806,538 | 4,542.16 MiB |
| Background worker one minute and save | 126 | 60.182 s | 806,730 | 4,482.75 MiB |

All runs completed under a 6 GiB process ceiling with normal system pressure and
no added swap. The minute run stayed between 806,510 and 806,735 objects. Its
first/last-quarter median simulation footprint was 3,705.27/3,709.21 MiB; this short
window does not establish long-term stability. Energy capacity stayed at 28,402
slots and ended with 14,701 live particles. Saving took 5.873 seconds.

The production GPU CLI reloaded and re-saved the minute checkpoint without
advancing it, peaking at 4,559.93 MiB. A separate comparison matched world size,
timestep, parameters, and all 719,558,751 encoded content bytes after sorting only
energy IDs, at a 2,696.97 MiB peak. Against the original input, only the runtime
external-energy pool and four moving-layer x coordinates changed; all configured
rates were retained. These checks also had normal pressure and no added swap.
Reports and checkpoints are under
`build-agent-tools/local-stability/energy-growth/`, with `actual-energy-` resource
reports under `larger-scenes/` and `mutation-support/`.

This is a memory milestone, not the large-scene performance target. The minute
probe uses the production facade and persistence path, not the complete GUI.
Throughput remains approximately 2.1 steps per second at 806,000 objects, with CPU
scene refresh still a significant cost. More than one million objects, at least
two million objects throughout 15 continuous minutes, and responsive GUI controls
remain unverified.

A subsequent two-tile fixture was prepared through the existing
`DescEditService::scaleContent` path: 1,613,074 objects, 28,402 energies, 44,474
creatures, and 16,580 distinct genome identities in a 20,000 by 1,500 world.
Configured parameters were retained; spatial layers and sources stay at the
original locations, as in the application resize operation, so this is not an
exact repeated biome. Every bond remained reciprocal and its original
minimum-image displacement was preserved within 0.00293 world units. No wall
seam repairs were necessary. Preparation peaked at 3,442.44 MiB with normal
pressure and no added swap.

The first one-step pilot was stopped during loading/upload by its 6 GiB process
ceiling at 6,146.05 MiB. A staged 7.5 GiB retry completed decoding but was stopped
during upload at 7,741.57 MiB. Both had normal pressure and no added swap; neither
completed a GPU step. No higher-budget retry was made. Cold upload currently
keeps the decoded description and complete temporary `SceneBuffers` arrays
while creating GPU storage. Reducing that overlap is the next memory target;
these stopped pilots do not establish a million-object simulation pass.

## Bounded scene loading and multi-million-object GPU pilots

The next loading pass removes several overlapping allocations without changing
simulation operators or the checkpoint wire format:

- Nested descriptions are decoded through a bounded input stream, using a
  512-byte inline cache or a 64 KiB cache for larger fields. Unknown fields and
  unread child tails are drained within their declared byte boundary. Endian
  conversion remains the responsibility of each nested archive.
- The facade and worker expose an owned-input path. Metal transfers the decoded
  description into its host mirror after a successful replacement upload; the
  existing const-input API and other backends retain their copy semantics. The
  CLI and GUI world-resize operation use the owned path. GUI file loading still
  retains a separate description for flashback and is not covered by this saving.
- Scene conversion reserves known plane sizes. On macOS, large temporary object
  planes and upload workspaces use mapped storage that is unmapped after use.
  Each staged plane is copied into shared Metal storage and released before the
  next allocations. Readback spans are rebound to the destination before the
  source is released. GPU buffers own their final storage; this is not a no-copy
  buffer adoption path.

The complete native app/CLI build and all 53 lightweight CTest groups passed
with a 689.47 MiB peak. Fourteen focused Metal groups also passed with API and
shader validation at an 889.45 MiB peak. Regressions cover copied versus owned
GPU trajectories, absent optional planes, invalid replacement preservation,
66,000-object mapped planes and neural payloads, bounded parent reads, big-endian
parent archives, unknown fields, unread tails, truncation, and nested overreads.
The three heavy reference/comparator groups were excluded. On the authorized
NVIDIA GPU, 196 persistence tests and six facade tests passed, one persistence
test remained disabled, and the production CUDA CLI loaded resource 150,
advanced one GPU step, and saved. This is not a fresh full CUDA engine suite or
Windows runtime validation.

Original resource 139 completed eight GPU steps and a save in 3.760 seconds of
simulation time, peaking at 4,265.11 MiB; its loading phase peaked at 3,514.32 MiB.
A zero-step GPU reload and save of the older eight-step checkpoint matched the
world, timestep, parameters, and all 719,164,048 encoded content bytes after
sorting only energy IDs. This checks retained checkpoint content, not identical
independent evolved trajectories. Independent eight-step outputs differ. A
repeated frozen baseline also differs in physical values after four steps;
that establishes baseline variability, but does not by itself explain every
later difference. No general bit-for-bit trajectory equivalence is claimed.

The earlier two-tile upload stops are superseded by these completed GPU pilots
on the M5 Pro with 24 GiB unified RAM:

| Initial objects | GPU steps | Simulation wall time | Final objects | Peak process footprint | Save wall time |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1,613,074 | 1 | 0.889 s | 1,613,061 | 6,841.02 MiB | No save |
| 1,613,074 | 8 | 7.902 s | 1,613,061 | 8,048.04 MiB | 10.803 s |
| 2,419,611 | 1 | 1.623 s | 2,419,594 | 8,198.52 MiB | No save |
| 2,419,611 | 8 | 12.863 s | 2,419,608 | 9,860.41 MiB | 16.829 s |
| 2,419,611 | 39 (one continuous minute) | 61.288 s | 2,419,691 | 10,117.15 MiB | 16.363 s |
| 2,419,691 (reloaded minute checkpoint) | 117 (three continuous minutes) | 180.940 s | 2,420,363 | 10,151.88 MiB | 16.697 s |
| 2,420,363 (reloaded continuation checkpoint) | 569 (fifteen continuous minutes) | 902.088 s | 2,419,841 | 12,141.49 MiB | 16.224 s |

These pilots use the production GPU facade and serializer through a private
headless driver. Loading and saving are excluded from simulation time and
included in the peak process footprint. All completed with normal pressure and
no added swap. The user authorized a 16 GiB ceiling for large-scene runs;
warning memory pressure or more than 256 MiB additional system swap still stops
the owned diagnostic. Small unit suites retain their separate lower budgets.

Both scaled fixtures use the application's existing world-resize operation,
retain configured physics and mutation rates, and preserve distinct genome
identities. The three-tile fixture has 42,603 energy particles, 66,711 creatures,
and 24,870 genomes in a 30,000 by 1,500 world. All connections remained reciprocal
and original minimum-image displacements were retained within 0.00293 world
units, with no wall seam repairs. Spatial layers and sources remain at their
original locations, as in application resize; the fixtures are not exact
repetitions of the original biome. Three-tile preparation peaked at 4,099.08 MiB.

The three-minute continuation stayed between 2,419,691 and 2,420,543 objects.
Together with the preceding minute this advances the same saved scene for about
four minutes, with a load/save interruption; it is not a continuous four-minute
run or a fifteen-minute pass.

The next continuation completed fifteen continuous minutes on the GPU, excluding
loading and saving, with 2,419,549 to 2,421,680 actual objects throughout. It used
the production libraries from `1be400d10` through the private timed facade driver,
retaining active physics and mutations. System pressure stayed normal and swap
remained 703.5 MiB. First/last-quarter median simulation footprint was
11,131.43/10,998.19 MiB; the 11.86 GiB peak includes export. This single run does
not prove an absence of long-term leaks. A single compiler job ran briefly during
the check; its observed throughput of about 0.63 steps per second is not a
controlled comparison. No other GPU tests or GUI instance ran concurrently.

The final synchronous pause took 2,059.37 ms. The checkpoint saved successfully
in 16.224 seconds. This verifies the headless population and duration checkpoint;
it does not meet the responsiveness or complete GUI acceptance requirement.

The first 2.42-million-object step spent 1.183 seconds in scene conversion and
host services out of 1.622 seconds total, versus 0.252 seconds of GPU execution.
Memory headroom alone therefore does not meet the speed target. Responsive GUI
controls and acceptable pause latency remain unverified at this size. The next
targets are reducing constructor stalls and full host-scene refresh costs while
preserving current simulation semantics, followed by complete GUI validation. Reports and checkpoints are under
`build-agent-tools/local-stability/energy-growth/` and `larger-scenes/`.

## Dispatch ready constructors in source order

Mutation and birth kernels previously used a single GPU thread to scan every
original object, even when only a few constructors were ready. Host mutation-job
planning repeated the same full scan. At 2.42 million objects, occasional GPU
steps approached 1.9 seconds.

After constructor preparation finishes, a parallel flag pass and stable prefix
scan now collect ready indices in ascending source order. Completed-preparation
scratch is reused only after its dependency loop ends. The resulting count must
match the GPU preparation counter; a mismatch fails instead of omitting work.
The serial mutation and birth kernels, and host mutation-job planning, visit
this list. They retain the original order, readiness checks, shared-state
updates, random streams, and newborn exclusion. Mutation and birth do not make
additional original objects ready during these visits. No active operators or
scene parameters are disabled. The retained index buffer uses four bytes per
reserved object plus a count, about 9.23 MiB in this large-scene probe.

The native app/CLI and all test targets built successfully. All 53 lightweight
CTest groups passed at a 616.11 MiB peak. The five constructor, constructor-birth,
genome, scene, and worker groups passed with Metal API and shader validation,
peaking at 910.58 MiB. A new 66,000-cell regression places ready constructors at
the first, middle, and last indices across scan levels, verifies source-order
identity assignment and inherited neural payloads, and checks that later steps
do not replay stale work, with genome mutation enabled and disabled. The three
heavy reference/comparator groups were excluded. CUDA sources are unchanged by
this dispatch optimization.

Three alternating pairs compared a frozen `1be400d10` production-facade driver
with the new driver on the same 2,419,611-object input, for eight GPU steps each.
Loading, teardown, and saving are excluded from simulation timing; these runs
have no checkpoint export:

| Measurement | Frozen baseline | Ready-index dispatch |
| --- | ---: | ---: |
| Median eight-step simulation wall time | 12.252 s | 10.714 s |
| Median of each run's slowest GPU step | 1.862 s | 0.373 s |
| Largest sampled process footprint | 11,848.57 MiB | 11,802.33 MiB |

The median simulation time decreased 12.56%, corresponding to 1.144 times the
throughput in this short comparison. Every run ended with 2,419,608 objects and
retained normal pressure and unchanged swap under the 16 GiB guard. Equal counts
are not a claim of full trajectory equivalence. The approximately 80% reduction
in the maximum GPU-step metric does not describe complete worker or GUI latency:
CPU scene conversion still takes roughly 0.85 seconds, followed by about 0.17
seconds of host services on ordinary steps.

The updated driver then reloaded the saved fifteen-minute checkpoint and ran
51 more GPU steps in 61.099 seconds, followed by a 16.170-second save. It retained
2,419,841 to 2,421,182 objects, ended with 2,421,174 objects, and peaked at
12,141.54 MiB with normal pressure and unchanged swap. The final pause took
1,020.33 ms, a single observation on this later state rather than a paired pause
benchmark. CPU conversion and host services remain the main measured cost.

The preceding fifteen-minute result used the frozen baseline, before this
optimization. The current version needs its own sustained and complete GUI
validation; the overall responsiveness goal remains open.

## Fuse scene readback and reduce geometry allocations

The Metal reader previously made separate passes over the same host objects for
energies, cell metadata, neural networks, neural activity, muscles, sensors, and
signal-cell state. These updates now share one pass after identity and creature
metadata resolution. Optional plane checks still cover non-cell objects before
the cell-only updates. Existing energy validation is shared with the independent
energy-update API. The const-input wrapper retains its copy-before-update
behavior; the owned API still requires discarding its source on conversion
failure.

Geometry extraction now reserves a flat object-ID index and exact per-object
connection storage. The worker sends overrides for selections and runtime
non-cell effects. Unselected cells use the render fields already synchronized
into their descriptions. Free-cell attack events retain their GPU state, and
selected energy particles retain their selection overrides. The running macOS
renderer already performs geometry extraction asynchronously; its 500 ms lock
wait is on that background path. These changes do not replace the transfer
scheduler or reduce active simulation operators.

A private comparison compiled the frozen `c3d9ff018` reader alongside the new
reader and fed both the same GPU state through eight actual original-resource-139
steps. The resulting 719,219,850 encoded content bytes matched exactly, including
unused nonfinite event coordinates, without normalization or sorting. Peak
footprint was 5,216.74 MiB with normal pressure and unchanged swap. This checks
readback equivalence on shared GPU states, avoiding variability between
independent physical trajectories.

Three alternating pairs on the 2,419,611-object fixture compared the frozen
production-facade driver with the fused reader for eight GPU steps. Median
simulation wall time decreased from 10.546 to 8.388 seconds: 20.46% less time, or
1.257 times the throughput. Loading and teardown are excluded; these runs do not
save. Ordinary-frame conversion decreased from roughly 0.84 to 0.57 seconds,
while host services still cost about 0.17 seconds. All runs retained normal
pressure and unchanged swap under the 16 GiB guard. This improvement is in
addition to the preceding constructor-dispatch change.

The native app/CLI and all test targets built, and all 53 lightweight CTest
groups passed, peaking at 612.83 MiB. Seven affected geometry, worker, scene,
constructor-birth, genome, and rendering groups passed with Metal API and shader
validation, peaking at 911.25 MiB. New regressions verify validation of non-cell
optional planes, actual free-cell attack markers, and object/energy selections.
The owned-versus-borrowed trajectory case also covers actual constructor births.
The three heavy reference/comparator groups were excluded. On Linux, the shared
geometry source passed a graph/activity-history/runtime-event/selection/replacement
probe, six facade tests, and a resource-150 CUDA CLI step and save on the authorized
GPU. This does not establish Windows runtime or full CUDA engine-suite coverage.

The original 806,537-object scene was also exercised through the actual desktop
app, with its full-width view, four GPU steps, pause, and an offscreen screenshot.
These single desktop observations are not controlled timing distributions:

| Desktop observation | Frozen baseline | Updated app |
| --- | ---: | ---: |
| Load response | 7.552 s | 4.690 s |
| Four-step real-time increment | 4.650 s | 3.077 s |
| Pause response | 624 ms | 398 ms |
| Screenshot response | 725 ms | 505 ms |
| Peak process footprint | 5,361.82 MiB | 5,276.55 MiB |

Both checks had normal pressure and unchanged swap. Their ordinary state-read
median was about 35 ms. Startup readiness delays are initialization measurements,
not steady GUI latency or frame-rate evidence.

The updated app loaded and displayed the 2,419,611-object fixture, advanced two
steps, paused at timestep 23,786,728, and produced a valid full-world image. It
peaked at 13,444.62 MiB with normal pressure and unchanged swap. The pause response
was 1,231 ms and the screenshot response was 1,390 ms; smooth operation is not
established by this brief check.

A subsequent one-minute GUI attempt reached the first constructor/genome and
object-capacity growth event, then its monitor stopped the owned app on **warning
system memory pressure**, below the 16 GiB process ceiling. Its sampled peak was
14,654.35 MiB; swap remained 695.5 MiB. Four GPU steps completed before the growth
event at timestep 23,786,730. The 28.756-second resource trace includes startup
and loading and is not a completed simulation minute. Pressure returned to
normal after the owned process closed.

A further experiment moved bounded object reservations into loading and left
bounded spare storage in owned genome tables. Its unit and GPU validation checks
passed and the growth trace showed no genome-table replacement at the first
birth, but the GUI retry still reached warning pressure, at a 15,336.54 MiB peak.
That experiment retained more memory and was removed; it is not part of this
checkpoint. The owned app closed and swap did not increase.

At this checkpoint the GUI retained a full decoded scene for flashback in addition to the
worker's host mirror, unlike the owned CLI path. This retained copy was the next
memory target. Object-buffer growth already uses bounded replacement groups;
that optimization should not be repeated as an explanation for this stop.
Flashback restore and undo behavior must be preserved while reducing snapshot
storage. The pressure and swap safeguards remain active. Sustained large-scene
GUI operation, final-version fifteen-minute acceptance, and responsive pause and
view controls remain open. Reports are under
`build-agent-tools/local-stability/refresh-fusion/`, `desktop-check/`, and
`mutation-support/`.

## GUI snapshot and compaction memory checkpoint (2026-12-03)

The GUI now stores flashback and all twenty undo entries as compressed native
content snapshots. They stream the existing description field lists directly
through a binary archive and Zstandard level 1 with two compression workers,
without the maps, nested size-prefixed payloads, or compatibility conversions of
the saved-file format. These snapshots only live within the current process;
the `.sim` wire format is unchanged. Runtime floating-point bit patterns, vector
sizes, entity IDs, metadata order, and optional values are retained. Creating a
snapshot borrows the Metal worker's live content instead of cloning it first;
restoration transfers ownership of the decoded content into the worker.

GUI loading creates its compressed flashback before transferring the original
decoded scene into the worker. Local and cloud MCP loading also transfer the
decoded simulation through the context, preserving the existing const-reference
fallback for other contexts. New sessions release the previous flashback and
undo entries before loading. Static-parameter, moving-source/layer-position,
external-energy, timestep, real-time, reusable-flashback, and twenty-entry undo
semantics remain covered by regression tests.

The 2,419,611-object fixture compressed to 208,634,511 bytes (198.97 MiB), taking
2,207.75 ms to encode and 3,168.67 ms to decode in one observation. Re-encoding
the decoded result produced exactly the same compressed snapshot. The probe
retained both decoded scenes and encoded payloads during verification, peaking
at 4,770.52 MiB with normal pressure and unchanged swap. This is a codec check,
not a GPU simulation benchmark or a large GUI restore acceptance result.

Object-plane compaction now uses at most 64 MiB of temporary GPU storage,
instead of a scratch plane proportional to the survivor population. Source
chunks are visited in order; each chunk is captured before its survivors are
restored toward the front, so later source chunks are not overwritten. GPU
prefix offsets retain the original survivor order. A 270,000-object regression
checks exact surviving neural planes, IDs/order, positions, energy, and the next
step, both for scattered removals and for a long removed prefix crossing chunk
boundaries. The 2.42-million-object trace confirmed `scratch_mib=64`, compared
with approximately 720 MiB in the earlier implementation.

All 53 lightweight CTest groups passed, with a 675.67 MiB peak. Five affected
rendering, cell-decay, geometry-transfer/temporal, scene, and constructor-birth
groups also passed with Metal API and shader validation enabled, peaking at
929.19 MiB. Both checks retained normal pressure and unchanged swap. The three
heavy reference/comparator groups were excluded; this checkpoint does not claim
new CUDA or Windows runtime validation.

One before/after eight-step GPU pair on the original 806,537-object scene reduced
peak process footprint from 4,267.05 to 4,020.27 MiB. Simulation wall times were
2,476.13 and 2,478.55 ms, respectively; this observation does not establish a
throughput improvement or statistical performance equivalence. Both runs
completed with normal pressure and no added swap.

The user authorized a 20 GiB process ceiling for large GUI checks. Warning or
critical system pressure and more than 256 MiB of added swap still stop an
owned test before that ceiling. The compressed-only GUI observation had an
approximately 2 GiB lower paused footprint than the earlier GUI run, but its
first update was stopped on warning pressure at 13,090.81 MiB. The subsequent
bounded-compaction GUI attempt was stopped at 10,853.96 MiB, before the first
GPU step completed. A corresponding headless attempt reached compaction and
was stopped at 9,215.12 MiB. Swap remained unchanged, and pressure returned to
normal after the owned processes closed. These are incomplete attempts under
changing system memory headroom, not comparable completed-run peak reductions.

Sustained GUI operation above two million objects, measured frame cadence and
view/pause responsiveness, and final-version fifteen-minute acceptance remain
open. Do not repeat unchanged large attempts without restored memory headroom.
Further work includes rendering allocation lifetime and geometry staging,
snapshot residency with many large undo entries, and GPU working-set costs.
Reports are under `build-agent-tools/local-stability/gui-memory/`,
`desktop-check/`, `larger-scenes/`, and `mutation-support/`.

### Contiguous geometry connections

Geometry extraction now reserves one neighbor-index array for the complete
scene and gives each temporary render object a span into it. This removes
per-object neighbor-list allocations during camera changes while preserving
connection order and missing-ID validation. The spans remain valid because the
complete connection count is checked and reserved before any are assigned.

A frozen previous extractor and the updated extractor received the same actual
GPU state after a step on the 806,537-object fixture. Across full-world,
close-up, and wrapped/shadow-grid views, all 49,083,940 geometry-buffer bytes and
all render counts matched exactly. Peak footprint was 3,512.46 MiB with normal
pressure and unchanged swap. Five affected interface, rendering, geometry,
transfer/temporal, and selection-facade test groups passed, peaking at 282.81 MiB.
The actual desktop also loaded the scene, advanced four GPU steps, paused, and
rendered a full-world screenshot, peaking at 4,948.21 MiB with normal pressure
and no added swap. This is functional and allocation-structure evidence; it
does not establish a large-scene frame-rate or throughput improvement.

### Sustained GUI checks and frame timing

After the user freed memory, the current production-facade GPU driver completed
eight steps on 2,419,611 objects in 8,431.20 ms. Peak footprint was 11,158.27 MiB,
with normal pressure and unchanged swap. This verifies the bounded compaction
path on the large scene; the earlier pressure-stopped attempt was not a pass.

The actual desktop then completed 60.005 seconds with three camera moves and
38 GPU steps. Sampled populations stayed between 2,419,550 and 2,419,769. Peak
footprint was 13,931.99 MiB (13.61 GiB), pause responded in 300.12 ms, and a
full-world screenshot rendered successfully. Pressure remained normal and swap
did not grow. The median ordinary state-read response was 16.61 ms; this is an
API latency observation, not a rendering frame-rate measurement.

The next three-minute attempt completed 94 GPU steps and nine camera moves
before its monitor stopped the owned app on warning pressure after approximately
136.94 seconds of simulation runtime. The peak was 15,078.49 MiB (14.73 GiB),
below the ceiling, and swap did not grow. Pressure returned to normal after
closing. This does not establish three-minute or fifteen-minute GUI acceptance.
Further allocation work is required before extending the duration again.

Setting `ALIEN_GUI_PROFILE=1` now logs optional desktop main-loop frame intervals,
session, simulation timestep/running state, and whether the window is minimized.
It is disabled normally and distinguishes display cadence from simulation TPS.
The app rebuilt, and the small actual-desktop check passed. Its 73 visible,
running frame samples had a 34.33 ms median, 36.64 ms p95, and 49.43 ms maximum
at the configured 30 FPS target. A subsequent large profiled attempt stopped on
warning pressure after four GPU steps, peaking at 16,068.51 MiB with no added
swap. Its 288 visible running samples had a 34.33 ms median, 41.11 ms p95, and
133.80 ms maximum. That brief capture does not establish sustained rendering
smoothness or isolate the cause of the higher allocation peak. Future work
should use the frame and memory traces to reduce temporary extraction/upload
allocation overlap, rather than treating cached API response latency as FPS.

### Reusable geometry workspace

Geometry extraction now reuses its temporary objects, connection indices,
object/creature lookup tables, output vectors, smoothing double buffers, and
ordered energy/fluid buffers. A session reset releases the workspace. Extractor
copies retain independent activity history and start with an independent empty
workspace; moves transfer ownership. Per-frame logical contents are cleared
before reuse, including after an invalid input, so old geometry and markers
cannot survive into a new request.

The native app/CLI and test targets built. Five affected interface, rendering,
geometry, transfer/temporal, and selection-facade groups passed, peaking at
283.05 MiB. Three affected rendering/geometry groups passed with Metal API and
shader validation, peaking at 512.53 MiB. New regressions cover empty scenes,
energy/fluid ordering, selection/attack/location/shadow clearing, invalid-input
recovery, and independent copied/moved extractors. A frozen previous extractor
and the new one produced exactly the same 392,699,328 geometry-buffer bytes and
counts across eight actual GPU steps and 24 full-world, close-up, and wrapped
shadow-grid views on the original resource-139 scene. Its peak was 4,423.36 MiB.
These checks all retained normal pressure and unchanged swap.

The small actual-desktop check advanced four steps and rendered a screenshot,
peaking at 5,026.21 MiB. A 2.42-million-object GUI check then completed 60.021
seconds, 41 GPU steps, and three camera moves, peaking at 12,846.09 MiB
(12.55 GiB). Pause responded in 360.50 ms. A read-only `vmmap` inspection ran
during this check, so its frame outliers are not an undisturbed cadence result.

A separate uninterrupted three-minute GUI check completed 180.120 seconds,
131 GPU steps, and nine camera moves. Sampled population remained between
2,419,550 and 2,420,070; the peak was 13,662.93 MiB (13.34 GiB). Pause responded
in 688.86 ms and a full-world screenshot rendered successfully. The 5,047
visible running frame samples averaged 28.03 FPS at the configured 30 FPS
limit, with median/p95/p99 intervals of 35.33/35.87/89.66 ms and a 127.04 ms
maximum. Nine intervals exceeded 100 ms and none exceeded 250 ms. All desktop
checks above retained normal system pressure and no added swap under the
20 GiB ceiling. These are observational results, not controlled before/after
performance distributions. Simulation throughput remains roughly one step per
second and is separate from displayed GUI cadence.

The desktop checks used an 800 x 600 logical window with a 1600 x 1200 Retina
framebuffer and the 30 FPS diagnostic setting. Five-minute mixed overview,
medium, and close-up views, normal application display defaults, and final
fifteen-minute GUI acceptance remain to be verified. The goal is still active.
Reports are under `build-agent-tools/local-stability/desktop-check/`,
`gui-memory/`, `larger-scenes/`, and `mutation-support/`.

### Mixed-view and normal-display follow-up

The workspace version completed a five-minute mixed-view check: 300.136 seconds,
189 GPU steps, and 18 overview/medium/close-up changes. Sampled population was
2,419,550--2,420,075 and peak footprint was 15,157.84 MiB (14.80 GiB). Pressure
stayed normal and swap did not grow. The 8,310 visible running frame samples
averaged 27.69 FPS at the 30 FPS setting; median/p95/p99 were
35.28/37.85/91.10 ms. One interval reached 3,703.32 ms. This is a completed
memory/duration check, not proof of consistently smooth rendering.

Optional `ALIEN_GUI_PROFILE=1` diagnostics now also identify stages taking at
least 50 ms: native events, controllers, frame limiting, settings writes,
render-fence waits, resource cleanup, swapchain acquisition/resizing, geometry
upload, scene drawing, submission, and presentation. `ALIEN_GUI_NO_FOCUS=1`
keeps a diagnostic window visible without taking keyboard focus; ordinary
startup behavior is unchanged when it is unset. Frame records include focus
state. All targets rebuilt, and BaseTests, RenderingTests, and
MetalGeometryTransferTests passed; actual desktop checks exercise the enabled
diagnostics and focus hints.

The first normal-display attempt was invalidated when a downloaded resource 146
replaced the benchmark scene. The user confirmed they were using ALIEN during
that attempt; it was not a crash or a memory-guard stop. Subsequent controlled
checks leave the browser panel closed so that the simulation is visible and
use the no-focus option. This changes the diagnostic window configuration,
not simulation contents or biology.

The normal Mac display defaults are a 1440 x 810 logical window, observed as
a 2880 x 1620 Retina framebuffer, and a 40 FPS limit. The smaller scene passed
four actual desktop GPU steps at these settings. The 2.42-million-object scene
then completed 60.126 seconds, 36 GPU steps, and three camera moves, peaking at
13,082.37 MiB (12.78 GiB). Pause responded in 189.65 ms. Its 2,217 visible
running frame samples averaged 36.87 FPS, with a 26.00 ms median, 29.56 ms p95,
90.80 ms p99, and 135.99 ms maximum; none exceeded 250 ms. All recorded running
frames were visible and unfocused. Pressure remained normal and swap did not
grow.

A fifteen-minute attempt at the same display defaults was stopped by its
monitor after approximately 25.81 seconds and ten completed GPU steps when
system pressure became warning. Its sampled peak was 12,355.60 MiB (12.07 GiB),
below the process ceiling, with no added swap. The owned app closed and system
pressure returned to normal. No final checkpoint was exported from this
incomplete attempt. Changing system headroom still prevents final acceptance;
the next memory target is GPU function-table storage reserved for every object
despite compact function indexing. Fifteen-minute GUI operation and the cause
of the earlier multi-second frame remain unverified. The goal remains active.

## Experimental compute lighting and fixed-resolution video

The Mac renderer now has an opt-in GPU compute ray-query path for the existing
upstream tissue, illuminated-fluid, source-light, shadow and anti-aliasing
shaders. It builds a balanced hierarchy from the same prepared bounding boxes,
orders leaves by Morton key on the GPU, and preserves primitive indices and the
shading calculations. Native Vulkan hardware ray queries remain the NVIDIA path.
This is not a native Metal hardware ray-tracing implementation, and large-scene
performance or matched NVIDIA/Mac image equivalence is not yet established.

Recording retains native Retina pixels and offers 1080p and 4K presets rendered
at the requested size. Output framing is locked during window resizing; the
preview preserves aspect ratio. Picture export also preserves the horizontal
world range when content scaling is not one. Requested lighting failures stop a
recording instead of silently encoding reduced quality. Reinitializing the
frame renderer now clears its submitted-frame flag and pending capture state.

FFmpeg can be selected with `ALIEN_FFMPEG` or installed beside the Mac executable
with `tools/setup_macos_video.sh`. The `--quality-gui` launcher enables compute
lighting with a 20 GiB owned-process guard, system-pressure checks and a 256 MiB
added-swap stop. Ordinary `--gui` remains the raster launch path. See
[macos-video.md](macos-video.md) for camera, encoder and quality-mode instructions.

The new GPU hierarchy/traversal check compares all returned candidates against
brute-force bounds, including inactive primitives, padding, boundaries, parallel
and reversed rays, and finite ray lengths. Both hardware and compute shader
variants compile. Capture rejection/recovery and viewport-framing regressions
are covered. These checks do not replace the outstanding long-running,
multi-million-object GUI validation.

## Legacy cloud snapshots and large-scene validation

The public cloud snapshot with resource ID 150 contains 205,476 objects in a
4,000 by 2,000 world. It exposed two stricter-than-CUDA import checks:

- 1,657 cells contain nonfinite coordinates in unused visual-event positions.
  The affected events are absent, expired, or attacking, so neither the CUDA nor
  Metal event processor reads those coordinates. A shared Metal validator now
  requires finite event coordinates only for an active attacked event. Neural
  signals, neural memory, event kinds, counters, and highlight ranges remain
  validated. Inactive coordinates are preserved through GPU readback and binary
  serialization rather than rewritten.
- 22 connection sectors exceed 360 degrees slightly after accumulated rounding.
  Metal now preserves finite nonnegative sectors above one turn, matching CUDA
  import behavior. Indices, distances, finite angles, duplicate connections, and
  range validation remain enforced. The readback path applies the same rule.

Three new scene checks exercise nonfinite unused-event round trips, atomic
rejection of invalid active attack positions, and sector drift above one turn.
Five focused target groups pass after these changes. The desktop and production
CLI build successfully.

The same input file was tested on the M5 Pro and the NVIDIA RTX 4500 Ada using
GPU UUID `GPU-e5b45b3f-b263-45a2-cb86-a428df930559`. Its SHA-256 on both hosts is
`99e92f561d2ba6a3e1627205f81caea6a6f37d53b0ed3f0ecbb46c09befe4c26`.
CUDA loads and saves it at zero steps and after one step. Metal now loads it,
executes four steps, and saves it. This proves those operations run; it does not
establish physical equivalence of the complete scene.

Large-scene performance remains incomplete. The first Metal step took 1,107 ms,
versus 5 ms in the CUDA one-step run. A four-step Metal run took 2,201 ms. Sampling
placed 565 of 716 simulation-call samples under host scene refresh, with repeated
indexing and allocation prominent. Readback now computes one object destination
mapping for all six state planes and indexes genome ancestry lookups. A single
four-step check after that change took 1,954 ms; these short observations are not
a controlled sustained-performance benchmark.

A 20-step attempt stops explicitly at an active unported genome mutation family.
At that checkpoint, constructor mutation parameters, structural mutations, and
meta-mutations still needed implementation. Their execution was not silently
disabled to make the scene continue. General editing and dragging also remain unsupported.

The final full rebuild and regression pass all 54 registered macOS targets in
390.90 seconds, including a fresh reference capture/comparison and the comparator
suite. Reports are `build-agent-tools/legacy-cloud-final-build.log` and
`legacy-cloud-macos-tests.{log,xml}`. These passing groups cover the implemented
scope; they do not certify the remaining mutation operators or complete editor.

A before/after comparison of the two four-step large-scene outputs has matching
object, energy-particle, creature, and genome counts, but many object fields are
not bit-identical. That observation requires a tolerance-based and repeat-run
audit before claiming large-scene deterministic equivalence. No such claim is
made from the short performance measurements.

Reports and private fixtures are under `build-agent-tools/cloud-scene-audit/`;
focused checks are `cloud-scene-final-tests.{log,xml}` and builds are recorded in
`cloud-scene-final-build.log` and `readback-optimization-build.log`.

## Original migration gates (historical)

These original gates predate the subsequent implementation checkpoints. Use the
current [package and editing scope](macos-package.md) and
[optimization status](macos-optimization.md) for the present remaining work.

1. Expand the CUDA/Metal engine reference corpus into representative full
   scenes and performance baselines on supported NVIDIA hardware. The current
   comparisons validate portions of the engine; they do not establish equivalence to a
   complete CUDA timestep.
2. Finish physics coverage for remaining layer-dependent parameters. Compare the implemented SPH, angular,
   collision, friction, and bond-breaking behavior against CUDA, including dense-grid
   and fixed-boundary cases.
3. Expand constructor creation and unchanged-genome offspring into crowded and
   conflicting mixed scenes. Complete the remaining genome mutation families,
   genotype representation, pool compaction, and garbage collection.
   Extend reconnectors into concurrent and mixed-scene validation.
   Integrate neural signals, events, and state/head updates with those processors,
   construction-time restoration of muscle angles and mixed cell/free-cell death stress.
   Include creature confirmation and GPU random-state persistence in complete
   simulation save/load support.
4. Complete the application-facing GPU backend boundary beneath SimulationFacade.
   The Metal worker now implements the production CLI lifecycle, data transfer,
   stepping, statistics, live parameter updates, timestep/TPS control, and shutdown.
   Preview execution has an independent Metal engine, and live geometry transfer
   and render synchronization are implemented. Finish cross-API device identity,
   editing, and the remaining engine test hooks; these currently fail explicitly.
5. Validate complete simulation file loading/saving, editing, previews, statistics,
   MCP operations, and persistence against the Metal engine.
6. Finish GUI and renderer integration. The desktop builds, the Vulkan device and
   swapchain initialize, and the raster geometry-stage adaptation passes GPU
   checks. Live Metal geometry passes through the complete raster frame pipeline,
   and extraction matches native CUDA in the shared checks. Finish editing, dragging, and full window interaction; compare native/expanded
   rendering on NVIDIA hardware.
   Finish remaining platform-specific application behavior and driver packaging.
7. Run the engine test suite against both backends, compare physical invariants and
   stochastic behavior, stress large scenes, profile sustained performance, add CI,
   and build a distributable, signed macOS application.

The full migration remains incomplete until all gates are verified. The prototype
must not silently substitute spring-only physics for the production simulation.

Current scale, readback, buffer, and recording optimization status is tracked in
[macOS scale and memory optimization](macos-optimization.md).
