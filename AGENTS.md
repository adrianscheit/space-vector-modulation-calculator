# AGENTS.md

Guidance for coding agents working in this repository.

## Project summary

Small C++17 command-line calculator for space-vector modulation (SVPWM). For a
set of uniformly spaced electrical angles over `[0, 2*pi)` it computes the
three-phase sine references and three normalized phase-A duties
(`pwm_min_shift`, `pwm_max_shift`, `pwm_centered`), then writes:

- a CSV table with all intermediates (`result.csv` by default), and
- a C source fragment with an 8-bit lookup table (`result0.c` by default).

There are no third-party dependencies. See `README.md` for the formulas and
output format details.

## Build, test, and run

CMake is the primary build system; CMake 3.16+ and a C++17 compiler are needed.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/svm-calculator --help
```

Convenience targets (CMake wrappers):

```sh
make build
make test
make run ARGS="--resolution 64 --output-dir out"
```

`./run.sh [args...]` builds with CMake when available and otherwise falls back
to a direct `g++`/`$CXX` compile, then runs the calculator.

Direct compile without CMake (also useful for a quick compile check):

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
    -Wsign-conversion -Iinclude src/svm.cpp src/cli.cpp src/main.cpp \
    -o build/svm-calculator
```

Direct unit-test compile:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
    -Wsign-conversion -Iinclude src/svm.cpp src/cli.cpp tests/test_svm.cpp \
    -o build/svm-tests
./build/svm-tests
```

## Code layout and responsibilities

- `include/svm/svm.hpp`, `src/svm.cpp`: pure math (`compute_sample`,
  `compute_table`), 8-bit conversion (`duty_to_u8`), and output formatting
  (`write_csv`, `write_c_table`). Keep these functions free of global state and
  file-system access so they remain unit-testable.
- `include/svm/cli.hpp`, `src/cli.cpp`: option structure, argument parsing
  (`parse_args`), validation, help text. Library-level parse errors are
  reported by throwing `std::invalid_argument`.
- `src/main.cpp`: thin entry point only. Parses options, creates the output
  directory, calls the library writers, maps errors to exit codes
  (`0` success, `1` runtime/I/O error, `2` invalid usage).
- `tests/test_svm.cpp`: dependency-free unit-test harness (macro-based
  `TEST(...)` registry plus `CHECK`, `CHECK_EQ`, `CHECK_NEAR`).
- `tests/cli_test.cmake`: end-to-end CLI test run by CTest.

## Coding conventions

- C++17, standard library only. Do not add third-party dependencies or fetch
  libraries.
- All code lives in `namespace svm`; helper functions internal to a translation
  unit go in an anonymous namespace.
- Use `std::` qualification explicitly; do not add `using namespace std;`.
- Follow the existing Allman brace style (opening brace on its own line, four
  spaces per indent) and keep lines reasonably short.
- Naming: `snake_case` for functions and variables, `PascalCase` for types,
  `k`-prefixed camelCase for constants (`kPi`, `kCsvPrecision`).
- Use fixed-width/standard types (`std::size_t`, `std::uint8_t`) and explicit
  `static_cast` where narrowing would otherwise occur.
- Builds must stay warning-free with
  `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion`.
- Prefer `'\n'` over `std::endl`; avoid flushing per row.
- Keep `long double` for the math; do not silently downgrade to `float`.

## Output contract

The CSV header and column order are part of the public interface and are
asserted by both `tests/test_svm.cpp` and `tests/cli_test.cmake`:

```
angle,phase_a,phase_b,phase_c,v_min,v_max,center,pwm_min_shift,pwm_max_shift,pwm_centered
```

The C output must include `<stdint.h>` and declare
`const uint8_t <symbol>[<resolution>] = { ... };` with values equal to
`duty_to_u8(pwm_min_shift)`. If you intentionally change either format, update
the writers, both tests, and `README.md` together.

Important semantics: `pwm_min_shift` is `(v_a - v_min) / sqrt(3)` and
`pwm_max_shift` is `(v_max - v_a) / sqrt(3)`. They are **not** complements of
each other; only their sum equals `(v_max - v_min) / sqrt(3)`.

## Testing requirements

- Add or update tests for any behavior change (math, formatting, CLI parsing,
  exit codes, file creation).
- Run the full CMake build and CTest suite before finishing; all tests must
  pass with no compiler warnings.
- Do not edit generated artifacts (`result.csv`, `result0.c`, files under
  `build/`); regenerate them by running the program instead. They are ignored
  by git.
- When adding a new CLI option, update `CliOptions`, `parse_args`,
  `print_usage`, the parser tests, and `README.md`.

## Notes

- Keep exit codes stable: `0` success, `1` runtime/I/O failure, `2` bad usage.
- `--resolution` must be in `[1, 10_000_000]`; zero is rejected.
- `--symbol` must be a valid C identifier, and CSV/C output file names must
  differ.
