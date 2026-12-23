#ifndef CYGONCE_DEVS_ETH_RDC_R6040_INFO_H
#define CYGONCE_DEVS_ETH_RDC_R6040_INFO_H
/*==========================================================================
//
//        r6040_info.h
//
//
//==========================================================================
//####ECOSGPLCOPYRIGHTBEGIN####
// -------------------------------------------
// This file is part of eCos, the Embedded Configurable Operating System.
// Copyright (C) 1998, 1999, 2000, 2001, 2002 Red Hat, Inc.
//
// eCos is free software; you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 or (at your option) any later version.
//
// eCos is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
// for more details.
//
// You should have received a copy of the GNU General Public License along
// with eCos; if not, write to the Free Software Foundation, Inc.,
// 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA.
//
// As a special exception, if other files instantiate templates or use macros
// or inline functions from this file, or you compile this file and link it
// with other works to produce a work based on this file, this file does not
// by itself cause the resulting work to be covered by the GNU General Public
// License. However the source code for this file must still be made available
// in accordance with section (3) of the GNU General Public License.
//
// This exception does not invalidate any other reasons why a work based on
// this file might be covered by the GNU General Public License.
//
// Alternative licenses for eCos may be arranged by contacting Red Hat, Inc.
// at http://sources.redhat.com/ecos/ecos-license/
// -------------------------------------------
//####ECOSGPLCOPYRIGHTEND####
//==========================================================================
//#####DESCRIPTIONBEGIN####
//
// Author(s):     Sten
// Contributors:  hmt
// Date:          2005-02-03
// Description:
//
//####DESCRIPTIONEND####
*/

#include <pkgconf/devs_eth_rdc_r6040.h>

#ifdef CYGDBG_DEVS_ETH_RDC_R6040_KEEP_STATISTICS
# define KEEP_STATISTICS
#else
# define nKEEP_STATISTICS
#endif


// ------------------------------------------------------------------------
//
//                       STATISTICAL COUNTER STRUCTURE
//
// ------------------------------------------------------------------------
#ifdef KEEP_STATISTICS
typedef struct {
/*  0 */    cyg_uint32 tx_good;
/*  4 */    cyg_uint32 tx_excessive_collisions;
/*  8 */    cyg_uint32 tx_late_collisions;
/* 12 */    cyg_uint32 tx_underrun;
/* 16 */    cyg_uint32 tx_carrier_loss;
/* 20 */    cyg_uint32 tx_deferred;
/* 24 */    cyg_uint32 tx_collisions;
/* 28 */    cyg_uint32 rx_good;
/* 32 */    cyg_uint32 rx_crc_errors;
/* 36 */    cyg_uint32 rx_overrun_errors;
/* 40 */    cyg_uint32 rx_short_frames;
/* 44 */    cyg_uint32 rx_long_frames;
} R6040_COUNTERS;


typedef struct {
    cyg_uint32 interrupts;
    cyg_uint32 rx_count;
    cyg_uint32 rx_deliver;
    cyg_uint32 rx_resource;
    cyg_uint32 rx_restart;
    cyg_uint32 tx_count;
    cyg_uint32 tx_complete;
    cyg_uint32 tx_dropped;
} STATISTICS;


extern STATISTICS statistics[CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT];
#ifdef CYGDBG_DEVS_ETH_RDC_R6040_KEEP_6040_STATISTICS
extern R6040_COUNTERS r6040_counters[CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT];
#endif

#endif // KEEP_STATISTICS

// ------------------------------------------------------------------------
//
//                      DEVICES AND PACKET QUEUES
//
// ------------------------------------------------------------------------

#ifndef MAX_RX_DESCRIPTORS
#define MAX_RX_DESCRIPTORS	32     // number of Rx descriptors
#endif
#ifndef MAX_TX_DESCRIPTORS
#define MAX_TX_DESCRIPTORS	32     // number of Tx descriptors
#endif

typedef struct r6040 {
    cyg_uint8                           // (split up for atomic byte access)
        found:1,                        // was hardware discovered?
        mac_addr_ok:1,                  // can we bring up?
        active:1,                       // has this if been brung up?
        hardwired_esa:1,                // set if ESA is hardwired via CDL
        promisc:1,                      // set if in promisc mode
        multicast_all:1,                // set if MultiCastALL mode
        duplex:1;                	// set if Full/half duplex mode
    cyg_uint8  index;                   // 0 or 1 or whatever
    cyg_uint32 devid;                   // PCI device id
    cyg_uint32 memory_address;          // PCI memory address
    cyg_uint32 io_address;              // memory mapped I/O address
    cyg_uint8  mac_address[6];          // mac (hardware) address
    void *ndp;                          // Network Device Pointer

    cyg_uint8 tx_free_cnt;		// Number of free TX descriptors
    cyg_uint8 rx_free_cnt;		// Number of free RX descriptors
    cyg_uint16 mcr0;			// MAC Control Register 0
    cyg_uint16 phy_addr;		// PHY Chip Address

    cyg_uint8* rx_ring[MAX_RX_DESCRIPTORS];   // location of Rx descriptors

    int tx_descriptor_add;              // descriptor index for additions
    int tx_descriptor_remove;           // descriptor index for remove

    int rx_descriptor_add;              // descriptor index for additions
    int rx_descriptor_remove;           // descriptor index for remove

    cyg_uint8* tx_ring[MAX_TX_DESCRIPTORS];  // location of Tx descriptors
    unsigned long tx_keys[MAX_TX_DESCRIPTORS];
                                        // keys for tx q management

    // Interrupt handling stuff
    cyg_vector_t    vector;             // interrupt vector
    cyg_handle_t    interrupt_handle;   // handle for int.handler
    cyg_interrupt   interrupt_object;

#ifdef KEEP_STATISTICS
    void *p_statistics;                 // pointer to statistical counters
#endif

} R6040;


// ------------------------------------------------------------------------

#ifdef KEEP_STATISTICS
void update_statistics(struct r6040* p_r6040);
#endif


#ifdef CYGDBG_DEVS_ETH_RDC_R6040_KEEP_6040_STATISTICS
#define ETH_STATS_INIT( p ) \
        update_statistics( (struct r6040 *)((p)->driver_private) )
#else
#define ETH_STATS_INIT( p ) // otherwise do nothing
#endif

#define CYGDAT_DEVS_ETH_DESCRIPTION "RDC Knight FastEthernet (R6040)"

#define ETH_DEV_DOT3STATSETHERCHIPSET 1,3,6,1,2,1,10,7,8,2,5

#endif /* ifndef CYGONCE_DEVS_ETH_RDC_R6040_INFO_H */

/* EOF r6040_info.h */

