#!/bin/bash

echo "Installing Unix V1+."
echo "You must have an installed and current /opt/pidp1-mods."
echo "Any existing /opt/pidp1-mods/ibm1301m0, ibm1301m1, and Drums/unix.drum will be overwritten."

if test ! -f /opt/pidp1-mods/Tools/Utils/dsk1301; then
    echo "No pidp1-mods with the current tool set found!"
    exit 1
fi

while true ; do
    read -p "Continue? " yn
    case $yn in
        [Yy]* )
         break
         ;;
        [Nn]* ) 
        exit 1
        ;;
        * ) echo "Please answer y or n.";;
    esac
done

echo "Installing the Unix drum image in Drums."
cp unix.drum /opt/pidp1-mods/Drums

echo "Creating the /usr disk image."
gunzip -c usr.dsk.gz > /opt/pidp1-mods/ibm1301m0
echo "ibm1301m0 created, it is device /dev/dsk0."

echo "Creating an empty mountable second disk image."
test -f /opt/pidp1-mods/ibm1301m1 && rm /opt/pidp1-mods/ibm1301m1
/opt/pidp1-mods/Tools/Utils/dsk1301 make /opt/pidp1-mods/ibm1301m1 1
/opt/pidp1-mods/Tools/Utils/dsk1301 format /opt/pidp1-mods/ibm1301m1 0-249 6 2 6 192 12
echo "ibm1301m1 created, it is device /dev/dsk1."

echo "Up to 8 more disks can be created, ibm1301m2-m9, but the default configuration is only 2."

echo "Use pdp1central to select unix.drum or copy it over /opt/pidp1-mods/pdp23drum."
echo "Load boot.rim via pdp1central, fastload, or the paper tape reader."
echo "Telnet to port 2030, up to 4 concurrent logins are allowed."
echo "If you want to use the second disk and it has not been formatted yet:"
echo "Log in as root, then:"
echo "/etc/mkfs /dev/dsk1"
echo "You can then mount it on a directory:"
echo "/etc/mount /dev/dsk1 some-directory"
echo "Done."
