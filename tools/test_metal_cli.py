"""Exercise the production Metal CLI using native simulation files."""

import argparse
from pathlib import Path
import subprocess
import tempfile


def run(*args, expected=0):
    result = subprocess.run(args, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    print(result.stdout, end="")
    if result.returncode != expected:
        raise AssertionError(f"Command {args[0]} returned {result.returncode}, expected {expected}")
    return result.stdout


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("cli", type=Path)
    parser.add_argument("fixture", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="alien-metal-cli-") as directory:
        directory = Path(directory)
        source = directory / "input.sim"
        zero = directory / "zero.sim"
        first = directory / "first.sim"
        resumed = directory / "resumed.sim"
        continuous = directory / "continuous.sim"
        run(str(args.fixture), "write", str(source))

        def simulate(input_file, output_file, steps):
            run(str(args.cli), "-i", str(input_file), "-o", str(output_file), "-t", str(steps), "--plain", "--no-count-as-active")
            run(str(args.fixture), "verify", str(input_file), str(output_file), str(steps))

        simulate(source, zero, 0)
        simulate(source, first, 12)
        simulate(first, resumed, 8)
        simulate(source, continuous, 20)
        run(str(args.fixture), "compare", str(resumed), str(continuous))
        output = run(str(args.cli), "-i", str(directory / "missing.sim"), "-o", str(directory / "invalid.sim"),
                     "-t", "1", "--plain", "--no-count-as-active", expected=1)
        if "Could not read" not in output and "Could not load" not in output:
            raise AssertionError("Missing input did not produce a clear loading error")
        debug = run(str(args.cli), "-i", str(source), "-o", str(directory / "debug.sim"), "-t", "1",
                    "--debug", "--plain", "--no-count-as-active", expected=1)
        if "does not yet implement GPU debug profiling" not in debug:
            raise AssertionError("Unsupported profiling was not rejected explicitly")
    print("Metal CLI load, step, save, resume, and error checks passed")


if __name__ == "__main__":
    main()
