# Pidp1-unix

This is an alternate-universe implementation of the original PDP-7 Unix V0 and
an even more alternate-universe implementation of PDP-11/20 Unix V1 with some additions.

Check out this repository to wherever you want to put it.
It expects to find /opt/pidp1-mods already installed, see wjenh/pidp1-mods.

## But this is not historically correct!

It says *alternate-universe* above.
It's what could have been done had an unused PDP-1 been lying around at Bell Labs
instead of a PDP-7.

V1 is an extension of V0, not an implementation of the original PDP-11 code.
If the PDP-11/20 hadn't come out, it would have been built on the PDP-1 also.

Both versions could actually have run on PDP-1s of the time.
Although they use a full 16 banks of memory, they don't have to, most of the
banks are used to avoid swapping to the drum.
Every device used was either on the DEC price list or was actually implemented on
a delivered PDP-1.

The V1 port uses the well-documented Stanford PDP-1D IBM 1301 disk drive bridge,
and V1 could have run on that machine with some minor tweaks to use the Philco terminal
system instead of DCS.

## UnixV0
A port of the original PDP-7 Unix V0 to the pidp1-mods ecosystem
This port is based on the work done by DoctorWkt/pdp7-unix also in github.
It requires a current pidp1-mods install.

### Using it
It also includes a prebuilt Unix filesystem and boot program so you
don't actually need to build anything.

In UnixV0, just:\
Copy unix.drum to /opt/pidp1-mods/pdp23drum or use the *pdp1central* program to manage it.\
Start the pidp1 emulator.\
Load boot.rim as usual.\
Telnet to <host> port 2030.\
At the login prompt, use ken, password ken, or dmr, password dmr.

Read the README.md in the install!
There is a lot here, including a version of B that generates executable PDP-1 code,
as well as all the commands and games the original PDP-7 system had.

## UnixV1

A new implementation of PDP-11/20 Unix V1 made over V0.
Since V1 was written in PDP-11 assembler and given that the PDP-11 architecture was
nothing like the PDP-1, this implements the functionality but using newly-written code.

It also goes a bit more alternate, adding a few very useful features from V2-V4, notably
viewable man pages, pipes, ps, and kill.

### Using it
It also includes a prebuilt Unix filesystem and boot program so you
don't actually need to build anything.
It's even easier than V0.

In V1, just:\

sh install.sh

That's it.

## In closing

Read the README.md for the system you're using.

There is a lot here, including a version of B that generates executable PDP-1 code,
as well as all the commands and games the original V0 system had and for V1, some of its games.

Enjoy!
Bill
