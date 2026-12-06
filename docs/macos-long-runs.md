# Streamed headless runs on macOS

The CLI can record statistics and periodic simulation checkpoints while the
physics runs on Metal. Outputs go to disk as the run advances. Video recording
remains available through the GUI's camera-flight recorder; see
[video recording](macos-video.md).

## Run an experiment

From the repository root, after building `build-agent-macos`:

```sh
python3 tools/run_macos_guarded.py --max-memory-gib 16 \
  ./build-agent-macos/alien-cli \
  -i /absolute/path/input.sim \
  -o /absolute/path/final.sim \
  --duration-seconds 900 \
  --record-dir /absolute/path/new-recording-directory \
  --stats-every 100 \
  --checkpoint-every 500 \
  --keep-checkpoints 20 \
  --plain --no-count-as-active
```

This requests a 15-minute simulation loop. Loading and the final save take
additional time. Duration is checked between GPU batches; a batch or checkpoint
write can extend it. `-t N` can also limit the number of steps; when both limits
are supplied, the first limit reached stops the loop. Q or Ctrl+C also requests
a stop followed by the final save.

The recording directory must be new. The final output may be a separate file
or a non-reserved filename inside that directory. The recording reserves
`statistics.jsonl` and the `checkpoints/` directory. Existing recordings are
preserved; resume a checkpoint into a new recording directory. Output collision
checks also account for case-insensitive filenames and symbolic-link aliases.

Intervals count simulated steps relative to the start of this run, independent
of display FPS or wall-clock TPS:

- `--stats-every N`: sample every N steps; default 100. The initial and final
  states are also sampled.
- `--checkpoint-every N`: save every N steps. Periodic checkpoints are disabled
  unless this option is provided.
- `--keep-checkpoints N`: retain the latest N periodic files, from 1 to 1000;
  default 3. Increase this when you need older worlds for analysis.
- `--duration-seconds N`: limit the simulation loop's wall-clock duration.

The guard watches its own processes and stops them on elevated system memory
pressure, more than 256 MiB added swap, or the configured process footprint.
A forced stop may prevent the final save. The most recent completed periodic
checkpoint remains useful. This command is an example configuration, not proof
that every million-object world can finish 15 minutes within that budget.

The Mac guard defaults `MallocLargeCache=0` for its child processes before they
start. This reduces retention of freed allocator storage on the tested macOS
26.5.1 system. An explicit caller value is preserved; use
`MallocLargeCache=1 python3 tools/run_macos_guarded.py ...` to restore caching.
Direct binary launches retain the caller's allocator policy. Current
measurements and the OS-specific scope are in
[scale and memory optimization](macos-optimization.md#packed-neural-payloads).

## Output and analysis

`statistics.jsonl` includes device/version/world metadata, exact sampled
timesteps, elapsed wall time, object counts and energy, and per-lineage raw
statistics. Each lineage occupies a separate record. A `sampleEnd` record marks
the completion of a sample, allowing a reader to retain complete samples after
an interrupted write. The timestep size is included in the header; simulated
time uses engine integration units, independently of wall time.

Summarize a recording and create a new CSV file:

```sh
python3 tools/summarize_recording.py \
  /absolute/path/new-recording-directory/statistics.jsonl \
  --csv /absolute/path/samples.csv
```

The reader processes one record at a time and keeps only the current sample's
aggregate and the first/last complete samples. It reports an incomplete tail
and omits unfinished samples from the CSV. CSV output is exclusive: an existing
file is preserved. The original JSONL retains the individual lineage data;
the CSV contains world-level aggregates. Mutation, attack, and muscle totals in
the CSV are explicitly totals over the currently active lineages.

An `end` record marks completion of the simulation loop. The CLI writes `-o`
afterward, so check its exit status to confirm that final save succeeded.

Periodic files are ordinary `.sim` files. Open one in ALIEN to inspect it or
record a camera flight, or use it as `-i` for a new headless run. Checkpoint
filenames include their absolute simulation timestep. Files are published after
the compressed write closes successfully; retention removes older completed
files only after the new file is published. A forced stop can leave a `.pending`
file, which is not a completed checkpoint.

## Memory and validation scope

Statistics and checkpoints are synchronous with stepping. Slow output applies
backpressure instead of queuing more worlds in memory. Statistics are streamed
per lineage, and one checkpoint is written at a time. Checkpoints stream 1,024-object batches from the live GPU world and borrow the
statistics history. The serializer still constructs temporary statistics
timelines, and persistent genome metadata scales with the scene. Compression,
metadata refresh, and statistics encoding can therefore raise the process peak;
checkpoints no longer require a full CPU object description.

GPU integration checks cover exact intervals, checkpoint retention and resume,
duration and zero-step runs, output collisions, invalid arguments, overflow,
interrupted analysis input, and an injected checkpoint-write failure that keeps
the previous completed checkpoint. They also verify the existing file bytes
when scene data and statistics are borrowed separately.

These checks do not establish hour-long stability, live high-quality GUI FPS,
or native Metal hardware ray tracing. Current measurements and remaining work
are tracked in [scale and memory optimization](macos-optimization.md).

On the M5 Pro, guarded runs of the same 806,537-object resource-139 world
completed 60.08 and 120.01 seconds of simulation-loop time, advancing 370 and
880 GPU steps respectively. Each wrote three periodic checkpoints and retained
the latest two. Sampled process peaks were 4,761.1 and 4,757.7 MiB (about
4.65 GiB), including the final save. Both used Metal API/shader validation,
stayed at normal memory pressure, and added no swap. Checkpoint intervals were
100 and 250 steps; these are output-enabled checks, not a pure TPS comparison.

The two-minute JSONL contained 10 complete samples and 21,240 lineage records.
Streaming CSV analysis verified the sample boundaries and completion marker.
A retained checkpoint containing 806,395 objects reloaded onto Metal, advanced
three GPU steps, and restored its captured content with matching serialized
SHA-256 digests. This verifies checkpoint loading and descriptor restore;
future stochastic trajectories are not guaranteed to replay identically.
Reports and outputs are under
`build-agent-tools/local-stability/streamed-runs/`.
