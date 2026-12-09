# Tools

The host tools that `Src/build.sh` uses to rebuild the system from its sources.

| Tool | What it is |
|---|---|
| `v0fs/` | `v0fs`, in C, which makes the drum image, `/usr`'s disk module, and any other
file system for the IBM 1301 disk or a Microtape, and reads them back, see `v0fs/README.md` |
| `as7` | the pdp7-unix the original restorers' PDP-7 assembler, in Perl, unchanged.
The build assembles B's two passes with it |

`Src/build.sh` builds `v0fs` itself, so neither needs building for a rebuild.
For a file system of your own, build `v0fs` with `make` in `v0fs/`, it needs only a C
compiler.

## A new Unix disk on the 1301, step by step

The emulator's IBM 1301 has two modules unless `ibm1301modules` in `pidp1.config` says
otherwise, and `/dev` has `dsk0` and `dsk1` for them.
Module 0 holds `/usr`, so a file system of your own goes on module 1.

Each module is one file on the host as named by the `ibm1301file` setting in /opt/pidp1-mods/pidp1.config,
`/opt/pidp1-mods/ibm1301m%d` by default, see `Docs/UsingIBM1301Disk.md`, "Configuration".

Unix expects a module formatted with twelve 192-character records per track.
A default module image has five records of 528 characters instead and the pidp1 makes one
in that format automatically at its first use for every module whose file doesn't exist.
During the first Unix boot `ibm1301m1` will be created if it's not present.
Unix won't be able to use it unless it is created before the first Unix boot
or until it is made again or formatted again as below.

There are two ways to create a new file system.

The first makes it on the host with `v0fs`, ready to mount.\
The second formats the module on the host with `dsk1301` and makes the file system on the
PDP-1 with `mkfs`.
Both use `/opt/pidp1-mods/bin/dsk1301`.
Stop the emulator before changing a module's file on the host, and keep a copy of any module
whose contents you want to save.

### With `v0fs`, the hard way

The commands run in `Tools/v0fs`.

1. Build `v0fs`.
   ```
   make
   ```
2. Write a prototype for an empty file system in a file, `empty.proto`:
   ```
   # An empty file system, the root only, the super-user's, read and written by all.
   dd drwrw 0 4
   $
   ```
   Files and directories can be listed in the root too, as `v0fs/README.md`, "The prototype",
   describes.
3. Make the file system as a plain image, and check it:
   ```
   ./v0fs make -n 12000 -i 187 empty.proto disk1.plain
   ./v0fs check -p disk1.plain
   ```
   `check` prints `valid` if it has been created properly.
   This will be a disk with 12,000 blocks and 187 i-node blocks, what `mkfs` makes unless told
   otherwise.
   An entire module is `-n 120000 -i 1023`.
4. Make module 1's image from it:
   ```
   DSK1301=/opt/pidp1-mods/bin/dsk1301 ./v0fs dsk -m 1 disk1.plain disk1.dsk
   ```
   `-m` is the module's number, written into the image.
   `dsk` creates the image and refuses if the file exists.
5. With the emulator stopped, put the image in module 1's place:
   ```
   mv /opt/pidp1-mods/ibm1301m1 /opt/pidp1-mods/ibm1301m1.old
   cp disk1.dsk /opt/pidp1-mods/ibm1301m1
   ```
   The first line is only if you want to save an existing image.
6. Start the emulator, boot Unix, and log in as `root`.
   Make a directory to mount it on, mount it, and use it.
   ```
   mkdir /mnt
   /etc/mount /dev/dsk1 /mnt
   ls -l /mnt
   ```
   Unmount it before the emulator stops, since the system can buffer some of its writes to the
   disk in memory, and unmounting flushes them.
   ```
   /etc/umount /dev/dsk1
   ```
7. To read it on the host, with the emulator stopped, copy it back into a plain image:
   ```
   DSK1301=/opt/pidp1-mods/bin/dsk1301 ./v0fs undsk /opt/pidp1-mods/ibm1301m1 back.plain
   ./v0fs ls -p back.plain
   ./v0fs cat -p back.plain name
   ```

### With `mkfs`, the easier way

1. With the emulator stopped, format module 1 for Unix:
   ```
   /opt/pidp1-mods/bin/dsk1301 format /opt/pidp1-mods/ibm1301m1 0-249 6 2 6 192 12
   ```
   That is cylinders 0 to 249, six-bit, a two-character HA2, six-character record addresses,
   and twelve records of 192 characters a track.
   Formatting clears every record, so whatever the module previously contained is lost.
   If there is no `ibm1301m1` yet, make it first with
   `/opt/pidp1-mods/bin/dsk1301 make /opt/pidp1-mods/ibm1301m1 1`.
2. Start the emulator, boot Unix, and log in as `root`:
   ```
   /etc/mkfs /dev/dsk1
   mkdir /mnt
   /etc/mount /dev/dsk1 /mnt
   ```
   `/etc/mkfs /dev/dsk1 n` uses the first n cylinders, 1 to 250, 25 when n is left out.\
   It reads each of them first and types `?` if one is not formatted for Unix.\
   Unmount as in step 6 above.

### A Microtape

A tape's file system is made the same way, in `Tools/v0fs`.
```
./v0fs make -n 2304 -i 36 empty.proto tape.plain
./v0fs mtp tape.plain tape1.mtp
```
Mount the tape on a drive as the PiDP-1's `Docs/UsingType550Microtape.md` says,
`root` mounts it with `/etc/mount /dev/tap1 /mnt` for drive 1.\
`./v0fs unmtp tape1.mtp back.plain` copies it back to a prototype file.

However, you can ignore the above.
`/etc/mkfs /dev/tap1`, with no count, creates a file system on the tape on drive 1, a tape needs no format.
