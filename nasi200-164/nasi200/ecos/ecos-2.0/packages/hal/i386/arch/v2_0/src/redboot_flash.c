#include<redboot.h>
#include<pkgconf/r8610.h>
#include<cyg/hal/hal_intr.h>
#include<cyg/hal/drv_api.h>
#include<pkgconf/spi.h>
#include<cyg/hal/hal_io.h>


#define INTEL_CHIP_CMD_RST		0xFF	/* reset flash 			*/
#define INTEL_CHIP_CMD_RD_ID		0x90	/* read the id and lock bits 	*/
#define INTEL_CHIP_CMD_RD_QUERY		0x98	/* read device capabilities 	*/
#define INTEL_CHIP_CMD_RD_STAT		0x70	/* read the status register 	*/
#define INTEL_CHIP_CMD_CLR_STAT		0x50	/* clear the staus register 	*/
#define INTEL_CHIP_CMD_WR_BUF		0xE8	/*write buffer command 		*/
#define INTEL_CHIP_CMD_PROG		0x40	/* program word command 	*/
#define INTEL_CHIP_CMD_ERASE1		0x20	/* 1st word for block erase 	*/
#define INTEL_CHIP_CMD_ERASE2		0xD0	/* 2nd word for block erase 	*/
#define INTEL_CHIP_CMD_ERASE_SUSP	0xB0	/* suspend block erase 		*/
#define INTEL_CHIP_CMD_LOCK		0x60	/* 1st word for all lock cmds 	*/
#define INTEL_CHIP_CMD_SET_LOCK_BLK	0x01	/* 2nd wrd set block lock bit 	*/
#define INTEL_CHIP_CMD_SET_LOCK_MSTR 	0xF1	/* 2nd wrd set master lck bit 	*/
#define INTEL_CHIP_CMD_CLR_LOCK_BLK	0xD0	/* 2nd wrd clear blk lck bit 	*/
#define INTEL_EARASE_MILI_TIMEOUT	(8000*10) 	/* mili Sec 		*/
#define INTEL_PROG_TIMEOUT		(0xA0000*10)	/* number of loops 	*/
#define INTEL_LOCK_MILI_TIMEOUT		(8000*10) 	/* mili Sec		*/
int flash_upgrade_redboot()
{
	int timeout=0,stat;
	(*((volatile unsigned short*)(0xff800000)))=0x50;
	(*((volatile unsigned short*)(0xfffe0000)))=0x60;
	(*((volatile unsigned short*)(0xfffe0000)))=0xd0;
	(*((volatile unsigned short*)(0xfffe0000)))=0x20;
	(*((volatile unsigned short*)(0xfffe0000)))=0xd0;
	
	timeout = 5000000;
        while(((stat = (*((volatile unsigned short*)(0xff800000)))) & 0x80) != 0x80) {
	            if (--timeout == 0) break;
	            }
	(*((volatile unsigned short*)(0xff800000))) =0xff;
	flash_write_buffer(0x400000,0xfffe0000,0x20000);
 	return stat; 
}
int flash_write_buffer(unsigned char *src, unsigned long addr, unsigned long cnt)
{
	unsigned short * p=src;
	unsigned short * p1=addr;
	int i=0;
	int j=0;
	int k=0;
	int status;
	for(i=0;i<cnt;i+=32){/*cnt mod 2==0*/
		start:
		(*((volatile unsigned short*)(0xff800000))) =INTEL_CHIP_CMD_CLR_STAT;
		(*((volatile unsigned short*)(0xff800000))) = INTEL_CHIP_CMD_WR_BUF;
		for(j = 0; j< INTEL_PROG_TIMEOUT; j++)
		{
			(*((volatile unsigned short*)(0xff800000))) =INTEL_CHIP_CMD_RD_STAT;
			status = ((*((volatile unsigned short*)(0xff800000))));
			if((status&0x80)==0x80) {
				if( (status & 0x30) != 0)
				{
					diag_printf("not ready--%08x",status);
					return -1;
				}
				break;
			}
		}
		*p1 =0x1f;
		for(k=0;k<16;k++){
			*p1=*p;
			p++;
			p1++;
		}

		(*((volatile unsigned short*)(0xff800000))) = 0xd0;
		
		for(j = 0; j< INTEL_PROG_TIMEOUT; j++)
		{
			(*((volatile unsigned short*)(0xff800000))) =INTEL_CHIP_CMD_RD_STAT;
			status = ((*((volatile unsigned short*)(0xff800000))));
			if((status&0x80)==0x80) {
				if( (status & 0x30) != 0)
				{
					diag_printf("write failed++%08x",status);
					return -1;
				}
				break;
			}
		}

	}
	(*((volatile unsigned short*)(0xff800000))) =INTEL_CHIP_CMD_RST;
	return 0;
	
}

void  flash_work(int argc,char *argv[])
{
	flash_upgrade_redboot();

}
int flash_erase(int start,int length)
{
	int rom,eb;
	int timeout=0,stat,count;
	rom=0xff800000;
	eb=start;
	if(eb<0xff820000){
		while(eb<0xff820000&&length>0){
			(*((volatile unsigned short*)(rom)))=0x50;
			(*((volatile unsigned short*)(eb)))=0x60;
			(*((volatile unsigned short*)(eb)))=0xd0;
			(*((volatile unsigned short*)(eb)))=0x20;
			(*((volatile unsigned short*)(eb)))=0xd0;
	
			timeout = 5000000;
       			 while(((stat = (*((volatile unsigned short*)(0xff800000)))) & 0x80) != 0x80) {
	            		if (--timeout == 0) break;
		         }
			 if(stat!=0x80) continue;
			 eb+=0x8000;
			 length-=0x8000;
			 diag_printf(".");
		}
	}
	count=length/0x20000;
	while(count>0){
		(*((volatile unsigned short*)(rom)))=0x50;
		(*((volatile unsigned short*)(eb)))=0x60;
		(*((volatile unsigned short*)(eb)))=0xd0;
		(*((volatile unsigned short*)(eb)))=0x20;
		(*((volatile unsigned short*)(eb)))=0xd0;
	
		timeout = 5000000;
       		 while(((stat = (*((volatile unsigned short*)(0xff800000)))) & 0x80) != 0x80) {
	            if (--timeout == 0) break;
	         }
		 if(stat!=0x80) continue;
		 eb+=0x20000;
		 count--;
		 diag_printf(".");
	}
	(*((volatile unsigned short*)(0xff800000))) =0xff;
	return 0;
		
}
void flash_test(int argc,char * argv[])
{
//	flash_erase(0xff800000,0x20000);
//	flash_write_buffer(0x400000,0xffa00000,0x400000);	
}
RedBoot_cmd("flash", 
            "flash program",
            "",
            flash_work
    );
RedBoot_cmd("test", 
            "flash program",
            "",
            flash_test
    );
#define FLASH_BASE     			0xFF800000
#define FLASH_BOOT_BASE      		0xFFFE0000
#define FLASH_IMAGE_BASE     		FLASH_BASE
#define FLASH_SIZE			0x800000
#define REDBOOT_SIZE			0x20000
#define ASSIGN_HW_ETHER 	 	0x0015
#define Redboot_ADDR_BASE	 	0xfffe0000
#define PID_OFFSET			0x1f9a0
#define NODE_OFFSET		 	0x1f9f0
#define REMEMBER_MAC 
#define FLASH_ADDR_BASE      		0xff800000
#define BLOCK_SIZE          	 	0x20000
#define REDBOOT_SIZE         		0x20000
#define NODE_ADDRESS           		0xfffe0000+0x1f9f0 
#define KERNEL_CODE_OFFSET      	0
#define UPGRADE_START_OFFSET  		0
#define UPGRADE_END_OFFSET    		FLASH_SIZE-REDBOOT_SIZE
#define DELAY(I) { int i=I; while(--i);}

static unsigned long time_now=0;
typedef struct {
#define UPGRADE_HW_ETHER 		0x8888
#define ASSIGN_HW_ETHER 		0x0015
  unsigned short     wcmd;
#define  GET_VERSION_INFO 		0x0000
#define  DOWN_REQUEST     		0x0001
#define  DOWN_DATA        		0x0002
#define  DOWN_RESET       		0x0003
#define  DOWN_VERIFY      		0x0004   
#define  DOWN_EALL        		0x0005   

  unsigned short     wsequence;
  unsigned short     woffset;
  unsigned short     wsegment;
  unsigned short     wLen;
  unsigned char      bData[600];
} __attribute__((packed)) DLC;

#define DLC_LEN      10

typedef struct  VCI  {
    unsigned char     Prifix[7];
    unsigned short    VerControl;
    unsigned short    DownControl;
    unsigned char     Hid[32];
    unsigned short    Hver;
    unsigned short    ProdID;
    unsigned short    ProdIDmask;
    unsigned short    ProtID;
    unsigned short    ProtIDmask;
    unsigned short    FuncID;
    unsigned short    FuncIDmask;
    unsigned short    Fver;
    unsigned short    Cseg;
    unsigned short    Csize;
    unsigned char     Postfix[7];
}  __attribute__((packed)) VCI_TABLE;

#define  VCI_LEN         56 //sizeof(VCI_TABLE)-14

typedef  struct  DCB_TYPE {
    unsigned short   sequn;
    unsigned short   dest_seg;
    unsigned short   dest_off;
    unsigned short   src_seg;
    unsigned short   src_off;
    unsigned short   count;
    unsigned         erase;
    unsigned         no;
    unsigned short   tme_of_day;
    unsigned long    state;
#define  IDLE            		0x00
#define  PROG            		0x01
#define  PROGERR         		0x02
#define  COM_SEQ_ERR     		0x05
#define  SEQ_NUM_ERR     		0x06
#define  PROG_ERR        		0x07
#define  VERIFY_ERR      		0x09

}DCB_BUF;
DCB_BUF dcb;
unsigned long  ulAddress=0;
int eall_flag=0;
static int led_flash_flag=0;
#ifdef REMEMBER_MAC
static unsigned char FlashNodeAddress[6];
#endif   
int FlashDriver(unsigned long flash_addr,char *mem_addr,unsigned long length,unsigned long dlFlag)
{
   int stat=0;
   switch (dlFlag) {
   case 0:
        if (eall_flag == 0) {
           if (( flash_addr >=  0)&&(flash_addr < 0x7e0000)) {
	       if ((stat = flash_write_buffer(mem_addr,flash_addr|FLASH_ADDR_BASE,length)) != 0){
	         diag_printf("program error\n");
	       }
           } 
	    else {
             stat = 0;
           } 
         }
	else if ((stat = flash_write_buffer(mem_addr,flash_addr|FLASH_ADDR_BASE,length)) != 0){
	       	diag_printf("program error\n");
	     	 }
        
        break;
   case 1:
        break;
   case 2:
        break;
   case 3: //erase all
    	if ((stat = flash_erase(0xff800000, 0x800000)) != 0){
	    diag_printf("erase error\n");
	}
	if ((stat = flash_write_buffer(mem_addr,flash_addr|FLASH_ADDR_BASE,length)) != 0){
	    diag_printf("program error\n");
	}
        eall_flag = 1;
        break;
   case 4://normal erase
    	if ((stat = flash_erase(FLASH_ADDR_BASE,FLASH_SIZE-0x20000) )!= 0){
	    diag_printf("erase error\n");
	}
	if (( flash_addr >=  0)&&(flash_addr < 0x7e0000)){
	    if ((stat = flash_write_buffer(mem_addr,flash_addr|FLASH_ADDR_BASE,length)) != 0){
		diag_printf("program error\n");
	    }
	} 
	else {
	    stat = 0;
	} 
        eall_flag = 0;
        break;
   case 5:
     if ((stat = flash_write_buffer(mem_addr,flash_addr|FLASH_ADDR_BASE,length)) != 0){
	 diag_printf("program error\n");
     }
     break;
   } 
   return stat;
}
void RDC_RESET__()
{
    int i;
    HAL_WRITE_UINT32(0xCF8,0x80003840);
    HAL_READ_UINT32(0xCFC,i);
    i |= 0x1600 ;
    HAL_WRITE_UINT32(0xCFC,i);
    HAL_WRITE_UINT8(0x92,1);
}


unsigned short xchg ( unsigned short dwData)
{
	return dwData;
}
pkt_handler_t
__assign_handler(pktbuf_t *pkt,eth_header_t *eth_hdr)
{
  unsigned char * psBuffer=(unsigned char *)pkt->buf;
  char line[256];
  char *command;
  struct cmd *boot_cmd;
  int block_buffer=0x400000;  
  diag_printf("assign mac address:%02x:%02x:%02x:%02x:%02x:%02x\n",
	      psBuffer[0],psBuffer[1],psBuffer[2],
	      psBuffer[3],psBuffer[4],psBuffer[5]);
  
  
  memcpy((char*)block_buffer,(char*)0xfffe0000,BLOCK_SIZE);
  memcpy((char*)(block_buffer+0x1f9f0),(char*)psBuffer,6);
  flash_erase(0xfffe0000,0x20000); 
  flash_write_buffer(0x400000,0xfffe0000,0x20000);
  strcpy( line,"go 0xfffe0000" ) ;
  command=line;
  boot_cmd = parse(&command, &argc, &argv[0]);
  (boot_cmd->fun)(argc, argv);
  return (pkt_handler_t)0;

}
void Assign_Flash(void)
{  
	if(MS_TICKS()-time_now>300)
	{
	    	if(led_flash_flag)
		{
		  HAL_WRITE_UINT32(0xcf8,0x80003848);
		  HAL_WRITE_UINT32(0xcfc,0x03);
		  HAL_WRITE_UINT32(0xcf8,0x8000384c);
		  HAL_WRITE_UINT32(0xcfc,0x2);
		  led_flash_flag=0;
		}
	      else
		{
		  HAL_WRITE_UINT32(0xcf8,0x80003848);
		  HAL_WRITE_UINT32(0xcfc,0x3);
		  HAL_WRITE_UINT32(0xcf8,0x8000384c);
		  HAL_WRITE_UINT32(0xcfc,0x1);
		  led_flash_flag=1;
		}     
	      time_now=MS_TICKS();
	}
            
	
}
void do_assign(int argc, char *argv[])
{
  __eth_install_listener(ASSIGN_HW_ETHER,(pkt_handler_t)__assign_handler);
  time_now=MS_TICKS();

  diag_printf("Assign mode\r\n");
 memcpy(FlashNodeAddress, (char *)(NODE_OFFSET+Redboot_ADDR_BASE), 6);
 diag_printf("current mac:%02x-%02x-%02x-%02x-%02x-%02x\n",FlashNodeAddress[0],FlashNodeAddress[1],FlashNodeAddress[2],FlashNodeAddress[3],
 	FlashNodeAddress[4],FlashNodeAddress[5]);
  while(1)
    {
      __enet_poll();
      MS_TICKS_DELAY();
      Assign_Flash();
    }
}
pkt_handler_t
__upgrade_handler(pktbuf_t *pkt,eth_header_t *eth_hdr)
{
    DLC * psDLCHead = (DLC *)pkt->buf;
    VCI_TABLE vci;
    unsigned char  * psPID;
//    unsigned short * dwTemp;
    unsigned long  i;
    unsigned long  ulCount;
    unsigned char  * ptr;
  char *command;
   struct cmd *boot_cmd;
	
   psPID = (unsigned char *)(PID_OFFSET+Redboot_ADDR_BASE);
   memcpy ((unsigned char *)&vci,psPID,sizeof(VCI_TABLE));
   switch (xchg(psDLCHead->wcmd)) {
   	
   case GET_VERSION_INFO:               						// get version
     		diag_printf("download: GET_VERSION_INFO\n");
     		pkt->pkt_bytes = DLC_LEN + VCI_LEN + 14;
     		psDLCHead->wLen=xchg(VCI_LEN);
     		memcpy((unsigned char *)psDLCHead->bData,(unsigned char *)&vci.VerControl,VCI_LEN);
	//	diag_printf("%02x-%02x-%02x-%02x-%02x-%02x\n",eth_hdr->source[0],eth_hdr->source[1],eth_hdr->source[2],eth_hdr->source[3],
	//		eth_hdr->source[4],eth_hdr->source[5]);
     		__enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
     		break;
   case DOWN_REQUEST:               							// download
     		diag_printf("download: DOWN_REQUEST normal\n");
     		dcb.state=PROG;
     		dcb.sequn=((xchg(psDLCHead->wsequence)+1) & 0xffff);
    		dcb.erase=4;
    		dcb.no = 0;
     		psDLCHead->wLen=xchg(2);
     		__enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
     		break;
   case DOWN_EALL:               								// download
     		diag_printf("download: DOWN_ALL all\n");
     		dcb.state=PROG;
     		dcb.sequn=((xchg(psDLCHead->wsequence)+1) & 0xffff);
     		dcb.erase=3;
     		dcb.no = 0;
     		psDLCHead->wLen=xchg(2);
     		__enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
     		break;
   case DOWN_DATA :
     		switch (dcb.state) {
     			case PROG:
       			if (dcb.sequn==xchg(psDLCHead->wsequence)){
	   				ulAddress = (xchg(psDLCHead->wsegment) << 4)+xchg(psDLCHead->woffset);
	 
	   				if (ulAddress == 0) {
	     					dcb.no ++;
	   				}
	   				ulAddress += (0x100000*(dcb.no-1));
	   				ulCount = (unsigned long)(xchg(psDLCHead->wLen));
	 
#ifdef REMEMBER_MAC
	   				if ( ulAddress <= (NODE_ADDRESS-0xff800000) && ulAddress + ulCount >( NODE_ADDRESS-0xff800000)) {
	       				unsigned long tempOffset;
						
	       				if ((memcmp(FlashNodeAddress, "\x00\x00\x00\x00\x00\x00", 6) != 0) ||
							(memcmp(FlashNodeAddress, "\xFF\xFF\xFF\xFF\xFF\xFF", 6) != 0)) {
		 					tempOffset = NODE_ADDRESS -0xff800000- ulAddress;
		 					//if (memcmp(&psDLCHead->bData[tempOffset], "\x00\x00\x00\x00\x00\x00", 6) == 0)
		 					memcpy ((unsigned char *)&psDLCHead->bData[tempOffset],FlashNodeAddress,6);
							diag_printf("\n<Verifying>\n");
	       				}    
	     				}                          
#endif
	   
	   				if (FlashDriver(ulAddress,(unsigned char *)psDLCHead->bData,ulCount,dcb.erase) == 0) {
	       				dcb.erase = 0;
	       				dcb.sequn += 1;
	       				*((unsigned short *) &psDLCHead->bData[0])=0;
	     				} else {
	       				dcb.state=PROGERR;
	      					 *((unsigned short *) &psDLCHead->bData[0])=xchg(PROG_ERR);
	     				}
	 			} else { 
	   					if (dcb.sequn >= xchg(psDLCHead->wsequence)) {
	       					*((unsigned short *) &psDLCHead->bData[0])=0;
	     					} else {
	       					*((unsigned short *) &psDLCHead->bData[0])=xchg(SEQ_NUM_ERR);
	     					} 
	 			} 
       		psDLCHead->wLen=xchg(2);
      			 __enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
       		break;
     		case IDLE:
       			psDLCHead->wLen=xchg(2);
       			*((unsigned short *) &psDLCHead->bData[0])=xchg(COM_SEQ_ERR);
       			__enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
       			break;
     }
     		break;
   case DOWN_RESET:
     		diag_printf("download: DOWN_RESET\n");
     		psDLCHead->wLen=xchg(0);
     		*((unsigned short *) &psDLCHead->bData[0])=0;
    		 __enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
     		for (i=0;i<30000;i++ ) {
       		;
     		}
		RDC_RESET__(); 
    		break;
   case DOWN_VERIFY:
     		switch (dcb.state){
       		case PROG:
	 		if (dcb.sequn==xchg(psDLCHead->wsequence)){
	   			if (dcb.erase == 0){
	     				for (i=0;i<15000;i++ ){ ;} 
	     				dcb.erase = 4;
	     				dcb.no = 0;
	     		} 
	  		 ulAddress = (xchg(psDLCHead->wsegment) << 4)+xchg(psDLCHead->woffset);
	   		if (ulAddress == 0) {
	     			dcb.no ++;
	   		} 
	   		ulAddress += 0x100000*(dcb.no-1);
	  		 ptr = ( unsigned char *)(ulAddress|FLASH_ADDR_BASE);
	   		ulCount = (unsigned long)(xchg(psDLCHead->wLen));
	  		 if (( ulAddress >=  UPGRADE_START_OFFSET)&&(ulAddress < UPGRADE_END_OFFSET)){
	     			if (memcmp ( ptr,(unsigned char *)&psDLCHead->bData[0],ulCount) == 0){
		 		++dcb.sequn;
		 		*((unsigned short *) &psDLCHead->bData[0])=0;
	       		} else {
		 			diag_printf("data verify error at %08x\n",ulAddress);
		 			dcb.state=PROGERR;
		 			*((unsigned short *) &psDLCHead->bData[0])=xchg(VERIFY_ERR);
	       		}
	     		} else {
	       		++dcb.sequn;
	       		*((unsigned short *) &psDLCHead->bData[0])=0;
	     		} 
	   		} else {
	     			if ((dcb.sequn-1)==xchg(psDLCHead->wsequence))
	       		{
		 			*((unsigned short *) &psDLCHead->bData[0])=0;
	       		} else {
		 			*((unsigned short *) &psDLCHead->bData[0])=xchg(SEQ_NUM_ERR);
	       		} 
	   		} 
	 		psDLCHead->wLen=xchg(2);
			 __enet_send(pkt,(enet_addr_t *)eth_hdr->source,UPGRADE_HW_ETHER);
	 		break;
       	} /* endswitch switch (dcb.state) */
     		break;
   } // end of switch (xchg(psDLCHead->wcmd)) 
   return (pkt_handler_t)0;
}
void Upgrade_Flash(void)
{
  if(MS_TICKS()-time_now>300)
    {
    	if(led_flash_flag)
	{
	  HAL_WRITE_UINT32(0xcf8,0x80003848);
	  HAL_WRITE_UINT32(0xcfc,0x03);
	  HAL_WRITE_UINT32(0xcf8,0x8000384c);
	  HAL_WRITE_UINT32(0xcfc,0x2);
	  led_flash_flag=0;
	}
      else
	{
	  HAL_WRITE_UINT32(0xcf8,0x80003848);
	  HAL_WRITE_UINT32(0xcfc,0x3);
	  HAL_WRITE_UINT32(0xcf8,0x8000384c);
	  HAL_WRITE_UINT32(0xcfc,0x1);
	  led_flash_flag=1;
	}     
      time_now=MS_TICKS();
            
    }
}
void do_upgrade(int argc, char *argv[])
{
  __eth_install_listener(UPGRADE_HW_ETHER,(pkt_handler_t)__upgrade_handler);
  time_now=MS_TICKS();
#ifdef REMEMBER_MAC
  memcpy(FlashNodeAddress, (char *)(NODE_OFFSET+Redboot_ADDR_BASE), 6);
#endif

  diag_printf("Entry to download\n");

  while(1)
    {
      __enet_poll();
      MS_TICKS_DELAY();
     Upgrade_Flash();
    }

  __eth_remove_listener(UPGRADE_HW_ETHER);
}
RedBoot_cmd("upgrade",       
	"upgrade",         
	"",       
	do_upgrade  
);

 RedBoot_cmd("assign",       
	"assign mac",         
	"",       
	do_assign  
);

