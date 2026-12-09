# v0fs, the drum and disk image tool

`v0fs` makes, checks and lists a Type 23 drum file that holds the PDP-1 Unix file system.
The formats are the 1970 PDP-7 Unix V0 kernel's, word for word, with Unix V1's hierarchy and free
map.
It also makes the file systems for the IBM 1301 disk modules and the Type 550 Microtapes and
reads them back.

`../README.md` has a step-by-step example of a new file system on the IBM 1301.

```
v0fs make [-k kernel.dmp] [-n blocks -i iblocks] [-t time] proto image
v0fs check [-p] image
v0fs ls [-b] [-p] image [path]
v0fs cat [-o] [-p] image path
v0fs dsk [-m module] plain module.img
v0fs undsk module.img plain
v0fs mtp plain tape.mtp
v0fs unmtp tape.mtp plain
```

| Command | What it does |
|---|---|
| `make` | builds `image` from the prototype `proto`, replacing any file of that name |
| `-k kernel.dmp` | also writes the kernel's am1 `-T` dump, bank 0 into field 31, banks 1 and 2 into field 30, each word at its own offset, bank 016 into field 28 and bank 017 into field 29; every word must be in those five banks, and bank 2's must all lie past bank 1's last, since the boot reads field 30 into both |
| `-n blocks -i iblocks` | with `make`, a plain image instead of a drum, a device's file system of `blocks` blocks with `iblocks` i-node blocks (below); not with `-k` |
| `-t time` | with `make`, every i-node's creation and modification time, in seconds since 00:00, 1 January 2000 (below); the host's local time when omitted |
| `check` | checks the system block's layout, the free map, the tree from the root with each directory's `.` and `..`, every i-node's links, and that no file has a block past the last its size in bytes needs; prints `valid`
  and exits 0, or prints each fault and exits 1 |
| `ls` | lists the directory `path`, or the one entry `path` names, the root when `path` is left out |
| `-b` | with `ls`, after each entry its blocks with each block's field and drum address (octal) |
| `cat` | copies the file `path` to standard output, two characters a word, high half first, as many as its size in bytes says |
| `-o` | with `cat`, the file's words instead, one octal word a line |
| `-p` | with `check`, `ls` and `cat`, the image is a plain one, its layout read from its system block, which must describe it and match its length |
| `dsk` | makes the IBM 1301 module image `module.img`, formatted for Unix (below), and copies the plain image `plain`'s nonzero blocks into it, refusing a `module.img` that exists |
| `-m module` | with `dsk`, the module's number, 0 to 9; 0 when omitted |
| `undsk` | copies the file system on `module.img` back into the plain image `plain`, its length from the module's system block |
| `mtp` | makes the Microtape image `tape.mtp`, all 576 tape blocks, from the plain image `plain`, of 2,304 blocks at most (below), refusing a `tape.mtp` that exists |
| `unmtp` | copies the file system on `tape.mtp` back into the plain image `plain`, its length from the tape's system block. Every tape block the file holds must sum to zero, its checksum test |

A path is names separated by `/`, looked up from the root, i-number 4, with or without a
leading `/`, as in `etc/passwd` or `/usr/ken/notes`.
The exit status is 0 on success and 1 on any error or, for `check`, any fault.

Build it with `make`.
make K=n` sets the interleave (below).
It needs only a C compiler.
`dsk` and `undsk` also run `dsk1301` see `Docs/UsingIBM1301Disk.md`, the one
`$DSK1301` names, else the one on `PATH`.
The install's path is `/opt/pidp1-mods/bin/dsk1301`.

## The listing

```
   4 drwr-   8 777777    144 .
  33 srw--   2 777777     87 passwd
```
Each line gives the i-number, the kind (`d` directory, `i` special file, `b` a device's
special file, `s` small file, `l` large file), V1's `x` or `u` when set, and the four permission
bits, owner read and write, others read and writem the links, the uid in octal, `-1` for
0777776, the size in bytes, and the name.
A device's special file has a second line, its device.

## The prototype

The format is that of the V0 pdp7-unix restoration's `build/proto`, one entry a line.
```
name f[-xu][r-][w-][r-][w-] uid source [inumber]  a file
name d[r-][w-][r-][w-] uid [inumber]            a directory, its entries end at a "$" line
name i[r-][w-][r-][w-] uid inumber              a special file
name b[r-][w-][r-][w-] uid device [inumber]     a device's special file (V1)
name l---- inumber                              a link, -1 is the entry on the line before
```
- A file's word takes V1's `x`, executable, or `u`, set-uid and executable, after the `f`,
  or `-` for neither.
  The five-character word `frwr-` is also neither.
  `v0fs ls` lists the `x` or `u` after the kind only when it is set,(`sxrwr-`.
- `#` starts a comment.
  Uids are octal words to 0777777 or -1, stored as 0777776.
  The super-user is uid 0, -1 and 0777777 are ordinary uids.
  I-numbers are decimal, 1 to 249 on the drum, on a plain image 1 to its last i-node.
- The first entry is the top directory, the root, i-number 4.
  Its name (the V0 restorers' file calls it `dd`) is not stored.
  The end of the file ends any directory still open.
- Names are 1 to 8 characters.
- Every directory begins with two entries, as V1 does, `.` naming the directory itself and
  `..` naming its parent, the root's `..` names the root.
  Each counts as a link, so a directory's link count is its entry in its parent, its `.`, and
  each subdirectory's `..`.
- I-numbers 1 to 32 are kept for the fixed files and the terminals, which the prototype names
  with their numbers.
  The kernel's device switch, `Src/kernel/dev.ac`, `dvTab`, gives 6 `tty0`, V0's `ttyin`, and
  11 its `ttyout`, 14 `tty1`, 7 `keyboard`, and 12 `display`, 17 to 24 `tty2`
  to `tty5`, each pair V0's in and out, 8 `ppt`, V0's `pptin`, and 13 its `pptout`.
  3 is V0's `system`, now `/etc`.
  Other entries get 33 upward, in prototype order.
- **A device's special file**, `b`, is V1's, a special i-node with the device's number, 0 to
  18, in its first block word, and no blocks.
  0 is the drum, 1 to 10 `dsk0` to `dsk9`, 11 to 18 `tap1` to `tap8`.
  The kernel accesses it after V0's device switch, so its i-number is 33 or more, given or
  assigned with the rest.

**A file's source** is identfied by its name's suffix, relative to the prototype's directory unless
absolute.
- `.dmp` is am1 `-T` output, `Docs/UsingAM1.md`, "Test mode".
  The last line, the start address, is not a word and is ignored.
  Every word must be in one bank.
  The file is the bank's words from its address 0 to its last
  stored word, gaps as zeros, so a program assembled in any bank is the same file.
  An executable ends at its last nonzero word instead, since the kernel's `exec` and
  its cold start for `init` clear the bank past the file size, so a command's trailing zeros take
  no space on the drum.
- `.oct` is octal words separated by white space so an overlay file (`as1x`, `bx`)
  read by offset is as written.
- Anything else is text, two 8-bit characters a word, high half first.
  An odd last character leaves the low half 0, and the size, its length, does not count it.

A file's size in its i-node is in bytes, two a word, as V1's.
A `.dmp`'s or `.oct`'s is twice its words, a text's its length, a directory's 16 an entry.
Line terminators are kept as they are.
Unix's line terminators is NL, 012.

## The layout

Block b is slot b mod 64 of drum field b / 64, a block and a slot are 64 words.

| Blocks | What |
|---|---|
| 0 | the system block, the layout's five words, seven zeros, `s.uniq`, `s.tim` (2), then zeros |
| 1 | unused |
| 2-64 | i-nodes, four a block, 16 words each, i-numbers 0 to 249. 0 is never used. The last block's last two places are not i-nodes |
| 65-66 | the free map |
| 67-1407 | files, directories, and indirect blocks, in fields 0 to 21 |
| fields 22-27 | the kernel's swap area, one process image a field, zeros initially, not part of the file system |
| field 28 | the kernel's bank 016, its words at their addresses, not part of the file system |
| field 29 | the kernel's bank 017, its words at their addresses, not part of the file system |
| field 30 | the kernel's bank 1, its words at their addresses, bank 2's code following, not part of the file system |
| field 31 | the kernel's bank 0, likewise |

- **The system block's layout**, words 0 to 4, where V0 kept the free chain's head, is the
  map's first block (65), its blocks (2), the first i-node block (2), the i-node blocks (63),
  and the last block (1407).
  The kernel keeps the same values as defines, `check` compares them.
- **The i-node** is flags, 0400000 used, 0200000 large, 040 special, 020 directory, 010 owner
  read, 04 owner write, 02 others read, 01 others write, seven block numbers, uid, link count,
  size in bytes and unique number, V0's twelve words.
  Next are V1's modification time and creation time, each two words, the high word first, as
  V0's time, seconds since 00:00, 1 January 2000, in 36 bits.
  `make` gives every i-node both times `-t`'s, or the host's local time now, which is what the
  pidp-1's Chrono-Log clock reads, and is the kernel's time.
  A file of more than seven blocks is large, its seven words naming indirect blocks of 64
  block numbers each, so a file holds 28,672 words, 57,344 bytes, at most.
- **Negative words are ones' complement**, the PDP-1's native representation.
  A link count of n is -n, `0777777 - n`, one link is `0777776`, and uid -1 is `0777776`.
- **The directory entry** is the i-number, four name words, space padded, the unique number
  and two zeros.
- **Unique numbers**: each i-node's is its i-number, copied into every entry referencing it, and
  `s.uniq` is the highest one, so the kernel's next one is new.
- **Blocks** are taken in order from 67 for each directory and file in prototype order, as the
  kernel's `pget` lays a file it writes into empty space.
  A small file has its data blocks.
  A large file has its first seven data blocks, then indirect block 0 giving those seven and
  the next 57, then data blocks 7 to 63, indirect block 1, data blocks 64 to 127, etc.,
  each indirect block just before the first data block it is for.
  A file of seven blocks or fewer has no indirect block.
- **The free map**, V1's, has a bit a block, set when the block is free.
  Block b is word b / 18 of the map, bit `0400000 >> (b mod 18)`, so the lowest block is the
  leftmost bit.
  79 words cover blocks 0 to 1407 and the rest of the two blocks is zeros.
  Blocks below 67 are never free.
  The kernel's `alloc` takes the lowest free block handing them out in ascending order.

## Plain images

`make -n blocks -i iblocks` makes a device's file system for `mount`.
Its blocks are consecutive, block b at word 64 x b, with no interleave and no kernel,
exactly `blocks` blocks long, 120,000 at most, an IBM 1301 module's size.
The layout is the drum's, scaled, with the system block 0, block 1 unused, `iblocks` i-node
blocks from 2, the free map after them in as many blocks as its words need, 18 blocks a map word,
then the data.
There are four i-nodes per block, as on the drum.
A device has at most 4,095 i-nodes, since the kernel names an i-node by the device in five
bits and the i-number in twelve, so `iblocks` is at most 1,023.
The kernel makes new i-nodes starting from 33, as on the drum, so `iblocks` is 9 or more for a device
the system will write.
`mkfs` on the PDP-1 gives a file system one i-node block for each 64 of its blocks, from 9 to
1,023, and `v0fs` takes any count in that range.
`check -p`, `ls -p` and `cat -p` read one back, its layout coming from its system block.

## IBM 1301 modules

`dsk` makes a disk module that the kernel's `dsk0` to `dsk9` read.
Note that 'module' is IBM-speak for a disk drive.
Every cylinder, 0 to 249, is formatted six-bit with twelve 192-character records a track
via `dsk1301 make` and `dsk1301 format FILE 0-249 6 2 6 192 12`.
Block b of the plain image is record b mod 12 + 1 of track b / 12, so a cylinder's 40 tracks
hold blocks 480 c to 480 c + 479.
Its 64 words are the record's 192 characters, three six-bit characters a word, the high one
first, as the 1301's channel controller transfers them.
A block of zeros is not copied since the formatted record is zeros already.
The module's number is written into the image, so `-m` must be the number of the module the
image is for.
`undsk` reads the system block, then every block below the first data block and every data
block the free map gives as in use.
A free block comes back as zeros so a module's file system, `undsk`ed, checks properly with `check -p`.
Each record is one run of `dsk1301`, a few milliseconds.

## Microtapes

`mtp` makes a tape that the kernel's `tap1` to `tap8` read, in the emulator's image format, see
PiDP-1's `Docs/UsingType550Microtape.md`, "The image file".
It holds 576 tape blocks of 258 words, each word in a little-endian 32-bit word, 594,432 bytes in all.
A tape block holds four file-system blocks, a group.
Block b is quarter b mod 4 of group b / 4, and group g is tape block 3 (g mod 192) + g / 192,
so that a file's groups in order are every third tape block, as the kernel reads them.
Each tape block is written as the kernel writes it, forward, -0 (777777) its leading checksum,
then the 256 data words, then the complement of their sum, so that the 258 words sum to zero
with the PDP-1's add, as `mkmicrotape check` requires.
Blocks past the plain image's are zeros.
A tape's file system is made with `make -n 2304 -i 36`.
`unmtp` reads every block including free ones, so a tape `unmtp`ed gives back the plain image `mtp`
was given, word for word.

## The interleave

Consecutive blocks are not adjacent on the drum.
Slot s of a field lies at word `64 x ((s x K) mod 64)` of the field, K odd.
A reader finishing one block then has K - 1 slots, about 0.54 ms each, to start the next
transfer before that block position is reached, rather than waiting an entire 35 ms revolution.
K is the define `INTERLEAVE`, 29 unless `make K=n` says otherwise.
The kernel's drum driver must use the same value, `Src/kernel/unix.ah`, in octal, 035.
29 is the fewest that lets the kernel start the next transfer of a run of 64-word reads before
its block position is reached, with the kernel's sequence breaks running.
`v0fs` prints it with its usage.
