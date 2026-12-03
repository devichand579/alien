# macOS scale and memory optimization

This work preserves the simulation operators and the existing rendering shaders.
The target remains millions of objects, long runs, and high-quality camera-flight
exports on a 24 GiB Apple Silicon Mac. Short headless results do not establish
smooth large-world GUI rendering or hour-long stability.

## Implementation status

| Area | Implemented | Remaining |
| --- | --- | --- |
| Simulation readback | Statistics scan shared Metal planes directly. Full descriptions are materialized on demand for rendering, saving, inspection, and selection. | GPU statistics reduction, selective inspection, and geometry extraction without a full CPU description. Active selections still refresh the description after each update. |
| Specialized storage | Sensor detection and packed attacker, muscle, and injector outputs grow by participant counts, including births that fit existing object capacity. | Audit dense function proposals, result planes, and neural storage; preserve their per-object indexing until it is explicitly redesigned. |
| Rendering transfers | Asynchronous snapshots download directly into mapped Vulkan staging memory, removing an intermediate vector and copy for each plane. | Direct shared GPU geometry and removal of the remaining staging-to-device transfer. |
| Hardware lighting | Experimental compute traversal reuses the existing lighting shaders. | Native Metal acceleration structures and hardware ray tracing, with matched image and frame-time comparisons. |
| History and checkpoints | Undo and flashback stream compressed borrowed scene data to temporary files. Undo retains at most 20 states / 2 GiB, with a separate 2 GiB flashback limit. | Restore still materializes a decoded world; larger GUI and long-duration checkpoint validation remain. |
| Recording and analysis | Video queues at most four frames. The CLI streams per-lineage statistics and one checkpoint at a time, with bounded checkpoint retention and a streaming CSV reader. | Longer million-object validation, GUI recording stress, and reducing statistics-encoding scratch allocations. |

## Readback correctness

Physics remains authoritative on the GPU. Statistics/history do not require a
complete `ContentDesc`. The worker marks its CPU description dirty after GPU
steps and refreshes it before any reader consumes it. History retains its
ten-timestep sampling boundaries; pause requests remain checked between steps.

A cell first observed after several GPU steps may belong to a creature whose
genome has already changed. Reconstructing its cell function from that current
genome can select the wrong node or exceed the new gene length. Full Metal
readback therefore initializes unseen cells from their live function, neural,
and constructor planes. Constructor branch counts occupy an existing reserved
word, preserving the cell-state layout size and physics calculations.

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
