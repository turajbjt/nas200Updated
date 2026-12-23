//==========================================================================
//
//      if_r6040.c V0.9C 03-17-2005	For Amit
//
//	RDC R6040 ethernet driver
//
//==========================================================================
//####ECOSGPLCOPYRIGHTBEGIN####
// -------------------------------------------
// This file is part of eCos, the Embedded Configurable Operating System.
// Copyright (C) 1998, 1999, 2000, 2001, 2002, 2003 Red Hat, Inc.
// Copyright (C) 2002, 2003 Gary Thomas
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
//####BSDCOPYRIGHTBEGIN####
//
// -------------------------------------------
//
// Portions of this software may have been derived from OpenBSD or
// other sources, and are covered by the appropriate copyright
// disclaimers included herein.
//
// -------------------------------------------
//
//####BSDCOPYRIGHTEND####
//==========================================================================
//#####DESCRIPTIONBEGIN####
//
// Author(s):    Sten
// Contributors: Ron Spence, Pacific Softworks, jskov, hmt, gthomas
// Date:         2005-02-03
// Purpose:      
// Description:  hardware driver for RDC R6040 fast ethernet
// Notes:        R6040 is a peripheral of R8610 or R3210 SOC
//
//####DESCRIPTIONEND####
//
//#### Modification ####
//
// 03-17-2005 17:17	Sten, Swap MAC0/1 finding sequence for AMIT board
//			modify pci_init_find_6040s(), first is MAC1, then MAC0
//==========================================================================

#include <pkgconf/system.h>
#ifdef CYGPKG_IO_ETH_DRIVERS
#include <pkgconf/io_eth_drivers.h>
#endif
#include <pkgconf/devs_eth_rdc_r6040.h>

#include <cyg/infra/cyg_type.h>
#include <cyg/infra/cyg_ass.h>
#include <cyg/hal/hal_arch.h>
#include <cyg/hal/hal_intr.h>
#include <cyg/infra/diag.h>
#include <cyg/hal/hal_if.h>
#include <cyg/hal/drv_api.h>
#include <cyg/io/eth/netdev.h>
#include <cyg/io/eth/eth_drv.h>
#include <pkgconf/r8610.h>

#ifdef CYGPKG_NET
#include <pkgconf/net.h>
#include <net/if.h>  /* Needed for struct ifnet */
#endif

#ifdef CYGPKG_IO_PCI
#include <cyg/io/pci.h>
// So we can check the validity of the PCI window against the MLTs opinion,
// and thereby what the malloc heap consumes willy-nilly:
#include CYGHWR_MEMORY_LAYOUT_H
#else
#error "Need PCI package here"
#endif

// Exported statistics and the like
#include <cyg/devs/eth/r6040_info.h>
#include <cyg/io/eth/eth_drv_stats.h>
#include CYGDAT_DEVS_ETH_RDC_R6040_INL

// ------------------------------------------------------------------------
//#define DEBUG         // Startup printing mainly
//#define DEBUG_R6040 	// This one prints stuff as packets come and go

#ifdef DEBUG_R6040
#define DEBUG_FUNCTION() do { diag_printf("%s\n", __FUNCTION__); } while(0)
#else
#define DEBUG_FUNCTION() do {} while(0)
#endif


// ------------------------------------------------------------------------
// I/O access macros as inlines for type safety

static inline void OUTB(cyg_uint8  value, cyg_uint32 io_address)
{   HAL_WRITE_UINT8( io_address, value );   }

static inline void OUTW(cyg_uint16 value, cyg_uint32 io_address)
{   HAL_WRITE_UINT16( io_address, value );   }

static inline void OUTL(cyg_uint32 value, cyg_uint32 io_address)
{   HAL_WRITE_UINT32( io_address, value );   }

static inline cyg_uint8  INB(cyg_uint32 io_address)
 {   cyg_uint8  _t_; HAL_READ_UINT8(  io_address, _t_ ); return _t_;   }

static inline cyg_uint16 INW(cyg_uint32 io_address)
 {   cyg_uint16 _t_; HAL_READ_UINT16( io_address, _t_ ); return _t_;   }

static inline cyg_uint32 INL(cyg_uint32 io_address)
 {   cyg_uint32 _t_; HAL_READ_UINT32( io_address, _t_ ); return _t_;   }


// ------------------------------------------------------------------------
// Macros for writing shared memory structures - no need for byte flipping

#define READMEM8(   _reg_, _val_ ) ((_val_) = *((volatile CYG_BYTE *)(_reg_)))
#define WRITEMEM8(  _reg_, _val_ ) (*((volatile CYG_BYTE *)(_reg_)) = (_val_))
#define READMEM16(  _reg_, _val_ ) ((_val_) = *((volatile CYG_WORD16 *)(_reg_)))
#define WRITEMEM16( _reg_, _val_ ) (*((volatile CYG_WORD16 *)(_reg_)) = (_val_))
#define READMEM32(  _reg_, _val_ ) ((_val_) = *((volatile CYG_WORD32 *)(_reg_)))
#define WRITEMEM32( _reg_, _val_ ) (*((volatile CYG_WORD32 *)(_reg_)) = (_val_))

// ------------------------------------------------------------------------
// Map from CPU-view addresses to PCI-bus master's view - however that is:

#define VIRT_TO_BUS( _x_ ) virt_to_bus((cyg_uint32)(_x_))
static inline cyg_uint32 virt_to_bus(cyg_uint32 p_memory)
{ return CYGARC_PHYSICAL_ADDRESS(p_memory);    }

// ------------------------------------------------------------------------
//
//               RECEIVE FRAME DESCRIPTORS
//
// ------------------------------------------------------------------------
#define	MAX_BUF_SIZE	0x600	// Maximum Buffer Size
#define	BUF_START	32	// Buffer start offset
#define	DS_SIZE		32	// Descriptor Size 32 byte
#define	DS_STATUS	0	// Descriptor strcture :Status
#define	DS_LEN		2	// Descriptor strcture :Length
#define	DS_BUFP		4	// Descriptor strcture :Buffer pointer
#define	DS_NDSP		8	// Descriptor strcture :Next Descriptor pointer

#define MAC1_PHY_ADDR	1
#define MAC2_PHY_ADDR	2

// ------------------------------------------------------------------------
//
//                       STATISTICAL COUNTER STRUCTURE
//
// ------------------------------------------------------------------------
#ifdef KEEP_STATISTICS
STATISTICS statistics[CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT];
R6040_COUNTERS r6040_counters[CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT];
#endif // KEEP_STATISTICS

// ------------------------------------------------------------------------
//
//                      DEVICES AND PACKET QUEUES
//
// ------------------------------------------------------------------------

#define MAX_RX_PACKET_SIZE  1536        // maximum Rx packet size
#define MAX_TX_PACKET_SIZE  1536        // maximum Tx packet size


// ------------------------------------------------------------------------
// Use arrays provided by platform header to verify pointers.
#ifdef CYGDBG_USE_ASSERTS
#define CHECK_NDP_SC_LINK()                                             \
    CYG_MACRO_START                                                     \
    int i, valid_netdev = 0, valid_sc = 0;                              \
    for(i = 0; i < CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT; i++) {       \
        if (r6040_netdev_array[i] == ndp) valid_netdev = 1;            \
        if (r6040_sc_array[i] == sc) valid_sc = 1;                     \
        if (valid_sc || valid_netdev) break;                            \
    }                                                                   \
    CYG_ASSERT( valid_netdev, "Bad ndp" );                              \
    CYG_ASSERT( valid_sc, "Bad sc" );                                   \
    CYG_ASSERT( (void *)p_r6040 == r6040_sc_array[i]->driver_private, \
                "sc pointer bad" );                                     \
    CYG_MACRO_END
#else
#define CHECK_NDP_SC_LINK()
#endif

#define IF_BAD_6040( _p_ )                                             \
if (({                                                                  \
    int i, valid_p = 0;                                                 \
    for(i = 0; i < CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT; i++) {       \
        if (r6040_priv_array[i] == (_p_)) {                            \
            valid_p = 1;                                                \
            break;                                                      \
        }                                                               \
    }                                                                   \
    CYG_ASSERT(valid_p, "Bad pointer-to-r6040");                       \
    (!valid_p);                                                         \
}))

// ------------------------------------------------------------------------
//
// Managing the memory that is windowed onto the PCI bus
//
// ------------------------------------------------------------------------

static cyg_uint32 r6040_heap_size;
static cyg_uint8 *r6040_heap_base;
static cyg_uint8 *r6040_heap_free;

// ------------------------------------------------------------------------
//
//                       FUNCTION PROTOTYPES
//
// ------------------------------------------------------------------------

static int pci_init_find_6040s(void);

static void r6040_set_mac_address(struct r6040* p_r6040);

static void InitRxRing(struct r6040* p_r6040);
static void ResetRxRing(struct r6040* p_r6040);
static void InitTxRing(struct r6040* p_r6040);
static void ResetTxRing(struct r6040* p_r6040);
static void r6040_stop( struct eth_drv_sc *sc );

static void
r6040_dsr(cyg_vector_t vector, cyg_ucount32 count, cyg_addrword_t data);
static cyg_uint32 r6040_isr(cyg_vector_t vector, cyg_addrword_t data);
static int r6040_up(struct r6040* p_r6040, int promisc);

#ifdef ETH_DRV_SET_MC_LIST
static void r6040_set_multicast(struct r6040* p_r6040,
                                int num_addrs,
                                cyg_uint8 *address_list );
#endif // ETH_DRV_SET_MC_ALL

static cyg_uint16 phy_read(struct r6040* p_r6040, cyg_uint8 idx);
static void phy_write(struct r6040* p_r6040, cyg_uint8 idx, cyg_uint16 dat);
static void chk_phy_mode(struct r6040* p_r6040);

// ------------------------------------------------------------------------
// Memory management
//
// Simply carve off from the front of the PCI mapped window into real memory

static void*
pciwindow_mem_alloc(int size)
{
    void *p_memory;
    int _size = size;

    CYG_ASSERT(
        (CYGHWR_RDC_R6040_PCI_MEM_MAP_BASE <= (int)r6040_heap_free)
        &&
        ((CYGHWR_RDC_R6040_PCI_MEM_MAP_BASE + 
          CYGHWR_RDC_R6040_PCI_MEM_MAP_SIZE) > (int)r6040_heap_free)
        &&
        (0 < r6040_heap_size)
        &&
        (CYGHWR_RDC_R6040_PCI_MEM_MAP_SIZE >= r6040_heap_size)
        &&
        (CYGHWR_RDC_R6040_PCI_MEM_MAP_BASE == (int)r6040_heap_base),
        "Heap variables corrupted" );

    p_memory = (void *)0;
    size = (size + 3) & ~3;
    if ( (r6040_heap_free+size) < (r6040_heap_base+r6040_heap_size) ) {
        cyg_uint32 *p;
        p_memory = (void *)r6040_heap_free;
        r6040_heap_free += size;
        for ( p = (cyg_uint32 *)p_memory; _size > 0; _size -= 4 )
            *p++ = 0;
    }

#ifdef CYGHWR_DEVS_ETH_RDC_R6040_PCIMEM_DISCONTIGUOUS
    // Then the underlying physical address can have breaks in it.
    // We cannot use such a block, clearly, so we just discard and re-do.
    if ( p_memory ) {
        char *bpm = (char *)VIRT_TO_BUS( p_memory );
        char *bmf = (char *)VIRT_TO_BUS( r6040_heap_free );
        
        if ( bpm + size != bmf ) {
            // then we found a break; retry:
            if ( (r6040_heap_free+size) < (r6040_heap_base+r6040_heap_size) ) {
                cyg_uint32 *p;
                p_memory = (void *)r6040_heap_free;
                r6040_heap_free += size;
                for ( p = (cyg_uint32 *)p_memory; _size > 0; _size -= 4 )
                    *p++ = 0;
            }
        }
    }
#endif
    CYG_ASSERT(
        NULL == p_memory ||
        VIRT_TO_BUS( p_memory ) + size == VIRT_TO_BUS( r6040_heap_free ),
        "Discontiguous PCI memory in real addresses" );

    return p_memory;
}

// ------------------------------------------------------------------------
//
//                NETWORK INTERFACE INITIALIZATION
//
//  Function : Init6040
//
//  Description :
//       This routine resets, configures, and initializes the chip.
//       It also clears the ethernet statistics structure, and selects
//       which statistics are supported by this driver.
//
// ------------------------------------------------------------------------
static bool
r6040_init(struct cyg_netdevtab_entry * ndp)
{
    static int initialized = 0; // only probe PCI et al *once*

    struct eth_drv_sc *sc;
    cyg_uint32 ioaddr;
    struct r6040 *p_r6040;
    unsigned char mac[6];
    DEBUG_FUNCTION();

    sc = (struct eth_drv_sc *)(ndp->device_instance);
    p_r6040 = (struct r6040 *)(sc->driver_private);

    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "Bad device private pointer %x\n", sc->driver_private );
#endif
        return 0;
    }

    CHECK_NDP_SC_LINK();

    if ( 0 == initialized++ ) {
        // then this is the first time ever:
        if ( ! pci_init_find_6040s() ) {
#ifdef DEBUG
            diag_printf( "pci_init_find_6040s failed\n" );
#endif
            return 0;
        }
    }

    // If this device is not present, exit
    if (0 == p_r6040->found)
        return 0;

    p_r6040->mac_addr_ok = 0;

    ioaddr = p_r6040->io_address; // get I/O address for 6040

    memcpy(mac,0xfffe0000+0x1f9f0,6);
	if((memcmp(mac,"\x00\x00\x00\x00\x00\x00",6) == 0)
	 ||(memcmp(mac,"\xff\xff\xff\xff\xff\xff",6) == 0) ){
		mac[0]=0x0;
		mac[1]=0x1;
		mac[2]=0x2;
		mac[3]=0x3;
		mac[4]=0x4;
		mac[5]=0x5;
		
	}	
    if (!p_r6040->hardwired_esa) {
        // Set Hardwire the address by default.
        p_r6040->mac_address[0] = mac[0];
        p_r6040->mac_address[1] = mac[1];
        p_r6040->mac_address[2] = mac[2];
        p_r6040->mac_address[3] = mac[3];
        p_r6040->mac_address[4] = mac[4];
        p_r6040->mac_address[5] = mac[5];
    	p_r6040->mac_addr_ok = 1;
    }

#ifdef DEBUG
    diag_printf("r6040_init: MAC Address = %02X %02X %02X %02X %02X %02X\n",
              p_r6040->mac_address[0], p_r6040->mac_address[1],
              p_r6040->mac_address[2], p_r6040->mac_address[3],
              p_r6040->mac_address[4], p_r6040->mac_address[5]);
#endif
    
    // and record the net dev pointer
    p_r6040->ndp = (void *)ndp;
    
    p_r6040->promisc = 1;  	// None of these initially
    p_r6040->multicast_all = 1;
    p_r6040->active = 0;    	// So far non-active 
    p_r6040->mcr0 = 0x1002;    	// TX/RX start
    p_r6040->tx_free_cnt = MAX_TX_DESCRIPTORS;
    p_r6040->rx_free_cnt = MAX_RX_DESCRIPTORS;
    p_r6040->tx_descriptor_add = 0;
    p_r6040->tx_descriptor_remove = 0;
    p_r6040->rx_descriptor_add = 0;
    p_r6040->rx_descriptor_remove = 0;
    p_r6040->phy_addr = MAC1_PHY_ADDR;

    InitRxRing(p_r6040);
    InitTxRing(p_r6040);

    // Initialize upper level driver
    if ( p_r6040->mac_addr_ok )
        (sc->funs->eth_drv->init)(sc, &(p_r6040->mac_address[0]) );
    else
        (sc->funs->eth_drv->init)(sc, NULL );

    return (1);
}

// ------------------------------------------------------------------------
//
//  Function : r6040_start
//
// ------------------------------------------------------------------------
static void 
r6040_start( struct eth_drv_sc *sc, unsigned char *enaddr, int flags )
{
    struct r6040 *p_r6040;
    cyg_uint32 ioaddr;

    DEBUG_FUNCTION();

#ifdef CYGPKG_NET
    struct ifnet *ifp = &sc->sc_arpcom.ac_if;
#endif

    p_r6040 = (struct r6040 *)sc->driver_private;
    ioaddr = p_r6040->io_address; // get 6040's I/O address
    
    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "r6040_start: Bad device pointer %x\n", p_r6040 );
#endif
        return;
    }

    if ( ! p_r6040->mac_addr_ok ) {
#ifdef DEBUG
        diag_printf("r6040_start %d: invalid MAC address, "
                  "can't bring up interface\n",
                  p_r6040->index );
#endif
        return;
    }

    if ( p_r6040->active )
        r6040_stop( sc );

    // Enable device
    p_r6040->active = 1;

    /* Enable promiscuous mode if requested, recept all frames always.
     */
    p_r6040->promisc = 0
#ifdef CYGPKG_NET
                     || !!(ifp->if_flags & IFF_PROMISC)
#endif
#ifdef ETH_DRV_FLAGS_PROMISC_MODE
                     || !!(flags & ETH_DRV_FLAGS_PROMISC_MODE)
#endif
            ;

    r6040_up(p_r6040, p_r6040->promisc );

}

// ------------------------------------------------------------------------
//
//  Function : BringDown6040
//
// ------------------------------------------------------------------------

static void
r6040_stop( struct eth_drv_sc *sc )
{
    struct r6040 *p_r6040;
    cyg_uint32 ioaddr;

    DEBUG_FUNCTION();

    p_r6040 = (struct r6040 *)sc->driver_private;
    ioaddr = p_r6040->io_address; // get 6040's I/O address

    p_r6040->active = 0;               	// stop people tormenting it
    OUTW(0x0000, ioaddr + 0x40);	// Disable MAC interrupt
    OUTW(0x0001, ioaddr + 0x04);	// Reset MAC
    CYGACC_CALL_IF_DELAY_US(10000);	// Delay 10ms to wait reset complte
}


// ------------------------------------------------------------------------
//
//  Function : InitRxRing
//
// ------------------------------------------------------------------------
static void
InitRxRing(struct r6040* p_r6040)
{
    int i;
    cyg_uint8 *rfd;
    cyg_uint8 *p_rfd = 0;

    DEBUG_FUNCTION();

    for ( i = 0; i < MAX_RX_DESCRIPTORS; i++ ) {
	/* Allocate descriptor memory and check address */
        rfd = (cyg_uint8 *)pciwindow_mem_alloc(DS_SIZE + MAX_BUF_SIZE);
        CYG_ASSERT( (cyg_uint8 *)rfd >= r6040_heap_base, "rfd under" );
        CYG_ASSERT( (cyg_uint8 *)rfd <  r6040_heap_free, "rfd over" );

	/* Decriptor field initilize and Ring pointer assign */
        p_r6040->rx_ring[i] = rfd;
        if ( i )
            WRITEMEM32(p_rfd+DS_NDSP, VIRT_TO_BUS(rfd));
        p_rfd = (cyg_uint8 *)rfd;	/* Previous descr pointer */

    }
    // link last Descriptor to first:
    WRITEMEM32(p_rfd+DS_NDSP,
                     VIRT_TO_BUS(p_r6040->rx_ring[0]));

    ResetRxRing( p_r6040 );

#ifdef DEBUG
    for ( i = 0; i < MAX_RX_DESCRIPTORS; i++ ) {
    	cyg_uint16 dat0, dat1;
	cyg_uint32 dat2, dat3;
	rfd = p_r6040->rx_ring[i];
	READMEM16(rfd+DS_STATUS, dat0);
	READMEM16(rfd+DS_LEN, dat1);
	READMEM32(rfd+DS_BUFP, dat2);
	READMEM32(rfd+DS_NDSP, dat3);
diag_printf("RX DESC%d LP:%lx S:%x L:%x BUF:%lx ND:%lx\n", i, rfd, dat0, dat1, dat2, dat3);
    }
#endif
}

// ------------------------------------------------------------------------
//
//  Function : ResetRxRing
//
// ------------------------------------------------------------------------
static void
ResetRxRing(struct r6040* p_r6040)
{
    cyg_uint8 *rfd;
    int i;

    DEBUG_FUNCTION();

    for ( i = 0; i < MAX_RX_DESCRIPTORS; i++ ) {
        rfd = p_r6040->rx_ring[i];
        CYG_ASSERT( (cyg_uint8 *)rfd >= r6040_heap_base, "rfd under" );
        CYG_ASSERT( (cyg_uint8 *)rfd <  r6040_heap_free, "rfd over" );

        WRITEMEM32(rfd + DS_BUFP, VIRT_TO_BUS(rfd) + DS_SIZE);
        WRITEMEM16(rfd + DS_LEN, 0);		/* Length field = 0 */
        WRITEMEM16(rfd + DS_STATUS, 0x8000 );	/* Own=1 */
    }
    p_r6040->rx_descriptor_add = 0;
    p_r6040->rx_descriptor_remove = 0;
}

// ------------------------------------------------------------------------
//
//  Function : PacketRxReady     (Called from delivery thread & foreground)
//
// ------------------------------------------------------------------------
static void
PacketRxReady(struct r6040* p_r6040)
{
    cyg_uint8 *rxd;
    int next_descriptor;
    int length;
    struct cyg_netdevtab_entry *ndp;
    struct eth_drv_sc *sc;
    cyg_uint32 ioaddr;

    DEBUG_FUNCTION();

    ndp = (struct cyg_netdevtab_entry *)(p_r6040->ndp);
    sc = (struct eth_drv_sc *)(ndp->device_instance);

    CHECK_NDP_SC_LINK();

    ioaddr = p_r6040->io_address;

    next_descriptor = p_r6040->rx_descriptor_remove;
    rxd = p_r6040->rx_ring[next_descriptor];

    CYG_ASSERT( (cyg_uint8 *)p_rfd >= r6040_heap_base, "rxd under" );
    CYG_ASSERT( (cyg_uint8 *)p_rfd <  r6040_heap_free, "rxd over" );

    while ( p_r6040->rx_free_cnt ) {
        cyg_uint16 rxstatus;

        READMEM16(rxd + DS_STATUS, rxstatus);
        if (rxstatus & 0x8000)		/* OWN bit=1, no packet coming */
            break;

        READMEM16(rxd + DS_LEN, length);

#ifdef DEBUG
        diag_printf( "PacketRxReady0: IDX %d, RXD %x, rx_remove %d, STS %x, rx_free_cnt %d, len %x \n", 
                   p_r6040->index, rxd, next_descriptor, rxstatus, p_r6040->rx_free_cnt, length );
#endif

        // Check for bogusly short packets; can happen in promisc mode:
        // Asserted against and checked by upper layer driver.
#ifdef CYGPKG_NET
        if ( length > sizeof( struct ether_header ) )
            // then it is acceptable; offer the data to the network stack
#endif
	{
	p_r6040->rx_free_cnt--;		/* One packet come & wait to process */
        (sc->funs->eth_drv->recv)( sc, length );
	}

#ifdef KEEP_STATISTICS
        statistics[p_r6040->index].rx_deliver++;
#endif
        if (++next_descriptor >= MAX_RX_DESCRIPTORS)
            next_descriptor = 0;
        rxd = p_r6040->rx_ring[next_descriptor];

        CYG_ASSERT( (cyg_uint8 *)p_rfd >= r6040_heap_base, "rfd under" );
        CYG_ASSERT( (cyg_uint8 *)p_rfd <  r6040_heap_free, "rfd over" );

#ifdef CYGPKG_IO_ETH_DRIVERS_STAND_ALONE
	// Can't deliver more than one packet in polled standalone mode
	break;
#endif
#ifdef DEBUG
        diag_printf( "PacketRxReady1: RXD %x, rx_remove %d \n", rxd, next_descriptor);
#endif
    }

    p_r6040->rx_descriptor_remove = next_descriptor;
}

// and the callback function

static void 
r6040_recv( struct eth_drv_sc *sc, struct eth_drv_sg *sg_list, int sg_len )
{
    struct r6040 *p_r6040;
    cyg_uint8 *rxd;
    int total_len;
    struct eth_drv_sg *last_sg;
    volatile cyg_uint8 *from_p;
    cyg_uint16 rxstatus;
    cyg_uint32 ioaddr;

    DEBUG_FUNCTION();

    p_r6040 = (struct r6040 *)sc->driver_private;
    ioaddr = p_r6040->io_address;      // get device I/O address
    
    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "r6040_recv: Bad device pointer %x\n", p_r6040 );
#endif
        return;
    }

    rxd = p_r6040->rx_ring[p_r6040->rx_descriptor_add];
    
    CYG_ASSERT( (cyg_uint8 *)rxd >= r6040_heap_base, "rfd under" );
    CYG_ASSERT( (cyg_uint8 *)rxd <  r6040_heap_free, "rfd over" );

    READMEM16(rxd + DS_STATUS, rxstatus);
    READMEM16(rxd + DS_LEN, total_len);
    if ( rxstatus & 0x8000 )	/* If OWN=1, no RX packet */
        return;

//    total_len -= 4;	/* Skip CRC 4 byte */
    
#ifdef DEBUG
    diag_printf("r6040_recv0: IDX %d, RXD %x, rx_free_cnt %d, rx_add %x, status:%x, len %d, SGL:%d \n",
         p_r6040->index, rxd, p_r6040->rx_free_cnt, p_r6040->rx_descriptor_add,
         rxstatus, total_len, sg_len);
#endif

    /* Move to next RX descriptor */
    if (++p_r6040->rx_descriptor_add >= MAX_RX_DESCRIPTORS) 
	p_r6040->rx_descriptor_add = 0;
    p_r6040->rx_free_cnt++;
    // Copy the data to the network stack
    from_p = rxd + BUF_START;

#ifdef DEBUG
{
	int i;
	diag_printf("\n== RX Data %d \n", total_len);
	for (i = 0; i < total_len; i++) {
		if ( !(i % 16) ) diag_printf("\n");
		diag_printf("%02x ", *(cyg_uint8 *) (from_p+i));
	}
}
#endif

    // check we have memory to copy into; we would be called even if
    // caller was out of memory in order to maintain our state.
    if ( 0 == sg_len || 0 == sg_list ) {
        WRITEMEM16(rxd + DS_STATUS, 0x8000); /* Reuse RX descriptor */
        return; // caller was out of mbufs
    }

    CYG_ASSERT( 0 < sg_len, "sg_len underflow" );
    CYG_ASSERT( MAX_ETH_DRV_SG >= sg_len, "sg_len overflow" );

    for ( last_sg = &sg_list[sg_len]; sg_list < last_sg; sg_list++ ) {
        cyg_uint8 *to_p;
        int l;
            
        to_p = (cyg_uint8 *)(sg_list->buf);
        l = sg_list->len;

        CYG_ASSERT( 0 <= l, "sg length -ve" );

        if ( 0 >= l || 0 == to_p ) {
            WRITEMEM16(rxd + DS_STATUS, 0x8000); /* Reuse RX descriptor */
            return; // caller was out of mbufs
	}

        if ( l > total_len )
            l = total_len;


        memcpy( to_p, (unsigned char *)from_p, l );
        from_p += l;
        total_len -= l;
    }

    /* Rx data already copy to the upper buffer, now can reuse RX descriptor */
    WRITEMEM16(rxd + DS_STATUS, 0x8000); /* Reuse RX descriptor */

    /* Signal RX ready */
    OUTW(p_r6040->mcr0, ioaddr);	/* Signal RX ready */

#ifdef DEBUG
    diag_printf("r6040_recv1: RXD %x, rx_free_cnt %d, rx_add %x\n",
         rxd, p_r6040->rx_free_cnt, p_r6040->rx_descriptor_add);
#endif

    CYG_ASSERT( 0 == total_len, "total_len mismatch in rx" );
    CYG_ASSERT( last_sg == sg_list, "sg count mismatch in rx" );
    CYG_ASSERT( rxd + DS_BUFP < from_p, "from_p wild in rx" );
    CYG_ASSERT( rxd + DS_BUFP + MAX_RX_PACKET_SIZE >= from_p,
                "from_p overflow in rx" );
}


// ------------------------------------------------------------------------
//
//  Function : InitTxRing
//
// ------------------------------------------------------------------------
static void
InitTxRing(struct r6040* p_r6040)
{
    int i;
    cyg_uint8 *tdp;
    cyg_uint8 *p_tdp = 0;

    DEBUG_FUNCTION();

    for ( i = 0; i < MAX_TX_DESCRIPTORS; i++) {
        tdp = (cyg_uint8 *)pciwindow_mem_alloc(DS_SIZE + MAX_BUF_SIZE);
        p_r6040->tx_ring[i] = (cyg_uint8 *) tdp;
        if ( i )
            WRITEMEM32(p_tdp + DS_NDSP, VIRT_TO_BUS(tdp));
        p_tdp = (cyg_uint8 *)tdp;		/* Previous descr pointer */
    }
    // link last Descriptor to first:
    WRITEMEM32(p_tdp + DS_NDSP,
                     VIRT_TO_BUS(p_r6040->tx_ring[0]));

    ResetTxRing(p_r6040);

#ifdef DEBUG
    for ( i = 0; i < MAX_TX_DESCRIPTORS; i++ ) {
    	cyg_uint16 dat0, dat1;
	cyg_uint32 dat2, dat3;
	tdp = (cyg_uint8 *) p_r6040->tx_ring[i];
	READMEM16(tdp+DS_STATUS, dat0);
	READMEM16(tdp+DS_LEN, dat1);
	READMEM32(tdp+DS_BUFP, dat2);
	READMEM32(tdp+DS_NDSP, dat3);
diag_printf("TX DESC%d LP:%lx S:%x L:%x BUF:%lx ND:%lx\n", i, tdp, dat0, dat1, dat2, dat3);
    }
#endif
}

// ------------------------------------------------------------------------
//
//  Function : ResetTxRing
//
// ------------------------------------------------------------------------
static void
ResetTxRing(struct r6040* p_r6040)
{
    int i;
    cyg_uint8 *tdp;

    DEBUG_FUNCTION();

    for ( i = 0; i < MAX_TX_DESCRIPTORS; i++) {
        tdp = (cyg_uint8 *) p_r6040->tx_ring[i];
        CYG_ASSERT( (cyg_uint8 *)tdp >= r6040_heap_base, "txcb under" );
        CYG_ASSERT( (cyg_uint8 *)tdp <  r6040_heap_free, "txcb over" );

        WRITEMEM16(tdp + DS_STATUS, 0);
        WRITEMEM16(tdp + DS_LEN, 0);
        WRITEMEM32(tdp + DS_BUFP, VIRT_TO_BUS(tdp) + DS_SIZE);
    }
}

// ------------------------------------------------------------------------
//
//  Function : TxDone          (Called from delivery thread)
//
// This returns Tx's from the Tx Machine to the stack (ie. reports
// completion) - allowing for missed interrupts, and so on.
// ------------------------------------------------------------------------

static void
TxDone(struct r6040* p_r6040)
{
    cyg_uint16 txstatus;
    cyg_uint8 *txd;
    unsigned long key;
    struct cyg_netdevtab_entry *ndp;
    struct eth_drv_sc *sc;
    int tx_descriptor_remove = p_r6040->tx_descriptor_remove;

    DEBUG_FUNCTION();

    ndp = (struct cyg_netdevtab_entry *)(p_r6040->ndp);
    sc = (struct eth_drv_sc *)(ndp->device_instance);

    CHECK_NDP_SC_LINK();
    
    while ( p_r6040->tx_free_cnt < MAX_TX_DESCRIPTORS ) {
        txd = p_r6040->tx_ring[ tx_descriptor_remove ];
        key = p_r6040->tx_keys[ tx_descriptor_remove ];

        READMEM16(txd + DS_STATUS, txstatus);

	/* TX Descriptor OWN=1, not complete */
        if (txstatus & 0x8000) 
            break;

        // Zero the key in global state before the callback:
        p_r6040->tx_keys[ tx_descriptor_remove ] = 0;

#ifdef DEBUG
        diag_printf("TxDone: IDX %d, tx_free_cnt %d, tx_remove %d, sts %x, KEY %x TXD %x\n",
                  p_r6040->index, p_r6040->tx_free_cnt, p_r6040->tx_descriptor_remove, txstatus, key, txd );
#endif
        // tx_done() can now cope with a NULL key, no guard needed here
        (sc->funs->eth_drv->tx_done)( sc, key, 1 /* status */ );
        
        if ( ++tx_descriptor_remove >= MAX_TX_DESCRIPTORS )
            tx_descriptor_remove = 0;
        p_r6040->tx_free_cnt++;
    }
    p_r6040->tx_descriptor_remove = tx_descriptor_remove;
}


// ------------------------------------------------------------------------
//
//  Function : r6040_can_send
//
// ------------------------------------------------------------------------

static int 
r6040_can_send(struct eth_drv_sc *sc)
{
    struct r6040 *p_r6040;

    DEBUG_FUNCTION();

    p_r6040 = (struct r6040 *)sc->driver_private;

    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "r6040_can_send: Bad device pointer %x\n", p_r6040 );
#endif
        return 0;
    }
    
#ifdef DEBUG
    diag_printf( "r6040_can_send: tx free cnt = %x\n", p_r6040->tx_free_cnt );
#endif

    return p_r6040->tx_free_cnt;
}

// ------------------------------------------------------------------------
//
//  Function : r6040_send
//
// ------------------------------------------------------------------------

static void 
r6040_send(struct eth_drv_sc *sc,
            struct eth_drv_sg *sg_list, int sg_len, int total_len,
            unsigned long key)
{
    struct r6040 *p_r6040;
    int tx_descriptor_add;
    cyg_uint8 *txd;
    cyg_uint32 ioaddr;

    DEBUG_FUNCTION();

//    r6040_deliver( sc );	/* To free the block RX packets */

    p_r6040 = (struct r6040 *)sc->driver_private;

    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "r6040_send: Bad device pointer %x\n", p_r6040 );
#endif
        return;
    }

#ifdef DEBUG
    diag_printf("r6040_send0: IDX %d, SGL %d, TL %d bytes, KEY %x desc_add %d\n",
              p_r6040->index, sg_len, total_len, key, p_r6040->tx_descriptor_add );
#endif

    if ( ! p_r6040->active )
        return;                         // device inactive, no return
#ifdef KEEP_STATISTICS
    statistics[p_r6040->index].tx_count++;
#endif

    if ( !p_r6040->tx_free_cnt ) {
#ifdef KEEP_STATISTICS
        statistics[p_r6040->index].tx_dropped++;
#endif
#ifdef DEBUG
        diag_printf( "r6040_send: Queue full, device %x, key %x\n",
                   p_r6040, key );
#endif
    }
    else {
        struct eth_drv_sg *last_sg;
        volatile cyg_uint8 *to_p;

    	ioaddr = p_r6040->io_address;      // get device I/O address
        tx_descriptor_add = p_r6040->tx_descriptor_add;
        p_r6040->tx_keys[tx_descriptor_add] = key;
        txd = (cyg_uint8 *)p_r6040->tx_ring[tx_descriptor_add];

        CYG_ASSERT( (cyg_uint8 *)txd >= r6040_heap_base, "txcb under" );
        CYG_ASSERT( (cyg_uint8 *)txd <  r6040_heap_free, "txcb over" );

	/* Set TX descriptor length field, 
	   if length less than 60 byte, directly padding to 60byte */
	if (total_len < 60)
		WRITEMEM16(txd + DS_LEN, 60);
	else
		WRITEMEM16(txd + DS_LEN, total_len);


        // Copy from the sglist into the txcb
        to_p = txd + BUF_START;

        CYG_ASSERT( 0 < sg_len, "sg_len underflow" );
        CYG_ASSERT( MAX_ETH_DRV_SG >= sg_len, "sg_len overflow" );

        for ( last_sg = &sg_list[sg_len]; sg_list < last_sg; sg_list++ ) {
            cyg_uint8 *from_p;
            int l;
            
            from_p = (cyg_uint8 *)(sg_list->buf);
            l = sg_list->len;

            if ( l > total_len )
                l = total_len;

#ifdef DEBUG
{
	int i;
	diag_printf("\n== TX Data %d \n", l);
	for (i = 0; i < l; i++) {
		if ( !(i % 16) ) diag_printf("\n");
		diag_printf("%02x ", *(cyg_uint8 *) (from_p+i));
	}
}
#endif

            memcpy( (unsigned char *)to_p, from_p, l );
            to_p += l;
            total_len -= l;

            if ( 0 > total_len ) 
                break; // Should exit via sg_last normally
        }

        CYG_ASSERT( 0 == total_len, "length mismatch in tx" );
        CYG_ASSERT( last_sg == sg_list, "sg count mismatch in tx" );
        CYG_ASSERT( txd + BUF_START < to_p, "to_p wild in tx" );
        CYG_ASSERT( txd + BUF_START + MAX_TX_PACKET_SIZE >= to_p,
                    "to_p overflow in tx" );
  
        // Next descriptor
        if ( ++tx_descriptor_add >= MAX_TX_DESCRIPTORS)
            tx_descriptor_add = 0;
        p_r6040->tx_descriptor_add = tx_descriptor_add;
	p_r6040->tx_free_cnt--;

	/* Set TX Descriptor Status field and trigger to send */
	WRITEMEM16(txd + DS_STATUS, 0x8000);
	OUTW(0x01, ioaddr + 0x14);

#ifdef DEBUG
    diag_printf("r6040_send1: desc_add %d, free_tx_cnt %d, TXD %x\n", p_r6040->tx_descriptor_add, p_r6040->tx_free_cnt, txd);
#endif
    }
}

// ------------------------------------------------------------------------
//
//                       INTERRUPT HANDLERS
//
// ------------------------------------------------------------------------

static cyg_uint32
r6040_isr(cyg_vector_t vector, cyg_addrword_t data)
{
    struct r6040* p_r6040 = (struct r6040 *)data;

    DEBUG_FUNCTION();

    cyg_drv_interrupt_mask(p_r6040->vector);
    cyg_drv_interrupt_acknowledge(p_r6040->vector);

    return CYG_ISR_CALL_DSR;	// schedule DSR
}


// ------------------------------------------------------------------------

static void
r6040_dsr(cyg_vector_t vector, cyg_ucount32 count, cyg_addrword_t data)
{
    // This conditioning out is necessary because of explicit calls to this
    // DSR - which would not ever be called in the case of a polled mode
    // usage ie. in RedBoot.
#ifdef CYGPKG_IO_ETH_DRIVERS_NET
    struct r6040* p_r6040 = (struct r6040 *)data;
    struct cyg_netdevtab_entry *ndp =
        (struct cyg_netdevtab_entry *)(p_r6040->ndp);
    struct eth_drv_sc *sc = (struct eth_drv_sc *)(ndp->device_instance);

    DEBUG_FUNCTION();

    // but here, it must be a *sc:
    eth_drv_dsr( vector, count, (cyg_addrword_t)sc );
#else
# ifndef CYGPKG_REDBOOT
#  error Empty r6040 ethernet DSR is compiled.  Is this what you want?
# endif
#endif
}

// ------------------------------------------------------------------------
// Deliver routine:

void
r6040_deliver(struct eth_drv_sc *sc)
{
    struct r6040* p_r6040 = (struct r6040 *)(sc->driver_private);
    cyg_uint32  ioaddr;
    cyg_uint16  intstatus;

    DEBUG_FUNCTION();

    ioaddr = p_r6040->io_address;  
    intstatus = INW(ioaddr + 0x3c);
    OUTW(intstatus, ioaddr + 0x3c);	/* Clear Interrupt status */

#ifdef DEBUG
    if ( intstatus & 0x02)
       diag_printf( "R6040_deliver() RXDU: INTS %x\n", intstatus );
#endif

    // First pass any rx data up the stack
    // Interrupt only set one time but there are many packets coming
    // In Redboot case, it only receive one packet and return
    // If depend on interrupt status, it will missed many packets.
    //if (intstatus & 0x01) PacketRxReady(p_r6040);
    PacketRxReady(p_r6040);

    // Then scan for completed Txen and inform the stack
    //if (intstatus & 0x10) TxDone(p_r6040);
    TxDone(p_r6040);

    // Allow interrupts to happen again
    cyg_drv_interrupt_unmask(p_r6040->vector);
}


// ------------------------------------------------------------------------
// Device table entry to operate the chip in a polled mode.
// Only diddle the interface we were asked to!

void
r6040_poll(struct eth_drv_sc *sc)
{
    struct r6040 *p_r6040;
    p_r6040 = (struct r6040 *)sc->driver_private;
    
    DEBUG_FUNCTION();

    IF_BAD_6040( p_r6040 ) {
#ifdef DEBUG
        diag_printf( "r6040_poll: Bad device pointer %x\n", p_r6040 );
#endif
        return;
    }

    // (no harm in calling this ints-off also, when polled)
    r6040_deliver( sc );

}

// ------------------------------------------------------------------------
// Determine interrupt vector used by a device - for attaching GDB stubs
// packet handler.
int
r6040_int_vector(struct eth_drv_sc *sc)
{
    struct r6040 *p_r6040;
    p_r6040 = (struct r6040 *)sc->driver_private;
    return (p_r6040->vector);
}


// ------------------------------------------------------------------------
//
//  Function : pci_init_find_6040s
//
// This is called exactly once at the start of time to:
//  o scan the PCI bus for objects
//  o record them in the device table
//  o acquire all the info needed for the driver to access them
//  o instantiate interrupts for them
//  o attach those interrupts appropriately
// ------------------------------------------------------------------------
static cyg_pci_match_func find_6040s_match_func;

// RDC 6040 are virtually identical, with different
// dev codes; also 6040 (cutdown) = 0x6040.
static cyg_bool
find_6040s_match_func( cyg_uint16 v, cyg_uint16 d, cyg_uint32 c, void *p )
{
    return
        (0x17F3 == v) &&
        (0x6040 == d);
}

static int
pci_init_find_6040s( void )
{
    cyg_pci_device_id devid, tmp_id[CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT];
    cyg_pci_device dev_info;
    cyg_uint16 cmd;
    int device_index;
    int found_devices = 0, all_device = 0;

#ifdef CYGNUM_DEVS_ETH_RDC_R6040_SEPARATE_MUX_INTERRUPT
    static cyg_handle_t mux_interrupt_handle = 0;
 #endif

    DEBUG_FUNCTION();

    // First initialize the heap in PCI window'd memory
    r6040_heap_size = CYGHWR_RDC_R6040_PCI_MEM_MAP_SIZE;
    r6040_heap_base = (cyg_uint8 *)CYGHWR_RDC_R6040_PCI_MEM_MAP_BASE;
    r6040_heap_free = r6040_heap_base;

    cyg_pci_init();
#ifdef DEBUG
    diag_printf("Finished cyg_pci_init();\n");
#endif

    devid = CYG_PCI_NULL_DEVID;
    for (device_index = 0; 
         device_index < CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT;
         device_index++) {
	tmp_id[device_index] = 0;
        if (cyg_pci_find_matching( &find_6040s_match_func, NULL, &devid )) {
		all_device++;
		tmp_id[device_index] = devid;
	}
    }
#ifdef UPGRADE_BY_MAC1
    /* Swap MAC0/1 sequence for Amit board */
    if (all_device == 2) {
    	devid = tmp_id[0];
    	tmp_id[0] = tmp_id[1];
    	tmp_id[1] = devid;
    }
#endif    
    for (device_index = 0; 
         device_index < CYGNUM_DEVS_ETH_RDC_R6040_DEV_COUNT;
         device_index++) {
        struct r6040 *p_r6040 = r6040_priv_array[device_index];

        p_r6040->index = device_index;

        // See above for find_6040s_match_func - it selects any of several
        // variants.  This is necessary in case we have multiple mixed-type
        // devices on one board in arbitrary orders.
        if ((devid = tmp_id[device_index])) {
#ifdef DEBUG
            diag_printf("eth%d = 6040\n", device_index);
#endif
	    // Allocate it a stats window:
	    p_r6040->p_statistics = pciwindow_mem_alloc(sizeof(R6040_COUNTERS));

            cyg_pci_get_device_info(devid, &dev_info);

            p_r6040->interrupt_handle = 0; // Flag not attached.
            if (cyg_pci_translate_interrupt(&dev_info, &p_r6040->vector)) {
#ifdef DEBUG
                diag_printf(" Wired to HAL vector %d\n", p_r6040->vector);
#endif

                cyg_drv_interrupt_create(
                    p_r6040->vector,
                    0,                  // Priority - unused
                    (CYG_ADDRWORD)p_r6040, // Data item passed to ISR & DSR
                    r6040_isr,            // ISR
                    r6040_dsr,            // DSR
                    &p_r6040->interrupt_handle, // handle to intr obj
                    &p_r6040->interrupt_object ); // space for int obj

                cyg_drv_interrupt_attach(p_r6040->interrupt_handle);
            }
            else {
                p_r6040->vector=0;
#ifdef DEBUG
                diag_printf(" Does not generate interrupts.\n");
#endif
            }

            if (cyg_pci_configure_device(&dev_info)) {
#ifdef DEBUG
                int i;
                diag_printf("Found device on bus %d, devfn 0x%02x:\n",
                          CYG_PCI_DEV_GET_BUS(devid),
                          CYG_PCI_DEV_GET_DEVFN(devid));

                if (dev_info.command & CYG_PCI_CFG_COMMAND_ACTIVE) {
                    diag_printf(" Note that board is active. Probed"
                              " sizes and CPU addresses invalid!\n");
                }
                diag_printf(" Vendor    0x%04x", dev_info.vendor);
                diag_printf("\n Device    0x%04x", dev_info.device);
                diag_printf("\n Command   0x%04x, Status 0x%04x\n",
                          dev_info.command, dev_info.status);
                
                diag_printf(" Class/Rev 0x%08x", dev_info.class_rev);
                diag_printf("\n Header 0x%02x\n", dev_info.header_type);

                diag_printf(" SubVendor 0x%04x, Sub ID 0x%04x\n",
                          dev_info.header.normal.sub_vendor, 
                          dev_info.header.normal.sub_id);

                for(i = 0; i < CYG_PCI_MAX_BAR; i++) {
                    diag_printf(" BAR[%d]    0x%08x /", i, dev_info.base_address[i]);
                    diag_printf(" probed size 0x%08x / CPU addr 0x%08x\n",
                              dev_info.base_size[i], dev_info.base_map[i]);
                }
                diag_printf(" eth%d configured\n", device_index);
#endif
                found_devices++;
                p_r6040->found = 1;
                p_r6040->active = 0;
                p_r6040->devid = devid;
                p_r6040->memory_address = dev_info.base_map[1];
                p_r6040->io_address = dev_info.base_map[0];
#ifdef DEBUG
                diag_printf(" memory address = 0x%08x\n", dev_info.base_map[1]);
                diag_printf(" I/O address = 0x%08x\n", dev_info.base_map[0]);
#endif
#ifdef CYGHWR_DEVS_ETH_RDC_R6040_USE_MEMORY
                // Use the memory address instead of I/O.  Some devices just
                // don't want to talk using the I/O registers :-(
                p_r6040->io_address = dev_info.base_map[1];
#endif

                // Don't use cyg_pci_set_device_info since it clears
                // some of the fields we want to print out below.
                cyg_pci_read_config_uint16(dev_info.devid,
                                           CYG_PCI_CFG_COMMAND, &cmd);
                cmd |= (CYG_PCI_CFG_COMMAND_IO         // enable I/O space
                        | CYG_PCI_CFG_COMMAND_MEMORY   // enable memory space
                        | CYG_PCI_CFG_COMMAND_MASTER); // enable bus master
                cyg_pci_write_config_uint16(dev_info.devid,
                                            CYG_PCI_CFG_COMMAND, cmd);

                // This is the indicator for "uses an interrupt"
                if (p_r6040->interrupt_handle != 0) {
                    cyg_drv_interrupt_acknowledge(p_r6040->vector);
#ifndef CYGPKG_IO_ETH_DRIVERS_STAND_ALONE
                    cyg_drv_interrupt_unmask(p_r6040->vector);
#endif // !CYGPKG_IO_ETH_DRIVERS_STAND_ALONE
                }
#ifdef DEBUG
                diag_printf(" **** Device enabled for I/O and Memory "
                          "and Bus Master\n");
#endif
            }
            else {
                p_r6040->found = 0;
                p_r6040->active = 0;
#ifdef DEBUG
                diag_printf("Failed to configure device %d\n",device_index);
#endif
            }
        }
        else {
            p_r6040->found = 0;
            p_r6040->active = 0;
#ifdef DEBUG
            diag_printf("eth%d not found\n", device_index);
#endif
        }
    }

    if (0 == found_devices)
        return 0;

#ifdef CYGNUM_DEVS_ETH_RDC_R6040_SEPARATE_MUX_INTERRUPT
    // Now enable the mux shared interrupt if it is in use
    if (mux_interrupt_handle) {
        cyg_drv_interrupt_acknowledge(CYGNUM_DEVS_ETH_RDC_R6040_SEPARATE_MUX_INTERRUPT);
        cyg_drv_interrupt_unmask(CYGNUM_DEVS_ETH_RDC_R6040_SEPARATE_MUX_INTERRUPT);
    }
#endif

    return 1;
}

// ------------------------------------------------------------------------
//
//  Function : r6040_set_mac_address
//
// ------------------------------------------------------------------------
static void r6040_set_mac_address(struct r6040* p_r6040)
{
    cyg_uint32  ioaddr = p_r6040->io_address + 0x68;
    cyg_uint16  *adrp = (cyg_uint16 *)p_r6040->mac_address;

    DEBUG_FUNCTION();

    /* Set MAC Address */
    OUTW(adrp[0], ioaddr); ioaddr += 2;
    OUTW(adrp[1], ioaddr); ioaddr += 2;
    OUTW(adrp[2], ioaddr);

#ifdef DEBUG
    diag_printf("ESA: %02X:%02X:%02X:%02X:%02X:%02X\n", 
		p_r6040->mac_address[0],
		p_r6040->mac_address[1],
		p_r6040->mac_address[2],
		p_r6040->mac_address[3],
		p_r6040->mac_address[4],
		p_r6040->mac_address[5]);      
    ioaddr = p_r6040->io_address + 0x68;
    diag_printf("REG 68, 6A, 6C: %04X %04X %04X\n", 
	INW(ioaddr), INW(ioaddr+2), INW(ioaddr+4) );
#endif
}

// ------------------------------------------------------------------------
//
//  Function : r6040_set_multicast
//
// ------------------------------------------------------------------------
static void r6040_set_multicast(struct r6040* p_r6040,
                                int num_addrs,
                                cyg_uint8 *address_list )
{
    cyg_uint32  ioaddr = p_r6040->io_address + 0x70;
    cyg_uint16  *adrp = (cyg_uint16 *) address_list;
    int i;

    DEBUG_FUNCTION();

    if (num_addrs > 3)
	diag_printf("<Error> too many multicast address: %d \n", num_addrs);

    /* Set MultiCast Address */
    for (i = 0; (i < num_addrs) && (i < 4); i++) {
    	OUTW(adrp[0], ioaddr); ioaddr += 2;
    	OUTW(adrp[1], ioaddr); ioaddr += 2;
    	OUTW(adrp[2], ioaddr); ioaddr += 4;
	adrp += 3;	/* Point to next multicast address */
    }

    /* Set non-use multicast address register */
    for (i = num_addrs; i < 4; i++) {
    	OUTW(0xffff, ioaddr); ioaddr += 2;
    	OUTW(0xffff, ioaddr); ioaddr += 2;
    	OUTW(0xffff, ioaddr); ioaddr += 4;
    }

#ifdef DEBUG
    ioaddr = p_r6040->io_address + 0x70;
    for (i = 0; i < (num_addrs * 6); i++) {
	if ( (i % 6) == 0 ) diag_printf("\n ML_%d", i/6);
	diag_printf("%02X:", address_list[i]);
    }
    diag_printf("REG 70,72,74: %04X %04X %04X\n", 
	INW(ioaddr), INW(ioaddr+2), INW(ioaddr+2) );
    diag_printf("REG 78,7A,7C: %04X %04X %04X\n", 
	INW(ioaddr+8), INW(ioaddr+10), INW(ioaddr+12) );
    diag_printf("REG 80,82,84: %04X %04X %04X\n", 
	INW(ioaddr+16), INW(ioaddr+18), INW(ioaddr+20) );
#endif
}

// ------------------------------------------------------------------------
//
//  Function : r6040_up
//
//  Return : 0 = It worked.
//           non0 = It failed.
// ------------------------------------------------------------------------

static int r6040_up(struct r6040* p_r6040, int promisc)
{
    cyg_uint32  ioaddr, busaddr;

    DEBUG_FUNCTION();

    ioaddr = p_r6040->io_address;  

    /* Set MAC & Multicast Address Register */
    r6040_set_mac_address( p_r6040 );
    r6040_set_multicast( p_r6040, 0, 0 );

    /* Set TX Descriptor Base Address Register */
    busaddr = VIRT_TO_BUS(p_r6040->tx_ring[0]);
    OUTW((cyg_uint16) busaddr, ioaddr + 0x2c);
    OUTW(busaddr >> 16, ioaddr + 0x30);

    /* Set RX Descriptor Base Address Register */
    busaddr = VIRT_TO_BUS(p_r6040->rx_ring[0]);
    OUTW((cyg_uint16) busaddr, ioaddr + 0x34);
    OUTW(busaddr >> 16, ioaddr + 0x38);

    /* Buffer Size Register */
    OUTW(MAX_BUF_SIZE, ioaddr + 0x18);

    /* RX Descriptor count */
    OUTW( ((MAX_RX_DESCRIPTORS - 1) << 8) + MAX_RX_DESCRIPTORS, ioaddr + 0x1a);

    /* Check PHY Mode */
    chk_phy_mode(p_r6040);

    /* MAC Control Register */
    OUTW(0x1f1a, ioaddr + 0x08);
    p_r6040->mcr0 &= ~0x8020;		/* Clear promiscous & duplex */
    if (promisc) p_r6040->mcr0 |= 0x20;	/* Enable promiscous mode */
    if (p_r6040->duplex) p_r6040->mcr0 |= 0x8000;  /* Enable Full Duplex */
    OUTW(p_r6040->mcr0, ioaddr);

    /* MAC Interrupt Mask Register */
    OUTW(0x0011, ioaddr + 0x40);

#ifdef DEBUG
    diag_printf( "MAC REG: REG0:%x REG8:%x REG18:%x REG2C:%x REG30:%x REG34:%x REG38:%x REG3C:%x REG40:%x\n", INW(ioaddr), INW(ioaddr+0x08), INW(ioaddr+0x18), INW(ioaddr+0x2c), INW(ioaddr+0x30), INW(ioaddr+0x34), INW(ioaddr+0x38), INW(ioaddr+0x3c), INW(ioaddr+0x40));
#endif

    return 0;
}

// ------------------------------------------------------------------------
//
//  Function : r6040_ioctl
//
// ------------------------------------------------------------------------
static int
r6040_ioctl(struct eth_drv_sc *sc, unsigned long key,
             void *data, int data_length)
{
    struct r6040 *p_r6040 = (struct r6040 *)sc->driver_private;

    DEBUG_FUNCTION();

    switch ( key ) {

#ifdef ETH_DRV_SET_MAC_ADDRESS
    case ETH_DRV_SET_MAC_ADDRESS:
    	memcpy( (char *)(&p_r6040->mac_address[0]), (char *)data, 6 );
	r6040_set_mac_address(p_r6040);
        return 0;
#endif

#ifdef ETH_DRV_GET_MAC_ADDRESS
    case ETH_DRV_GET_MAC_ADDRESS:
    	memcpy( (char *)data, (char *)(&p_r6040->mac_address[0]), 6 );
        return 0;
#endif

#ifdef ETH_DRV_GET_IF_STATS_UD
    case ETH_DRV_GET_IF_STATS_UD: // UD == UPDATE
        ETH_STATS_INIT( sc );    // so UPDATE the statistics structure
#endif
        // drop through
#ifdef ETH_DRV_GET_IF_STATS
    case ETH_DRV_GET_IF_STATS:
#endif
#if defined(ETH_DRV_GET_IF_STATS) || defined (ETH_DRV_GET_IF_STATS_UD)
    {
        struct ether_drv_stats *p = (struct ether_drv_stats *)data;

#ifdef KEEP_STATISTICS
        {
            R6040_COUNTERS *pc = &r6040_counters[ p_r6040->index ];
            STATISTICS      *ps = &statistics[      p_r6040->index ];

            // Admit to it...
            p->supports_dot3        = true;

            // Those commented out are not available on this chip.

            p->tx_good              = pc->tx_good             ;
            p->tx_max_collisions    = pc->tx_max_collisions   ;
            p->tx_late_collisions   = pc->tx_late_collisions  ;
            p->tx_underrun          = pc->tx_underrun         ;
            p->tx_carrier_loss      = pc->tx_carrier_loss     ;
            p->tx_deferred          = pc->tx_deferred         ;
            //p->tx_sqetesterrors   = pc->tx_sqetesterrors    ;
            p->tx_single_collisions = pc->tx_single_collisions;
            p->tx_mult_collisions   = pc->tx_mult_collisions  ;
            p->tx_total_collisions  = pc->tx_total_collisions ;
            p->rx_good              = pc->rx_good             ;
            p->rx_crc_errors        = pc->rx_crc_errors       ;
            p->rx_align_errors      = pc->rx_align_errors     ;
            p->rx_resource_errors   = pc->rx_resource_errors  ;
            p->rx_overrun_errors    = pc->rx_overrun_errors   ;
            p->rx_collisions        = pc->rx_collisions       ;
            p->rx_short_frames      = pc->rx_short_frames     ;
            //p->rx_too_long_frames = pc->rx_too_long_frames  ;
            //p->rx_symbol_errors   = pc->rx_symbol_errors    ;
        
            p->interrupts           = ps->interrupts          ;
            p->rx_count             = ps->rx_count            ;
            p->rx_deliver           = ps->rx_deliver          ;
            p->rx_resource          = ps->rx_resource         ;
            p->rx_restart           = ps->rx_restart          ;
            p->tx_count             = ps->tx_count            ;
            p->tx_complete          = ps->tx_complete         ;
            p->tx_dropped           = ps->tx_dropped          ;
        }
#endif // KEEP_STATISTICS

        p->tx_queue_len = MAX_TX_DESCRIPTORS;

        return 0; // OK
    }
#endif

#ifdef ETH_DRV_SET_MC_LIST
    case ETH_DRV_SET_MC_LIST:    {
            struct eth_drv_mc_list *mcl = (struct eth_drv_mc_list *)data;
            r6040_set_multicast( p_r6040, mcl->len, &(mcl->addrs[0][0]) );
            return 0;
    }
#endif // ETH_DRV_SET_MC_LIST

    default:
        break;
    }
    return -1;
}

// ------------------------------------------------------------------------
// Read PHY chip register
// ------------------------------------------------------------------------
static cyg_uint16 phy_read(struct r6040* p_r6040, cyg_uint8 idx)
{
    cyg_uint32 ioaddr = p_r6040->io_address;
    cyg_uint16 i = 0;

    DEBUG_FUNCTION();

    OUTW(0x2000 + idx + (p_r6040->phy_addr << 8), ioaddr + 0x20);
    do {} while( (i++ < 2048) && (INW(ioaddr + 0x20)  & 0x2000) );

    return INW(ioaddr + 0x24);
}

// ------------------------------------------------------------------------
// Write PHY chip register
// ------------------------------------------------------------------------
static void phy_write(struct r6040* p_r6040, cyg_uint8 idx, cyg_uint16 dat)
{
    cyg_uint32 ioaddr = p_r6040->io_address;
    cyg_uint16 i = 0;

    DEBUG_FUNCTION();

    OUTW(dat, ioaddr + 0x28);
    OUTW(0x4000 + idx + (p_r6040->phy_addr << 8), ioaddr + 0x20);
    do {} while( (i++ < 2048) && (INW(ioaddr + 0x20)  & 0x4000) );
}

// ------------------------------------------------------------------------
// Write PHY chip register
// ------------------------------------------------------------------------
static void chk_phy_mode(struct r6040* p_r6040)
{
    cyg_uint16 phy_dat, i = 0;

    DEBUG_FUNCTION();

    p_r6040->duplex = 0;	/* half duplex */

    /* Check Link Status */
    do {} while ( (i++ < 1024) && (phy_read(p_r6040, 1) & 0x0004) );
    if (i == 1024) return;	/* Link failed */

    /* Check Auto_negotiation Status */
    i = 0;
    do {} while ( (i++ < 100) && (phy_read(p_r6040, 1) & 0x0020) );

    /* Decide PHY mode */
    phy_dat = phy_read(p_r6040, 1);
    if (phy_dat & 0x0020) {
    	phy_dat = phy_read(p_r6040, 4);
	if ( (phy_dat & phy_read(p_r6040, 5)) & 0x140 ) p_r6040->duplex = 1;

#ifdef DEBUG
    diag_printf("PHY: duplex %x, reg1 %x, reg4 %x, reg5 %x\n", p_r6040->duplex,
 	phy_read(p_r6040, 1), phy_read(p_r6040, 4), phy_read(p_r6040, 5));
#endif
    } else {
    	phy_dat = phy_read(p_r6040, 0);
	if (phy_dat & 0x0100) p_r6040->duplex = 1;
    }
}

// ------------------------------------------------------------------------

// EOF if_r6040.c
