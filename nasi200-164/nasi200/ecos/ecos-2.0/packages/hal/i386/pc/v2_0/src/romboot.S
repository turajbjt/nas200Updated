##=============================================================================
##
##      romboot.S
##
##      x86 romboot
##
##=============================================================================
#####ECOSGPLCOPYRIGHTBEGIN####
## -------------------------------------------
## This file is part of eCos, the Embedded Configurable Operating System.
## Copyright (C) 1998, 1999, 2000, 2001, 2002 Red Hat, Inc.
##
## eCos is free software; you can redistribute it and/or modify it under
## the terms of the GNU General Public License as published by the Free
## Software Foundation; either version 2 or (at your option) any later version.
##
## eCos is distributed in the hope that it will be useful, but WITHOUT ANY
## WARRANTY; without even the implied warranty of MERCHANTABILITY or
## FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
## for more details.
##
## You should have received a copy of the GNU General Public License along
## with eCos; if not, write to the Free Software Foundation, Inc.,
## 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA.
##
## As a special exception, if other files instantiate templates or use macros
## or inline functions from this file, or you compile this file and link it
## with other works to produce a work based on this file, this file does not
## by itself cause the resulting work to be covered by the GNU General Public
## License. However the source code for this file must still be made available
## in accordance with section (3) of the GNU General Public License.
##
## This exception does not invalidate any other reasons why a work based on
## this file might be covered by the GNU General Public License.
##
## Alternative licenses for eCos may be arranged by contacting Red Hat, Inc.
## at http://sources.redhat.com/ecos/ecos-license/
## -------------------------------------------
#####ECOSGPLCOPYRIGHTEND####
##=============================================================================
#######DESCRIPTIONBEGIN####
##
## Author(s):   jskov
## Contributors:jskov
## Date:        1999-01-07
## Purpose:     x86 romboot
## Description: When booting from ROM we need to run a short sequence of real
##		mode code before jumping into 32 bit protected mode. There are
##              problems in GAS with mixing all this code together, and it is
##              easier to just move this bit of code out to a separate file.
##              
##
######DESCRIPTIONEND####
##
##=============================================================================
    

#include <pkgconf/system.h>
#include <pkgconf/hal.h>

#include <cyg/hal/arch.inc>
#include <pkgconf/r8610.h>

#==============================================================================

//    .file   "romboot.S"

#------------------------------------------------------------------------------
	.code16

romboot_start:			
	/* Disable interrupt handling. */
	cli

	# Set DS == CS
	movw	%cs,%ax
	movw	%ax,%ds
	# set ES == 0
	movw	$0,%ax
	movw	%ax,%es


	# hlin ->
	# init chipset

	movw	$0x4d0,%dx	# master interrupt
	movb	$0xf8,%al	# irq5 level, others edge
	outb	%al,%dx
	incw	%dx		# slave interrupt
	movb	$0xde,%al	# irq15,14,12,11,10,9 level; others edge
	outb	%al,%dx

	# init DRAM refresh
	movw	$0x43,%dx	#
	movb	$0x54,%al	#
	outb	%al,%dx
	movw	$0x41,%dx	#
	movb	$0x12,%al	#
	outb	%al,%dx
 
	# enable L1 cache
  
	invd
	movl	%cr0,%eax
	andl	$0x9fffffff, %eax
	movl	%eax,%cr0

	# init north bridge
#if defined(__R3210__)	
	movw	$0xcf8,%dx
	movl	$0x80000068,%eax	
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x0006C99F,%eax	#For CPU=150Mhz
	outl	%eax,%dx
#endif

	movw	$0xcf8,%dx
	movl	$0x8000006c,%eax	# memory size
	outl	%eax,%dx
	movb	$0xfc,%dl
        movl    $MEM_SIZE,%eax
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80000070,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x04000003,%eax	#
	outl	%eax,%dx

	# delay line for Memory
	movw	$0xcf8,%dx
	movl	$0x80000064,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	inl	%dx,%eax
	andl	$0xff00ffff,%eax
	orl	$DELAY_LINE,%eax
	outl	%eax,%dx


#if defined(__R3233__)	|| defined(__R3235__)
	movw	$0xcf8,%dx
	movl	$0x80000074,%eax	# DDR Memory timing reg
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x036B8E55,%eax	# DDR II
	outl	%eax,%dx
#endif
	movw	$0xcf8,%dx		# memory attribute
	movl	$0x80000084,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x00000000,%eax	# 0x15500050 pc bios
	outl	%eax,%dx


	# init MAC0
	movw	$0xcf8,%dx
	movl	$0x8000403c,%eax	# IRQ
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x0000000a,%eax	# IRQ 10
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004010,%eax	# IO base address
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x0000e801,%eax	#
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004014,%eax	# Memory mapped IO address
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0xd1900000,%eax	#
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004004,%eax	# enable command register
	outl	%eax,%dx
	movb	$0xfc,%dl
	movw	$0x07,%ax		# I/O, Mem, Master	
	outw	%ax,%dx

	# init MAC1
	movw	$0xcf8,%dx
	movl	$0x8000483c,%eax	# IRQ
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x0000000b,%eax	# IRQ 11
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004810,%eax	# IO base address
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x0000e901,%eax	#
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004814,%eax	# Memory mapped IO address
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0xd2900000,%eax	#
	outl	%eax,%dx

	movw	$0xcf8,%dx
	movl	$0x80004804,%eax	# enable command register
	outl	%eax,%dx
	movb	$0xfc,%dl
	movw	$0x07,%ax		# I/O, Mem, Master	
	outw	%ax,%dx

	# init south bridge	
	movw	$0xcf8,%dx
	movl	$0x80003840,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	inl	%dx,%eax
	# movl	$0x80010600,%eax	# enable 128K ROM
	# movl	$0x87ff0600,%eax	# enable TSOP FLASH ROM
	#orl	$0x00010000,%eax
	orl     $0x87ff0600,%eax        # enable Flash(0xffc00000 ~ 0xffffffff) and enable internal port 92
	outl	%eax,%dx
	       
	movw	$0xcf8,%dx
	movl	$0x80003844,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x00000010,%eax	#
	outl	%eax,%dx
	
	movw	$0xcf8,%dx
	movl	$0x80003850,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
#ifdef INIT_SUPERIO
	movl	$0x82C005c1,%eax	# Include super I/O COM support
#else
	#movl	$0x840004c1,%eax	# No init LPC
	movl	$0x840000c1,%eax	# No init LPC
#endif
	outl	%eax,%dx		# 53h for internal UART control

	movw	$0xcf8,%dx
	movl	$0x80003854,%eax	# internal UART COM port
	outl	%eax,%dx
	movb	$0xfc,%dl
#	movl	$0x000002f8,%eax	# RDC UART io port
	movl    $UART1_IO_BASE,%eax
	outl	%eax,%dx


	movw	$0xcf8,%dx
	movl	$0x8000385c,%eax	# Buffer Strength
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl    $SDRAM_DRIVING_CURRENT,%eax
	outl	%eax,%dx	
#
#	shadow F/E segment for 128K 
#
	movw	$0xcf8,%dx		# memory attribute
	movl	$0x80000084,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x2aa00000,%eax	# bit 27-20 for E segment
	outl	%eax,%dx		# bit 29-28 for F segment
					# 10b: read from PCI, write to SDRAM
	xorw	%si,%si
	xorw	%di,%di
	movw	$0xe000,%ax
	movw  	%ax,%ds
	movw  	%ax,%es
	cld
	movw	$0x4000,%cx
	rep	movsl

	xorw	%si,%si
	xorw	%di,%di
	movw	$0xf000,%ax
	movw  	%ax,%ds
	movw  	%ax,%es
	cld
	movw	$0x4000,%cx
	rep	movsl

	movw	$0xcf8,%dx		# memory attribute
	movl	$0x80000084,%eax	#
	outl	%eax,%dx
	movb	$0xfc,%dl
	movl	$0x3ff00000,%eax	# bit 27-20 for E segment
	outl	%eax,%dx		# bit 29-28 for F segment
					# 11b: read/write from/to SDRAM
      	


	movw	%cs,%ax
	movw	%ax,%ds
	# set ES == 0
	movw	$0,%ax
	movw	%ax,%es

	# build a GDT descriptor in memory at location zero
	movw	$(gdtEnd - gdtStart),%ax
	movw	%ax,%es:0
	lea	gdtStart,%ax
	#addw	$0xFc00,%ax		# hlin, for 512B code
	addw	$0xFB00,%ax		#
	movw	%ax,%es:2
	movw	$0x000F,%ax
	movw	%ax,%es:4
	
	# load GDTR
	lgdt	%es:0

	# Switch to protected mode.
	movl	%cr0,%eax
	orb	$1, %al
	movl	%eax,%cr0

	# and do a jump to flush instruction prefetch
	jmp	romboot_pm

	hlt

	.align	4, 0xCC
gdtStart:
	/* Selector 0x00 == invalid. */
	.word	0x0000
	.word	0x0000
	.byte	0x00
	.byte	0x00
	.byte	0x00
	.byte	0x00

	/* Selector 0x08 == code. */
	.word	0xFFFF
	.word	0x0000
	.byte	0x00
	.byte	0x9B
	.byte	0xCF
	.byte	0x00

	/* Selector 0x10 == data. */
	.word	0xFFFF
	.word	0x0000
	.byte	0x00
	.byte	0x93
	.byte	0xCF
	.byte	0x00

	/* Selector 0x18 == shorter code: faults any code 
         * access 0xF0000000-0xFFFFFFFF.
         */
	.word	0xFFFF
	.word	0x0000
	.byte	0x00
	.byte	0x9B
	.byte	0xC7
	.byte	0x00

	/* Selector 0x20 == data; faults any access 0xF0000000-0xFFFFFFFF. */
	.word	0xFFFF
	.word	0x0000
	.byte	0x00
	.byte	0x93
	.byte	0xC7
	.byte	0x00

	.align	4, 0xCC
gdtEnd:

	# We arrive here in protected mode
romboot_pm:	

	# Load data selectors
	movw	$0x10, %ax
	movw	%ax, %ds
	movw	%ax, %es
	movw	%ax, %fs
	movw	%ax, %gs
	
	# jump to start of ROM, where the PM code starts	
#	ljmp	$8,$0xF0000
	.byte	0x66,0xea	# opsize + ljmp opcode
	.long	0x000e0000	# destination address for 128K ROM
#	.long	0x000F0000	# destination address for 64K ROM
	.word	0x0008		# code selector

	.code16

	.org	0x4F0
romboot_reset:		
#	jmp	romboot_start
	.byte	0xea		# to update CS for DT to work properly
	.word	0xfb00
	.word	0xf000

	.org	0x500
	
#------------------------------------------------------------------------------
# end of romboot.S
