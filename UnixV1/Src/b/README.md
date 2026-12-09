# B on the PDP-1

B compiled to PDP-1 instructions, where 1970's `b` wrote threaded code for an interpreter.
The language and the library are 1970's, with two departures.
- Arithmetic is the PDP-1's ones' complement.
- A scalar auto lives in a fixed word, saved and restored by each call, and `&x` gives that
  word.
  A deeper activation of the same function that reads an outer one's scalar through its
  address therefore reads its own.
  An auto vector's words lie in each activation's block on the stack.

| File | What |
|---|---|
| `bn.c` | the restorers' `b.c` with its generator replaced by the native one, the host bootstrap, and the model the PDP-1's `b` matches byte for byte |
| `bop.s` | `..=0`, then the PDP-1's names for `as`, the instructions, `i`, `sys` and the system calls |
| `brt.s` | the run time (the start, `bent` and `bret`, `bmul`, `bdiv` and `bmod`) and 1970's library (`read`, `write`, `flush`, `array`, `fin`, `fout`) |
| `b1.b` | the PDP-1's `b`, pass 1, the restorers' lexer and parser, writing the generator's calls to `btmp` |
| `b2.b` | pass 2, `bx` in `/etc`, `bn.c`'s generator in B, reading `btmp` and writing `x.s` |
| `brtb.s` | `brt.s` for `b` and `bx` alone, with the byte frame and `getc`, `putc` and `bfls` counting bytes; each line added ends `"B+`, each taken out is kept as `"B-` and its text |
| `bx.s` | the chain between the passes, assembled after `brtb.s` in both, which makes `btmp`, reads `bx` over pass 1 and removes `btmp` |

A program is compiled and assembled on the host in three files, `bop.s` first:

```
gcc -std=gnu89 -w -o bn bn.c
./bn x.b x.s
perl as7 -o x.a7 bop.s brt.s x.s
```

On the PDP-1 the same is `b x.b x.s`, then `as bop.s brt.s x.s`.
`b` is in `/bin`, and `bx`, `bop.s` and `brt.s` are in `/etc`.
`as1` is not run on the result, and refuses it (`a.out is not PDP-7 code`).

`b` and `bx` are built by `../build.sh`, in its part 4.
`bn` compiles `b1.b` and `b2.b`, and `as7` (`../../Tools/as7`) assembles each after `bop.s`,
`brtb.s` and `bx.s`.
`b` is pass 1's image, and `bx` pass 2's words from `bgo` on.
`build.sh` first checks that `brtb.s`, its `"B+` lines dropped and its `"B-` lines restored,
is `brt.s` but for its first line, so the users' run time and `b`'s cannot drift apart.
`/etc/brt.s` and every program built with it count words, as 1970's did; `b` and `bx` count
bytes.

`brt.s` has no comment past its first line, since `as` on the PDP-1 takes about 5.9 ms a
character.

`bn.c`, `b1.b` and `b2.b`, like `b.c` and `b.b`, are GPL3, (C) 2016 Robert Swierczek, from the
pdp7-unix repository (https://github.com/DoctorWkt/pdp7-unix).
