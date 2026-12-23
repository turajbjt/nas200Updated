$Id: ReadMe.Nasi200.txt 86 2008-05-10 15:29:47Z jac_goudsmit $

NASi200 -- NAS200 Improved

NASi200 is free software, you may modify and redistribute it under the GNU 
General Public License, version 2.00.

The Linksys NAS200 is a Network Attached Storage device based on an RDC3210 
System-On-Chip which emulates an 80486-based PC. Not only does Linksys 
make the GPL source code available, they also provide a complete build 
system and all necessary configuration files to roll your own firmware 
with all the functionality of the original binary distribution.

The purpose of the NASi200 project (NAS200 Improved) is to:
- Find out what changes the Linksys engineers made to the GPL source 
code to make it work on this hardware
- Fix any problems that Linksys didn't fix (yet)
- Add flexibility e.g. shell access (telnet and ssh)
- Add different boot options, e.g. from harddisk or network

We want to accomplish all of this without losing any part of the original 
functionality, particularly the web configuration interface. Eventually, 
the NASi200 firmware will be a platform from which other Linux distros can be 
booted (including future versions of the official Linksys firmware), while 
simultaneously providing a fallback platform that can be used for 
troubleshooting.
