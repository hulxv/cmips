<center>

<p>Ciscified MIPS, A preprocessor that make you be able to write MIPS as CISC assembly.</p>

</center>

## Build

we are using cmake to compile the C code:

```
$ mkdir build && cd build && cmake ..
$ cmake --build build -j$(nproc)
```

for advanced use, google it or ask your smart LLM.

## Targets

The same program can be built for different systems:

```
$ cmips program.cm                    # MARS (the default, -target=mars)
$ cmips -target=linux program.cm      # Linux MIPS, built with GNU as
```

Run the Linux version with the cross tools and QEMU (`.globl main` must
be in the program, or in front of it, because `ld -e main` needs a global
symbol):

```
$ mipsel-linux-gnu-as -mips32r2 -o program.o program.s
$ mipsel-linux-gnu-ld -e main -o program program.o
$ qemu-mipsel ./program
```

Only the parts that differ are written per target:

* `.inst <name> <kinds> target=linux` (or a list, `target=linux,spim`) is
  a template for those targets only. It wins over a template without
  `target=`. A helper that differs is looked up in `rt/<target>/` first.
* `.const NAME 4001 target=linux` is a number that differs; use it as
  `%NAME` in a template body or in a program line. `-D NAME=4001` on the
  command line wins over every `.const`.

If an instruction has templates only for other targets, the error says
which. `-target=` accepts any name; cmips warns when no template or
constant mentions it, which catches typos.

Plain MIPS lines are copied as they are, so MARS-only forms in them stay
MARS-only (for example `li $v0, 2` / `syscall` to print a float, or
`div $s0, $s1`, which GNU as reads as `div $s0, $s0, $s1`; write
`div $zero, $s0, $s1`).


## License

we dont have license yet but dont steal the code, we trust in you:)