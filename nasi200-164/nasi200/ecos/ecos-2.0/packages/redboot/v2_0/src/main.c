//==========================================================================
//
//      main.c
//
//      RedBoot main routine
//
//==========================================================================
//####ECOSGPLCOPYRIGHTBEGIN####
// -------------------------------------------
// This file is part of eCos, the Embedded Configurable Operating System.
// Copyright (C) 1998, 1999, 2000, 2001, 2002, 2003 Red Hat, Inc.
// Copyright (C) 2002 Gary Thomas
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
// Author(s):    gthomas
// Contributors: gthomas, tkoeller
// Date:         2000-07-14
// Purpose:      
// Description:  
//              
// This code is part of RedBoot (tm).
//
//####DESCRIPTIONEND####
//
//==========================================================================

#define  DEFINE_VARS
#include <redboot.h>
#include <pkgconf/r8610.h>
#include <cyg/hal/hal_io.h>

#include <cyg/hal/hal_arch.h>
#include <cyg/hal/hal_intr.h>
#include <cyg/hal/hal_if.h>
#include <cyg/hal/hal_cache.h>
#include CYGHWR_MEMORY_LAYOUT_H

#include <cyg/hal/hal_tables.h>

#ifdef CYGDBG_HAL_DEBUG_GDB_INCLUDE_STUBS
#ifdef CYGBLD_HAL_PLATFORM_STUB_H
#include CYGBLD_HAL_PLATFORM_STUB_H
#else
#include <cyg/hal/plf_stub.h>
#endif
// GDB interfaces
extern void breakpoint(void);
#endif

// Builtin Self Test (BIST)
externC void bist(void);

// Return path for code run from a go command
static void return_to_redboot(int status);


// CLI command processing (defined in this file)
RedBoot_cmd("version", 
            "Display RedBoot version information",
            "",
            do_version
    );
RedBoot_cmd("help", 
            "Help about help?", 
            "[<topic>]",
            do_help 
    );
RedBoot_cmd("go", 
            "Execute code at a location", 
            "[-w <timeout>] [entry]",
            do_go 
    );
#ifdef HAL_PLATFORM_RESET
RedBoot_cmd("reset", 
            "Reset the system", 
            "",
            do_reset 
    );
#endif
#ifdef CYGSEM_REDBOOT_VARIABLE_BAUD_RATE
RedBoot_cmd("baudrate", 
            "Set/Query the system console baud rate", 
            "[-b <rate>]",
            do_baud_rate
    );
#endif

// Define table boundaries
CYG_HAL_TABLE_BEGIN( __RedBoot_INIT_TAB__, RedBoot_inits );
CYG_HAL_TABLE_END( __RedBoot_INIT_TAB_END__, RedBoot_inits );
extern struct init_tab_entry __RedBoot_INIT_TAB__[], __RedBoot_INIT_TAB_END__;

CYG_HAL_TABLE_BEGIN( __RedBoot_CMD_TAB__, RedBoot_commands );
CYG_HAL_TABLE_END( __RedBoot_CMD_TAB_END__, RedBoot_commands );
extern struct cmd __RedBoot_CMD_TAB__[], __RedBoot_CMD_TAB_END__;

CYG_HAL_TABLE_BEGIN( __RedBoot_IDLE_TAB__, RedBoot_idle );
CYG_HAL_TABLE_END( __RedBoot_IDLE_TAB_END__, RedBoot_idle );
extern struct idle_tab_entry __RedBoot_IDLE_TAB__[], __RedBoot_IDLE_TAB_END__;

#ifdef HAL_ARCH_PROGRAM_NEW_STACK
extern void HAL_ARCH_PROGRAM_NEW_STACK(void *fun);
#endif

void RDC_PCI_INIT(void);
void RDC_DISABLE_WDT(void);
void INIT_GPCS(void);
void INIT_SLOT3(void);
void INIT_SLOT1(void);
void INIT_SLOT2(void);
void INIT_CARDBUS(void);
#if defined(__W5610__)
void INIT_ZD1212B(void);
#endif
#if defined(__R3210__)
void INIT_ITE8212(void);
void INIT_USB(void);
void INIT_MINIPCI(void);
#endif

void
do_version(int argc, char *argv[])
{
#ifdef CYGPKG_IO_FLASH
    externC void _flash_info(void);
#endif
    char *version = CYGACC_CALL_IF_MONITOR_VERSION();

    diag_printf(version);
#ifdef HAL_PLATFORM_CPU
    diag_printf("Platform: %s (%s) %s\n", HAL_PLATFORM_BOARD, HAL_PLATFORM_CPU, HAL_PLATFORM_EXTRA);
#endif
    diag_printf("Copyright (C) 2000, 2001, 2002, Red Hat, Inc.\n\n");
    diag_printf("RAM: %p-%p, %p-%p available\n", 
                (void*)ram_start, (void*)ram_end,
                (void*)user_ram_start, (void *)user_ram_end);
    //diag_printf(BOOT_INFO);
    diag_printf(BOOT_PROJECT);
    diag_printf(BOOT_VER_DATE);
    diag_printf("<press Ctrl+C to enter prompt mode>\r\n\n");

#ifdef CYGPKG_IO_FLASH
    _flash_info();
#endif
}

void
do_idle(bool is_idle)
{
    struct idle_tab_entry *idle_entry;

    for (idle_entry = __RedBoot_IDLE_TAB__; 
         idle_entry != &__RedBoot_IDLE_TAB_END__;  idle_entry++) {
        (*idle_entry->fun)(is_idle);
    }
}

// Wrapper used by diag_printf()
static void
_mon_write_char(char c, void **param)
{
    if (c == '\n') {
        mon_write_char('\r');
    }
    mon_write_char(c);
}
#define BLINK_TIME	300000
#define BEEP_TIME	20000


#define STATUS_LED		0
#define READY_LED		1
#define DISK_FULL		2
#define USB_LED			6
#define DSK_MOD1_LED 	9
#define HDD_LED			10
#define DSK_MOD2_LED 	11
#define DSK_ST1_LED 	12
#define DSK_ST2_LED		13

#define GPIO_CONTROL_REG1 	0x80003848
#define GPIO_DATA_REG1 		0x8000384c
#define GPIO_CONTROL_REG2 	0x80003884
#define GPIO_DATA_REG2 		0x80003888
void enable_gpio(int led_num)
{
	long long_data=0x0;
	HAL_WRITE_UINT32(0xcf8,GPIO_CONTROL_REG1);
	HAL_READ_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcfc,long_data|0x01<<led_num);
	HAL_WRITE_UINT32(0xcf8,GPIO_DATA_REG1);
	HAL_READ_UINT32(0xcfc,long_data);
	long_data&=~(0x01<<led_num);
	HAL_WRITE_UINT32(0xcfc,long_data);
}
void enable_gpio_2(int num)
{
	long long_data=0x0;
	int led_num=num-32;
	HAL_WRITE_UINT32(0xcf8,GPIO_CONTROL_REG2);
	HAL_READ_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcfc,long_data|0x01<<led_num);
	HAL_WRITE_UINT32(0xcf8,GPIO_DATA_REG2);
	HAL_READ_UINT32(0xcfc,long_data);
	long_data&=~(0x01<<led_num);
	HAL_WRITE_UINT32(0xcfc,long_data);
}

void disable_gpio(int led_num)
{
	long long_data=0x0;
	HAL_WRITE_UINT32(0xcf8,GPIO_CONTROL_REG1);
	HAL_READ_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcfc,long_data|0x01<<led_num);
	HAL_WRITE_UINT32(0xcf8,GPIO_DATA_REG1);
	HAL_READ_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcfc,long_data|0x01<<led_num);
}
void disable_gpio_2(int num)
{
	long long_data=0x0;
	int led_num=num-32;
	HAL_WRITE_UINT32(0xcf8,GPIO_DATA_REG2);
	HAL_READ_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcfc,long_data|0x01<<led_num);
}

void own_beep()
{
        long long_data=0x0;
        HAL_WRITE_UINT32(0xcf8,GPIO_CONTROL_REG2);
        HAL_READ_UINT32(0xcfc,long_data);
        HAL_WRITE_UINT32(0xcfc,long_data|0x01<<(53-32));
        HAL_WRITE_UINT32(GPIO_DATA_REG2,0xcf8);
        HAL_READ_UINT32(0xcfc,long_data);
        HAL_WRITE_UINT32(0xcfc,long_data|0x01<<(53-32));
        CYGACC_CALL_IF_DELAY_US(200000);
        HAL_WRITE_UINT32(0xcf8,GPIO_CONTROL_REG2);
        HAL_READ_UINT32(0xcfc,long_data);
        HAL_WRITE_UINT32(0xcfc,long_data&0xffdfffff);
        return;
}
void set_led()
{
	long long_data=0x0;
	HAL_WRITE_UINT32(0xcf8,0x80003898);
	HAL_READ_UINT32(0xcfc,long_data);
	long_data&=~(0x01);
	HAL_WRITE_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcf8,0x80003848);
	HAL_READ_UINT32(0xcfc,long_data);
	long_data|=0x01<<6;
	HAL_WRITE_UINT32(0xcfc,long_data);
	HAL_WRITE_UINT32(0xcf8,0x8000384c);
	long_data|=0x01<<6;
	HAL_WRITE_UINT32(0xcfc,long_data);
	enable_gpio(1);
	disable_gpio(0);
	enable_gpio(2);
	enable_gpio(6);
	enable_gpio(9);
	enable_gpio(11);
	enable_gpio(12);
	enable_gpio(13);
	enable_gpio_2(58);		
	own_beep();
}


//
// This is the main entry point for RedBoot
//
void
cyg_start(void)
{
    int res = 0;
    bool prompt = true;
    static char line[CYGPKG_REDBOOT_MAX_CMD_LINE];
    char *command;
    struct cmd *cmd;
    int cur;
    struct init_tab_entry *init_entry;
    extern char RedBoot_version[];
    int Counter=0;
    int RUN=0;
    int BREAK=0;
    long long_data=0; 
    //RDC
    RDC_PCI_INIT();
    
    // Export version information
    CYGACC_CALL_IF_MONITOR_VERSION_SET(RedBoot_version);

    CYGACC_CALL_IF_MONITOR_RETURN_SET(return_to_redboot);

    // Make sure the channels are properly initialized.
    diag_init_putc(_mon_write_char);
    hal_if_diag_init();

    // Force console to output raw text - but remember the old setting
    // so it can be restored if interaction with a debugger is
    // required.
    cur = CYGACC_CALL_IF_SET_CONSOLE_COMM(CYGNUM_CALL_IF_SET_COMM_ID_QUERY_CURRENT);
    CYGACC_CALL_IF_SET_CONSOLE_COMM(CYGNUM_HAL_VIRTUAL_VECTOR_DEBUG_CHANNEL);
#ifdef CYGPKG_REDBOOT_ANY_CONSOLE
    console_selected = false;
#endif
    console_echo = true;
    CYGACC_CALL_IF_DELAY_US((cyg_int32)2*100000);

    ram_start = (unsigned char *)CYGMEM_REGION_ram;
    ram_end = (unsigned char *)(CYGMEM_REGION_ram+CYGMEM_REGION_ram_SIZE);
#ifdef HAL_MEM_REAL_REGION_TOP
    {
        unsigned char *ram_end_tmp = ram_end;
        ram_end = HAL_MEM_REAL_REGION_TOP( ram_end_tmp );
    }
#endif
#ifdef CYGMEM_SECTION_heap1
    workspace_start = (unsigned char *)CYGMEM_SECTION_heap1;
    workspace_end = (unsigned char *)(CYGMEM_SECTION_heap1+CYGMEM_SECTION_heap1_SIZE);
    workspace_size = CYGMEM_SECTION_heap1_SIZE;
#else
    workspace_start = (unsigned char *)CYGMEM_REGION_ram;
    workspace_end = (unsigned char *)(CYGMEM_REGION_ram+CYGMEM_REGION_ram_SIZE);
    workspace_size = CYGMEM_REGION_ram_SIZE;
#endif

    if ( ram_end < workspace_end ) {
        // when *less* SDRAM is installed than the possible maximum,
        // but the heap1 region remains greater...
        workspace_end = ram_end;
        workspace_size = workspace_end - workspace_start;
    }

    bist();

#ifdef CYGOPT_REDBOOT_FIS_ZLIB_COMMON_BUFFER
    fis_zlib_common_buffer =
    workspace_end -= CYGNUM_REDBOOT_FIS_ZLIB_COMMON_BUFFER_SIZE;
#endif

    for (init_entry = __RedBoot_INIT_TAB__; init_entry != &__RedBoot_INIT_TAB_END__;  init_entry++) {
        (*init_entry->fun)();
    }

    user_ram_start = workspace_start;
    user_ram_end = workspace_end;

    do_version(0,0);
	HAL_WRITE_UINT32(0xCF8,0x80003848 );
	HAL_WRITE_UINT32(0xcfc,0x01<<5);
	HAL_WRITE_UINT32(0xCF8,0x8000384c);
	HAL_WRITE_UINT32(0xcfc,0x01<<5);
	HAL_READ_UINT32(0xcfc,long_data);
	if(!(long_data&(0x01<<5))){
		CYGACC_CALL_IF_DELAY_US(3000000); //wait 3s	
		HAL_WRITE_UINT32(0xcfc,0x01<<5);
		HAL_READ_UINT32(0xcfc,long_data);
		if(!(long_data&(0x01<<5))){
				HAL_WRITE_UINT32(0xCF8,0x80003848 );
				HAL_WRITE_UINT32(0xcfc,0x0);
				strcpy(line,"assign");
				command=line;
				cmd = parse(&command, &argc, &argv[0]);
				(cmd->fun)(argc, argv);
		}
		CYGACC_CALL_IF_DELAY_US(500000); //wait 0.5s	
		HAL_WRITE_UINT32(0xcfc,0x01<<5);
		HAL_READ_UINT32(0xcfc,long_data);
		if(long_data&(0x01<<5)){
				HAL_WRITE_UINT32(0xCF8,0x80003848 );
				HAL_WRITE_UINT32(0xcfc,0x0);
				strcpy(line,"upgrade");
				command=line;
				cmd = parse(&command, &argc, &argv[0]);
				(cmd->fun)(argc, argv);
		}
	}
#if 0
	memcpy(mac_address, (char *)(0xffc00000+0x3c0000-0x46), 6);
	if(memcmp(mac_address,"sErCoM",6)!=0){
		diag_printf("==sErCoM not found, will enter download mode\n");
		strcpy(line,"upgrade");
		command=line;
		cmd = parse(&command, &argc, &argv[0]);
		(cmd->fun)(argc, argv);
	}
	memcpy(mac_address, (char *)(0xfffe0000+0x1fbf0), 6);
	if((memcmp(mac_address,"\x00\x00\x00\x00\x00\x00",6) == 0)
	 ||(memcmp(mac_address,"\xff\xff\xff\xff\xff\xff",6) == 0) ){ 
	 	strcpy(line,"assign");
		command=line;
		cmd = parse(&command, &argc, &argv[0]);
		(cmd->fun)(argc, argv);
	}
#endif
	set_led();

#ifdef CYGFUN_REDBOOT_BOOT_SCRIPT
# ifdef CYGDAT_REDBOOT_DEFAULT_BOOT_SCRIPT
    if (!script) {
      script = CYGDAT_REDBOOT_DEFAULT_BOOT_SCRIPT;
#  ifndef CYGSEM_REDBOOT_FLASH_CONFIG
      script_timeout = CYGNUM_REDBOOT_BOOT_SCRIPT_DEFAULT_TIMEOUT;
#  endif
    }
# endif
    if (script) {
        // Give the guy a chance to abort any boot script
        unsigned char *hold_script = script;
        int script_timeout_ms = script_timeout * CYGNUM_REDBOOT_BOOT_SCRIPT_TIMEOUT_RESOLUTION;
        diag_printf("== Executing boot script in %d.%03d seconds - enter ^C to abort\n", 
                    script_timeout_ms/1000, script_timeout_ms%1000);
        script = (unsigned char *)0;
        res = _GETS_CTRLC;  // Treat 0 timeout as ^C
        while (script_timeout_ms >= CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT) {
            res = _rb_gets(line, sizeof(line), CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT);
            if (res >= _GETS_OK) {
                diag_printf("== Executing boot script in %d.%03d seconds - enter ^C to abort\n", 
                            script_timeout_ms/1000, script_timeout_ms%1000);
                continue;  // Ignore anything but ^C
            }
            if (res != _GETS_TIMEOUT) break;
            script_timeout_ms -= CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT;
        }
        if (res == _GETS_CTRLC) {
            script = (unsigned char *)0;  // Disable script
        } else {
            script = hold_script;  // Re-enable script
        }
    }
#endif

    initial_serial();               //pre-clear the uart TX/RX buffer
    
    while (true) {
        if (prompt) {
            diag_printf("RedBoot> ");
            prompt = false;
        }
#if CYGNUM_REDBOOT_CMD_LINE_EDITING != 0
        cmd_history = true;  // Enable history collection
#endif
// ==> hlin
#if 1
        res = _rb_gets(line, sizeof(line), CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT);     
	
	if(RUN)
	{		
	  memcpy((char *)0x400000,(char *)0xff800000,0x200000);
	 // memcpy((char *)0x1a00000,(char *)0xff9c0000,0x600000); 
	  res = _GETS_OK ;
	  strcpy( line,"linux -b 0x400000 -l 0x200000 -s 0x600000 -c \"console=ttyS0,38400 root=/dev/mtdblock1\"" ) ;
	}
#endif
// <== hlin
#if CYGNUM_REDBOOT_CMD_LINE_EDITING != 0
        cmd_history = false;  // Enable history collection
#endif
	
	if (res == _GETS_CTRLC)
            BREAK=1;

        if (res == _GETS_TIMEOUT) {             	             	    	 	
	    if(! BREAK)
	      if( Counter++ == BOOT_TIME )
	         RUN=1;

        } else {	        
#ifdef CYGDBG_HAL_DEBUG_GDB_INCLUDE_STUBS
            if (res == _GETS_GDB) {
		int dbgchan;
                hal_virtual_comm_table_t *__chan;
                int i;
                // Special case of '$' - need to start GDB protocol
                gdb_active = true;
                // Mask interrupts on all channels
                for (i = 0;  i < CYGNUM_HAL_VIRTUAL_VECTOR_NUM_CHANNELS;  i++) {
                    CYGACC_CALL_IF_SET_CONSOLE_COMM(i);
                    __chan = CYGACC_CALL_IF_CONSOLE_PROCS();
                    CYGACC_COMM_IF_CONTROL( *__chan, __COMMCTL_IRQ_DISABLE );
                }
    
                CYGACC_CALL_IF_SET_CONSOLE_COMM(cur);
#ifdef HAL_ARCH_PROGRAM_NEW_STACK
                HAL_ARCH_PROGRAM_NEW_STACK(breakpoint);
#else
                breakpoint();  // Get GDB stubs started, with a proper environment, etc.
#endif
		dbgchan = CYGACC_CALL_IF_SET_DEBUG_COMM(CYGNUM_CALL_IF_SET_COMM_ID_QUERY_CURRENT);
		CYGACC_CALL_IF_SET_CONSOLE_COMM(dbgchan);
            } else 
#endif // CYGDBG_HAL_DEBUG_GDB_INCLUDE_STUBS
            {
		
                expand_aliases(line, sizeof(line));
		command = (char *)&line;
		
                if ((*command == '#') || (*command == '=')) {
                    // Special cases
                    if (*command == '=') {
                        // Print line on console
                        diag_printf("%s\n", &line[2]);
                    }
                } else {
                    while (strlen(command) > 0) {                    
                        if ((cmd = parse(&command, &argc, &argv[0])) != (struct cmd *)0) {
                            (cmd->fun)(argc, argv);
                        } else {
                            diag_printf("** Error: Illegal command: \"%s\"\n", argv[0]);
                        }
                    }
                }
                prompt = true;
            }
        }
    }
}

void
show_help(struct cmd *cmd, struct cmd *cmd_end, char *which, char *pre)
{
    bool show;
    int len = 0;

    if (which) {
        len = strlen(which);
    }
    while (cmd != cmd_end) {
        show = true;
        if (which && (strncasecmp(which, cmd->str, len) != 0)) {
            show = false;
        }
        if (show) {
            diag_printf("%s\n  %s %s %s\n", cmd->help, pre, cmd->str, cmd->usage);
            if ((cmd->sub_cmds != (struct cmd *)0) && (which != (char *)0)) {
                show_help(cmd->sub_cmds, cmd->sub_cmds_end, 0, cmd->str);
            }
        }
        cmd++;
    }
}

void
do_help(int argc, char *argv[])
{
    struct cmd *cmd;
    char *which = (char *)0;

    if (!scan_opts(argc, argv, 1, 0, 0, (void **)&which, OPTION_ARG_TYPE_STR, "<topic>")) {
        diag_printf("Invalid argument\n");
        return;
    }
    cmd = __RedBoot_CMD_TAB__;
    show_help(cmd, &__RedBoot_CMD_TAB_END__, which, "");
    return;
}

static void * go_saved_context;
static int go_return_status;

static void
go_trampoline(unsigned long entry)
{
    typedef void code_fun(void);
    code_fun *fun = (code_fun *)entry;
    unsigned long oldints;

    HAL_DISABLE_INTERRUPTS(oldints);

#ifdef HAL_ARCH_PROGRAM_NEW_STACK
    HAL_ARCH_PROGRAM_NEW_STACK(fun);
#else
    (*fun)();
#endif
}

static void
return_to_redboot(int status)
{
    CYGARC_HAL_SAVE_GP();

    go_return_status = status;
    HAL_THREAD_LOAD_CONTEXT(&go_saved_context);
    // never returns

    // need this to balance above CYGARC_HAL_SAVE_GP on
    // some platforms. It will never run, though.
    CYGARC_HAL_RESTORE_GP();
}

void
do_go(int argc, char *argv[])
{
    unsigned long entry;
    unsigned long oldints;
    bool wait_time_set;
    int  wait_time, res;
    bool cache_enabled = false;
    struct option_info opts[2];
    char line[8];
    hal_virtual_comm_table_t *__chan = CYGACC_CALL_IF_CONSOLE_PROCS();

    entry = entry_address;  // Default from last 'load' operation
    init_opts(&opts[0], 'w', true, OPTION_ARG_TYPE_NUM, 
              (void **)&wait_time, (bool *)&wait_time_set, "wait timeout");
    init_opts(&opts[1], 'c', false, OPTION_ARG_TYPE_FLG, 
              (void **)&cache_enabled, (bool *)0, "go with caches enabled");
    if (!scan_opts(argc, argv, 1, opts, 2, (void *)&entry, OPTION_ARG_TYPE_NUM, "starting address"))
    {
        return;
    }
    if (wait_time_set) {
        int script_timeout_ms = wait_time * 1000;
#ifdef CYGSEM_REDBOOT_FLASH_CONFIG
        unsigned char *hold_script = script;
        script = (unsigned char *)0;
#endif
        diag_printf("About to start execution at %p - abort with ^C within %d seconds\n",
                    (void *)entry, wait_time);
        while (script_timeout_ms >= CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT) {
            res = _rb_gets(line, sizeof(line), CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT);
            if (res == _GETS_CTRLC) {
#ifdef CYGSEM_REDBOOT_FLASH_CONFIG
                script = hold_script;  // Re-enable script
#endif
                return;
            }
            script_timeout_ms -= CYGNUM_REDBOOT_CLI_IDLE_TIMEOUT;
        }
    }
    CYGACC_COMM_IF_CONTROL(*__chan, __COMMCTL_ENABLE_LINE_FLUSH);

    HAL_DISABLE_INTERRUPTS(oldints);
    HAL_DCACHE_SYNC();
    if (!cache_enabled) {
	HAL_ICACHE_DISABLE();
	HAL_DCACHE_DISABLE();
	HAL_DCACHE_SYNC();
    }
    HAL_ICACHE_INVALIDATE_ALL();
    HAL_DCACHE_INVALIDATE_ALL();

    // set up a temporary context that will take us to the trampoline
    HAL_THREAD_INIT_CONTEXT((CYG_ADDRESS)workspace_end, entry, go_trampoline, 0);

    // switch context to trampoline
    HAL_THREAD_SWITCH_CONTEXT(&go_saved_context, &workspace_end);

    // we get back here by way of return_to_redboot()

    // undo the changes we made before switching context
    if (!cache_enabled) {
	HAL_ICACHE_ENABLE();
	HAL_DCACHE_ENABLE();
    }

    CYGACC_COMM_IF_CONTROL(*__chan, __COMMCTL_DISABLE_LINE_FLUSH);

    HAL_RESTORE_INTERRUPTS(oldints);

    diag_printf("\nProgram completed with status %d\n", go_return_status);
}

#ifdef HAL_PLATFORM_RESET
void RDC_RESET()
{
    int i;
    HAL_WRITE_UINT32(0xCF8,0x80003840);
    HAL_READ_UINT32(0xCFC,i);
    i |= 0x1600 ;
    HAL_WRITE_UINT32(0xCFC,i);
    HAL_WRITE_UINT8(0x92,1);
}
void
do_reset(int argc, char *argv[])
{
    diag_printf("... Resetting.");
    CYGACC_CALL_IF_DELAY_US(2*100000);
    diag_printf("\n");
    RDC_RESET();
    CYGACC_CALL_IF_RESET();
    diag_printf("!! oops, RESET not working on this platform\n");
}
#endif

#ifdef CYGSEM_REDBOOT_VARIABLE_BAUD_RATE
#ifdef CYGSEM_REDBOOT_FLASH_CONFIG
#include <flash_config.h>
#endif

static int
set_comm_baud_rate(hal_virtual_comm_table_t *chan, int rate)
{
    int current_rate;

    current_rate = CYGACC_COMM_IF_CONTROL(*chan, __COMMCTL_SETBAUD, rate);
    if (rate != current_rate)
        return CYGACC_COMM_IF_CONTROL(*chan, __COMMCTL_SETBAUD, rate);

    return 0;
}

int
set_console_baud_rate(int rate)
{
    int ret;
#ifdef CYGPKG_REDBOOT_ANY_CONSOLE
    if (!console_selected) {
        int cur = CYGACC_CALL_IF_SET_CONSOLE_COMM(CYGNUM_CALL_IF_SET_COMM_ID_QUERY_CURRENT);
        int i;
        // Set baud for all channels
        for (i = 0;  i < CYGNUM_HAL_VIRTUAL_VECTOR_COMM_CHANNELS;  i++) {
            CYGACC_CALL_IF_SET_CONSOLE_COMM(i);
	    ret = set_comm_baud_rate(CYGACC_CALL_IF_CONSOLE_PROCS(), rate);
	    if (ret < 0)
		break;
        }
        CYGACC_CALL_IF_SET_CONSOLE_COMM(cur);
    } else
#endif
    ret = set_comm_baud_rate(CYGACC_CALL_IF_CONSOLE_PROCS(), rate);

    if (ret < 0)
	diag_printf("Setting console baud rate to %d failed\n", rate);

    return ret;
}

static void
_sleep(int ms)
{
    int i;
    for (i = 0;  i < ms;  i++) {
        CYGACC_CALL_IF_DELAY_US((cyg_int32)1000);
    }
}

void
do_baud_rate(int argc, char *argv[])
{
    int new_rate, ret, old_rate;
        diag_printf("Baud rate will be changed to %d - update your settings\n", new_rate);
        _sleep(500);  // Give serial time to flush
        old_rate = CYGACC_COMM_IF_CONTROL(*__chan, __COMMCTL_GETBAUD);
        ret = set_console_baud_rate(new_rate);
        if (ret < 0) {
            if (old_rate > 0) {
                // Try to restore
                set_console_baud_rate(old_rate);
                _sleep(500);  // Give serial time to flush
                diag_printf("\nret = %d\n", ret);
            }
            return;  // Couldn't set the desired rate
        }
        old_rate = ret;
        // Make sure this new rate works or back off to previous value
        // Sleep for a few seconds, then prompt to see if it works
        _sleep(3000);  // Give serial time to flush
        if (!verify_action_with_timeout(5000, "Baud rate changed to %d", new_rate)) {
            _sleep(500);  // Give serial time to flush
            set_console_baud_rate(old_rate);
            _sleep(500);  // Give serial time to flush
            return;
        }
#ifdef CYGSEM_REDBOOT_FLASH_CONFIG
        opt.type = CONFIG_INT;
        opt.enable = (char *)0;
        opt.enable_sense = 1;
        opt.key = "console_baud_rate";
        opt.dflt = new_rate;
        flash_add_config(&opt, true);
#endif
    } else {
        ret = CYGACC_COMM_IF_CONTROL(*__chan, __COMMCTL_GETBAUD);
        diag_printf("Baud rate = ");
        if (ret <= 0) {
            diag_printf("unknown\n");
        } else {
            diag_printf("%d\n", ret);
        }
    }
}
#endif

// 
// [Null] Builtin [Power On] Self Test
//
void bist(void) CYGBLD_ATTRIB_WEAK;

void
bist(void) 
{
}

void RDC_PCI_INIT(void)
{
	int i,j ;

#if defined(__R3210__)
	#ifdef ATHEROS_WIRELESS
	HAL_WRITE_UINT32(0xCF8,0x800000F8);
	HAL_WRITE_UINT16(0xCF8,0x2A);	
	#endif
	INIT_GPCS();
	
	INIT_SLOT1();
	INIT_MINIPCI();
	INIT_SLOT3();
	INIT_ITE8212();
	INIT_USB();
	
	
	//PCI Routing
	HAL_WRITE_UINT32(0xCF8,0x80003858);
	HAL_WRITE_UINT32(0xCFC,0xDF9311B7);
	
#elif defined(__R3231__)
	INIT_GPCS();
	
	INIT_SLOT1();
	INIT_SLOT2();
	INIT_SLOT3();
	
	//PCI Routing
	HAL_WRITE_UINT32(0xCF8,0x80003858);
	HAL_WRITE_UINT32(0xCFC,0xDF9311B7);
#elif defined(__W5610__)
	INIT_GPCS();
	INIT_ZD1212B();

	
	//PCI Routing
	HAL_WRITE_UINT32(0xCF8,0x80003858);
	HAL_WRITE_UINT32(0xCFC,0xDF9311B7);
#elif defined(__R3233__)
	RDC_DISABLE_WDT();

	INIT_SLOT1();
	INIT_SLOT2();
	INIT_SLOT3();
	INIT_CARDBUS();

	//PCI Routing
	HAL_WRITE_UINT32(0xCF8,0x80003858);
	HAL_WRITE_UINT32(0xCFC,0xDF9311B7);
#elif defined(__R3235__)
	RDC_DISABLE_WDT();

	INIT_SLOT1();
	INIT_SLOT2();
	INIT_SLOT3();
	//INIT_CARDBUS();

	//This is old rule,must be modified
	HAL_WRITE_UINT32(0xCF8,0x800038C4);
	HAL_WRITE_UINT32(0xCFC,1);

	
	//PCI Routing
	HAL_WRITE_UINT32(0xCF8,0x80003858);
	HAL_WRITE_UINT32(0xCFC,0xDF9311B7);
#endif
}

void RDC_DISABLE_WDT(void)
{

    	HAL_WRITE_UINT8(0x22,0x13);
    	HAL_WRITE_UINT8(0x23,0xC5);
    
    	HAL_WRITE_UINT8(0x22,0x37);
    	HAL_WRITE_UINT8(0x23,0xBF);
    	        
    	HAL_WRITE_UINT8(0x22,0x13);
    	HAL_WRITE_UINT8(0x23,0xC5);

}


void INIT_GPCS(void)
{	
	HAL_WRITE_UINT32(0xCF8,0x80003890);
	HAL_WRITE_UINT32(0xCFC,0x200002);
	
	HAL_WRITE_UINT32(0xCF8,0x80003898);
	HAL_WRITE_UINT32(0xCFC,0x300002);
}


void INIT_SLOT2(void)
{
	unsigned long base;
	
	HAL_WRITE_UINT32(0xCF8,0x8000103C);		//IRQ 12
	HAL_WRITE_UINT8(0xCFC,0x0C);
	
	HAL_WRITE_UINT32(0xCF8,0x80001010);
	HAL_READ_UINT32(0xCFC,base);
	
	
	if(base & 1) 	//IO
	    {
	    HAL_WRITE_UINT32(0xCF8,0x80001010);
	    HAL_WRITE_UINT32(0xCFC,SLOT2_IO_BASE);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80001004);		//IO,Master
	    HAL_WRITE_UINT16(0xCFC,5);
	    }
	else
	    {
	    HAL_WRITE_UINT32(0xCF8,0x80001010);
	    HAL_WRITE_UINT32(0xCFC,SLOT2_MEM_BASE);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80001004);		//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,6);
	    }
			
}

void INIT_SLOT3(void)
{
	unsigned long base;
	
	HAL_WRITE_UINT32(0xCF8,0x8000183C);		//IRQ 9
	HAL_WRITE_UINT8(0xCFC,9);
	
	HAL_WRITE_UINT32(0xCF8,0x80001810);
	HAL_READ_UINT32(0xCFC,base);
	
	if(base & 1) 	//IO
	    {
	    HAL_WRITE_UINT32(0xCF8,0x80001810);
	    HAL_WRITE_UINT32(0xCFC,SLOT3_IO_BASE);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80001804);		//IO,Master
	    HAL_WRITE_UINT16(0xCFC,5);
	    }
	else
	    {
	    HAL_WRITE_UINT32(0xCF8,0x80001810);
	    HAL_WRITE_UINT32(0xCFC,SLOT3_MEM_BASE);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80001804);		//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,6);
	    }
}

void INIT_SLOT1(void)
{
	unsigned long base;
	
	
	HAL_WRITE_UINT32(0xCF8,0x80000810);
	HAL_READ_UINT32(0xCFC,base);
	
	if(base & 1)	//IO
	    {
	    //Fun 0
	    HAL_WRITE_UINT32(0xCF8,0x80000810);
	    HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE);
	    
	             //Just for IDE
	             {
	             HAL_WRITE_UINT32(0xCF8,0x80000814);
	    	     HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*1);
	    	     
	    	     HAL_WRITE_UINT32(0xCF8,0x80000818);
	    	     HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*2);
	    	     
	    	     HAL_WRITE_UINT32(0xCF8,0x8000081C);
	    	     HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*3);
	    	     
	    	     HAL_WRITE_UINT32(0xCF8,0x80000820);
	    	     HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*4);
	             }	    	
	                 
	    HAL_WRITE_UINT32(0xCF8,0x8000083C); 	//IRQ 6
	    HAL_WRITE_UINT32(0xCFC,0x80000106);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000804);		//IO,Master
	    HAL_WRITE_UINT16(0xCFC,5);
	           	       	   
	    //Fun 1
	    HAL_WRITE_UINT32(0xCF8,0x8000093C); 	//IRQ 12
	    HAL_WRITE_UINT32(0xCFC,0x8000020C);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000910); 	//MEM Base
	    HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*5);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000904); 	//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,5);
	    
	    //Fun 2
	    HAL_WRITE_UINT32(0xCF8,0x80000A3C); 	//IRQ 9
	    HAL_WRITE_UINT32(0xCFC,0x80000309);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000A10); 	//MEM Base
	    HAL_WRITE_UINT32(0xCFC,SLOT1_IO_BASE + IO_OFF*6);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000A04); 	//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,5);	   
	    }
	else
	    {
	    //Fun 0
	    HAL_WRITE_UINT32(0xCF8,0x80000810);		//MEM Base
	    HAL_WRITE_UINT32(0xCFC,SLOT1_MEM_BASE);
	    
	    HAL_WRITE_UINT32(0xCF8,0x8000083C); 	//IRQ 6
	    HAL_WRITE_UINT32(0xCFC,0x80000106);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000804);		//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,6);
	    
	    //Fun 1
	    HAL_WRITE_UINT32(0xCF8,0x8000093C); 	//IRQ 12
	    HAL_WRITE_UINT32(0xCFC,0x8000020C);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000910); 	//MEM Base
	    HAL_WRITE_UINT32(0xCFC,SLOT1_MEM_BASE + MEM_OFF);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000904); 	//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,6);
	    
	    //Fun 2
	    HAL_WRITE_UINT32(0xCF8,0x80000A3C); 	//IRQ 9
	    HAL_WRITE_UINT32(0xCFC,0x80000309);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000A10); 	//MEM Base
	    HAL_WRITE_UINT32(0xCFC,SLOT1_MEM_BASE + MEM_OFF*2);
	    
	    HAL_WRITE_UINT32(0xCF8,0x80000A04); 	//MEM,Master
	    HAL_WRITE_UINT16(0xCFC,6);
	    }	
}

void INIT_CARDBUS()
{
	unsigned long data;

//The SOC support cardbus
#if defined(__R3233__) || defined(__R3235__)
	HAL_WRITE_UINT32(0xCF8,0x800000F0); 	
	HAL_READ_UINT32(0xCFC, data);
	HAL_WRITE_UINT32(0xCFC, data | 0x06);		//Turn on bit 3 		
#endif	
	//Dev 31
	HAL_WRITE_UINT32(0xCF8,0x8000F83C); 		//IRQ C
	HAL_WRITE_UINT8(0xCFC,12);
	
	HAL_WRITE_UINT32(0xCF8,0x8000F810);		//MEM Base
	HAL_WRITE_UINT32(0xCFC,CARDBUS_MEM_BASE );
	    
	HAL_WRITE_UINT32(0xCF8,0x8000F804);		//MEM,Master
	HAL_WRITE_UINT16(0xCFC,6);
	
	//Configure Cardbus MEM base
	HAL_WRITE_UINT32(0xCF8,0x800000B0);
	HAL_WRITE_UINT32(0xCFC,CARDBUS_MEM_BASE | 1);
	
	//Configure Cardbus MEM mask(1000h)
	HAL_WRITE_UINT32(0xCF8,0x800000B4);
	HAL_WRITE_UINT32(0xCFC,0xFFFF0000);
	
	//Configure Cardbus IO base/mask
	HAL_WRITE_UINT32(0xCF8,0x800000B8);
	HAL_WRITE_UINT32(0xCFC,0xFF000000 | CARDBUS_IO_BASE | 1);
}


#if defined(__W5610__)
void INIT_ZD1212B(void)
{
	//4th slot
	HAL_WRITE_UINT32(0xCF8,0x8000203C);	//IRQ 9
	HAL_WRITE_UINT8(0xCFC,9);
	
	HAL_WRITE_UINT32(0xCF8,0x80002010);	//MEM
	HAL_WRITE_UINT32(0xCFC,SLOT4_MEM_BASE);
	
	HAL_WRITE_UINT32(0xCF8,0x80002004);	//MEM ,Master
	HAL_WRITE_UINT16(0xCFC,6);
}
#endif

#if defined(__R3210__)
void INIT_MINIPCI(void)
{
	//Dev 2
	HAL_WRITE_UINT32(0xCF8,0x8000103C);	//IRQ 12
	HAL_WRITE_UINT16(0xCFC,0x0000010C);
	
	HAL_WRITE_UINT32(0xCF8,0x80001010);	//MEM BASE
	HAL_WRITE_UINT32(0xCFC,SLOT2_MEM_BASE);
	
	HAL_WRITE_UINT32(0xCF8,0x80001004);	//MEM,Master
	HAL_WRITE_UINT16(0xCFC,6);
}

void INIT_ITE8212(void)
{
	//4th slot
	HAL_WRITE_UINT32(0xCF8,0x8000203C);	//IRQ 9
	HAL_WRITE_UINT8(0xCFC,9);
	
	HAL_WRITE_UINT32(0xCF8,0x80002010);	//Primary master
	HAL_WRITE_UINT32(0xCFC,SLOT4_IO_BASE);
	
	HAL_WRITE_UINT32(0xCF8,0x80002014);	//Primary slave
	HAL_WRITE_UINT32(0xCFC,SLOT4_IO_BASE + IO_OFF*1);
		
	HAL_WRITE_UINT32(0xCF8,0x80002018);	//Secondary master
	HAL_WRITE_UINT32(0xCFC,SLOT4_IO_BASE + IO_OFF*2);
	
	HAL_WRITE_UINT32(0xCF8,0x8000201C);	//Primary slave
	HAL_WRITE_UINT32(0xCFC,SLOT4_IO_BASE + IO_OFF*3);
	
	HAL_WRITE_UINT32(0xCF8,0x80002020);	//IDE Card
	HAL_WRITE_UINT32(0xCFC,SLOT4_IO_BASE + IO_OFF*4);
	
	HAL_WRITE_UINT32(0xCF8,0x80002004);	//IO,Master
	HAL_WRITE_UINT16(0xCFC,5);
}

void INIT_USB(void)
{
	//INIT EHCI
	HAL_WRITE_UINT32(0xCF8,0x8000513C);	//IRQ 14
	HAL_WRITE_UINT32(0xCFC,0x0000020E);
	
	HAL_WRITE_UINT32(0xCF8,0x80005110);	//MEM BASE
	HAL_WRITE_UINT32(0xCFC,IPCI_MEM_BASE0);
	
	HAL_WRITE_UINT32(0xCF8,0x8000510C);	//Latency timer
	HAL_WRITE_UINT32(0xCFC,0x00002008);
	
	HAL_WRITE_UINT32(0xCF8,0x80005104);	//MEM,Master
	HAL_WRITE_UINT16(0xCFC,6);
	
	//INIT OHCI
	HAL_WRITE_UINT32(0xCF8,0x8000503C);	//IRQ 15
	HAL_WRITE_UINT32(0xCFC,0x5000010F);
	
	HAL_WRITE_UINT32(0xCF8,0x80005010);	//MEM BASE
	HAL_WRITE_UINT32(0xCFC,IPCI_MEM_BASE0 + MEM_OFF);
	
	HAL_WRITE_UINT32(0xCF8,0x8000500C);	//Latency timer
	HAL_WRITE_UINT32(0xCFC,0x00002008);
	
	HAL_WRITE_UINT32(0xCF8,0x80005004);	//MEM,Master
	HAL_WRITE_UINT16(0xCFC,6);
	
	//USB PHY 
	HAL_WRITE_UINT32(0xCF8,0x800000C0);	
	HAL_WRITE_UINT32(0xCFC,0x000C0000);
}

#endif
