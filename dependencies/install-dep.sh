#!/bin/bash
# Make: sudo ./install-dep.sh

if (which dnf &> /dev/null)
then
	dnf install $(cat required_fed.txt)
#elif (which zypper &> /dev/null)
#then
#	echo "You must add 'multimedia:libs' repository"
#	zypper install $(cat required_suse.txt)
elif (which apt &> /dev/null)
then
	apt install $(cat required_deb.txt)
elif (which pacman &> /dev/null)
then
	pacman -S $(cat required_pkg.txt)
fi

# xargs sudo apt-get install < required.txt

# for i in $(cat required.txt); do sudo apt-get install $i; done
