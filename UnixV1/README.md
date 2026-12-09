# Unix V1+ on the PDP-1

This is version 1.0\
8-Dec-2026\
Initial release

This is an alternate-universe Unix V1.
Unlike the V0 PDP-1 version's translated PDP-7 assembly source, it is not based on the PDP-11 sources.
Instead, it's an imagining of what could have happened if Ken and Dennis hadn't had a PDP-11/20,
but still had the PDP-1 they developed V0 on.
Alternate universe, remember?

It implements the features that V1 added on top of the V0 version, but it also
adds a few features from later versions, in particular, the man command, pipes, ps, and kill.

It looks like the actual Unix V1 from November 1971 looked, with the above additions.
Most of the V1 commands are included, dropping ar, ld, strip, tap, and rkd.
They are not applicable to the PDP-1 implementation. 
Some of the V1 games are included, but not bj, chess, and moo.
The V0 games remain.

The login, the shell, the terminal's keys, the directory tree and the commands are V1's, as
V1's manual of 3-November-1971 describes them.

V1 supports mountable file systems on the IBM 1301 disk and the Type 550
Microtapes, with `/usr` on the disk just as the real V1 had.

Everything in the V0 distribution's `README.md`, ../UnixV0/README.md, applies here except as
described below.

This document describes only what is new or changed.

## Quick start for the TL;DR crowd

Run install.sh and answer a few questions.\
You will be up and running.

Remember, this is a PDP-1, it is a bit slower than the PDP-11/20 was.

## What's new

- **V1's login.**
  Connect a telnet client to port 2030.\
  Each terminal types `PDP-1 login: `, then `Password: ` with no echo.\
  The users are `root`, the super-user, with no password, `ken`, `dmr` and `doug`, each
  with the user's name as the password.
  The password file is `/etc/passwd`, in V1's format.
- **V1's shell.**
  The prompt is `@ `, or `# ` for the super-user.\
  `*`, `?` and `[...]` match names, `"` and `'` quote, `\` quotes one character, `>>`
  appends, `;` separates commands, and `sh file args` runs a command file with `$0` to `$9`.\
  if`, `goto`, `exit`, `skip`, and `:` work in a command file.\
  `chdir dir` changes directory; `ch` is an alternate name for it.
- **V1's terminal.**
  `#` erases a character and `@` kills the line, `\` before either making it a regular character.\
  DEL interrupts a command, as does ctrl-C; FS (ctrl-backslash) quits and leaves a `core`
  file in the current directory.\
  An interrupt or quit goes to every command of a pipeline, so an interrupt of `a | b` ends both.\
  A command run with `&` ignores the keys.\
  EOT (ctrl-D) at the shell prompt logs out.\
  A login typed in capitals folds the terminal's input to lower case.
- **The directory tree** is V1's, with `/bin`, `/etc`, `/dev`, `/tmp` and `/usr`.\
  The users' directories are `/usr/ken`, `/usr/dmr` and `/usr/doug`.\
  `/usr/bin` holds the display programs and the commands infrequently needed, freeing space
  on the drum.
  The shell looks there if a command is not found in `/bin`.\
  `/dev` has `tty0` to `tty3` for the four terminals, `ppt` for the paper tape,
  `keyboard`, `display` for the Type 340, `drum`, `dsk0` and `dsk1` which are IBM 1301 modules 0 and 1,
  and `tap1` to `tap8` for Microtape drives 1 to 8.
- **`/usr` on the disk.**
  `/usr` is a file system on IBM 1301 module 0, which `init` mounts at boot, just as V1 mounted
  its RK disk.
- **Bytes.**
  Files are sized and read in bytes, as V1 did.
  `ls -s`, `du`, `df` and `check` count 128-byte blocks.
- **Users and modes.**
  The super-user is uid 0.\
  A file's mode has V1's executable and set-uid bits which `chmod` sets.
- **The commands** are V1's.
  They are `cat`, `cp`, `mv`, `rm`, `ln`, `chmod`, `chown`, `ls` with `-l`, `-t`, `-a`, `-s`
  and `-d`, `od`, `cmp`, `wc`, `sum`, `find`, `dsw`, `check`, `date`, `cal`, `tty`, `who`,
  `mesg`, `write`, `su`, `mail`, `sort`, `pr`, `echo`, `du`, `ed`, `form`, `dc`, `roff` and
  `bas`.\
  `mkdir`, `rmdir`, `df`, `/etc/mount`, `/etc/umount` and `/etc/mkfs` manage file systems.\
  `ps` lists the processes and `kill` terminates them.
- **The manual.**
  `man title [section]` types a page of the man-page manual, which is on the system in `/usr/man`.\
  `man ls | more` types it a screenful at a time.\
  The manual set is V1's, corrected where this system differs, with additional pages for what this version adds.
- **The time.**
  The system keeps the date and time, and each file has the proper modification time.\
  `date mmddhhmm` or `sdate mmddhhmm`, as the super-user, sets it.\
  However, it is initialized at boot time from the Chronolog clock.
- **Pipes.**
  `a | b` connects one command's output to the next's input; `^` is an alternate for `|`.
  This is one of the '+' additions, pipes came in V3, but they're just too useful to leave out.
- **Swapping.**
  17 concurrent processes are supported, eleven in memory and six swapped to the drum.
  A slow device like the Microtape drive only suspends the process using it, other processes
  continue to run.
- **Held writes.**
  Writes to the disk and the tapes are held in memory and flushed when a terminal waits for
  input, at `/etc/mount`, `/etc/umount`, `sync`, and at a system call return once the
  oldest deferred write is 30 seconds old.
  At most four disk blocks are held.
  A call that would hold a fifth writes them all when it returns.
  At a prompt, all buffers are flushed.
- **The system calls.**
  The 1970 calls keep their original numbers.
  These are added, each with its man page in section 2\.
  They are `exec` and `wait`, `pipe` and `dup`, `mkdir` and `rmdir`, `mount` and `umount`,
  `gtime`, `stime` and `ftime` for the time, `fstat`, `gtty` and `stty`, `intr` and `quit`
  for the interrupt keys, `dcreat`, `sync`, and `kill` and `pstat`.\
  `read`, `write`, `seek`, and `tell` count bytes, but a program `as1` creates counts words, as
  1970's assembler did.

The files here are as in V0, except for the changes in this table:
| File | What |
|---|---|
| `unix.drum` | the drum with V1's directory tree, the swap area on tracks 22 to 27, and the kernel on tracks 28 to 31 |
| `boot.rim` | the drum boot, which reads the kernel from tracks 28 to 31 and starts it |
| `unix.rim` | the kernel only, does not read or update tracks 28 to 31 but expects the drum's file system |
| `usr.dsk.gz` | the /usr file system on IBM 1301 module 0, compressed |
| `Tools/` | the two tools used for a build, `v0fs` and `as7`. see `Tools/README.md` |
| `install.sh` | installs the drum, /usr as IBM 1301 module 0, and an empty module 1 in `/opt/pidp1-mods` |

## What it needs

A pidp1-mods install that has the IBM 1301 disk and its tools.
In addition to V0's devices it uses the IBM 1301 disk and the Type 550 Microtape which the
PiDP-1's `Docs/UsingIBM1301Disk.md` and `Docs/UsingType550Microtape.md` describe.

## Starting it

Run install.sh.
It will ask for confirmation.
Note that any existing unix.drum, ibm1301m0, and ibm1301m1 files will be overwritten.
Save them first if you want to preserve them.

It will also print directions for starting Unix.

## Using it

The commands are as V1's manual describes them, except for the departures below.

**Logging in.**\
Telnet to the terminals as in V0, and log in as `ken`, `dmr`, `doug` or `root`.
A user starts in that user's directory in `/usr`, the super-user in `/`.

**B.**\
`sh /usr/b/rc name` compiles `name.b`, assembles it with `/etc/bop.s` and `/etc/brt.s`, and
leaves `a.out`, as V1's B command did.
`/usr/dmr/b_readme` has an example, `hello.b`.

**Commands in `/usr/bin`.**\
`st`, `psych`, `ttt`, `dttt` and `p`, and `dc`, `form`, `cal`, `mail`, `pr`, `find`, `sort`,
`cmp`, `dsw`, `wc`, `sum`, `od`, `rn`, `pd`, `man`, `more` and `roff`, are in `/usr/bin`.\
They are typed by name as before, `*` and `?` work, e.g. `wc *`.
Each starts slightly slower than it would from the drum, about 0.4 s for a small command and 0.8 s for
`roff`.
The Type 23 drum is significantly faster than the IBM 1301.

`/usr` is mounted at boot, present when a user logs in.
The super-user working with `/usr` not mounted has only what is in `/bin`.

**`ps` and `kill`.**\
`ps` lists every process, one line each, under the heading `PID TTY USER S COMMAND`.\
Each line gives the process ID in decimal, the terminal, 0 to 3 for a 4 terminal build,
`-` for none, the user's name, the state, `R` running or ready, `S` asleep,
`W` waiting for a child, `*` after it while swapped out, and the name of the file it is running.

`kill pid ...` ends each process given just as the interrupt key would but with no core image.
It cannot be caught or ignored.

A user can end only the user's processes, the super-user any process but `init`, process 1.
A pid `kill` can't end is typed back with `?`, as `6?`.\
`kill` is the only way to stop a command run with `&`, which ignores the interrupt keys.

**`roff`.**\
`roff [+n] [-n] [=] name ...` prints the files formatted just as V1 did.\
V1's manual lists the requests in a separate publication not found, so `roff` does what V1's surviving
binary does, request by request, including its quirks.
`=` waits after each page for a line typed, or the interrupt key, before continuing.
While `roff` runs, other processes can't `write` to the terminal.

**The manual.**\
`man title [section]` formats the man page with `roff` and types it.
The section numbers are 1 to 7, and with no section given `man` looks in sections 1 to 7
in turn and types the first page it finds.
For duplicate names in different sections, qualify with the section number or the first found is
what will be shown.
`man chdir 2` is the system call, `man chdir` is the command.
A page takes a while to load and format, `man ls` about 14 s and `man ed`, seven pages, about 60 s.
Patience is a virtue.

Piping into `more` types a screenful at a time, 23 lines, then `--More--`.
Return continues, `q` and return stops, and DEL ends the whole pipeline.

`ls /usr/man/man1` lists section I.
Section II is the system calls,
IV the devices, V the file formats, VI the games and display programs, VII the system files.
`man man` shows `man`'s page, from V2.

V1's introduction to the manual, amended for this system, is `/usr/man/man0/intro`, typed by
`roff /usr/man/man0/intro` in about 30 s.
A permuted index of the pages, in the same layout as V1, is `/usr/man/man0/index`.
`cat /usr/man/man0/index | more` types it a screenful at a time.

**`bas`.**\
`bas [file]` is V1's BASIC.
It reads the file's lines, then the terminal's, with no prompt.
A line starting with a number is stored, any other line executes immediately.
An expression's value is printed as `d.dddddddde<n>`.
`run` runs the stored lines, `list [from [to]]` lists them, and `done`, or an EOT at the
beginning of a line ends `bas`.
The interrupt key stops a running program and types `ready`.

`draw x y z` draws on the Type 340, x and y range from 0 to 1 from the lower left to upper right.
If z is not zero a line is drawn, otherwise it moves to the new location without drawing.
`run` clears the display first.
The arithmetic matches that of the original V1 to the last digit.

`bas` keeps its stored lines in `/tmp/btma` to `/tmp/btmz`, the first unused name, and removes
the file when it exits.

**A file system on the 1301.**\
The host formats each module, which must be done before one can be used.\
Note that *module* is IBM's name for a physical disk drive attached to the controller.
Just another IBM mystery.

`v0fs make -n` makes a file system as a plain image, `v0fs dsk` puts it on a new module
image, formatted, and `v0fs undsk` copies the image back from a module.\
A module for use by `mkfs` is formatted with `dsk1301 format`.\
`Tools/README.md`, "A new Unix disk on the 1301, step by step", gives step-by-step instructions.

Module 0 holds `/usr`, don't overwrite it or you won't have a usable Unix.\
New file systems go on additional modules.
Module 1 is created by the install, `/opt/pidp1-mods/ibm1301m1`, for use as a general purpose
mount.

On a module formatted for Unix with no mkfs file system, as super-user type:
```
/etc/mkfs /dev/dsk1
mkdir /tmp/disk
/etc/mount /dev/dsk1 /tmp/disk
```
`/etc/mkfs special [cylinders]` makes a 25 cylinder file system, 12,000 blocks, unless `cylinders` is given.\
Up to four file systems can be mounted at once, `/usr` being one of them.

**A file system on a tape.**\
`v0fs mtp` makes a Microtape image holding a file system, `v0fs unmtp` copies an image back from a tape,
see `Tools/README.md`, "A Microtape".

A tape is 'mounted' on a drive on the host with `mtp`, `pdp1central`, or by adding to `microtapes.txt`,
see `Docs/UsingType550Microtape.md`.\
Then, `/etc/mount /dev/tap1 dir` as for the disk.

A tape is slow, about 53 ms per block passing the head.
The system writes a tape four blocks at a time, and all pending blocks when a terminal waits
for input.
Still, *unmount a tape before changing it*, as the original V1 manual states for every removable
device.

## Departures from V1

V1 is PDP-11 code, its behavior is added to the 1970 system, not translated from the source.
A user sees these differences from V1:
- **PDP-1's programs and devices.**\
  The display programs `st`, `psych`, `ttt`, `dttt`, and `p` are in `/usr/bin`.
  `ttt` is V0's game, not V1's.\
  The Soroban typewriter is the operator's console, with no `/dev/tty`.\
  The device names are `drum`, `dsk0`, `dsk1`, `tap1` to `tap8`, `keyboard` and `display`.
- **Additions.**\
  `pwd`, pipes, arguments longer than eight characters, `chrm`, `rn`, `pd`,
  `salv`, `sync`, `more`, `ps`, and `kill`, with the system calls `pstat` and `kill`
  are post-V1 features.
  `as1` is a PDP-1 addition.\
  `mkdir` and `rmdir` are system calls any user with write access can make.
- **`/usr/bin`**\
  A feature which V1 did not intrinsically have, but it was usually created manually
  because of the limited space on /bin.
  The shell and `glob` will look there if a program isn't found in `/bin`.
  The display programs and seventeen commands seldom needed are there, not in `/bin`.
- **The manual.**\
  `man` is a V2 command, V1 left it to the user to run `roff` manually.
  The man pages in roff format are in `/usr/man`, V2's were in `/sys/man`\.
  With no section given it looks in sections 1 to 7 in order, as V7 did.
  V2 looked in section 1 only, the user had to know what section to look in.\
  The pages are V1's, corrected for differences here with each departure listed as a line in its page's BUGS.
  New pages are added for ones V1 didn't have and pages for what is not here are removed.\
  Names are limited to 8 characters.
  Example, `display.4` and `keyboard.4` are listed as `display.` and `keyboard`.
  `man display 4` finds display.
- **The special keyboard characters**\
  They are V6's.
  DEL, ctrl-C and FS are sent to every command of the terminal's pipeline that does not ignore them.
  V1 sent them only the first, leaving orphaned processes.
  A `&` command or subshell ignores them.\
  A program's `intr` and `quit` calls return the handler value they replace, where V1 returned 0.\
  A write to a pipe nothing is reading terminates the writer, it was an error in V1.
- **A full disk module or tape**\
  The write call fails where V1 halted the system.\
  A `write` keeps what could be written and returns -1, a `mkdir` does nothing.\
  A full drum still halts the system, so be careful what you add to the directories on it,
  specifically `/etc`.
- **The language system.**\
  `as` generates PDP-7 code and `as1` converts it to PDP-1 instructions in two steps.\
  `a.out` and `n.out` are V0 names, as are `db`'s commands.\
  `b` compiles to PDP-1 code, it is not interpreted.\
  `as` lists every file in its second pass, V1 listed a file only if it had errors.
- **18-bit words.**\
  Words are 18 bits, not 16 as they were on the PDP-11, bytes are 9 bits.
  `od` and `cmp` show six-digit words, two bytes each, high byte first.\
  `od` stops at the end of the file.\
  `sum` differs from V1 for a file with bytes with values greater than 0177.\
  `du`, `ls -s`, `df` and `check` count 128-byte blocks.\
  `ls -l` types `l` for a file larger than 896 bytes, where V1 typed it for those larger than 4,096.
- **`check`** uses the device names `DRUM:`, `DSK0:`, and `DSK1:`, and types `n unlinked`.
- **`date`** uses the Gregorian calendar from 2000, where V1 used 1972's weekdays, and only
  the super-user can set it. `pr`'s headers use the same calendar.
- **`sort`** orders a byte greater than 0177 after every ASCII character.
- **The login** prompt is `PDP-1 login: `, passwords are kept in plain text, and there is no
  `/tmp/wtmp`.
  `su` asks for `root`'s password as listed in `/etc/passwd`.
- **`glob`** takes at most 31 arguments and types `Arg count` past that, V1 took 100.
- **`ed`** buffer holds at most 1,065 lines, V1's manual states it held 1,500.
- **`form`** follows V1's manual, since V1's surviving binary's behavior does not match the manual.\
  Its memory is a text file, each entry its name on a line, its text, then an empty line.\
  `\0` gives the date as `December 3`.\
  It rescans at most eight levels deep, and the texts it can hold share 2,048 characters.
- **`dc`** follows V1's manual, with the surviving binary's `(n) value` and its limit of 49
  values.\
  `%` is a remainder with the dividend's sign.\
  `h` types a list of the commands.\
  Every value shares a pool of about 6,500 digits and a result exceeding it types `Out of space.`.\
  A long value's lines are at most 64 characters, the same as the original binary's, with no digit dropped.
- **`roff`** is a port of V1's surviving binary, with that binary's unchecked limits as the V1 manual warns.\
  A word longer than 100 characters loses the start of its line, a line longer than 300 characters loses
  its end, and tab stops past 20 are ignored.\
  A file not found is skipped as the manual says, the binary stopped.\
  `/etc/suftab` is 3,434 bytes where V1 was 2,082.\
  It has V1's suffixes, then the binary's hyphenation tables.\
  Hyphenating is slow, 2,000 characters of long words taking about 35 s more with `.hy 1`
  than without it.\
  A number greater than 32,767 in a request is not cut to 16 bits.
- **`bas`** is a port of V1's surviving binary, its arithmetic matching bit for bit, with these
  changes:\
  Two negative numbers compare by value, a value below 3.4e-26 prints as itself, `list`
  shows `exp`, `log`, `sin`, `cos` and `atn` as full words, and a one-line `for` keeps no stack, where
  the binary failed for each.\
  Exceeding a limit types the later BASIC's messages, `too many lines` past about 155 short lines,
  `out of symbol space` past 35 names, the nine functions among them, and
  `out of code space` for the code and the stacks.\
  A line is truncated at 99 characters.\
  An array reference (`a[1]`) ends `bas`, where the binary just died.\
  A syntax error's `_` is typed before the character it marks, with no backspace.\
  `draw` uses the Type 340; the image can hold about 120 short segments, any exceeding that are not drawn.\
  `/etc/basx` is the part of `bas` that runs a program. If missing, `bas` types `/etc/basx?`.\
  Arithmetic is slow, a multiply taking about 4 ms, `sin(1.5)` about 0.6 s and `log(3e20)` about 1.7 s.
- `if`, `goto`, `exit`, `skip` and `:` are built into the shell, not executables in `/bin`.
- `sdate` and `stat` are links to `date` and `ls`.
- The i-numbers `ls -i` shows and directories' 16-byte entries differ from V1's.

## Departures from V0

- The directory hierarchy, the login, the shell, the interrupt keys, and the commands are V1, as above.\
  V0's `system` directory and `/core` are gone.\
  `bop.s`, `brt.s` and `op.s` are in `/etc`,
  and a user copies them, `cp /etc/op.s op.s`, rather than linking them.
- The drum's file system is 1,408 blocks with six swap tracks, where V0 had 1,984 blocks.
  It has 250 i-nodes.
- Processes are swapped. `fork` with no bank free creates the child on the drum and swaps it as needed.
  With no swap track free it fails.
- The shell searches for commands in `/bin`, then `/usr/bin`, and continues a line with `\`, where
  V0 used `/`.
- The drum's interleave is 29, about 19.5 ms a 64-word block.
- A 1301 operation that gets no response from the disk is abandoned after about a second and
  retried, ten tries, then the call fails.
  This is really just a simulation of a hardware failure, which won't occur.

## Known issues

- The drum has 459 blocks free as shipped.
  Users' files go on `/usr`, which has about 9,428 blocks free.
  When the drum is full, the system halts with `out of disk` as V0 did.
  A full disk module or tape fails the write call instead.
- V0's known issues still hold.

## Building

`bash Src/build.sh OUT`, as in V0.

It needs pidp1-mods's `dsk1301` as well as `am1`.
`DSK1301` names it, `/opt/pidp1-mods/bin/dsk1301` by default.
The kernel also needs the pidp1-mods's `Am1Includes/IBM1301` and `Am1Includes/MICROTAPE`.\
The created images are `OUT/unix.drum`, `OUT/kernel/unix.rim`, `OUT/boot/boot.rim` and `OUT/usr.dsk`.

## License

As in V0, the V0 PDP-1 code is under the GNU General Public License, version 3, in `LICENSE`.
V1's sources and manual were only the specification here, no actual V1 code is included.
