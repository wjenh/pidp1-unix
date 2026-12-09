# The commands

Each command's am1 source, each assembled into a process bank.
`<p>.am1` is command `p`'s primary file; the `as1*` files together make `as1`, and `basf.ac`
is part of `bas`.
The code the commands share is in `../include`.
- `unixsys.ah`, the system calls' numbers and the frame at 0100-0107 every image carries.
- `bio.ac`, buffered character input and output for the byte-unit programs.
- `argv.ac`, strings and the exec block, for `sh`, `glob`, `msh`, `ln` and `mv`.
- `wname.ac`, the writer that types a name argument, a long path whole, for `chrm`, `mkdir`,
  `nm` and `rn`.
- `ttyn.ac`, the terminal whose special file a descriptor is, for `tty`, `mesg`, `write`,
  `pr`, `roff` and `more`.
- `fop.ac` and `fsintab.ac`, Space Travel's floating point rewritten for the PDP-1, for `st`
  and `psych`.

The commands are of three kinds.
- **1970's, translated.**
  `chrm`, `rn`, `pd`, `nm`, `un`, `db`, `as`, `salv`, `st`, `psych`, `ttt` and `p` were
  translated by a tool from 1970's PDP-7 sources, then fixed by hand where the PDP-1, the
  kernel or V1's tree needs it.
  Each hand fix carries a comment with the words `by hand`; "The translated programs" below
  says what they do.
- **V1's, written in am1.**
  The rest of V1's commands here are written from V1's manual of 3-Nov-1971, with the 1972 s2
  binaries for the exact output where the manual is silent, and the manual's word where the
  two differ.
  `roff` and `bas` are ports of the s2 binaries, routine by routine.
- **This system's.**
  `pwd`, `sync`, `man`, `more`, `ps`, `kill` and `as1`, which V1 did not have.
  `man` is a stub that runs V2's `man` command file.

A program's unit is the frame's word 0107, `FRUNIT`, which `exec` reads.
A byte-unit program, made with `SYSFRAMEB()` (`../include/unixsys.ah`), counts the bytes of
`read`, `write`, `seek` and `tell`, as V1's did; a word-unit program, made with `SYSFRAME()`,
counts words, as 1970's did.
Every command here is byte-unit but `ls`, which keeps words.
The programs a user builds with `as` and `as1`, or with `b`, are word-unit.

## The files

The places are those of `../proto` (the drum) and `../usrproto` (`/usr`, IBM 1301 module 0),
which give each file's i-number, uid and mode.
`/usr/bin` holds the display programs and the commands seldom needed; the drum's `/bin` keeps
what the super-user needs with `/usr` not mounted.

The translated programs:

| File | Command | Installed | What |
|---|---|---|---|
| `as.am1` | `as` | `/bin` | 1970's PDP-7 assembler, which also writes `a.rel` for `as1` |
| `chrm.am1` | `chrm` | `/bin` | removes names from a directory |
| `db.am1` | `db` | `/bin` | 1970's debugger, reading PDP-1 code as well as PDP-7 |
| `nm.am1` | `nm` | `/bin` | types `n.out`'s name list |
| `p.am1` | `p` | `/usr/bin` | pool, on the 340 |
| `pd.am1` | `pd` | `/usr/bin` | packs the current directory |
| `psych.am1` | `psych` | `/usr/bin` | figures on the 340 |
| `rn.am1` | `rn` | `/usr/bin` | renames files in pairs |
| `salv.am1` | `salv` | `/bin` | rebuilds the drum's free map |
| `st.am1` | `st` | `/usr/bin` | Space Travel, on the 340 |
| `ttt.am1` | `ttt`, `dttt` | `/usr/bin` | 4x4x4 tic-tac-toe, on the 340 as `dttt` |
| `un.am1` | `un` | `/bin` | the names `n.out` leaves undefined |

V1's commands:

| File | Command | Installed | What |
|---|---|---|---|
| `bas.am1`, `basf.ac` | `bas` | `/bin`, `/etc/basx` | BASIC, with the FP11's double arithmetic bit for bit |
| `cal.am1` | `cal` | `/usr/bin` | a year's calendar |
| `cat.am1` | `cat` | `/bin` | copies files to the standard output |
| `check.am1` | `check` | `/bin` | checks a file system's blocks |
| `chmod.am1` | `chmod` | `/bin` | sets a file's mode |
| `chown.am1` | `chown` | `/bin` | gives a file to a user |
| `cmp.am1` | `cmp` | `/usr/bin` | compares two files |
| `cp.am1` | `cp` | `/bin` | copies files in pairs |
| `date.am1` | `date`, `sdate` | `/bin` | types the time, or as `sdate` sets it |
| `dc.am1` | `dc` | `/usr/bin` | the desk calculator |
| `df.am1` | `df` | `/bin` | a device's free blocks |
| `dsw.am1` | `dsw` | `/usr/bin` | asks of each file in a directory whether to remove it |
| `du.am1` | `du` | `/bin` | the blocks a file or tree takes |
| `echo.am1` | `echo` | `/bin` | types its arguments |
| `ed.am1` | `ed` | `/bin` | the text editor |
| `find.am1` | `find` | `/usr/bin` | finds files by name or i-number |
| `form.am1` | `form` | `/usr/bin` | the form letter generator |
| `getty.am1` | `getty` | `/etc` | reads a login name |
| `glob.am1` | `glob` | `/etc` | expands the shell's `*`, `?` and `[` |
| `init.am1` | `init` | `/etc` | the first process, a `getty` for each terminal |
| `ln.am1` | `ln`, `link` | `/bin` | makes a link |
| `login.am1` | `login` | `/bin` | logs a user in, set-uid |
| `ls.am1` | `ls`, `list`, `stat` | `/bin` | lists directories, `list` as `ls -l`, `stat` as V1's `stat` |
| `mail.am1` | `mail` | `/usr/bin` | sends and reads mail, set-uid |
| `mesg.am1` | `mesg` | `/bin` | lets others write to the terminal, or not |
| `mkdir.am1` | `mkdir` | `/bin` | makes directories |
| `mkfs.am1` | `mkfs` | `/etc` | makes a file system on a 1301 module or a tape |
| `mount.am1` | `mount` | `/etc` | mounts a device |
| `msh.am1` | `msh` | `/etc` | runs one line, for `ed`'s and `write`'s `!` |
| `mv.am1` | `mv` | `/bin` | moves files in pairs |
| `od.am1` | `od` | `/usr/bin` | dumps a file in octal |
| `pr.am1` | `pr` | `/usr/bin` | types files in pages |
| `rm.am1` | `rm` | `/bin` | removes files |
| `rmdir.am1` | `rmdir` | `/bin` | removes empty directories |
| `roff.am1` | `roff` | `/usr/bin` | the text formatter |
| `sh.am1` | `sh` | `/bin` | the shell |
| `sort.am1` | `sort` | `/usr/bin` | sorts a file's lines |
| `su.am1` | `su` | `/bin` | the super-user's shell, set-uid |
| `sum.am1` | `sum` | `/usr/bin` | a file's checksum |
| `tty.am1` | `tty` | `/bin` | the terminal's name |
| `umount.am1` | `umount` | `/etc` | unmounts a device |
| `wc.am1` | `wc` | `/usr/bin` | counts a file's lines and words |
| `who.am1` | `who` | `/bin` | who is logged in |
| `write.am1` | `write` | `/bin` | writes to another user's terminal |

This system's commands:

| File | Command | Installed | What |
|---|---|---|---|
| `as1.am1`, `as1c.ac` and the other `as1*` files | `as1` | `/bin`, `/etc/as1x` | makes the PDP-1 program from what `as` leaves |
| `kill.am1` | `kill` | `/bin` | ends processes |
| `man.am1` | `man` | `/usr/bin` | runs `/usr/man/man0/man` with `sh` |
| `more.am1` | `more` | `/usr/bin` | its standard input a screenful at a time |
| `ps.am1` | `ps` | `/bin` | lists the processes |
| `pwd.am1` | `pwd` | `/bin` | types the current directory's path |
| `sync.am1` | `sync` | `/bin` | makes every write the kernel holds |

`/etc` also holds `op.s`, `bop.s` and `brt.s` (from `../fs` and `../b`), which `as` and `b`
read, and `suftab`, `roff`'s, from `../fs/suftab`.
`/usr/b/rc`, from `../fs/brc`, is V1's B command file, `sh /usr/b/rc name`.
`b` and `bx` are built from `../b` (`../b/README.md`).

## Building

`../build.sh OUT` builds every command here, with the kernel, the boot program, the drum and
`/usr`'s module; `../../README.md`, "Building", says what it needs.
Its part 2 assembles each name in its `PROGS` list into `OUT/cmd/<p>.dmp`, with `../include`
on am1's include path, and `v0fs` reads the `.dmp` for `../proto` or `../usrproto`.
A new command goes into `PROGS` and into one of the two prototypes.

`bas` (part 2a) is two images that take turns at `OV`, the compiler and the run time.
`bas.am1` assembled as it is gives `bas.dmp`, `/bin/bas`, the common part with the compiler
at `OV`; with `BASR` defined it gives the run time.
The two must hold the same words below `OV`, and the run time none past `OV+OVSZ-1`.
`basx.oct`, `/etc/basx`, is the run time's `OVSZ` words from `OV`.
`bas` reads the compiler back from `/bin/bas`'s words from `OV`, so `bas.dmp` must hold a
nonzero word past them, since `v0fs` leaves trailing zero words off a command.

`as1` (part 3) is a core part, `as1c.ac`, that stays in core, and ten overlays that take
turns at `OV`.
`as1.dmp`, `/bin/as1`, is the core part with the first overlay, `as1.am1`.
`as1x.oct`, `/etc/as1x`, holds `as1m.am1`'s texts, `MSGSZ` words, then each other overlay's
words from `OV`, `OVSZ` each, in the order `as1k`, `as1f`, `as1l`, `as1g`, `as1d`, `as1h`,
`as1e`, `as1p`, `as1o`, then a block whose first word is `cal 016`, so that a load past the
last overlay ends the run.
A stub of `as1c.ac` alone gives the core part's end, which must be below `OV`.
Each overlay must hold the same words below `OV` as `as1.dmp`, and none past `OV+OVSZ-1`.
`as1c.ac` defines `OV`, `OVSZ` and `MSGSZ`, and the order of the overlays in `OVK`.

`b` (part 4) is two passes, `b.dmp` pass 1 and `bx.oct`, `/etc/bx`, pass 2's words from
`bgo` on.
The two must hold the same words below `bgo` but word 020, `bsp`, and each must leave its
stack room below `brt.s`'s buffers at 07570, `BSTK1` (200) words for pass 1 and `BSTK2` (96)
for pass 2.

A few programs take a define on am1's command line for another build; `build.sh` uses the
defaults.
`ST_K`, 3, is how many of 1970's one-second steps a frame of `st` takes, and only 1 and 3 have
words; `P_K`, 2, the same for `p`, 1 giving 1970's frame; `CKMAPW` is the size of `check`'s
bit table.

## Notes on the commands

What the manual pages and `../../README.md` do not say, and the limits the sources set.
Each file's header comment says what its program does in full.
- **`bas`** keeps its stored lines in `/tmp/btma`, or the next free name to `/tmp/btmz`, and
  compiles them into the store, 500 words, when a program runs.
  A number is the FP11's double, four 16-bit words, each in the low bits of a PDP-1 word.
  Its output buffer, `BOMAX`, is 64 bytes, the words saved going to the 340's list.
- **`cat`** keeps its output 512 bytes, as V1's, so lines read from a terminal come back at
  its EOT.
- **`check`** keeps a block a bit, in a table of `CKMAPW` words, 2,560, for 46,080 blocks; a
  larger file system is checked a range of blocks at a time, each range's lines together.
  With no argument it checks `/dev/drum`, `/dev/dsk0` and `/dev/dsk1`, and goes on past a
  device it cannot open.
  It also types `n unlinked` for an i-node in use with no links.
- **`chown`** takes a decimal uid or a name in `/etc/uids`; with fewer than two arguments it
  types the usage line, then what the s2 binary typed after it.
- **`cp`** refuses a directory as a second file before `creat`, which refuses it too.
- **`date`**, given eight digits, sets that minute of this year and types the time less a
  second, as the s2 binary did; run as `sdate`, the name after the last `/`, it only sets.
- **`dc`** holds at most `STKMX`, 49, values, in base 10,000 in a compacting pool from the
  program's end to 07570; a printed line is at most `LINEW`, 64, characters.
- **`df`** with no argument types `/dev/drum`'s, `/dev/dsk0`'s and `/dev/dsk1`'s counts joined
  by `+`, a device it cannot read counting 0.
- **`du`** and **`find`** close a directory while one below it is walked and open it again at
  its offset, so the depth is not bound by the open files; each keeps `MAXD`, 32, levels.
  `du` counts a file of several links once, by device and i-number, for up to `NSEEN`, 256,
  such files, and types a path past the kernel's 63 characters with ` ?`, counting it 0.
- **`ed`** keeps its text in `/tmp/etma` (to `etmz`), mode 010, each line's characters written
  there once; the bank keeps a word a line, so it holds at most 1,065 lines, past the
  program's end, and the file's text at most `TMAX`, 57,344 bytes.
  A line is at most `LMAX`, 256, characters.
  Numbers are decimal, `f` and `k` are not commands, and `a` and `c` are refused in `g`'s
  list, as the manual has it where the binary differs.
- **`form`** keeps the texts it scans and its responses in a pool of `POOLSZ`, 2,048,
  characters, rescans `FDEPTH`, 8, levels deep, and keeps a name to `NMX`, 64, characters.
- **`glob`** builds `exec`'s block in `ARGMAX` words, so at most 31 arguments; a longer list
  types `Arg count` and runs nothing.
  A name beginning `.` never matches, as the s2 binary's.
  It looks for the command in `/usr/bin` after `/bin`, as `sh` does.
- **`init`** mounts `/dev/dsk0` on `/usr` before its first fork and does not test the result,
  as V1's did; it starts `NTTY`, 4, terminals.
- **`login`** reads `/etc/passwd` in V1's format, the password in plain text, and keeps a name
  and a password to `NMX`, 8, characters.
- **`ls`** sorts up to `NENT`, 144, entries a directory; past that it lists the first 144, then
  the directory's name and ` ?`.
  The user's name comes from `/etc/uids`, the uid in octal when it is not there.
  Run as `list` it is `ls -l`; run as `stat` each argument is a name, never a flag, typed as
  its `-l` line, with V1's header unless there is exactly one name.
- **`mail`** is set-uid, the super-user's, so that it can write any user's mailbox, and makes
  a new mailbox `rwrw`.
- **`man`** builds an exec block of `sh`, the command file `/usr/man/man0/man`
  (`../man/man0/man`) and the user's arguments, and execs `/bin/sh` over itself.
- **`mkfs`** first reads the first block of each cylinder it will use, since the host formats a
  module and an unformatted cylinder reads as an error; it then writes blocks 0 to the root's
  directory as `v0fs make -n` lays them, the later blocks left for `alloc` to zero.
  A tape is made over all its 2,304 blocks, with no count.
- **`more`** reads its answers from the terminal its output goes to (`ttyn.ac` on descriptor
  1), opened by name, since its input is the pipe; `MORELN`, 23, lines a screenful.
- **`mount`** and **`umount`** type `?` when the call refuses or the arguments are not two (one
  for `umount`), where V1's manual gives no message.
- **`ps`** reads the kernel's process records with `sys pstat`, `PSREC` words each; **`kill`**
  ends a process with `sys kill`.
- **`pwd`** climbs by the (device, i-number) pairs `sys status` gives of `.` and `..`, finding
  each name in the parent, across a mount by the entry whose status gives the pair; it types
  `?` past `MAXD`, 32, levels.
- **`roff`** keeps titles and macros in `/tmp/rtma` (to `rtmz`) through a 64-byte block
  buffer.
  Its hyphenation's digram tables are at the end of `/etc/suftab`, past V1's 2,082 bytes, laid
  by letter pair, 3,434 bytes in all; the bank has no room for them, and the pairs read are
  kept in a cache of `NPC`, 64, entries.
- **`sh`** looks for a command in `/usr/bin` after `/bin`; a login shell ignores DEL and FS, a
  `&` command ignores them too, and a login shell's other commands get them back.
  `chdir` and `ch`, `login`, `if`, `goto`, `exit`, `skip` and `:` are built in.
- **`sort`** keeps at most `SMAX`, 1,000, lines; with anything but two arguments, an input not
  opened or an output not made, it types nothing.
- **`su`** compares its argument with the password of the first `/etc/passwd` entry whose uid
  is 0, in plain text; an entry with no password refuses every argument.
- **`sum`** adds each byte, sign-extended from its top bit, into 16 bits with the carry out
  added back, the s2 binary's sum; its read count is never reset between files.
- **`write`** and **`ed`** ignore DEL and FS while their `!` command runs through `/etc/msh`,
  and put back the handlers they found.

## The translated programs

Each is laid out for a process bank.
Word 0 is the jump to the start, 020-077 the translator's words, 0100-0107 the system call
frame, then from 0110 the routines' return words and the constants, laid down at the end.
A label `u_name` is 1970's `name`, `w_NNNNN` a word 1970's source left unlabeled, at its PDP-7
address, `r_name` a routine's return word, and `h_name` a hand fix's.
The hand fixes' data words go at 024-077 where they fit.

What the hand fixes do, program by program.
- **Bytes.**
  Every translated program is byte-unit.
  A terminal's text is 1970's characters, with their NUL halves repacked or left out of the
  count; a binary record's count and a read's or a seek's offset are doubled; a count returned
  and used as words is halved.
- **`chrm`, `nm` and `rn`** type a name argument through `h_wn`, from `../include/wname.ac`,
  so that a long path shows whole; `chrm` names the root `/`, not 1970's `dd`.
- **`pd`** names the current directory `.`, has no `hlt` in its error routine, which would
  stop every user's process, and instead writes a core image by `sys save` with the caller's
  address in AC.
  It rewrites the directory through `sys dcreat`, the super-user's, since `creat` refuses a
  directory.
- **`nm`** steps to the next entry by the PDP-1's `law 6`, +6, where the PDP-7's `law 6`
  loaded 760006 and its sum wrapped at 13 bits.
- **`un`** needs only the byte fixes.
- **`db`** reads the name list to the bank's top, 07777 (`h_top`).
  `print`'s call through `type` goes through `h_ty`, since the PDP-1's `jda` has no indirect
  form; `proct`, `prdec` and `prasc`, PDP-7 routines returning through their first word, get
  their return there and are entered at their second word.
  It types no `*` on starting, ends at an EOT at a line's start, and types `File not found.`
  and ends for a core file it cannot open, as V1's `db`.
  It reads a file as PDP-7 code, 1970's `db` exactly, only when the file named is `a.out` and
  `a.rel`'s head word 2 is 4096 (`h_md`); every other file is PDP-1 code, its address masks
  07777 and `relocval` 0.
  For PDP-1 code an instruction's name comes from the table `h_tab`, 56 entries, never from
  `n.out` (`h_p1`); a `skp` or `opr` word with no single name is typed as its bits' names,
  any left in octal; `n.out` names only addresses and calls.
  A name typed is looked up in `h_tab` first, then in `n.out` (`h_gs`).
  These words sit after the program, ahead of the name list.
- **`as`** keeps its return in `tlookup`'s first word, which is its flag.
  It also writes `a.rel`, four side words for each word it stores and a head, for `as1`; the
  format is in the comment before `h_tad`, and the hooks are in `assm2`, `expr`'s assignment,
  `init`, `init2`, `nextfil`, `finis`, `process`, `grand`, `oper`, `ominus` and `error`.
  Its sums are the PDP-7's two's complement, through `h_tad`, which adds in nine-bit halves,
  so that `a.out` and `n.out` are 1970's word for word.
  It types each file's name unpadded, and `name?` for a file it cannot open, through a name
  writer at words 1 and 2 and 011-017, which `as` leaves free.
  Its output is PDP-7 code, `..` at 4096.
- **`salv`** makes no `sysloc` calls into the kernel.
  It reads an i-node with `h_iget`, `sys rblk` of its block into `ldskbuf`, and an indirect
  block likewise, passing over a block the kernel refuses; `betwen` is `h_betw`; a block's
  bit comes from `h_bits`, the powers of two, in place of 1970's `alss` built at run time.
  It builds V1's free map in `h_map`, setting each free block's bit (`h_free`), and makes it
  the kernel's with `sys wblk` of the map's blocks, 65 and 66.
  Its bounds are the drum's, 250 i-numbers, 66 the last block before the data and 1,408 the
  first past the file system.
  An i-node in use with no links is cleared (`h_iclr`) and typed with `freed`.
  It asks `sys getuid` first and answers `?` to any user but the super-user, who alone may
  write blocks.
- **`st`** includes `fop.ac` in place of the translation of `fop.s`, with `FOP_NOSIN`,
  `FOP_NOSFAD` and `FOP_NOFNO`; `fop.s`'s `buf` is `u_buf`, since `dsplanet` has the name.
  `lac dhalt` stands between `law dspl-1` and `dac lanflg`, since the PDP-1's `law` gives a
  positive word where the PDP-7's gave the negative one the flag needs.
  The display is rewritten for the 340.
  From `dispcl` to the bank's top are the texts' words, the routines that build a list
  (`h_put`, `h_room`, `h_text`, `h_lst`, `h_lend`), the buttons' reader `h_rdpb`, which reads
  the pen and the sense switches, and the two lists with the static part between them.
  `HLA`, list A's room, is half of what the program leaves, so that `h_gate` + 1 + `HLA` + 1 is
  010000 or a word short of it, 147 with `ST_K` 3 and 151 with `ST_K` 1; a change of the
  program's length sets it again.
  For speed, with what it computes unchanged, `h_far` takes `updacc`'s early return for a far
  body, and each `fld` and `fst` of `absx`, `absy` and `ftmp1`, and `fst` of `ftmp2`, is one `jsp` to a
  fast entry, its operand word gone.
  The pace, `ST_K`, is `#if ST_K == 1` 1970's words and `#else` k = 3's, with the constants
  scaled.
- **`psych`** includes `fop.ac` with `FOP_NOSFAD`, `FOP_NOFNO` and `FOP_TSIN`, `sin` from
  `fsintab.ac`'s table.
  The buttons are `h_pbs` and `h_pbi`, made by `h_rdpb`.
  The display is rewritten for the 340, each segment by `h_seg`.
  `done`'s count is `u_9f`, the word after `skp` that 1970's label `9f:` names.
- **`ttt`**'s tables, which `xct` runs to add a cell, hold the PDP-1's `add` where the
  translation kept the PDP-7's `tad`, the PDP-1's `dzm`.
  Their words are negative, so `try`'s end mark, -1, is found by `sad`, and the cell's number
  is masked before the shifts that would carry its sign in.
  `try` saves and restores its return word in `r_try` as it recurses, and `messg` steps past
  its string by its return word.
  The pen's hit on a cell is `h_lp` and the buttons `h_pbs`, made by `h_rdpb`.
  The display is rewritten for the 340, each cell keeping 1970's 16 words, the board's planes
  and buttons in one list (`h_stat`); a blinking cell's first word changes between bright and
  dim every 14 sixtieths.
- **`p`** writes each step of 1970's EAE arithmetic again to give the PDP-7's result from
  values kept as the PDP-1's integers.
  `h_t12`, `h_t15` and `h_t16` are the signed products `ballball` and `rotate` are rewritten
  on; `h_frc` is `frict`'s product; `h_mag` is `gsm`; `h_fl1`, `h_fl6` and `h_fl8` are the
  PDP-7's `lrss`, a floor; `h_b16` adds 2^16 before a mask of a negative sum; `h_near` tests
  two balls near and leaves x**2+y**2 in `h_q`.
  The buttons are `h_pbs`, made by `h_rdpb`.
  The display is rewritten for the 340, one list captured once, a ball's circle shown or
  hidden by its vectors' visible bit.
  For speed, the pair loop tests the second ball before its copy (`h_pr`), and `getball` and
  `putball` multiply by 5 with a shift (`h_g5`); the pace, `P_K`, takes that many of 1970's
  steps a frame (`h_kc`, `h_kb`).
