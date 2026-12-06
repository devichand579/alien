# macOS scale and memory optimization

This work preserves the simulation operators and the existing rendering shaders.
The target remains millions of objects, long runs, and high-quality camera-flight
exports on a 24 GiB Apple Silicon Mac. Short headless results do not establish
smooth large-world GUI rendering or hour-long stability.

## Implementation status

| Area | Implemented | Remaining |
| --- | --- | --- |
| Simulation readback | GPU counts, energy reductions, creature liveness, and genome color masks feed compact statistics; the CPU completes lineage metadata. Rendering and selection borrow compact shared fields. Running worlds release their CPU object cache. GPU inspection and selected-data export reconstruct only requested subsets. | Further lineage-metadata reduction, GPU selection hit tests/reductions, and GPU geometry generation. Saves now stream 1,024-object batches. Region queries and explicit legacy full-description APIs still materialize their requested data. |
| Specialized storage | Sensor detection and packed attacker, muscle, and injector outputs grow by participant counts, including births that fit existing object capacity. Sequential emission producers share scratch. Neural payloads and sensor state use packed slots and recycled birth slots. Sensor random streams follow those private slots. | Audit other signal, state, and result planes; dense proposals retain per-object indexing in the shared scratch until it is explicitly redesigned. |
| Rendering transfers | Supported Apple integrated GPUs import retained, page-aligned geometry snapshots directly, removing the final host-to-Vulkan copy for eligible planes. Other uploads use coherent mapped geometry or staging. Background updates and picture rendering retain immutable extraction storage; its per-object cache is compact, visible fields feed vertices directly, and outline scratch follows eligible solids. Metal connections are borrowed with a small solid-traversal cache. | GPU geometry generation and removal of the remaining CPU topology, culling, smoothing, and output working storage; broader GUI and hour-scale recording validation. |
| Hardware lighting | A pinned experimental MoltenVK backend runs the existing hardware shaders. Compatible completed scenes refit their acceleration structures, with exact activity-mask checks and periodic rebuilds. Three matched still views were compared with NVIDIA, and a historical 2.42-million-object camera run completed over seventeen minutes. | Hour-scale large-world validation, profiling of rebuild-heavy views, broader matched scenes, and motion comparisons. |
| History and checkpoints | Undo and flashback stream compressed GPU-backed object batches to temporary files. Restore validates disk-backed records and fills one GPU world in batches, retaining a disk rollback snapshot. Undo retains at most 20 states / 2 GiB, with a separate 2 GiB flashback limit. | Larger GUI and long-duration checkpoint validation; persistent genome metadata and compact ID indices still scale with world size. |
| Recording and analysis | Video queues at most four frames. macOS FFmpeg also limits conversion to one thread and video encoding to two threads. The CLI streams per-lineage statistics and one checkpoint at a time, with bounded checkpoint retention and a streaming CSV reader. Saving converts selected history directly to encoded timelines and moves unique color timelines into deduplication storage. | Hour-scale validation, larger recording headroom, GUI recording stress, and bounded statistics-encoding scratch. |

The subsequent [Mac preview package](macos-package.md) includes a native 16 GiB
launcher guard, source-versioned portable Metal library, six GPU-backed
selection controls, and bounded selection deletion.
Its read-only/relocated package checks and all 57 regression groups passed.
The remaining public editing controls subsequently passed 40 focused checks,
including 27 unchanged upstream editing tests and a split-particle state/order
regression. A full 58-group pass preceded the final split-order fix; all six
affected test groups passed again after it. Movement, dragging, topology edits, and the
energy inspector use compact live buffers. Creation, the cell inspector, and genome injection now update only their changed
payloads. Save/restore also avoids full CPU object descriptions and simultaneous
old/new GPU worlds. The [incremental editing and persistence evidence](#incremental-editing-and-streamed-persistence)
below records the new implementation and guarded large-scene checks; the broader
GUI and duration validation above remains open.

## Compact rendering workspace

Geometry extraction caches only the fields needed for topology, activity, and
shadows for every object. Velocity, connection weights, glow, and event fields
are retained only for visible objects. Object colors are computed once per
extraction. Visibility, smoothing, lighting, and simulation operators retain
their previous behavior; geometry generation still runs on the CPU.

Paired native ray-traced recordings used the same starting world, camera flight,
bounded encoder settings, and validation settings:

| Starting objects | Previous combined peak | Compact workspace peak | Recording wall time, before / after |
| --- | ---: | ---: | ---: |
| 806,537 | 4,063.0 MiB | 3,862.2 MiB | 24.78 / 24.53 s |
| 1,613,074 | 6,328.6 MiB | 5,811.2 MiB | 40.83 / 40.06 s |

Each recording advanced 120 real GPU steps and exported 121 frames at 1920 x
1080 / 60 FPS; every frame decoded. All stayed at normal memory pressure with
no added swap. These single short comparisons include allocator and stochastic
trajectory variation. They demonstrate lower sampled memory, not an established
speedup, live 60 FPS, or long-duration acceptance.

An independent comparison against the previous extraction implementation used
the same 806,000-object GPU snapshot across 120 views, including wrapped bounds,
shadows, five coloring modes, and selection, signal, highlight, and event
overlays. All ten geometry planes matched across 1,963,618,240 meaningful bytes;
undefined detonation-record padding was excluded. The Mac build and all 47
regression groups passed, including the 572-case CUDA reference comparison and
native rendering, with Metal API/shader validation, normal pressure, and no
added swap. Reports are under
`build-agent-tools/local-stability/compact-geometry/`.

A subsequent 2,419,611-object native recording completed the same 120-step,
121-frame camera flight at an 8,210.3 MiB combined peak. Recording took 54.40 s;
all frames decoded, pressure stayed normal, and swap did not grow. This is a
completed short large-world export. Earlier attempts stopped on pressure, and
their incomplete peaks cannot be used as before/after memory comparisons.

The longer native check then completed 2,400 real GPU steps in 1,039.49 s
(17 minutes 19 seconds), ending with 2,414,942 objects and 77,456 energy
particles. All 2,401 frames decoded at 1920 x 1080 / 60 FPS, giving a
40.02-second camera video. This verifies more than fifteen minutes of wall-clock
processing, not fifteen minutes of video, live 60 FPS, or hour-long stability.

Peak combined footprint was 8,558.6 MiB (8.36 GiB). All 4,434 pressure samples
were normal and no swap was added. Between minutes five and sixteen, sampled
footprint ranged from about 7.67 to 8.36 GiB. Metal allocation grew from 4,777.6
to 5,451.1 MiB as energy, neural, genome, and other capacities changed; the run
does not establish constant memory indefinitely. API and shader validation were
enabled, with all scene operators retained. The camera panned and zoomed over a
dense region, tracing at most 3,080 visible spheres, 3,804 connections, and
1,168 triangles while the full world continued simulating. It is not a test of
millions of simultaneously visible ray-traced primitives. Shutdown released all
imported snapshot ownership, and recording restored the paused state and prior
render synchronization. The report and video use the `native-2419k-long` prefix
in the same artifact directory.

A short check with normal app settings (API/shader validation disabled) also
completed 120 GPU steps and decoded all 121 frames. Its combined peak was
7,615.9 MiB and recording took 45.17 s, with normal pressure and no added swap.
This retains all scene operators and image settings; it is a separate short
configuration check, not a speedup caused by the workspace change. The longer
seventeen-minute result above used validation throughout.

The NVIDIA host separately built commit `f15b25063` and passed all 19 shared
engine-interface tests and 2,294 CUDA engine tests, with two skipped and two
disabled. That checks the compact workspace change on the CUDA build as well;
it is not a matched rendering comparison.

## Matched NVIDIA/Mac still images

The same 215,379-object lighting-demo snapshot was rendered at its saved
timestep on the M5 Pro and an NVIDIA RTX 4500 Ada GPU. Neither simulation
advanced. Both used native hardware ray queries, identical rendering parameters,
1080p output, and three fixed camera views. The snapshot SHA-256 was
`a6ea575dc7653e7a9375872e6b4ff0d9c8cf83de8f0fae46a8f05fcdaaefa121`
on both hosts. The CUDA renderer used native geometry shaders; the Mac used
vertex-stage expansion. Mac API/shader validation stayed enabled, peak process
footprint was 2,004.4 MiB, pressure stayed normal, and swap did not grow.

| View / zoom | RGB PSNR | SSIM |
| --- | ---: | ---: |
| Wide / 0.4x | 36.66 dB | 0.993302 |
| Medium / 2x | 46.17 dB | 0.991304 |
| Detail / 10x | 62.25 dB | 0.997427 |

These compare uncompressed rendered pixels, before video encoding. Visual
inspection retained the tissue, glowing fluid clouds, colors, and detail in
these views. The outputs are close but not pixel-identical; the largest
individual channel difference was 119 in the wide view. This is evidence for
this snapshot, not universal backend equivalence, matched motion, or a
performance comparison. The exact world in the user's reference video remains
unidentified. Raw PPMs, PNG previews, metrics, source, and device logs are under
`build-agent-tools/local-stability/matched-rendering/`.

## Bounded recording encoder memory

The macOS FFmpeg command now uses one filter thread and two video-encoder
threads. It retains the selected resolution, FPS, bitrate, pixel format, and
existing codec selection. The four-frame application queue remains bounded.
Linux FFmpeg and Windows Media Foundation retain their previous settings.

An 806,537-object native ray-traced recording exposed a separate encoder peak
of 963.1 MiB. With the production thread limits, it fell to 393.2 MiB, while
ALIEN's own peak remained essentially unchanged at 3,556 MiB. The combined peak
fell from 4,514.7 to 3,949.3 MiB. Short paired wall times were 24.78 and 25.67 s;
this is a memory improvement, not an established speedup. Both completed 120
GPU steps and 121 frames at 1080p / 60 FPS, with normal pressure and no added
swap. A 1,613,074-object recording also completed at a 5,960.7 MiB combined peak.
Every frame of both production exports decoded successfully.

A quality check captured all 121 uncompressed GPU-rendered RGB frames before
encoding and encoded the same frames with the previous and bounded settings at
the same requested 50 Mb/s. Against a common YUV420 reference, average PSNR was
53.95 versus 54.16 dB and SSIM 0.998244 versus 0.998307. This sample shows no
average quality regression; it is not a universal codec-quality guarantee.
An Apple hardware-encoding prototype used less memory but produced lower scores
on this sample, so it was not selected as the new default.

The Mac build, video tests, native rendering tests, and CLI integration passed.
The subsequent 2,419,611-object production recording still reached warning
system pressure at a 7,602.8 MiB sampled peak. The guard stopped it with no added
swap, so that export remains unverified. Lower encoder memory does not guarantee
enough system headroom for every concurrent workload. Probes and per-process
resource reports are under `build-agent-tools/local-stability/recording-memory/`.

## Imported geometry snapshots

On Apple integrated GPUs advertising `VK_EXT_external_memory_host`, the renderer
can import page-aligned CPU geometry snapshots instead of copying their bytes
into a second geometry allocation. The extension requires both the pointer and
allocation size to satisfy the driver's import alignment; the tested M5 Pro
reports 16,384 bytes. The renderer checks external-buffer capabilities, memory
types, alignment, and allocation bounds before importing. Unsupported snapshots
retain the existing copy path. See the
[Vulkan host-memory import specification](https://docs.vulkan.org/refpages/latest/refpages/source/VK_EXT_external_memory_host.html).

The extraction allocator maps whole pages for output vectors. Each imported
buffer retains its immutable snapshot owner. Extraction uses copy-on-write and
caches one reusable spare snapshot. Replacing buffers requires completion of
their preceding GPU reads, as ordinary mapped uploads already do. Replaced
imports can then be freed immediately; deferring every replacement by GUI frame
number would retain frames during headless captures, whose frame number does
not advance. Final renderer destruction still defers cleanup through the normal
GPU retirement mechanism. Explicit uploads detach imported storage before
writing, preserving the snapshot. Allocation IDs change when the buffer changes
so render descriptors can bind the new handles.

Both asynchronous live updates and synchronous picture/recording updates use
this path. It removes a copy and a separate rendering allocation for imported
planes; CPU geometry extraction, topology, and smoothing remain. This is not
GPU geometry generation or direct access to the simulation's Metal buffers.

Focused native GPU tests verify every geometry plane, aliasing of the original
allocation before submission, retained ownership through readback, release after
replacement and renderer retirement, and detachment before explicit uploads.
Rendered pixels match staged uploads exactly across growth, empty scenes,
replacement, and copied fallback. The full Mac build and all 47 requested CTest
groups passed, including the 572-case CUDA reference comparison and native
rendering, with normal memory pressure and no added swap.

A real 806,537-object GPU scene, advanced eight steps, produced the same
94,085,056 bytes when its populated planes were read back through staged and
imported rendering buffers. The previous direct-host path reserved 97,608,720
bytes of separate geometry storage; import reduced that to 3,360,000 bytes for
the remaining empty/fallback planes, while borrowing 60,669,952 bytes already
owned by the snapshot. These figures describe allocation sharing, not a measured
whole-process peak reduction. The probe also exercises staged mode, which can
dominate its sampled peak.

Repeated asynchronous GPU updates then ran without advancing a GUI frame number.
GPU readback of every populated plane matched the source on the first and last
updates. Production operators and mutations remained enabled, with Metal
API/shader validation and the 16 GiB resource guard:

| Starting objects | GPU steps / updates | Compared geometry bytes | Sampled process peak |
| ---: | ---: | ---: | ---: |
| 806,537 | 64 | 95,892,400 | 3,144.1 MiB |
| 1,613,074 | 32 | 189,904,796 | 5,117.8 MiB |
| 2,419,611 | 64 | 283,941,308 | 7,377.5 MiB |

All three kept normal pressure and added no swap. These short headless checks
do not establish live GUI FPS or hour-scale stability.

Native ray-traced camera exports at 806,537 and 1,613,074 starting objects each
completed 120 GPU steps and produced 121 frames at 1920x1080 / 60 FPS. Every frame
decoded successfully, and first/last frame hashes differed. Each recording
exercised 610 host imports, all released by renderer shutdown. Peaks including
the encoder were 4,462.4 and 6,467.1 MiB respectively, with normal pressure and
no added swap. Export wall times were 24.60 and 40.30 seconds for approximately
two seconds of video; encoded FPS is not real-time rendering throughput.

The subsequent 2,419,611-object camera attempt reached warning system memory
pressure at a sampled 8,302.1 MiB. The guard stopped the owned test process group
with no added swap. Its recording is incomplete and does not count as a passed
export. Larger recording validation remains open. Probes, resource reports,
decoded-media metadata, and the two completed videos are under
`build-agent-tools/local-stability/host-import/`.

## Packed sensor state and random streams

Sensor state now uses a four-byte index per object and 56-byte payloads for
actual sensor cells and custom inactive records. Two immutable shared payloads
preserve the distinct CPU default and the all-zero state of energy-born free
cells. Comparison is bitwise, including signed zero and padding. Actual sensors
always receive private mutable slots, even when their initial values equal a
shared default. The dense compatibility getter still reconstructs one record per
object; normal shared scene views resolve the index without materializing it.

When sensors are enabled, their 16-byte random streams use the same private
slots. Surviving streams stay with the object during stable compaction; recycled
slots are seeded from the new object's identity. Constructors reserve private
slots before GPU writes, including births inside existing object capacity.
Unused reservations and exact inactive defaults are released afterward. Removed
private slots are recycled. Payload and index capacities grow independently,
with payload growth spare limited to 65,536 records. Storage retains its high
water mark, so a scene that previously needed many private records does not
immediately shrink after removal.

The full Mac build and all 47 requested CTest groups passed with API/shader
validation, including native rendering and all 572 captured CUDA reference
cases. New coverage checks custom inactive bits, both shared defaults,
compaction with unchanged random streams, recycled slots seeded for their new
identity, and repeated sensor births inside existing object capacity with
sensors enabled and disabled. The combined suite peaked at 6,368.1 MiB, with
normal memory pressure and no added swap.

A paired whole-worker check loaded the same world in the previous and packed
builds, then ran 16 real GPU steps with selection and cluster exports active.
Production operators and mutations stayed enabled; API/shader validation was
disabled equally for timing. The final-step Metal allocation was:

| Starting objects | Previous GPU allocation | Packed GPU allocation | Reduction |
| ---: | ---: | ---: | ---: |
| 806,537 | 1,837.92 MiB | 1,784.09 MiB | 53.83 MiB |
| 1,613,074 | 3,555.92 MiB | 3,452.52 MiB | 103.40 MiB |
| 2,419,611 | 5,269.64 MiB | 5,116.67 MiB | 152.97 MiB |

Sampled process peaks fell by 52.9, 99.9, and 146.2 MiB respectively. At the
largest size, packed sensor payload/index storage occupied 15.85 MiB and sensor
random streams 1.82 MiB. Whole-worker elapsed time fell from 1.706 to 1.684 s,
3.100 to 3.067 s, and 4.573 to 4.496 s respectively. These single pairs indicate
a small timing improvement, not a reliable speedup or live GUI FPS guarantee.
They run independent trajectories; parallel energy merging can change an energy
particle count between runs. All six runs kept normal pressure, added no swap,
and made no CPU energy fallback.

A separate same-snapshot check after eight GPU steps of the 806,537-object world
compared packed inspection against a dense sensor representation. All 37
inspection cases and 263,532 encoded bytes matched exactly. It peaked at
2,473.5 MiB with API/shader validation, normal pressure, and no added swap.

A subsequent 120.20-second whole-worker run started at 2,419,611 objects and
completed 367 GPU steps and 367 selected-cluster exports. Selection remained
active, with no full CPU scene refresh or CPU energy fallback. API/shader
validation stayed enabled. The sampled process peak was 7,010.4 MiB (6.85 GiB),
with normal pressure and no added swap under the 16 GiB ceiling. This short
headless run does not establish smooth GUI FPS or hour-scale stability.

Probes and reports are under
`build-agent-tools/local-stability/packed-sensors/`.

## GPU statistics reduction

The running worker now collects object counts, energy sums, first live cells per
creature, and active-genome color masks on Metal. It reads block and creature
summaries instead of scanning the full object, cell, signal, and genome-node
planes on the CPU. Summary buffers grow with current creature/genome table sizes
and the number of object/energy workgroups. Workgroups containing cells from one
creature combine their contributions before issuing device atomics.

Energy accumulation uses ten 32-bit integer words in units of 2^-149, enough
for the engine's binary32 energies and 32-bit entity counts. The CPU merges these
compact exact sums and rounds once to nearest-even binary64. This avoids ordinary
float reduction error. It does not reproduce every rounding step of the old
sequential double sum; the mathematically rounded result can differ by a few ULPs.
Negative/nonfinite computed energies and cell-energy components requiring CPU
handling retain the existing CPU collector. Raw subnormal non-cell and energy
particle values remain supported by the integer path. A zero cell ID invokes a
representative-only CPU scan to preserve the existing sentinel semantics.

Lineage metadata is completed on the CPU in first-live-object order, preserving
shared-genome attribution, signed creature metadata, representative tie-breaking,
mutation-rate calculation, sorted lineage output, and accumulated events.
This still reads creature/genome metadata; it is not fully GPU-resident lineage
aggregation. Extra compact summary buffers target speed and bandwidth; this
change does not claim a measured RAM reduction.

Six GPU energy fixtures cover rounding ties, sticky bits, block tails, large
carries, the binary32 exponent range, and subnormals. Their expected binary64
patterns are independently checked using exact rational arithmetic by
`python3 tools/check_metal_statistics_energy_reference.py`. Worker coverage also
includes homogeneous/mixed creature groups, dormant invalid genomes, invalid
live metadata, CPU energy fallback, births/deaths, shared genomes, and zero IDs.

A paired check advanced each source world by 16 real GPU steps with production
operators and mutations enabled. Both statistics collectors consumed each same
post-step GPU snapshot; call order alternated. API/shader validation was disabled
equally for timing. Counts, lineage metadata, and accumulated events matched
exactly. Energy differences from the old sequential sum were at most 1.06e-14
relative. Global and all lineage energy totals on each final snapshot separately
matched exact rational sums bit for bit.

| Starting objects | Mean previous collection | Mean GPU collection | Compact summary bytes read |
| ---: | ---: | ---: | ---: |
| 806,537 | 9.55 ms | 3.70 ms | 1,371,128 |
| 1,613,074 | 20.27 ms | 6.53 ms | 2,741,812 |
| 2,419,611 | 30.54 ms | 9.32 ms | 4,113,004 |

At the largest size this statistics phase was 3.28x faster. These are single
paired measurements of statistics during GPU simulation, not whole-app speedups
or live GUI FPS. Summary bytes exclude CPU creature/genome metadata reads and the
CPU-to-GPU creature/genome index mapping. All three kept normal memory pressure
and added no swap; no energy fallback occurred. Reports and independent probes
are under `build-agent-tools/local-stability/gpu-statistics/`.

The full Mac build and all 47 requested CTest groups passed, including the
572-case CUDA physics reference comparison and native rendering. A separate
prior-library whole-worker check at 806,537 objects included 16 GPU steps and
selected-cluster exports. Wall time fell from 1.784 s to 1.689 s (about 5.4%),
and median step/update time fell from 71.76 ms to 67.56 ms. This smaller
end-to-end gain reflects the remaining physics and selection work. Sampled
process peaks were similar; no whole-app memory saving is claimed here.

A subsequent 120.12-second whole-worker run started at 2,419,611 objects with
selection and exports active, plus API/shader validation. It completed 374 GPU
steps and 374 cluster exports, kept the direct selection throughout, and made
no full CPU scene refresh or CPU energy fallback. It peaked at 7,124.2 MiB
(6.96 GiB), with normal pressure and no added swap. This is a two-minute
headless stability check, not live GUI FPS or an hour-scale memory bound.

## Selective GPU inspection

Inspection of an evicted CPU object cache no longer rebuilds the whole world.
A read-only Metal kernel finds requested IDs and incoming neighbors, returning
an ordered index list. Its small result buffer grows and repeats the query if
necessary, including asymmetric graphs with unusually many incoming neighbors.
The CPU converts only those objects, their retained connections, requested
energy particles, and the creature/genome ancestry needed to reconstruct them.
It leaves the full object cache evicted. Queued inspection requests get access
between background physics batches, including when physics exceeds a TPS limit.
Requested memory-cell storage is copied and rebased locally, so validation does
not scan the global signal-entry pool. Overlapping selected source regions still
fail explicitly. GPU-updated energy-only worlds also use the selective reader.

The existing limit of 20 requested IDs, stop sentinel, duplicate handling,
immediate-neighbor semantics, connection-angle trimming, cell functions, custom
neural payloads, runtime state, and optional/signed metadata remain covered.
Tests also cover GPU-born mutated creatures, injector ancestry chains, complete
64-bit IDs, result-buffer growth, malformed graph ranges/targets, and subsequent
full readback. Inspection does not advance the simulation or change selection.
Metadata vectors are accessed by ID; the large byte comparison canonicalizes
creature/genome ordering before encoding.

A same-GPU-snapshot comparison after eight steps of the 806,537-object fixture
matched 37 inspection results against full readback, including 263,553 encoded
bytes. The full Mac build passed, as did all 45 Metal CTest groups, the interface
group, and 19 native rendering cases. The CUDA-reference comparison passed all
572 captured cases. Its first run reached a conservative 6 GiB test guard; the
remaining comparison passed alone at a 6,361.1 MiB peak under the approved
16 GiB ceiling, with normal pressure and no added swap. This reference corpus
does not establish complete CUDA/Metal equivalence.

A paired GPU check started with 806,537 objects and advanced 16 steps, inspecting
after each step. Both runs used the same input and enabled production operators;
API/shader validation was disabled for this timing comparison.

| Measurement | Previous full readback | Selective inspection |
| --- | ---: | ---: |
| Total time in 16 inspection calls | 14,496.1 ms | 27.3 ms |
| Median inspection call | 903.24 ms | 1.80 ms |
| Wall time for physics and inspection | 16.601 s | 1.255 s |
| Sampled peak process footprint | 2,977.5 MiB | 2,358.3 MiB |
| Full CPU scene refreshes during inspection | 16 | 0 |

The observed peak reduction was 619.2 MiB. Both kept normal memory pressure and
added no swap. These are short single comparisons, not general throughput or
bit-identical stochastic-trajectory guarantees. A separate guarded check with
2,419,611 starting objects, API/shader validation, 16 GPU steps, and 16 inspections
also completed. Inspection averaged 3.32 ms; process footprint peaked at
6,708.0 MiB (6.55 GiB), with normal pressure and no added swap.

A subsequent 120.15-second GPU run on that larger world completed 576 steps and
576 inspection calls without a full CPU scene refresh. Inspection averaged
2.96 ms. The sampled process peak was 6,876.5 MiB (6.72 GiB); pressure remained
normal and swap did not grow. Late-run samples before shutdown ranged
from 6,267.8 to 6,876.5 MiB, including transient peaks. This is a two-minute
inspection-stability check, not an hour-scale memory bound or live GUI benchmark.

Active selection now also uses compact shared fields, as described below.
Energy IDs are still copied as a compact list, and required genome ancestry is
decoded on the CPU. GPU statistics reduction, selection hit tests/reductions,
and longer large-world validation remain open.
Reports, independent prior-library probes, and the large exact comparison are
under `build-agent-tools/local-stability/selective-inspection/`.

## Compact active selection

Selecting an object no longer keeps a full CPU object description alive or
rebuilds it after each GPU update. Point, toggle, rectangle, cluster, retention,
and shallow-bound operations read IDs, positions, velocities, object types,
creature IDs, and indexed connections from shared Metal storage. Temporary
unwrapping storage scales with the selected subset. Energy ordering shares the
renderer helper and retains survivors before appending births.

Selected-data export reconstructs only selected objects, requested energies,
and required creature/genome ancestry. It retains direct-versus-cluster behavior,
connection-angle trimming, cell functions, neural payloads, and optional fields.
The existing facade still expands connected clusters when copying selected data;
ordinary updates only retain living selected IDs. Selection commands and exports
get access between background physics batches, including unattainable TPS limits.

The full Mac build and all 47 requested CTest groups passed: 45 Metal groups,
the interface group, and native rendering. The CUDA-reference comparison passed
all 572 captured cases. Selection coverage includes wrapped and reversed hits,
connected bounds, direct/cluster exports, births and deaths, energy-only scenes,
96-object exports with memory cells, and background access under an unattainable
TPS limit. A dedicated case checks inactive event-coordinate NaN payload bits.

After eight GPU steps on the 806,537-object fixture, 20 point/toggle/rectangle
and energy selection cases matched full readback, including 164,700 encoded
bytes across direct and cluster exports. Both wrapped and borderless shallow
bounds matched. Inactive event coordinates in the source can contain NaN;
the comparison verifies their raw payload bits before comparing the remaining
descriptor fields, then checks the unmodified encoded bytes exactly.

A paired GPU timing check used the same 806,537-object input and 16 physics
steps, with an active one-object selection and a nine-object connected export
after each step. Both runs kept production operators enabled; API/shader
validation was disabled equally for timing.

| Measurement | Previous retained CPU scene | Compact active selection |
| --- | ---: | ---: |
| Median physics/update call | 380.08 ms | 72.11 ms |
| Median selected-data query | 207.95 ms | 22.36 ms |
| Wall time for 16 steps and exports | 9.638 s | 1.803 s |
| Sampled peak process footprint | 2,800.6 MiB | 2,344.0 MiB |
| Full CPU scene refreshes | 16 | 0 |

The observed peak reduction was 456.6 MiB, with a 5.35x speedup for this check.
Both maintained normal memory pressure without added swap. These are short,
single comparisons, not general throughput, identical stochastic trajectories,
or live GUI FPS measurements.

A guarded follow-up with API/shader validation started at 1,613,074 objects.
The initial 16-step check passed at 4,632.2 MiB peak. A 120.38-second run then
completed 509 GPU steps and 509 cluster exports, averaging 37.67 ms per query,
with the direct selection active throughout and no full CPU scene refreshes.
It peaked at 5,068.6 MiB (4.95 GiB), with normal pressure and no added swap.

The first 2,419,611-object attempt stopped safely after four steps when system
pressure changed to warning. Its sampled peak was 6,735.3 MiB (6.58 GiB), and
swap did not grow. The approved 16 GiB process ceiling does not override the
system-pressure guard. That attempt is not a completed large-selection check.

After system headroom improved, the 2,419,611-object 16-step retry passed at
6,609.3 MiB peak. A separate 120.18-second run then completed 348 GPU steps and
348 cluster exports, averaging 52.10 ms per query. The direct selection remained
active throughout, and no full CPU scene refresh occurred. API/shader validation
remained enabled. Peak process footprint was 7,173.4 MiB (7.01 GiB), pressure
stayed normal, and swap did not grow. These are two-minute headless checks,
not long-duration GUI, FPS, or hour-scale memory guarantees.

Reports, prior-library timing probes, and the exact comparison are under
`build-agent-tools/local-stability/compact-selection/`.

This is a CPU traversal of shared GPU fields, not a GPU selection reduction.
Selecting or exporting an entire world still requires storage proportional to
that selection. Full saves and region queries remain separate full-readback paths.

## Save-time statistics scratch

Saving no longer clones the complete overall history and selected lineage sample
vectors before converting them to encoded timelines. It converts directly from
the original history, then moves unique temporary color timelines into the
deduplication result. The caller's history remains unchanged. Final timeline
columns still materialize in memory; this is not fully bounded history encoding.

Six independent before/after fixtures matched the previous serializer byte for
byte after decompression. They cover normal and borrowed saves, empty history,
duplicate and unique color timelines, and histories exceeding the existing
250-lineage save limit. The repeated-save regression also checks input history
preservation. Persister primitive/serialization, Metal worker, and CLI integration
groups passed with Metal API and shader validation.

A guarded 806,537-object GPU check advanced eight steps and saved successfully,
peaking at 3,124.8 MiB. Its output reloaded and saved again at zero steps, peaking
at 2,083.0 MiB. Both stayed at normal memory pressure and added no swap. These
checks establish save/reload correctness; they do not quantify the memory savings
of this change. Reports and byte-compatibility fixtures are under
`build-agent-tools/local-stability/save-scratch/`.

## Asynchronous geometry snapshots

The live Mac renderer's asynchronous transfer retains the extractor's final
geometry vectors through shared lifetime owners. It no longer allocates and
copies a second host snapshot. The consumer still copies into the mapped Vulkan
buffers before starting another transfer. Ordinary uploads from other producers
continue to own their input, including temporary stack data.

An extractor detaches its output storage when another snapshot retains it.
Reusing the same consumed destination releases the previous owners before
extraction, allowing its vector capacity to be reused. Retained snapshots survive
other destinations, scene changes, extractor reset, and destruction. A producer
that has no new geometry leaves its cached snapshot available; this matters for
TPS restrictions and unsuccessful nonblocking worker-lock attempts.

The full Mac build and five focused CTest groups passed with Metal API and shader
validation: interface, native rendering (19 cases), worker, geometry transfer,
and selection facade. Tests cover all ten geometry planes, lifetime isolation,
ordinary upload ownership, cached asynchronous frames, coloring modes, camera
changes, selection, and GPU births.

Guarded before/after checks started with 806,537 objects. Each advanced 16 GPU
steps and prepared full-world asynchronous geometry. GPU readback matched the
source snapshot at the first and last steps, checking about 95.9 million bytes
per run. Sampled peaks were 3,138.3 and 3,120.3 MiB. Separate native-lighting checks
used the actual asynchronous renderer, 1080p targets, camera pan/zoom, and a
10-TPS restriction. Both advanced 33 GPU steps; the new path rendered 176 frames
at a sampled peak of 3,587.9 MiB. All checks kept normal memory pressure and added
no swap.

These are short correctness checks. Concurrent compilation and validation were
enabled, so their timings do not establish a throughput improvement or sustained
60-FPS interaction. The small peak-footprint differences also do not measure the
entire removed allocation: loading and other retained workspace dominate these
peaks. Reports and independent prior-library probes are under
`build-agent-tools/local-stability/geometry-views/`.

## Visible outline smoothing

Outline smoothing now keeps positions for extracted vertices only. Offscreen
neighbors retain their original corrected positions, matching the previous
per-pass behavior. A compact source-index map is built only when culling leaves
gaps; an identity prefix needs no map. All smoothing passes, outline decisions,
and final vertex calculations remain unchanged.

An independent extractor compiled from the prior implementation matched
392,699,648 geometry bytes across eight GPU steps and 24 full-world, close-up,
and wrapped/shadow-grid views of resource 139. Detonation-record padding was
excluded. The full Mac build and five focused regression groups passed; an
additional regression covers visible-index gaps, empty views, and workspace reuse.

Private live GPU profiles started with 806,537 objects and drew roughly 5,400
visible objects. Median smoothing time fell from 10.49 ms to 0.194 ms per
extraction. Retained preparation-vector capacity fell from 142,242,784 to
129,497,216 bytes, about 12.16 MiB less. Both short runs advanced 32 GPU steps,
kept normal pressure, and added no swap. Their sampled process peaks were
3,141.1 and 3,164.3 MiB: the workspace reduction did not translate to a lower
sampled overall peak in these runs. These are phase measurements, not a general
live-FPS or whole-application speedup guarantee. The remaining gather and object
passes each took about 20--23 ms, so whole-world preparation remains a larger
target. Profiles and the independent comparison are in the same artifact folder.

## Rendering access during heavy physics

The background worker now hands completed GPU state to queued geometry requests
before starting another physics batch. Previously, when a step exceeded a TPS
restriction's interval, its expired timed wait could immediately reacquire the
simulation lock. Geometry requests repeatedly timed out, leaving the renderer
without fresh geometry even though physics and presentation continued.

An atomic request count and wait/notification provide the handoff without copying
the world. Scoped completion releases requests on success, exceptions, and lock
timeouts. A regression with a deliberately unattainable TPS restriction failed on
the previous worker with zero extracted objects and passes on the new worker.
Tests also cover concurrent requests, errors, subsequent physics progress, and
pause. The full Mac build and seven focused CTest groups passed with API/shader
validation, including preview, CLI, and native rendering.

A guarded live native-rendering check started with 2,419,611 objects, advanced
32 GPU steps, and presented 645 frames in 15.74 seconds while panning and zooming.
Actual extraction logs and acceleration-structure instrumentation confirmed
visible geometry, with up to 9,106 ray primitives. Its sampled process peak was
7,748.4 MiB (7.57 GiB), with normal pressure and no added swap. The preceding
starved-worker attempt produced no geometry and is not a successful rendering
benchmark, regardless of its presentation counter.

The successful check used API/shader validation and averaged about 41 presented
frames per second, with a 120.4 ms 95th-percentile frame time. Physics advanced
about 2.0 steps per second despite a 10-TPS restriction. This does not establish
smooth 60-FPS interaction or sustained large-world stability. Full-world gather
and object preparation still dominate close-up updates and remain GPU-porting
targets. Reports are under `build-agent-tools/local-stability/geometry-views/`.

## Readback correctness

Physics remains authoritative on the GPU. Statistics/history do not require a
complete `ContentDesc`. The worker marks its CPU description dirty after GPU
steps and refreshes it before a full-scene reader consumes it. Rendering reads
completed shared Metal planes directly while the worker holds its simulation
lock; it does not mark the CPU description current. History retains its
ten-timestep sampling boundaries; pause requests remain checked between steps.

A cell first observed after several GPU steps may belong to a creature whose
genome has already changed. Reconstructing its cell function from that current
genome can select the wrong node or exceed the new gene length. Full Metal
readback therefore initializes unseen cells from their live function, neural,
and constructor planes. Constructor branch counts occupy an existing reserved
word, preserving the cell-state layout size and physics calculations.

## Compact live rendering and statistics

Live geometry now uses a borrowed source containing only the fields that affect
rendering: positions, velocities, energies, colors, connection indices and
weights, creature/lineage IDs, events, activity, and selection. It uses the same
geometry extraction, smoothing, topology, culling, shadow-grid, and shading math
as the full-description path. Neural networks and genome descriptions are not
rebuilt to draw a frame. Static fluid-glow metadata stays in a small ID cache;
energy-particle draw order is retained across GPU compaction and births.

Statistics cache each creature's lineage accumulator and count its genome once
per creature, removing repeated per-cell map/hash lookups. Encounter order,
energy sums, representative-cell selection, signed metadata, and event totals
remain covered by the independent descriptor-based statistics collector.

A guarded comparison started from the same 806,537-object resource-139 fixture
and executed 32 real GPU steps. Both rendering-preparation runs used the same
optimized statistics collector; the baseline worker and geometry extractor were
compiled from the previously published commit.

| Measurement | Full CPU scene before rendering | Compact live source |
| --- | ---: | ---: |
| 32-step wall time including full-world geometry preparation | 20.624 s | 11.275 s |
| Sampled peak process footprint | 4,196.1 MiB | 4,165.7 MiB |

This is a single short comparison. It measures simulation and geometry
preparation into host buffers, excluding the graphics draw/presentation. It
shows a substantial preparation-speed improvement and only a small peak-memory
change; it does not establish smooth live FPS. CPU geometry work and on-demand
scene materialization still consume memory. The retained cold object cache was
subsequently addressed as described below.

In a separate 32-step headless comparison, the statistics work at the final
update fell from about 17 ms to 8.6 ms; wall time fell from 3.154 s to 2.730 s.
Both finished with 806,538 objects and 14,322 energy particles. These are short
GPU runs, not sustained throughput guarantees.

An independent geometry implementation from the published commit matched
392,699,648 bytes across all ten geometry planes, eight GPU steps, and 24 camera
views of the 806,537-object fixture. Padding bytes in detonation records were
excluded. Small GPU tests also cover all coloring modes, selection weights,
fluid glow including negative zero, events, activity, camera changes, newborn
cells, invalid planes/connections, and energy compaction ordering.

A private-window camera-flight check advanced 60 GPU timesteps and exported
61 frames at 1920 x 1080 / 60 FPS from a 215,379-object starting world. It
completed in 7.59 seconds and peaked at 3,519.2 MiB, including the encoder. A
window resize preserved the recording dimensions and framing. This is offline
60-FPS output, not live 60-FPS simulation. Large-run checks and this recording
kept normal memory pressure and added no swap. Correctness and recording checks
used Metal API and shader validation; timing comparisons disabled validation.
Reports are under `build-agent-tools/local-stability/statistics-cache/` and
`build-agent-tools/local-stability/larger-scenes/`.

## GPU-backed CPU object cache

Before stepping an unselected world, the Metal worker releases the cached
`ObjectDesc` array and its nested neural/function allocations. Live physics and
rendering continue from completed shared Metal planes. Creature/genome records,
energy descriptions/order, and compact non-GPU object metadata remain available.
The cache is reconstructed only when a full reader needs it. Selected worlds
retain the existing full-cache path. Direct inspection uses the selective path
described above.

The non-GPU metadata preserves fluid glow, including negative zero, and optional
sensor/reconnector cell-count bounds and constructor trigger intervals. An unset
bound and an explicit zero can share the same GPU encoding while differing in
the exported description. Keeping those small fields avoids silently changing
saved settings. Reconstruction requires complete live planes and an empty object
cache; it preserves the existing update-only API for other callers.

A same-GPU-snapshot check compared the complete encoded scene before and after
reconstruction. It matched 719,217,323 bytes for 806,537 uploaded objects and
719,219,934 bytes for 806,523 objects after eight real GPU steps. Metadata for
the latter reconstruction was captured before stepping, so the check includes
new births, removals, and genome/creature changes. Unit checks cover every cell
function, explicit-zero versus unset options, static objects, repeated saving,
inspection, selection, missing metadata/planes, and signed-zero fluid glow.

The 45-group Metal regression suite passed before the optional-field refinement;
the refinement passed the worker, geometry-transfer, selection-facade, scene, and
CLI integration groups, plus all 19 native rendering tests. The large exact-byte
checks above validate the final metadata representation.

A paired 806,537-object dense native recording advanced 60 GPU steps and exported
61 frames at 1080p/60 FPS. Sampled combined peaks fell from 5,771.2 to
5,124.0 MiB, about 647.2 MiB less. Retained object-array storage alone accounted
for 397,665,288 bytes (379.24 MiB), before nested allocations. Mean measured GPU
physics times were essentially unchanged at 82.77 and 82.83 ms; recording took
14.08 and 13.49 seconds. These short single comparisons used API/shader validation
and profiling and do not establish a general throughput gain.

The 1,613,074-object short native check completed at a sampled peak of
8,163.3 MiB. A 2,419,611-object short native check completed 60 GPU steps in
33.48 seconds, peaking at 11,519.5 MiB (11.25 GiB), with normal pressure and no
added swap. It traced up to 3,099 visible objects, 3,825 connections, and 1,176
triangles. This follows the earlier pressure-stopped attempt; it does not prove
that memory pressure is independent of other applications or longer runs.

A subsequent 2,419,611-object native run used normal app validation settings
(Metal debug/API and shader validation disabled), with profiling and all
simulation operators retained. It completed 600 real GPU steps in 272.13 seconds,
finishing with 2,419,080 objects. The 601-frame 1080p/60 FPS export decoded
successfully. Peak combined footprint was 12,511.7 MiB (12.22 GiB); pressure
stayed normal and no swap was added. The visible ray workload reached 3,126
objects, 3,836 connections, and 1,180 triangles, with 384 bottom-level builds /
828 updates and one top-level build / 1,211 updates. This is about 4.5 minutes
of wall time and a ten-second video, rather than sustained live 60 FPS or
hour-long acceptance. Reports and recordings are under
`build-agent-tools/local-stability/cpu-scene-retention/`.

## Multi-million-object camera-flight soak

The next guarded check started with 2,419,611 objects and completed 1,800 real
GPU timesteps over 801.72 seconds (13 minutes 22 seconds). It used native Metal
ray queries, normal app validation settings, and the original scene operators.
The camera panned and changed zoom from 8x to 12x and then 10x; a window resize
kept the export at 1920 x 1080. All 1,801 exported frames decoded successfully
at 60 FPS, making a 30.02-second video. This verifies processing over thirteen
minutes, rather than thirteen minutes of video or sustained live 60 FPS.

Peak combined ALIEN/encoder footprint was 12,437.1 MiB (12.15 GiB). Every system
pressure sample remained normal, and swap did not grow. From minutes five
through thirteen, the sampled footprint stayed between approximately 8.66 and
9.34 GiB. This bounded observation does not establish hour-long stability or
the same margin with additional memory-heavy applications.

| Streamed measurement | Initial | After 1,800 steps |
| --- | ---: | ---: |
| Total objects | 2,419,611 | 2,415,480 |
| Cell objects | 1,222,173 | 1,218,042 |
| Energy particles | 42,603 | 66,926 |
| Live lineages | 2,165 | 2,256 |

Statistics streamed to 31 summary snapshots and 68,854 per-lineage CSV records.
The physical-cell count and the sum of stored creature cell counts are distinct
measurements: the latter exceeded the former by 29 after 1,800 steps. Both
the CUDA and Metal injector paths reassign a target cell to a cloned creature
without decrementing the previous creature count. Statistics preserve that
existing metadata convention; the table above counts actual cell objects.
This source comparison identifies a mechanism for divergence, not a complete
event-by-event attribution of the long-run difference.
Internal energy is recorded separately from the external energy pool; the CSV
does not claim a complete energy-conservation audit. The native ray scene
reached 4,566 visible objects, 5,604 connections, and 1,724 triangles. It used
1,758 bottom-level builds / 1,854 updates and one top-level build / 3,611 updates.
The visible ray scene remains smaller than the global physics population.

The video, resource samples, statistics, summary JSON, and PNG/SVG analysis plot
are under `build-agent-tools/local-stability/cpu-scene-retention/`, with prefix
`native-2419k-camera-1800steps`.

The version used for this soak kept a 312-byte neural-network record per object,
about 720 MiB at the initial population before growth spare, including default
networks for non-cell objects. It also allocated temporary scratch/output
buffers during compaction. The following changes pack neural payloads and bound
that workspace. Other dense specialized planes, GPU geometry generation, and
active selection remain memory/throughput targets.

## Packed neural payloads

Each object now carries a four-byte neural-network index instead of a dense
312-byte payload. Slot zero is an immutable exact default. Non-default networks
have separate slots, including custom data on solids, fluids, and free cells.
Sharing compares all bytes, so a signed zero does not silently become positive
zero. Neural execution and rendering read the indexed payload without changing
weights, connection weights, activation functions, or shading calculations.

Constructors reserve private slots for their possible births. After GPU
completion, unsuccessful reservations return to a free list. Removal collects
only the removed objects' slot indices, and those private slots can be reused
by later births. Object compaction moves the four-byte indices while neural
payloads stay in place. Pool capacity follows its high-water demand with at
most 65,536 spare slots on growth, rather than total world object capacity;
uploading a different world releases the previous pool and free list.

Explicit `getNeuralNetworks()` calls still materialize one network per object.
Borrowed `SceneView` readers use `getNeuralNetwork(objectIndex)`, which supports
both indexed GPU storage and legacy dense input. Saving, object reconstruction,
and geometry extraction use that accessor; they do not expand the pool just to
read one cell. The uploaded CPU description and other dense state planes remain
separate memory costs.

A guarded 806,537-object real-scene readback check compared cached and
reconstructed descriptions from identical GPU snapshots. Their complete encoded
bytes matched: 719,217,323 bytes at upload and 719,220,060 bytes for 806,523
objects after eight GPU steps. The check used API/shader validation and the
launcher allocator policy, peaked at 3,406.5 MiB, kept normal pressure, and
added no swap. It validates readback from the same snapshots, not bit-identical
independent stochastic runs.

GPU regressions cover exact defaults and custom networks on every object type,
signed zero, malformed indices, neural arithmetic, object growth/removal, and
newborns overwriting recycled slots without changing surviving networks. The
existing scene, worker, and geometry tests cover owned upload, complete save
readback, selection, and reconstruction through the indexed view.
All 45 final Metal CTest groups passed with API/shader validation and the
launcher allocator policy, including saved CUDA reference capture/comparison.
The guarded suite peaked at 6,359.9 MiB, with normal pressure and no added swap.

A paired native dense-view recording used 806,537 starting objects, 60 actual
GPU steps, and 61 exported frames at 1080p/60 FPS. Both sides used
`MallocLargeCache=0`, disabled API/shader validation, and enabled profiling.

| Measurement | Dense neural plane | Packed neural pool |
| --- | ---: | ---: |
| Sampled combined process peak | 4,087.7 MiB | 3,814.8 MiB |
| Recording-phase wall time | 9.575 s | 9.264 s |
| Mean measured physics time | 67.60 ms | 62.32 ms |
| Retained neural payload/index buffers after growth | 259.48 MiB | 87.93 MiB |

The packed run retained a 284,351-slot payload buffer (84.61 MiB) and a
3.33 MiB object-index plane. Pool high-water count reached 227,620;
41 private slots were free at the end. All 61 frames from each export decoded successfully. The native scene had the same maximum
2,672 visible objects, 3,010 connections, and 690 triangles, with 23 bottom-level
builds / 109 updates in both runs. Both kept normal pressure and added no swap.
These are single short comparisons, not sustained throughput guarantees or
proof of identical independent stochastic trajectories. The 60-FPS value is
export cadence, not live simulation FPS. Reports are under
`build-agent-tools/local-stability/packed-neural/`.

All 19 native rendering tests passed with API/shader validation and the launcher
allocator policy, at a 791.5 MiB peak, with normal pressure and no added swap.

The following short scale check started with 1,613,074 objects and completed
60 native-recorded GPU steps in 17.43 seconds. Peak combined footprint was
5,871.1 MiB (5.73 GiB), with normal pressure and no added swap. It exported
61 frames at 1080p/60 FPS. This check uses the packed pool and launcher allocator
policy; it is not a matched old/new scale comparison or a sustained test.

The next check started with 2,419,611 objects and completed 60 native-recorded
GPU steps in 25.43 seconds. Peak combined footprint was 8,397.9 MiB (8.20 GiB),
with normal pressure and no added swap. It exported 61 frames at 1080p/60 FPS;
maximum ray geometry was 3,099 visible objects, 3,825 connections, and 1,176
triangles. Neural payload and index storage were 222.56 and 9.48 MiB after
capacity growth. This short result does not replace the longer camera-flight
acceptance check above or establish hour-long stability.
Both scaled exports decoded all 61 frames successfully.

### Sustained camera flight with packed storage

The subsequent check used commit `0386ad78c`, native ray queries, the same
2,419,611-object input and 8x/12x/10x camera flight as the earlier soak, and the
launcher allocator policy. It completed 1,800 GPU steps in 720.59 seconds
(12 minutes 1 second). All 1,801 frames of the 1080p/60 FPS export decoded,
producing a 30.02-second video. This verifies twelve minutes of processing,
not twelve minutes of video or live 60 FPS.

Peak combined footprint was 9,058.3 MiB (8.85 GiB), below the 16 GiB test
ceiling. Pressure stayed normal and swap did not increase. From minutes five
through twelve, samples ranged from 8.22 to 8.85 GiB, including brief peaks.
The previous build's same camera-flight check took 801.72 seconds and peaked
at 12.15 GiB. These runs occurred at different times and follow independent
stochastic trajectories; they are bounded observations, not general throughput
or backend-equivalence guarantees.

| Streamed measurement | Initial | After 1,800 steps |
| --- | ---: | ---: |
| Total objects | 2,419,611 | 2,415,552 |
| Cell objects | 1,222,173 | 1,218,114 |
| Energy particles | 42,603 | 67,004 |
| Lineages present | 2,165 | 2,263 |

The recording streamed 31 summary snapshots and 69,050 per-lineage records.
Sample boundaries, lineage counts/unique keys, and finite recorded energies
were checked. Stored creature cell totals exceeded physical cells by 32 at the
end; the existing injector metadata caveat above still applies. Internal energy
excludes the external pool, so this is not a full energy-conservation audit.
Native tracing used 1,767 bottom-level builds / 1,845 updates and one top-level
build / 3,611 updates. Maximum visible ray geometry was 4,566 objects, 5,604
connections, and 1,724 triangles; global physics population is larger.

The MP4, summary/per-lineage CSVs, resource trace, summary JSON, and inspected
PNG/SVG analysis plots use prefix `native-2419k-camera-1800steps` under
`build-agent-tools/local-stability/packed-neural/`. Hour-long stability and
matched NVIDIA quality remain unverified.

## macOS allocator retention

The Mac launchers default `MallocLargeCache=0` before starting ALIEN and its
children. An explicit caller value is preserved. On the tested macOS 26.5.1
system this reduces retention of freed allocator storage, which otherwise hid
some of the packed-payload savings in the process footprint. This is an
implementation-specific allocator option, not a change to physics or rendering.
Apple's [allocator implementation](https://github.com/apple-oss-distributions/libmalloc/blob/main/src/xzone_malloc/xzone_malloc.c)
reads this option during initialization; other OS versions need validation.
Use `MallocLargeCache=1` with either launcher to restore caching. For a direct
binary launch, pass `MallocLargeCache=0` explicitly to use the measured policy.
A diagnostic run with system-default caching retained more freed large heap
storage: its packed recording peaked at 5,194.1 MiB despite smaller live
Metal buffers. Process peak reductions therefore depend on the launch policy;
they are not established for direct launches with the system default.

## Bounded object compaction

Object removal now reuses one scratch allocation of at most 16 MiB for both
per-object planes and particle/connection compaction. It no longer allocates
whole-capacity replacement particle and connection arrays for each removal
step. Uploading a different world releases the retained scratch allocation.

The connection pass captures a source chunk before restoring its surviving
objects and connections. Stable survivor offsets and fixed six-connection
slots ensure that restoration cannot overwrite the next unread source chunk.
Connection index remapping, angle accumulation around removed neighbors, and
zeroed unused connection slots retain the previous behavior. GPU completion
still precedes publishing the new object count or exposing borrowed views.

The 270,000-object regression crosses both neural-plane and connection scratch
boundaries, with sparse and large-prefix removal patterns. It checks every
surviving object's identity, motion, energy, neural network/activity, connection
index/angle/distance, and unused slots. A subsequent removal consumes the entire
remaining cohort using the same retained scratch allocation.

All 45 Metal CTest groups passed with API and shader validation enabled,
including reference capture and comparison against the saved CUDA results.
The suite peaked at 6,375.5 MiB, with normal pressure and no added swap.

A paired native dense-view recording started with 806,537 objects and advanced
60 GPU steps while exporting 61 frames at 1080p/60 FPS. The baseline used the
published worker and 64 MiB scratch plus full particle/connection replacements;
the new path used the bounded shared scratch. With API/shader validation off
and profiling on, sampled combined peaks were 5,420.6 versus 4,691.5 MiB.
Recording phases took 11.29 versus 10.19 seconds, and mean measured physics
times were 76.72 versus 72.03 ms. Both runs kept normal pressure and added no
swap. All 61 frames from each export decoded successfully. All 19 native
rendering tests also passed with API/shader validation, normal pressure, and
no added swap. These are single short comparisons, not sustained performance
guarantees or proof of identical independent stochastic trajectories. A subsequent
2,419,611-object baseline attempt stopped on warning system memory pressure
before completing its first GPU step, at a sampled 7,618.7 MiB process peak.
Swap did not increase. No large paired result is claimed for this change. Reports are under
`build-agent-tools/local-stability/compaction-scratch/`.

## Shared emission scratch

Radiation, injection costs, attacker costs, muscle costs, and cell removal each
finish their proposal, scan, backflow, and commit operations before the next
emission producer starts. They now reuse one flags buffer, one proposal buffer,
and one backflow-index buffer. Each proposal kernel initializes its flags across
the dispatched object population. Metal compute encoders retain their sequential
ordering and tracked resource dependencies.

The buffers grow with object capacity, including transformation and constructor
births. Enabling backflow through a live settings update grows the shared index
buffer before it is used. Uploads prepare scratch when constructors can introduce
new function participants, even if no such participants exist initially.
Profiling reports the retained lengths as `metal_emission_scratch_profile` when
`ALIEN_METAL_PROFILE=1`.

Packed emission outputs remain separate until energy compaction consumes them;
early radiation also contributes to sensor density. Sharing those live outputs
would overwrite data still needed by later stages. Persistent random streams,
results, emitted particles, and the simulation operators are unchanged.

A GPU regression exercises all five emission kinds in the same timestep, with
an injected creature, a transformed newborn object, and a removed cell. It checks
the exact birth IDs, emitted costs, and total energy through subsequent live
backflow changes. The wider operator, constructor, mutation, settings, and CLI
tests provide coverage for growth and state reconstruction.

In the 806,537-object resource-139 world, instrumentation measured retained
emission scratch at 129,045,920 bytes before sharing and 25,809,184 bytes after
sharing: 123.07 MiB to 24.61 MiB, saving 98.45 MiB at upload. All five producers
and backflow were enabled. Eight-step GPU runs, including final save, sampled
process peaks of 4,235.8 and 4,123.8 MiB. Their simulation phases took 893 and
891 ms; this change targets memory, without a measured throughput improvement.
The shared scratch also grew correctly to 872,073 object slots during births.

A native dense-view recording of the same world advanced 60 GPU steps and
exported 61 frames at 1920 x 1080 / 60 FPS. Sampled process peaks, including the
encoder, fell from 5,926.9 to 5,802.1 MiB; elapsed recording times were 13.95 and
13.78 seconds. Both used 23 bottom-level builds / 109 updates and one top-level
build / 131 updates. These are short single comparisons, with normal timing and
allocation variation; they do not establish sustained live 60 FPS.

All 45 Metal CTest groups passed across guarded runs with API/shader validation,
including the saved CUDA-reference comparison. Its Python comparison needed a
higher process budget than the small GPU tests: the first run stopped at the
4 GiB guard, and the required capture/comparison pair passed under an 8 GiB guard.
Memory pressure stayed normal and no swap was added in these checks.

The large-world independent replays are not bit-identical. After eight steps,
both builds had 806,523 objects, 14,229 energy particles, and identical creature
and genome descriptions. An additional replay of the unchanged baseline also
diverged in per-object floating-point state, with comparable or larger maximum
position/velocity differences. The independent native videos measured 53.27 dB
decoded PSNR; this is a comparison of evolving simulations, not a pixel-equality
claim or a rendering-quality adjustment. Reports and videos are under
`build-agent-tools/local-stability/emission-scratch/`.

## Unified geometry buffers

On supported Apple integrated GPUs, the renderer now allocates geometry from a
memory type that is device-local, host-visible, and host-coherent. Uploads and
asynchronous snapshots write directly into the buffers used for vertex, index,
and storage reads. There is no second Vulkan staging allocation or subsequent
staging-to-device copy. Other automatic configurations retain the staged or
external-engine-interop paths. Explicit staged and direct modes support paired
correctness checks.

The frame renderer waits for its preceding frame before updating geometry;
offscreen pictures also wait for prior work. This ordering prevents host writes
from overwriting geometry still being read by the GPU. Submission and an
explicit host-write-to-geometry-read barrier make the mapped writes visible to
rendering. The allocation follows the [Vulkan unified-memory guidance](https://docs.vulkan.org/guide/latest/memory_allocation.html)
and [host-write synchronization rules](https://docs.vulkan.org/guide/latest/synchronization_examples.html).

A guarded check loaded the 806,537-object resource-139 world, advanced eight
real Metal GPU steps, and extracted 806,523 visible objects. Both allocation
modes consumed 97,608,720 bytes for their retained geometry buffers. The staged
mode required another 97,608,720 bytes; the direct mode required zero staging
bytes. That removes 93.09 MiB of duplicate allocation for this view. GPU copies
back to host verified 94,085,056 geometry bytes across both modes. The sampled
process peak, including the paired verification and readbacks, was 4,437.3 MiB;
pressure stayed normal and no swap was added.

All 17 rendering tests passed with Metal API/shader validation. Tests compare
staged and mapped triangle-rendering pixels exactly through updates, allocation
growth, clearing, and reuse, and verify all ten geometry planes through GPU
readback. A 215,379-object camera-flight recording exported 61 frames at
1920 x 1080 / 60 FPS and advanced 60 GPU timesteps. The staged and mapped runs
completed in 8.61 and 7.21 seconds, with sampled peaks of 3,497.9 and 3,392.1 MiB.
These are single short runs with ordinary timing/allocation variation; the
allocation figures above are the direct evidence of the removed duplication.
The independent recordings are not pixel-identical stochastic replays. A
window resize preserved the output dimensions, framing, and recording state.
Reports and videos are under `build-agent-tools/local-stability/unified-geometry/`.

CPU extraction and its working geometry remain. This allocation change is not
GPU geometry generation, Metal/Vulkan buffer interop, or native hardware ray
tracing.

## Native hardware ray tracing

An opt-in launcher now selects a verified, pinned experimental MoltenVK build
from [upstream PR #2771](https://github.com/KhronosGroup/MoltenVK/pull/2771).
The M5 Pro exposes hardware acceleration structures and ray queries through it,
allowing ALIEN's existing hardware renderer to run without replacing its shading
model. All 17 rendering tests and short 1080p/60 FPS moving/close-up exports
passed with Metal API/shader validation. After adding refit checks, all 19
rendering tests pass. A paired paused close-up flight measured
55.41 dB PSNR between the decoded compute and native recordings.

The native path used more memory in the initial short comparisons. Compatible
structures now refit after GPU completion; mask/count changes and shadows-only
views rebuild. A paired close-up export improved from 5.43 to 4.18 seconds with
identical decoded frames, but without a peak-memory reduction. This does not
establish large-world or hour-long performance. Setup, provenance, measurements, and remaining limits
are documented in [native Metal ray tracing](macos-native-ray-tracing.md).

A subsequent 806,537-object dense-view check advanced 600 GPU steps over
124.53 seconds, exporting 601 frames at 1080p/60 FPS. Native ray queries traced
up to 2,699 visible objects, 3,039 connections, and 690 triangles. It used
1,001 bottom-level updates and 1,211 top-level updates, peaking at 6,493.2 MiB
with normal pressure and no added swap. The world population differs from the
visible ray workload. This is two-minute validation, not million-object
hour-long acceptance.

With the shared emission scratch, native validation subsequently reached a
1,613,074-object world for 600 real GPU steps over 225.91 seconds. The 601-frame
1080p/60 FPS export decoded successfully; combined peak memory was 10.11 GiB,
pressure stayed normal, and swap did not grow. A 2,419,611-object short trial
then reached warning pressure at 11.31 GiB and the guard stopped it before the
16 GiB process ceiling. Larger native acceptance remains incomplete; increasing
the ceiling alone does not address system memory pressure.

## Disk-backed history

Undo and flashback snapshots stream the existing binary/Zstandard encoding into
temporary files instead of retaining complete compressed strings in RAM.
Serialization borrows the current CPU description. Compression buffers are
bounded independently of world size; only snapshot metadata stays in history.

Undo retains at most 20 states and 2 GiB of compressed payloads, evicting the
oldest states when either limit is reached. Flashback has a separate 2 GiB
limit. The writer checks its limit while streaming and reports write failures
before replacing an existing flashback. Eviction, clearing, and normal shutdown
remove owned files. These temporary snapshots are not persistent recovery saves.

Capturing a running world pauses it briefly, takes its content, timestep, and
parameters together, and resumes it. Restore decodes a snapshot before clearing
the current world; a failed read leaves the current world available. Decoding
still requires one complete CPU description.

A guarded GPU comparison started from the same 806,537-object resource-139
fixture. Each run advanced 21 real GPU steps, retained 20 undo states plus a
flashback, and successfully restored one undo state and the flashback.

| Sampled process footprint | Published in-memory history | Disk-backed history |
| --- | ---: | ---: |
| Overall peak, including restore | 6,404.5 MiB | 4,289.6 MiB |
| Peak while holding the complete history | 6,404.5 MiB | 3,981.8 MiB |

The observed overall peak reduction was 2.07 GiB. Both runs used Metal API and
shader validation, stayed at normal memory pressure, and added no system swap.
This single comparison includes allocator variation and measures history use,
not continuous simulation throughput.

A separate three-step GPU run on that large fixture streamed SHA-256 checks of
the complete serialized content before capture and after flashback restore. The
digests matched, including runtime descriptor bytes. This verifies restored
content, not identical future stochastic trajectories. A 215,379-object GPU
check also passed before the larger checks. Serialization/facade/CLI tests cover
the unchanged snapshot bytes, reusable restores, truncated/missing files,
output failures, size limits, and capture of a running world. Reports are under
`build-agent-tools/local-stability/disk-snapshots/`.

## Initial measurement

The same public-resource-139 fixture started with 806,537 objects. Eight GPU
steps produced 806,523 objects and 14,229 energy particles in each run.

| Measurement | Before | Specialized buffers | Buffers plus deferred readback |
| --- | ---: | ---: | ---: |
| Eight-step wall time | 2.949 s | 2.623 s | 0.766 s |
| Sampled peak process footprint | 4,121.6 MiB | 3,900.1 MiB | 3,826.0 MiB |
| Metal allocation at final step | 2,205.6 MiB | 2,009.1 MiB | 2,009.1 MiB |

These are single short runs, including ordinary timing variation, not a sustained
speedup guarantee. At the final step, host statistics/readback work fell from
about 220 ms to 17 ms. No biological functions were disabled. Memory pressure
remained normal and system swap did not increase.

After fixing deferred first-observation readback, a 60.10-second headless run
completed 703 GPU steps and saved a checkpoint containing 806,322 objects and
17,868 energy particles. Its sampled peak, including checkpoint saving, was
4,003.8 MiB (3.91 GiB). Saving took 6.09 seconds; the full CPU scene was
materialized once at that boundary. Pressure remained normal and swap did not
grow. This is a one-minute checkpoint result, not hour-long acceptance.
The saved checkpoint reloaded with the same timestep and object/energy counts.

Validation includes all 45 Metal CTest groups, including GPU reference capture
and CUDA/Metal comparison, plus worker, 16 rendering, and 23 video checks.
GPU checks use Metal API and shader validation. Specialized-buffer tests cover
sensor and emitting-cell births inside already reserved object capacity;
rendering transfer checks verify every plane through growth, emptying, and
shrinkage. Deferred readback checks cover births, deaths, history boundaries,
live selection, stored/reserved energy, and first-observed cells whose current
genome no longer describes their original node.

The updated app also exported 61 frames at 1920 x 1080 / 60 FPS from the
215,379-object lighting demo, advancing exactly 60 GPU steps. A window resize
kept the output dimensions fixed, all frames decoded, and the flight restored
the paused state and prior rendering synchronization. Recording took 14.06
seconds with a sampled 3,537.5 MiB process-group peak, normal pressure, and no
added swap. The existing lighting shaders were retained; this is an offline
recording check, not a live 60 FPS measurement or a matched NVIDIA comparison.

A 2,419,611-object attempt stopped on warning system memory pressure at a sampled
8.8 GiB process footprint, before completing its first update. It added no swap;
it is not a completed large-scene benchmark. Tests stop on elevated pressure or
more than 256 MiB added swap even below their process ceiling.

Local measurement logs and resource samples are under
`build-agent-tools/local-stability/sparse-functions/` and `larger-scenes/`.
See [video setup and quality scope](macos-video.md) for export details.
See [streamed headless runs](macos-long-runs.md) for statistics, checkpoints,
duration controls, and analysis commands.

The streaming path subsequently completed one- and two-minute headless GPU
runs on 806,537 starting objects, with 370 and 880 steps and three checkpoints
per run. Peak process footprint stayed about 4.65 GiB, with normal pressure and
no added swap. The two-minute output included 21,240 streamed lineage records;
a retained checkpoint reloaded and passed descriptor checksum restore checks.
Million-object sustained GUI and high-quality recording validation remains open.


## Incremental editing and streamed persistence

Creation, inspector changes, and genome injection now update the existing Metal
world. Creation uploads only the added objects and metadata; inspection replaces
one object's planes while retaining its connections; injection uploads one genome
and changes selected creatures' genome roots. Existing objects' random streams
and unrelated sensor detection tags are retained. Capacity growth still replaces
individual buffers, so these operations do not have a fixed total memory ceiling.
They no longer require a complete CPU object description and a second GPU world.

`readContentSource` exposes a synchronous, borrowed view of the live simulation.
Objects are converted in batches of 1,024, including connections to objects outside
the current batch. Normal GUI saves, CLI output and checkpoints, undo/flashback
capture, local loads, startup loads, cloud saves/downloads, and agent-triggered loads
use the streamed path on Metal. Statistics are borrowed while saving instead of
copying the history. The cloud HTTP interface still holds one compressed request
body in memory; it no longer requires an uncompressed CPU world on Metal. Existing portable simulation files and snapshot bytes remain
compatible with the non-streaming readers.

Loading decodes records to an owned disk spool. A replay validates IDs, metadata,
cell state, and all connection targets before replacing the live world. Upload
reserves object and specialized-function capacities once, then fills them in
batches and restores cross-batch connections. The old GPU world is released before
the replacement is allocated; a compressed disk snapshot permits recovery after
an unexpected upload failure. This trades disk space and extra sequential reads
for lower RAM peaks. Spools and rollback snapshots are removed when their owners
are released normally. Restore retains the serialized descriptor state; the existing
file formats do not capture every backend random generator, so identical future
stochastic trajectories are not guaranteed. Genomes, persistent metadata, and compact ID indices still
scale with world size; the implementation does not promise constant total RAM.

Genome mutation growth also copies and releases replacement planes individually,
rather than retaining every old plane until all growth copies and mutation work
finish. This changes allocation lifetime, without disabling mutation operators.

Guarded checks on the M5 Pro with 24 GiB memory use Metal API and shader validation:

| Starting objects | Operations | Sampled process peak |
| --- | --- | ---: |
| 215,379 | Common and complex edits, save, restore, eight GPU steps | 1,448.7 MiB |
| 806,537 | Common and complex edits, save, restore, eight GPU steps | 2,418.1 MiB |
| 2,419,611 | Common and complex edits, save, restore, eight GPU steps | 6,410.9 MiB |

The earlier 806,537-object editing-only check peaked at 3,208.0 MiB; the new check
includes an additional save/restore cycle and two further GPU steps. These are
single composite runs, not isolated kernel or sustained TPS benchmarks. All three
stayed at normal system pressure and added no swap. The 806,537-object complex
editing sequence took 192.3 ms in this check, compared with 4,274.5 ms previously;
this includes inspector, injection, and creation rather than a live GUI FPS test.

Focused regressions cover unchanged file bytes, old/new readers, downloaded
simulation bytes, snapshot limits and truncation, connections across the 1,024-
object boundary, large-world positions, metadata growth, reusable undo/flashback,
recovery after an injected upload failure, and unaffected sensor caches. Local
reports use the `streamed-*` prefix under
`build-agent-tools/mac-package-validation/`. Larger-scene and complete-suite
results are recorded after their checks finish; these short runs do not certify
hour-long operation or CUDA/Metal stochastic equivalence.

The 2,419,611-object check saved and restored 2,419,608 objects plus 42,379 energy
particles, then completed two further GPU steps. The composite run took 336.9
seconds, including disk replay and validation; this is not 336.9 seconds of
continuous simulation. Its common edits took 774.5 ms and its inspector/injection/
creation sequence took 428.7 ms. An earlier attempt stopped on warning pressure
at 5,979.4 MiB during growth, without added swap. The successful retry used the
sequential genome-growth change and ran without a concurrent Mac build, so the
difference cannot be attributed solely to the code change. The 16 GiB process
ceiling never overrides the system-pressure or swap guards.


Final regression checks cover all 58 Mac CTest groups: the full run found only
a CLI missing-input diagnostic regression, and the corrected CLI plus six other
affected groups passed afterward. The focused editor suite now contains 49
checks, including the 27 unchanged upstream editing cases. The full capture and
saved-CUDA-reference comparison passed, as did rendering and video checks.
The final affected runs also cover streamed cloud encoding with nonempty history.

The same source files were rebuilt on `apache_proxy` using its NVIDIA RTX 4500
Ada GPU. There, 2,294 engine tests, 19 interface tests, 203 persistence tests,
and 42 MCP tests passed. Two parameterized energy cases were skipped; the engine
suite also retains two disabled cases and persistence retains one disabled case.
The source hashes matched the Mac worktree. These results establish regression
coverage, not long-duration CUDA/Metal biological equivalence.


An additional offline cloud-format check on 806,537 starting objects saved
806,525 objects and 14,210 energy particles, restored the encoded world, and
continued for two further GPU steps. Streamed 64-bit checksums of every object,
energy, creature, and genome record matched before encoding, after decoding,
and after GPU restore. It peaked at 2,433.9 MiB with normal pressure and no added
swap. This validates the cloud codec without publishing a resource; reports use
`streamed-806k-cloud-checksum`.


## Bounded genome growth headroom

Genome metadata buffers now reserve a small amount of reusable capacity when
mutation is enabled. Each plane reserves one eighth of its element count, with
a minimum of 32 extra elements and a maximum of 32 MiB of spare storage. Empty
planes keep their required binding size. Validation-only staging worlds disable
the reserve. Live counts, exported data, mutation allocation limits, and random
streams do not include the spare capacity.

Small mutation batches can therefore reuse the existing buffers instead of
repeatedly replacing and copying the large genome-node table. A plane grows only
when the required elements exceed its current capacity, and replacement still
copies and releases one plane at a time. This reduces allocation frequency; it
does not make an evolving world's total memory constant or eliminate a future
replacement peak when the reserve is exhausted.

A regression compares exact-capacity and reserved worlds after each of eight
GPU steps for three genome sizes, including memory signal entries and active
mutations. All scene descriptions must remain equal. The small-genome case also
checks that the original node buffer survives the mutation batches.

All 58 Mac CTest groups passed with Metal API and shader validation, normal
pressure, and no added swap. A subsequent 2,419,611-object CLI check completed
eight GPU steps and saved its result, peaking at 5,777.2 MiB. The first mutation
batch requested three new genomes and reported `growth_mib=0`; the old allocation
path replaced about 581 MiB across its genome planes at that batch. This short
check validates reuse and the save path, not sustained memory or GUI throughput.
Reports use the `genome-reserve-*` prefix under
`build-agent-tools/mac-package-validation/`.

The next guarded run completed a five-minute simulation loop (300.21 s,
820 GPU steps), saved its final 2,413,145-object world, and wrote one periodic
checkpoint. Its ten statistics samples and end marker were complete. All 136
mutation batches reused existing genome storage. Peak footprint was 6,145.5 MiB,
pressure stayed normal, and no swap was added. The preceding run without this
reserve stopped on pressure after 706 steps during a genome-buffer replacement;
the different stopping points are not a matched throughput comparison.

A separate native-lighting check then rendered fifteen 1920 x 1080 frames while
advancing fifteen GPU steps in the 2,419,611-object world. It alternated full,
4x, and 16x views and peaked at 7,750.0 MiB, with normal pressure and no added
swap. All three initial matched PNGs were byte-identical to the earlier capture.
Full-world picture rendering still took about 1.85 seconds per sampled frame;
the check includes pixel readback and does not establish live 60 FPS. Both checks
retained API/shader validation and the original simulation operators.

The native camera recorder subsequently completed 3,600 GPU steps in 1,708.18 s
(28 minutes 28 seconds of recording-loop wall time). The 2,419,611-object starting
world ended with 2,372,290 objects and 91,735 energy particles. All 3,601 encoded
frames decoded at 1920 x 1080 / 60 FPS, producing 60.02 seconds of video. Its
final simulation checkpoint also saved successfully. The camera panned and
zoomed, and the test resized its window during recording while keeping the
export resolution fixed.

Combined footprint peaked at 7,603.3 MiB (7.43 GiB), pressure stayed normal, and
swap did not increase. Of 600 mutation batches, only one needed genome-plane
growth (16.85 MiB); the large node table retained its initial reserved allocation.
All imported geometry ownership was released at shutdown. API/shader validation
remained enabled. The dense camera view traced at most 3,080 spheres, 3,807
connections, and 1,171 triangles while the complete world continued simulating;
this is not millions of simultaneously visible ray-traced primitives or live
60 FPS. Evidence uses `genome-reserve-native-long-encoder-2420k`, with the video
and checkpoint under `build-agent-tools/local-stability/genome-reserve/`.

An experimental import limit of 4,096 objects with a 16 MiB estimated genome
payload budget reduced the large world's upload batches from 2,363 to 1,176.
The first GPU step nevertheless arrived at 142.78 s versus 129.05 s, and peak
footprint rose from 5,777.2 to 5,927.8 MiB. This single comparison did not
establish a speedup, so the experiment was discarded and import retained its
1,024-object batches. Reports use `adaptive-import-*`; those reports do not
describe the retained implementation.

## Borrowed topology and compact geometry workspace

Metal geometry extraction now borrows the live, strided connection table while
holding the simulation lock. It copies only the visible solid rows that benefit
from repeated outline traversal into a compact 32-bit cache. Other backends and
sources without the borrowed view retain an indexed fallback. Every live target
is still checked before topology generation; malformed record strides and ranges
are rejected. Borrowed simulation storage never escapes into a completed render
snapshot.

Vertex emission now consumes visible fields directly during object gathering,
removing the separate world-sized visible-detail array. Activity history uses a
flat integer-key table and a single lookup per cell. Solid smoothing keeps two
position arrays only for eligible visible solids, retaining the original four
passes, bend rules, and maximum displacement. Nonmoving and offscreen objects
keep their original positions. The compact topology header is 64 bytes per
object, down from 72 bytes. These changes preserve simulation operators and the
rendering/shading model; geometry processing is still on the CPU.

A guarded native-ray-query check on the same 806,537-object world rendered 15
960 x 540 offscreen frames and advanced 15 real Metal physics steps. It cycled
through full-world, 4x, and 16x camera views. Three matched PNGs were byte-for-byte
identical before and after the change. API and shader validation were enabled.

| View | Prior median extraction | Compact workspace | Prior median full render | Compact workspace |
| --- | ---: | ---: | ---: | ---: |
| Full world | 304.02 ms | 217.94 ms | 727.61 ms | 639.84 ms |
| 4x | 69.23 ms | 52.55 ms | 213.58 ms | 190.23 ms |
| 16x | 53.21 ms | 36.21 ms | 140.92 ms | 123.31 ms |

Medians exclude the first three frames and use four samples per view. Sampled
process peak fell from 3,659.5 to 3,510.5 MiB (149.0 MiB); both runs stayed at
normal memory pressure and added no swap. This is a short composite GPU-rendering
check, including offscreen pixel readback, rather than a live desktop FPS or
sustained throughput guarantee. An intermediate version that borrowed all solid
rows without a compact traversal cache reduced memory but slowed geometry; that
version was replaced before publication.

The profiling switch `ALIEN_GEOMETRY_PROFILE=1` reports extraction phases and
workspace capacities. After vertex emission was merged into gathering, compare
the sum of gather and vertex time across revisions; total time remains directly
comparable. Reports and PNGs use the `geometry-borrow-*` and
`geometry-solid-cache-*` prefixes under
`build-agent-tools/mac-package-validation/`.

Five affected Mac CTest groups passed, covering geometry, extraction lifetime,
worker behavior, facade behavior, and rendering. New cases compare borrowed and
fallback topology, retain snapshots while source connections change, and reject
malformed shared records. The seven shared geometry-transfer cases also passed
against actual CUDA geometry on `apache_proxy`, including solid smoothing,
periodic boundaries, colors, selection/events, shadows, and activity history;
19 engine-interface checks passed there as well.

A separate 2,419,611-object native-driver attempt rendered four 1920 x 1080 frames
and advanced at least three GPU steps before warning system pressure stopped the owned
process. The sampled peak was 6,333.1 MiB and system swap did not increase.
Pressure returned to normal afterward. This does not establish sustained
large-world GUI stability. Further GPU geometry generation and longer runs remain
open; the system-pressure guard takes precedence over the 16 GiB ceiling.
