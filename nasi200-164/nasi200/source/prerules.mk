#---------------------------------------------------
#                COMPILE OPTIONS
#---------------------------------------------------
#ECHO_CMD         =  @echo $@;
CROSS_COMPILE   :=   $(TOPDIR)/../gcc-3.3.4-glibc-2.3.2/i386-linux/bin/i386-linux-
CC               =  $(ECHO_CMD)$(CROSS_COMPILE)gcc 
CPP             :=  $(CROSS_COMPILE)cpp
LD              :=  $(CROSS_COMPILE)ld
AS              :=  $(CROSS_COMPILE)as
AR              :=  $(CROSS_COMPILE)ar
STRIP           :=  $(CROSS_COMPILE)strip
RANLIB          :=  $(CROSS_COMPILE)ranlib
OBJCOPY         :=  $(CROSS_COMPILE)objcopy
OBJDUMP         :=  $(CROSS_COMPILE)objdump
LINUXDIR        :=  ../linux-2.6.19
PLATFORMDIR     :=  $(TOPDIR)/mipsel

export CC CPP LD AS AR STRIP RANLIB OBJCOPY OBJDUMP
# We should warning all messages
CFLAGS          :=  -Wall 

# We use this flags to build depence files which extend filename is ".d"
CFLAGS          +=  -Os -fomit-frame-pointer
CFLAGS          +=  -DXFS_SUPPORT
CFLAGS          +=  -D_QUOTA_
#---------------------------------------------------
#                KERNEL PATH
#---------------------------------------------------
K_PATH          = $(TOPDIR)/../linux-2.6.19
K_INC_PATH      = $(K_PATH)/include

SRCBASE = $(TOPDIR)/../
#---------------------------------------------------
#                COMMON PATH
#---------------------------------------------------
COMM_LIB_PATH   = $(TOPDIR)/library/lib
COMM_INC_PATH   = $(TOPDIR)/library/include

#---------------------------------------------------
#                TARGET PATH
#---------------------------------------------------

# RAMDISK path
RAMDISK_DIR     = $(TOPDIR)/mipsel/target

# Target path
T_SBIN          := $(RAMDISK_DIR)/sbin
T_BIN           := $(RAMDISK_DIR)/bin
T_USBIN         := $(RAMDISK_DIR)/usr/sbin
T_UBIN          := $(RAMDISK_DIR)/usr/bin


T_ETC           := $(RAMDISK_DIR)/etc
T_HOME          := $(RAMDISK_DIR)/home

T_LIB           := $(RAMDISK_DIR)/lib

T_SHARE         := $(RAMDISK_DIR)/share
T_MODULE         := $(RAMDISK_DIR)/lib/modules/2.4.20

