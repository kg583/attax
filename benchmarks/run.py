import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from time import perf_counter

from tests import TESTS

ROOT = Path(__file__).parent.parent
RUNS_PER_TEST = 3


def run_test(*, BEST_SOLUTION, **kwargs):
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
        contents = params.read_text()
        for k, v in kwargs.items():
            if isinstance(v, list):
                values = ", ".join(map(str, v))
                contents = re.sub(
                    r"^(static constexpr auto %s = Array\()[^;]*(\);)" % k,
                    r"\1 %s \2;" % values,
                    contents,
                    flags=re.MULTILINE,
                )

            contents = re.sub(
                r"^(#define) (%s) .*$" % k,
                r"\1 \2 %s" % v,
                contents,
                flags=re.MULTILINE,
            )

        for disable in kwargs.get("DISABLE", []):
            contents = re.sub(
                r'(?=Op.*"%s")' % re.escape(disable), "// ", contents, count=1
            )

        params.write_text(contents, encoding="utf-8")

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
                for line in result.stdout.split("\n\n")[-1].splitlines()
                if line and not line.startswith("Length ")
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
