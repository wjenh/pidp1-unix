# The manual, `/usr/man`'s pages

The pages go to `/usr/man/manN/` on IBM 1301 module 0, and `man` formats them with V1's
`roff` behind `man0/aa`.
Each page is V1 `roff` source and comes from one of three places.
- **V1's, cleaned.** V1's manual of 3-Nov-1971, with the Model 37's overstrikes and half-line
  motions removed and the words unchanged.
  `man1/man.1` is V2's page (3/15/72), cleaned the same way.
- **V1's, amended.** A cleaned page with the lines that are false on this system corrected,
  and this system's departures added to BUGS.
  Each amendment is listed below.
- **This system's.** A page V1 lacked, or one rewritten under V1's name, in V1's form.

Not every V1 page is here.
The pages for what this system lacks were removed.

`man0/man` is not a page.
It is `man`'s command file, V2's `man (I)` written for V1's shell (`if`, `goto`, `exit`),
which `/usr/bin/man` (`Src/cmd/man.am1`) runs with `sh`, the user's arguments after it.
`man title [section]` runs `roff /usr/man/man0/aa /usr/man/manS/title.S`, the pages typed at
once with no stop; `more` shows them a screenful at a time.
With no section, sections 1 to 7 are tried in order and the first page found is run off, a
departure from V2's section 1.
It types `File not found` for a page in none (`if -r`), and `Usage: man title [section]`
with no title.

`man0/intro` is V1's introduction to the manual, amended (below).
`man0/index` is a permuted index of this system's pages in the layout of V1's.
`man` looks in sections 1 to 7 only, so a user reads them with `roff /usr/man/man0/intro`
and `cat /usr/man/man0/index`.

On the 1301 (`Src/usrproto`, i-numbers 400 to 544, bin's) each file is stored under its
name's first eight characters, a directory entry's limit, so `man4/display.4` is stored as
`display.` and `man4/keyboard.4` as `keyboard`.
The kernel passes over a path component's characters past the eighth, as V1's did, so `man
display 4` finds the page.
`man3` is there, empty.

## V1's pages kept as cleaned

`man0/aa`, the prologue; section I's `cat`, `chmod`, `chown`, `cp`, `dsw`, `find`, `mail`,
`mesg`, `mv`, `rm`, `rmdir`, `tty`, `wc`, `who`, `write`; section V's `passwd`, `uids`,
`utmp`; section VII's `msh`.

## The amended pages

Each V1 page amended, and what was changed.
The `.he` date and OWNER stay V1's.

| Page | What |
|---|---|
| `man0/intro` | section III empty; `/usr/bin` searched too; `sys` a synonym for `cal`; no loader; `ken` and `dmr` user names, this system's entries with no owner; no table of contents, the permuted index `/usr/man/man0/index`; how to run off an entry and the introduction |
| `man1/as.1` | 1970's PDP-7 assembler for PAL-11R: its syntax and errors, `/etc/op.s`, `n.out` and `a.rel`, then `as1`; 87 of V1's 207 lines kept; BUGS: two commands, 1970's formats, every file named in pass 2 |
| `man1/b.1` | `b name.b name.s` beside `rc`; native code, two passes, `/etc/bop.s` and `brt.s`; BUGS: no interpreter |
| `man1/bas.1` | `draw` on the Type 340, a run empties it; `/etc/basx`; BUGS: `[` ends `bas`, the limits checked, the four faults corrected |
| `man1/chdir.1` | `ch` another name |
| `man1/check.1` | the drum's and the 1301's devices for RF and RK; BUGS: the swap line gone, this system's departures |
| `man1/cmp.1` | BUGS: 18-bit words |
| `man1/date.1` | an argument sets the date first; `?`; BUGS: the calendar from 2000, the setting the super-user's |
| `man1/db.1` | 1970's commands, each V1 one checked against `db.s`; PDP-1 and PDP-7 code; `n.out`; EOT and `File not found.` |
| `man1/dc.1` | BUGS: `%` is correct; the pool's limit; `h`'s list |
| `man1/df.1` | the drum's and the 1301's devices; BUGS: 128-byte blocks |
| `man1/du.1` | BUGS: removable file systems work (device and i-number); 128-byte blocks; a path past 63 characters |
| `man1/ed.1` | 1065 lines; BUGS: the editing system's uid gone, the over-strike table side by side, the limits |
| `man1/form.1` | SEE ALSO `type` gone; BUGS: the limits |
| `man1/ln.1` | NAME: `link`, 1970's name, a link to `ln` |
| `man1/ls.1` | NAME: `list`, 1970's name, a link to `ls`; BUGS: 128-byte blocks, `l` past 896 bytes, `stat` a link |
| `man1/man.1` | FILES `/usr/man/man?/*`; the output at once, `more` for a screenful; with no section, sections 1 to 7 in order; BUGS: that, this system's |
| `man1/mkdir.1` | write permission in the parent, the maker the owner; BUGS emptied |
| `man1/mkfs.1` | the 1301's modules by cylinders and the Microtapes; the free map; `?` |
| `man1/mount.1` | the super-user's; DIAGNOSTICS in full; BUGS: `..` at a mounted root, `?` for a wrong count |
| `man1/nm.1` | 1970's `nm`: `n.out`, several files, its output's form; no underlining or `ld`; BUGS: `n.out` |
| `man1/od.1` | dumping stops at the end; BUGS: 18-bit words |
| `man1/pr.1` | BUGS: the calendar from 2000 |
| `man1/roff.1` | BUGS: `/etc/suftab`'s length, a number past 32,767 |
| `man1/sdate.1` | `?` cases; BUGS: the super-user's, a link to `date` |
| `man1/sh.1` | a command looked for in `/usr/bin` after `/bin`; pipelines, by the bar or `^`; a `&` command ignores the keys; glob's other messages; BUGS: V1's glob line replaced, pipes this system's, `/usr/bin` this system's, 31 arguments, V1's `&` commands kept the keys, a `&` not seen in time |
| `man1/stat.1` | small to 896 bytes; BUGS: that, and `stat` a link to `ls` |
| `man1/su.1` | BUGS: the password `/etc/passwd`'s |
| `man1/sum.1` | a Microtape for a DECtape; BUGS: 9-bit bytes |
| `man1/umount.1` | BUGS: the super-user line false; in use; `?` for a wrong count |
| `man1/un.1` | 1970's `un`: no argument, `n.out`, name-list order; no underlining or `ld`; BUGS: `n.out` |
| `man4/ppt.4` | NULs not punched, blank tape skipped, the end of the tape after 2 s; SEE ALSO's removed commands; BUGS: polled |
| `man4/tty0.4` | DCS2 lines by telnet, four by default; no speeds, parity or delays; ctrl-C; a key to every process of the terminal; BUGS: the typewriter the console, output not emptied, the 64-character ring, V1's key to one process |
| `man6/cal.6` | `cal` by its name, the year asked for; `Bad Year` |
| `man6/sort.6` | no options: the binary's collation; BUGS: bytes past 0177, the output made first |
| `man7/ascii.7` | SYNOPSIS `man ascii 7`; BUGS: no `/etc/ascii` |
| `man7/glob.7` | the other messages; BUGS: the command not bound to `/bin`, 31 arguments |
| `man7/init.7` | no tapes' modes; `/usr` on `/dev/dsk0`; `getty` and `login`; no speeds or switches' shell; FILES; V1's second BUGS heading made OWNER, as its other pages have it |
| `man7/login.7` | DCS2 by telnet; `PDP-1 login:` and `Password:`; BUGS: plain-text passwords, no `/tmp/wtmp` |
| `man7/suftab.7` | BUGS: the digram tables after V1's bytes |

## This system's pages

Written in V1's form under V1's name or a new one, each from the sources named.

| Page | Written from |
|---|---|
| `man0/index` | generated from a list of the pages' titles; not `roff` source |
| `man1/as1.1` | `Src/cmd/as1.am1`, `as1c.ac`, `as1m.am1`, `as1p.am1`, `as1o.am1` |
| `man1/chrm.1` | `Src/cmd/chrm.am1`, 1970's `chrm.s`, `Src/include/wname.ac`, `Src/kernel/s2.ac` (`sysUnlink`, `sysChdir`) |
| `man1/echo.1` | `Src/cmd/echo.am1`, `Src/include/bio.ac` (`argp`), `Src/include/argv.ac` (`mkblk`) |
| `man1/kill.1` | `Src/cmd/kill.am1`, `Src/kernel/procs.ac` (`sysKill`) |
| `man1/more.1` | `Src/cmd/more.am1`, `Src/include/ttyn.ac` |
| `man1/pd.1` | `Src/cmd/pd.am1`, 1970's `pd.s`, `Src/kernel/s2.ac` (`sysDcreat`), `s3.ac` and `users.ac` (`sysSave`, `svcore`) |
| `man1/ps.1` | `Src/cmd/ps.am1`, `Src/kernel/procs.ac` (`sysPstat`), `Src/include/unixsys.ah` |
| `man1/pwd.1` | `Src/cmd/pwd.am1` |
| `man1/rn.1` | `Src/cmd/rn.am1`, 1970's `rn.s`, `Src/include/wname.ac`, `Src/kernel/s2.ac` (`sysRename`, `sysUnlink`) |
| `man1/salv.1` | `Src/cmd/salv.am1`, 1970's `salv.s`, `Src/kernel/k1.ac` (`sysRblk`, `sysWblk`, `blkargs`) |
| `man1/sync.1` | `Src/cmd/sync.am1`, `Src/kernel/tty.ac` (`sysSync`), `Src/include/unixsys.ah` |
| `man2/save.2` | `Src/kernel/s3.ac` (`sysSave`, `badcal`), `users.ac` (`svcore`), `k4.ac` (`alfull`) |
| `man2/getuid.2` | `Src/kernel/s2.ac` (`sysGetuid`), V1's `getuid.2` |
| `man2/open.2` | `Src/kernel/s2.ac` (`sysOpen`), `s5.ac` (`fassign`, `access`), `unix.ah` (`NOFILE`), V1's `open.2` |
| `man2/read.2` | `Src/kernel/k4.ac` (`sysRead`, `rwargs`, `bread`), `s6.ac` (`finac`, `fopen`), V1's `read.2` |
| `man2/write.2` | `Src/kernel/k4.ac` (`sysWrite`, `rwargs`, `bwrite`, `alfull`), V1's `write.2` |
| `man2/creat.2` | `Src/kernel/s2.ac` (`sysCreat`), `s5.ac` (`icreat`, `access`, `fassign`), `users.ac` (`crmode`, `v1bits`, `ofopen`), V1's `creat.2` |
| `man2/seek.2` | `Src/kernel/k4.ac` (`sysSeek`, `seektell`), `dev.ac` (`stmode`), `s6.ac` (`finac`), V1's `seek.2` |
| `man2/tell.2` | `Src/kernel/k4.ac` (`sysTell`, `seektell`), `dev.ac` (`stmode`), 1970's `s2.s` (`.tell`), V1's `tell.2` |
| `man2/close.2` | `Src/kernel/s2.ac` (`sysClose`), `s6.ac` (`fopen`), `k3.ac` (`pexit`), V1's `close.2` |
| `man2/link.2` | `Src/kernel/s2.ac` (`sysLink`), V1's `link.2` |
| `man2/unlink.2` | `Src/kernel/s2.ac` (`sysUnlink`), `s6.ac` and `dev.ac` (`nmCross`), V1's `unlink.2` |
| `man2/setuid.2` | `Src/kernel/users.ac` (`sysSetuid`), V1's `setuid.2` |
| `man2/rename.2` | `Src/kernel/s2.ac` (`sysRename`), `s5.ac` (`namep`, `pathi`), 1970's `s2.s` (`.rename`) |
| `man2/exit.2` | `Src/kernel/s3.ac` (`sysExit`), `k3.ac` (`pexit`), `unix.ah` (`NZOMB`), V1's `exit.2` |
| `man2/time.2` | `Src/kernel/s2.ac` (`sysTime`), `chrono.ac`, `time.ac`, V1's `time.2` |
| `man2/intrp.2` | `Src/kernel/tty.ac` (`sysIntrp`, `kclr`), `users.ac` (`exfin`) |
| `man2/chdir.2` | `Src/kernel/s2.ac` (`sysChdir`), `s5.ac` (`pidir`), V1's `chdir.2` |
| `man2/chmod.2` | `Src/kernel/users.ac` (`sysChmod`, `v1bits`), `s5.ac` (`isown`), `Src/include/unixsys.ah`, V1's `chmod.2` |
| `man2/chown.2` | `Src/kernel/users.ac` (`sysChown`), `s5.ac` (`isown`), V1's `chown.2` |
| `man2/rblk.2` | `Src/kernel/k1.ac` (`sysRblk`, `blkargs`, `mapptr`), `unix.ah` (`FSLAST`) |
| `man2/sysloc.2` | `Src/kernel/k1.ac` (`sysSysloc`, `locTab`) |
| `man2/wblk.2` | `Src/kernel/k1.ac` (`sysWblk`, `blkargs`, `mapptr`) |
| `man2/capt.2` | `Src/kernel/dsp.ac` (`sysCapt`, `dybrk`), `unix.ah` (`DSWORD`, `DSHIT`) |
| `man2/rele.2` | `Src/kernel/dsp.ac` (`sysRele`, `dyoff`), `s3.ac` (`sysExit`, `sysExec`); V1's `rele.2`, its form only |
| `man2/status.2` | `Src/kernel/s2.ac` (`sysStatus`), `s5.ac` (`namep`, `pathi`), `s8.ac` (`inode`), `unix.ah` |
| `man2/dcreat.2` | `Src/kernel/s2.ac` (`sysDcreat`, `sysCreat`, `open1`), `users.ac` (`ofopen`); `Src/fs/op.s` |
| `man2/smes.2` | `Src/kernel/s3.ac` (`sysSmes`, `awake`, `sysExit`) |
| `man2/rmes.2` | `Src/kernel/s3.ac` (`sysRmes`, `awake`) |
| `man2/fork.2` | `Src/kernel/k1.ac` (`sysFork`), `tty.ac` (`fkint`, `kclr`), `unix.ah` (`NPROC`), V1's `fork.2` |
| `man2/exec.2` | `Src/kernel/s3.ac` (`sysExec`), `users.ac` (`exchk`, `exfin`), `unix.ah` (`ARGMAX`, `ARGTOP`, `PATHW`), `unixsys.ah` (`FRUNIT`), V1's `exec.2` |
| `man2/wait.2` | `Src/kernel/s3.ac` (`sysWait`, `sysExit`, `zfind`), `unix.ah` (`NZOMB`), V1's `wait.2` |
| `man2/mkdir.2` | `Src/kernel/s2.ac` (`sysMkdir`), `users.ac` (`mkundo`), V1's `mkdir.2` |
| `man2/rmdir.2` | `Src/kernel/s2.ac` (`sysRmdir`), `s6.ac` (`nmCross`) |
| `man2/mount.2` | `Src/kernel/dev.ac` (`sysMount`, `mtspec`), `unix.ah`, V1's `mount.2` |
| `man2/umount.2` | `Src/kernel/dev.ac` (`sysUmount`), V1's `umount.2` |
| `man2/gtime.2` | `Src/kernel/time.ac` (`sysTm`, `tg`, `tmnow`) |
| `man2/stime.2` | `Src/kernel/time.ac` (`tst`), V1's `stime.2` |
| `man2/ftime.2` | `Src/kernel/time.ac` (`sysTm`), `s8.ac` (`iMtime`) |
| `man2/pipe.2` | `Src/kernel/k3.ac` (`sysPipe`) |
| `man2/dup.2` | `Src/kernel/k3.ac` (`sysDup`) |
| `man2/intr.2` | `Src/kernel/tty.ac` (`sysIntr`, `kclr`, `kintr`), `users.ac` (`exfin`), V1's `intr.2` |
| `man2/quit.2` | `Src/kernel/tty.ac` (`sysQuit`, `kintr`), `s3.ac` (`sysSave`), V1's `quit.2` |
| `man2/stty.2` | `Src/kernel/tty.ac` (`sysStty`, `ttyfd`), `unixsys.ah`, V1's `stty.2` |
| `man2/gtty.2` | `Src/kernel/tty.ac` (`sysGtty`, `ttyfd`), V1's `gtty.2` |
| `man2/fstat.2` | `Src/kernel/users.ac` (`sysFstat`), `s2.ac` (`sysStatus`), V1's `fstat.2` |
| `man2/kill.2` | `Src/kernel/procs.ac` (`sysKill`), `tty.ac` (`kchk`, `kclr`, `kwake`), `unix.ah` (`KILLED`) |
| `man2/pstat.2` | `Src/kernel/procs.ac` (`sysPstat`, `cmTab`), `Src/include/unixsys.ah` (`PSREC` to `PSOUT`) |
| `man2/sync.2` | `Src/kernel/tty.ac` (`sysSync`) |
| `man4/display.4` | `Src/kernel/dsp.ac`, `dev.ac` (`dvTab`), `k1.ac` (`sysloc`), `s3.ac`, `Src/proto` |
| `man4/drum.4` | `Src/kernel/dev.ac` (`rawio`, `blkrd`, `blkwr`, `stmode`, `dvcount`), `unix.ah` (`FSLAST`), `Src/proto`; V1's `rf0.4`, its shape |
| `man4/dsk.4` | `Src/kernel/dev.ac`, `unix.ah` (`DSKBLKS`), `Src/cmd/init.am1`, `Src/proto`; V1's `rk0.4`, its shape |
| `man4/keyboard.4` | `Src/kernel/dev.ac` (`dvTab`), `Src/proto` |
| `man4/tap.4` | `Src/kernel/tape.ac`, `dev.ac`, `unix.ah` (`TAPBLKS`), `Src/proto`; V1's `tap0.4`, its shape |
| `man5/a.out.5` | 1970's `as.s` and `nm.s`; V1's `a.out.5`, its shape |
| `man5/core.5` | `Src/kernel/users.ac` (`svcore`), `tty.ac` (`kintr`), `s1.ac` (`kbrk`), `s8.ac` (`userdata`); V1's `core.5` |
| `man5/dir.5` | `Src/kernel/s8.ac` (`dnode`), `s2.ac`, `s5.ac`, `s6.ac`, `dev.ac` (`nmup`), `Tools/v0fs/README.md`; V1's `dir.5` |
| `man5/fs.5` | `Src/kernel/unix.ah`, `s8.ac` (`sysdata`, `inode`), `s5.ac` (`icreat`), `Tools/v0fs/README.md`, `Src/cmd/mkfs.am1`; V1's `fs.5`, its shape |
| `man6/p.6` | `Src/cmd/p.am1` |
| `man6/psych.6` | `Src/cmd/psych.am1`, 1970's `psych.s` |
| `man6/st.6` | `Src/cmd/st.am1`, 1970's `st1.s` to `st6.s` |
| `man6/ttt.6` | `Src/cmd/ttt.am1`, 1970's `ttt1.s`; V1's `ttt.6`, its name |
| `man7/brt.7` | `Src/b/brt.s`, `Src/b/bop.s`, `Src/fs/brc`, `Src/b/README.md`; V1's `brt.7`, its shape |
| `man7/libb.7` | `Src/b/brt.s` (`.read`, `.write`, `.flush`, `.array`, `getc`, `putc`, `bfls`, `bstart`); V1's `libb.7`, its shape |
