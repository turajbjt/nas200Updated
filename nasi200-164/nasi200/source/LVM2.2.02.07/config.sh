#!/bin/sh
# Copyright (c) 2006 Jick Nan <jick.nan@gmail.com>.
# $Header: /home/nas-cvsroot/Linksys_SMB/source/LVM2.2.02.07/config.sh,v 1.2 2006/08/01 05:14:45 jick Exp $

# config.sh
# Created at Tue 25 Jul 2006 05:13:01 PM CST by jick.
# 

./configure \
--disable-nls \
--disable-rpath \
--disable-libtool-lock \
--disable-o_direct \
--host=arm-linux-gnueabi \
$1
