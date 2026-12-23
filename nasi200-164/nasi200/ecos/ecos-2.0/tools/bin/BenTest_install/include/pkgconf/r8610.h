#ifndef __R8610__H__
#define __R8610__H__

/* Project define */
	#define __R3210__
	//#define __W5610__
	//#define __R3231__

//======================================================================================
//#define MINI_PCI_SLOT1                 /*marked it means it is used by SLOT2 */
//#define UPGRADE_BY_MAC1    		 /*marked it means it is used by MAC0  */
//#define ATHEROS_WIRELESS               /*marked it means there is no atheros wireless*/

//#define INIT_SUPERIO                   /*marked it means system does not init super io*/
	#ifdef  INIT_SUPERIO
      		//#define   WINBOND_83627
     		  #define   ITE_8761  

      		#if defined(WINBOND_83627)
        		#define SuperIO_INIT   Winbond83627_init
        		//#define FDC_INIT		
			#define UARTA_INIT        
			//#define UARTB_INIT	  
			//#define LPT_INIT          
			//#define KBC_INIT	  
      		#elif defined(ITE_8761)
        		#define SuperIO_INIT   IT8761_init
        		//#define FDC_INIT		
			#define UART_INIT        
			//#define KBC_INIT	  
        		//#define MOUSE_INIT
      		#endif
	#endif

#define UART1_IO_BASE      0x03F8
#define UART2_IO_BASE      0x02F8


#define BOOT_LEN           0x20000
#define BOOT_TIME 	   0xFF         /* the time to wait 'CTRL+C' to press */
//=========================R3210=================================================
#if defined(__R3210__)

	#define FLASH_SIZE_4M	     
	//#define FLASH_SIZE_8M

	#if defined(FLASH_SIZE_4M)
		#define FLASH_BASE         0xFFC00000
		#define INITRD_LEN         0x1E0000	
		#define FLASH_SIZE         0x0400000
		#define INITRD_RAM_BASE    0x1E00000	/* Please change this value, if you change INITRD_LEN */
		#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x1E0000 -c \"console=ttyS0,38400\""
	#elif defined(FLASH_SIZE_8M)
		#define FLASH_BASE         0xFF800000
		#define INITRD_LEN         0x5E0000  
		#define FLASH_SIZE         0x0800000
		#define INITRD_RAM_BASE    0x1A00000	/* Please change this value, if you change INITRD_LEN */
		#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x5E0000 -c \"console=ttyS0,38400\""
	#endif

	#define KERNEL_FLASH_BASE  FLASH_BASE
	#define FLASH_BOOT_BASE    0xFFFE0000

	#define INITRD_FLASH_BASE  FLASH_BASE + KERNEL_LEN

	/* linux kernel ram base */
	#define KERNEL_RAM_BASE    0x400000	/* if you change this value, please update LINUX_CMD_S */

	/* linux kernel size */
	#define KERNEL_LEN         0x200000	/* if you change this value, please update LINUX_CMD_S */

	#define SDRAM_SIZE         0x2000000

	/*  MEM SIZE */
	#define MEM_EVB_16M   0x00000331   /* -6 for 166MHZ */
	#define MEM_EVB_32M   0x00000451
	#define MEM_EVB_64M   0x00000551
	#define MEM_FPGA_64M  0x00000532
	#define MEM_SIZE      MEM_EVB_64M

	/*  DELAY LINE */
	#define DELAY_LINE_EVB_32M  0x009C0000
	#define DELAY_LINE_EVB_64M  0x00770000
	#define DELAY_LINE	    DELAY_LINE_EVB_64M

	#define SDRAM_DRIVING_CURRENT 0x00002755


        #define BOOT_INFO	   "R3210   00:0007 06-01-2006\r\r\n"
//=========================R3231=================================================
#elif defined(__R3231__)

	#define FLASH_SIZE_4M	     

	#if defined(FLASH_SIZE_4M)
		#define FLASH_BASE         0xFFC00000
		#define INITRD_LEN         0x1E0000	
		#define FLASH_SIZE         0x0400000
		#define INITRD_RAM_BASE    0x3E00000	/* Please change this value, if you change INITRD_LEN */
		#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x1E0000 -c \"console=ttyS0,38400\""
	#endif

	#define KERNEL_FLASH_BASE  FLASH_BASE
	#define FLASH_BOOT_BASE    0xFFFE0000

	#define INITRD_FLASH_BASE  FLASH_BASE + KERNEL_LEN

	/* linux kernel ram base */
	#define KERNEL_RAM_BASE    0x400000	/* if you change this value, please update LINUX_CMD_S */

	/* linux kernel size */
	#define KERNEL_LEN         0x200000	/* if you change this value, please update LINUX_CMD_S */

	#define SDRAM_SIZE         0x4000000

	/*  MEM SIZE */	
	#define MEM_EVB_64M   0x00000551
	#define MEM_SIZE      MEM_EVB_64M

	/*  DELAY LINE */
	#define DELAY_LINE_EVB_64M_133  0x00770000
	#define DELAY_LINE_EVB_64M_150  0x00C80000
	#define DELAY_LINE	    DELAY_LINE_EVB_64M_150

	#define SDRAM_DRIVING_CURRENT 0x00002EEE

        #define BOOT_INFO	   "R3231   00:0007 06-01-2006\r\r\n"
//=========================W5610=================================================
#elif defined(__W5610__)
	#define FLASH_SIZE_4M	     
	//#define FLASH_SIZE_8M

	#if defined(FLASH_SIZE_4M)
		#define FLASH_BASE         0xFFC00000
		#define INITRD_LEN         0x1E0000	
		#define FLASH_SIZE         0x0400000
		#define INITRD_RAM_BASE    0x1E00000	/* Please change this value, if you change INITRD_LEN */
		#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x1E0000 -c \"console=ttyS0,38400\""
	#elif defined(FLASH_SIZE_8M)
		#define FLASH_BASE         0xFF800000
		#define INITRD_LEN         0x5E0000  
		#define FLASH_SIZE         0x0800000
		#define INITRD_RAM_BASE    0x1A00000	/* Please change this value, if you change INITRD_LEN */
		#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x5E0000 -c \"console=ttyS0,38400\""
	#endif

	#define KERNEL_FLASH_BASE  FLASH_BASE
	#define FLASH_BOOT_BASE    0xFFFE0000

	#define INITRD_FLASH_BASE  FLASH_BASE + KERNEL_LEN

	/* linux kernel ram base */
	#define KERNEL_RAM_BASE    0x400000	/* if you change this value, please update LINUX_CMD_S */

	/* linux kernel size */
	#define KERNEL_LEN         0x200000	/* if you change this value, please update LINUX_CMD_S */

	#define SDRAM_SIZE         0x2000000

	/*  MEM SIZE */
	#define MEM_EVB_16M   0x00000331   /* -6 for 166MHZ */
	#define MEM_EVB_32M   0x00000451
	#define MEM_EVB_64M   0x00000551
	#define MEM_FPGA_64M  0x00000532
	#define MEM_SIZE      MEM_EVB_32M

	/*  DELAY LINE */
	#define DELAY_LINE_EVB_32M  0x00780000
	#define DELAY_LINE	    DELAY_LINE_EVB_32M

	#define SDRAM_DRIVING_CURRENT 0x00002755

        #define BOOT_INFO	   "W5610   00:0007 06-01-2006\r\r\n"
#endif






#if 0 //For reference
==============================================================================================
/* Note: -b specify KERNEL_RAM_BASE
 *       -l specify KERNEL_LEN
 *       -s specify INITRD_LEN
 * if you modify above constant -- Please modify following value for your need */

#define LINUX_CMD_S	   "linux -b 0x400000 -l 0x200000 -s 0x1E0000 -c \"console=ttyS0,38400\""

==============================================================================================
/* generate rule : (ramdisk ram base) 
 * total memory size -  redboot size - INITRD_LEN 
 * ex. 0x2000000 -0x20000 - 0x260000 = 0x1D80000
 * */
#define INITRD_RAM_BASE    0x1E00000	/* Please change this value, if you change INITRD_LEN */
#endif


#endif

