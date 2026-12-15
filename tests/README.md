# Tests

We build cmips test-first: the tests here describe exactly what the
tool must do, and they fail until the code is written.

## Run

```
cmake -S . -B build -DMARS_JAR=/path/to/Mars4_5.jar
cmake --build build --target check
```

`check` builds `cmips` and the test runner, then runs every test with
ctest. Each program, each error case and the command line checks are
their own ctest test, so you can pick some:

```
ctest --test-dir build -L errors            # only the error tests
ctest --test-dir build -R full_demo -V      # one program, every check shown
ctest --test-dir build -j8                  # in parallel
```

`MARS_JAR` defaults to `$MARS`, then to `Mars4_5.jar` in the repo root.
Without MARS (or java) the MARS checks are skipped; configure with
`-DTESTS_REQUIRE_MARS=ON` to fail instead, as CI does.

The `run-linux` checks need `qemu-mipsel` and the cross assembler and
linker (`apt install qemu-user binutils-mipsel-linux-gnu`). `QEMU=` is the
path of `qemu-mipsel` and `CROSS=` the prefix of the tools (default
`mipsel-linux-gnu-`). Without them the checks are skipped; configure with
`-DTESTS_REQUIRE_QEMU=ON` to fail instead, as CI does.

The runner is `tests/run_tests.c`, built as `build/run_tests`. You can
also run it by hand: `build/run_tests [-c path/to/cmips] [group...]`,
where a group is `programs/<name>`, `errors/<name>`, `cli`, `programs`
or `errors`, and no group means everything.

Every check prints a status and an id:

| Status | Meaning |
|---|---|
| `PASS` | the check passed |
| `FAIL` | the check failed |
| `XFAIL` | the check failed, and it is listed in `known_failures` |
| `XPASS` | the check passed, but it is still in `known_failures`: remove its line (counts as a failure) |
| `SKIP` | MARS, or QEMU and the cross tools for `run-linux`, is not available |

MARS runs with a limit of one million steps, and a program in QEMU is
stopped after 20 seconds, so a program that loops forever fails instead of
hanging.

CI (`.github/workflows/ci.yml`) runs the tests on every pull request
twice: a normal build with `-Werror`, and a build with the address and
undefined-behaviour sanitizers. It downloads MARS 4.5.1 from
github.com/dpetersanderson/MARS and checks its SHA-256, and installs
`qemu-user` and `binutils-mipsel-linux-gnu` for the Linux checks.

## Layout

```
tests/
├── run_tests.c             the test runner (built as build/run_tests)
├── test.h                  PASS / FAIL / XFAIL reporting for C tests
├── programs/
│   └── full_demo/
│       ├── program.cm      the CISC-style program
│       ├── mylib.cmh       a library that program.cm includes
│       ├── expected.s      what `cmips program.cm` must write (-O0)
│       ├── expected.txt    what every version must print in MARS
│       ├── expected.linux.txt  only if Linux must print something else
│       └── program.s       the same program in hand-written MIPS
├── errors/
│   ├── <name>.cm           a program with one mistake
│   ├── <name>.err          the first line cmips must print for it
│   └── <name>.args         extra cmips options for it (optional, one line)
└── known_failures          ids of checks that are expected to fail for now
```

## What each program test checks

| Id | Check |
|---|---|
| `<name>/unfold` | `cmips program.cm` writes the same code as `expected.s`. Spacing and blank lines do not matter. |
| `<name>/size` | the `MIPS instructions` total in the listing equals the number of instructions MARS assembles (`dump .text HexText`) |
| `<name>/run-linux` | `cmips -target=linux program.cm` builds a program that, assembled with GNU as, linked with `ld -e main` and run in QEMU (`qemu-mipsel`), prints `expected.linux.txt`, or `expected.txt` when there is none |
| `<name>/run-O0` | the `-O0` output prints `expected.txt` in MARS |
| `<name>/run-O1` | the `-O1` output prints `expected.txt` |
| `<name>/run-hand` | `program.s`, the hand-written MIPS, prints `expected.txt` |
| `<name>/run-hand-O1` | `program.s` after `cmips -O1` prints `expected.txt` |

The run checks still apply after the optimizer exists: any rule that
changes what a program prints fails here.

A program test whose plain MIPS lines use something that only MARS has
(a MARS system call, a MARS-only form) cannot run on Linux; list its
`run-linux` check in `known_failures`, with the reason.

`programs/targets` shows the target features: the same program prints
different numbers on MARS and on Linux, because it uses a `target=`
template, a template for a list of targets, and a `.const` with a value
for Linux. Its Linux output is `expected.linux.txt`.

## What each error test checks

`cmips <name>.cm` (id `errors/<name>`) must exit with 1, write no output
file, and the first line it prints must equal `<name>.err` exactly,
including the line and column:

| Test | Mistake |
|---|---|
| `reserved_register` | uses `$t9` |
| `two_memory_operands` | `add x, y` |
| `bad_scale` | `arr($t1*3)` |
| `missing_operand` | `push` with no operand |
| `bad_operand` | `@x` |
| `unclosed_inst` | `.inst` without `.end_inst` |
| `missing_include` | `.include` of a file that does not exist |
| `scaled_index_conflict` | template writes `$t8` and gets `arr($t0*4)` |
| `no_template_for_target` | a template that exists only for `target=mars`, built with `-target=linux` (`.args`) |
| `unknown_constant` | `%SYS_EXITT` in a program line |
| `unknown_constant_in_template` | `%NOPE` in a template body |
| `bad_const_value` | `.const X abc` |

The column is where the problem starts, counting from 1: the operand at
fault, or the mnemonic when no operand is at fault.

## What the command line tests check

The `cli/<name>` checks run `cmips` on two tiny programs (only plain MIPS,
so they need no templates): wrong options and their messages, `--help`,
`--version`, the default output names (`ok.s`, `ok.lst`), `-o -`, and
that a failed run (an error, or a warning under `-Werror`) writes no
output file, `-target=` (a typo is a warning, a bad name an error), and
`-D` with `.const` (`-D` wins; `.const` for the target wins over the one
with no target; `.const` lines are not in the output). They are written
out in `cli_tests()` in `run_tests.c`.

## Output rules that expected.s fixes

`expected.s` settles these details, so every member writes code to the
same target:

- The first line is `# Generated by ciscify from program.cm`.
- `.include` lines and `.inst` ... `.end_inst` blocks are removed.
- Plain MIPS lines, directives, comments and blank lines are copied as
  they are.
- A CISC instruction with a label puts the label on its own line, then
  `# line N: <instruction>`, with the spaces in the instruction collapsed
  to one and its comment removed, then the expanded lines.
- The expanded lines are, in order: the scaled-index `sll`, the template
  body, the post-increment `addiu`.
- Comments inside templates are not copied.
- A label line in a template body (`max_%u:`) starts at column 0.
- `%u` is the line number of the instruction in the program, so `max`
  on line 59 uses the label `max_59`.
- After the last line come a blank line, `# ---- helpers ----`, and each
  helper file from `rt/` that the program used, in the order of first
  use, with a blank line between them.

If the team decides to change one of these rules, change `expected.s` in
the same pull request.

## Working test-first

1. **Red:** pick the next failing check, or add a small test for the
   next feature (a new folder in `programs/` or a new error case). Run
   the tests and watch it fail.
2. **Green:** write the least code that makes it pass.
3. **Refactor:** clean the code while all tests stay green.

`full_demo` uses almost every feature at once, so it passes only near
the end. Add small programs for each step along the way, for example
one with only plain MIPS (passes as soon as lines are copied), then
`mov` only, then `push`/`pop`, and so on. Every pull request adds at
least one test.

To add a program test: write `program.cm` and `expected.txt`, then write
`expected.s` by hand from the template tables in the issues, and check it
with `java -jar Mars4_5.jar nc expected.s`.
