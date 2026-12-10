import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from time import perf_counter

from tests import TESTS

ROOT = Path(__file__).parent.parent
RUNS_PER_TEST = 3


def array_str(lst):
    return ", ".join(map(str, lst))


def run_test(
    *,
    MAX_LENGTH,
    MAX_CACHE_LENGTH,
    INPUTS,
    TARGETS,
    BEST_SOLUTION,
    MAX_LITERAL=10,
    INITIAL_X=(),
    INITIAL_Y=(),
):
    settings = f"""#define MAX_LENGTH {MAX_LENGTH}
#define MAX_CACHE_LENGTH {MAX_CACHE_LENGTH}
#define MAX_LITERAL {MAX_LITERAL}
static constexpr int64_t INPUTS[] = {{{array_str(INPUTS)}}};
static constexpr int64_t TARGETS[] = {{{array_str(TARGETS)}}};
static constexpr std::array<int64_t, {len(INITIAL_X)}> initial_x = {{{array_str(INITIAL_X)}}};
static constexpr std::array<int64_t, {len(INITIAL_Y)}> initial_y = {{{array_str(INITIAL_Y)}}};
"""

    status = (
        "Mapping on ",
        "Searching expressions ",
        "Factorization enabled ",
        "Length ",
    )
    expected_length = len(BEST_SOLUTION)
    elapsed = 0.0
    passed = True

    # Build in a temporary copy and replace the marked settings block
    with TemporaryDirectory() as tmp:
        build = Path(tmp)
        shutil.copytree(ROOT / "src", build / "src")
        shutil.copyfile(ROOT / "Makefile", build / "Makefile")
        shutil.copyfile(ROOT / "params.h", build / "params.h")

        params = build / "params.h"
        before, rest = params.read_text().split("// BEGIN PROFILE SETTINGS\n", 1)
        _, after = rest.split("// END PROFILE SETTINGS\n", 1)
        params.write_text(before + settings + after, encoding="utf-8")

        # Build
        subprocess.run(
            ["make", "-s"],
            cwd=build,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=True,
        )

        # Test
        for _ in range(RUNS_PER_TEST):
            start = perf_counter()
            result = subprocess.run(
                [str(build / ("attax.exe" if os.name == "nt" else "attax"))],
                cwd=build,
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
            )
            elapsed += perf_counter() - start

            solutions = [
                line
                for line in result.stdout.splitlines()
                if line and not line.startswith(status) and " ops enabled, " not in line
            ]

            is_shorter = any(len(solution) < expected_length for solution in solutions)
            if result.returncode or (BEST_SOLUTION not in solutions) or is_shorter:
                passed = False

    return elapsed / RUNS_PER_TEST, passed


def main():
    total = 0.0
    total_passed = 0
    for name, settings in TESTS.items():
        print(f"{name} ", end="", flush=True)
        try:
            average, passed = run_test(**settings)
        except subprocess.CalledProcessError as error:
            print(f"FAIL ({error})")
            continue
        total += average
        total_passed += passed
        print(f"{average:.3f} s" + (" (FAIL)" if not passed else ""))

    print(f"Total {total:.3f} s")
    print(f"{total_passed}/{len(TESTS)} passed")


if __name__ == "__main__":
    main()
