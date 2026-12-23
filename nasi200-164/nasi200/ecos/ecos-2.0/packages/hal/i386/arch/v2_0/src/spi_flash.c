#include<redboot.h>
#include<pkgconf/r8610.h>
#include<pkgconf/spi.h>
#include<cyg/hal/hal_io.h>
#include<stdlib.h>

#define DELAY(I) { unsigned long i=I; while(--i);}

#define INFINITE_TEST

static void  SPI_work(int ,char **);
static short compare_data(unsigned long,unsigned long,unsigned long);
static short check_block(unsigned long,unsigned long,short *,short *);
static short generic_program(unsigned long,unsigned long,unsigned long);
static short SST_program(unsigned long,unsigned long,unsigned long);
static short generic_block_erase(int);
static short spi_upgrade(unsigned short,unsigned short);
static short flash_info();
static short spi_info(char,char);
static short upgrade(long,long);
static short END_SPI();

RedBoot_cmd("spi","SPI flash upgrade","[-s <source>][-d <destination>][-l <image length>]",SPI_work);

static unsigned short first_block,last_block;
static unsigned long  gImage_len,gImage_src,gImage_dest;

static struct spi_info SPI_FLASH_TYPE[]=
{
 //ST
 {0x20,0x16,0xFFC00000,0x10000,0xD8,2},
 //MX
 {0xC2,0x15,0xFFE00000,0x10000,0xD8,2},
 {0xC2,0x17,0xFF800000,0x10000,0xD8,2},
 //NEXFLASH
 {0xEF,0x15,0xFFE00000,0x10000,0xD8,2},
 //SST
 {0xBF,0x80,0xFFF00000,0x08000,0x52,0xAF},//??device id
 //ATMEL
 {0x1F,0x60,0xFFFE0000,0x08000,0x52,2},//??device id
 //NULL
 {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF},
};
static struct spi_device *dev ;
static unsigned long counter=0;

static void SPI_work(int argc,char **argv)
{
  struct option_info opts[3];
  bool memory_source;
  unsigned long source_addr;
  bool flash_dest;
  unsigned long dest_addr;
  bool image_length;
  unsigned long image_len;
 
  init_opts(&opts[0], 's', true, OPTION_ARG_TYPE_NUM,
		                &source_addr, &memory_source, "memory source");  
  
  init_opts(&opts[1], 'd', true, OPTION_ARG_TYPE_NUM,
		                &dest_addr, &flash_dest, "flash destination");
  
  init_opts(&opts[2], 'l', true, OPTION_ARG_TYPE_NUM,
		                &image_len, &image_length, "image length");
  
  
  if( !scan_opts(argc,argv, 1 ,opts ,3 ,0,0," ") )
       return ;

#if 0
  if(!  ( memory_source && flash_dest && image_length ))
    {
       diag_printf("\rNot enough parametersr\r\n");
       return;
    }
  if( dest_addr <  FLASH_BASE ) 
    {
       diag_printf("\rFlash destination error\r\n");
       return ;
    }
  
  if( image_len > 4*1024*1024 )
    {
       diag_printf("\rImage len error\r\n");
       return ;
    }

  if( (dest_addr + (image_len-1) ) < dest_addr ) 
   {
       diag_printf("\rWrapper error\r\n");
       return ;
   }
#endif  

  //diag_printf("< %x,%x,%x>",source_addr,dest_addr,image_len);
  gImage_len  = image_len ;
  gImage_src  = source_addr;
  gImage_dest = dest_addr;

  dev=(struct spi_device *)malloc(sizeof(struct spi_device));
  if(!dev)
      {
      diag_printf("Alloc dev buffer fail\r\n");
      CS_DISABLE;
      //HAL_WRITE_UINT8(CTR_BASE,0x42); //return to memory-cycle
      HAL_WRITE_UINT8(CTR_BASE,0x02); //return to memory-cycle
      //DELAY(0x80000);
      DELAY(0x5000);      
      return;
      }

  if(flash_info())
      {
      diag_printf("\r\n===== This is a not-supported SPI FLASH ====== \r\n");
      goto END_SPI;
      }
  
#ifndef INFINITE_TEST
  if(upgrade(dest_addr,image_len))
     diag_printf("\r\nUpgrading fail,please try again\r\n");

#else //infinite test
  {
    while(1)
    {  
       counter++;
       if(upgrade(dest_addr,image_len))
	    break;
    }
    
  diag_printf("\r\nUpgrading fail,please try again\r\n");
  }
#endif
  
END_SPI:
   free(dev);
   CS_DISABLE;
   //HAL_WRITE_UINT8(CTR_BASE,0x42); //return to memory-cycle
   HAL_WRITE_UINT8(CTR_BASE,0x02); //return to memory-cycle
   //DELAY(0x80000);
   DELAY(0x5000);


   return;

   
}

static short check_block(unsigned long addr,unsigned long len,short *start,short *end)
{
	int i,j,k ;
	unsigned long temp,base ;

	//diag_printf("\r\naddr=%x, base=%x,block_size=%x\r\n",addr,dev->flash_base,dev->block_size);
	*start  = (addr - dev->flash_base )/dev->block_size;
	*end = *start + (len / dev->block_size) - 1 ;
	//diag_printf("*start=%x,*end=%x",*start,*end);
	if( len % dev->block_size )
		*end +=1 ;
	return 0;
}

static short spi_upgrade(unsigned short first,unsigned short last)
{
  unsigned int i,j,k;
  int Loop;
  unsigned long tmp_len;
  unsigned long tmp_dst = gImage_dest;
  unsigned long tmp_src = gImage_src;

  for(i=first ; i<= last ;i++)
   { 
     diag_printf("\r\n[EraseBlock %x/%x]",i,counter);
     //diag_printf("\r\n[EraseBlock %x]",i);
     dev->erase(i);
     if( i < last )
	 tmp_len = dev->block_size ;
     else
	 tmp_len = gImage_len - (dev->block_size * ( last - first) );
      
     diag_printf(" Programming...\r\n");
     dev->write(tmp_src,tmp_dst,tmp_len);

     if(compare_data(tmp_src,tmp_dst,tmp_len))
         {
         diag_printf("\r\n Compare data fail");
	 return 1;
	 }
     //else
     //	 diag_printf(" Compare OK\r\n");
     
     tmp_dst += dev->block_size;
     tmp_src += dev->block_size;
     
   }
  
  diag_printf("\r\n");
  return 0;
}
static short compare_data(unsigned long src,unsigned long dst,unsigned long len)
{
   int i,j;
   unsigned long *tmp_dst=(unsigned long *)dst;
   unsigned long *tmp_src=(unsigned long *)src;
   unsigned long tmp_len = len /4 ;

   //Use memory-cycle to check;
   CS_DISABLE;
   //HAL_WRITE_UINT8(CTR_BASE,0x42);    
   HAL_WRITE_UINT8(CTR_BASE,0x02);
   //DELAY(0x1000);
   
   for(i =0;i <tmp_len;i++)
      {
	if(*tmp_dst != *tmp_src)
            {
	    diag_printf(" src=%x,dst=%x,src_data=%x,dst_data=%x\r\n",(long)tmp_src,(long)tmp_dst,*tmp_src,*tmp_dst);
	    return 1;
	    }
	tmp_dst++;
	tmp_src++;
      }

   return 0;
}


static short upgrade(long source,long len)
{
  unsigned short id,i;
  unsigned short match =0;

  if(check_block(source,len,&first_block,&last_block))
     {	  
      diag_printf("X");
      return 1;
     }
  else 
     diag_printf("\r\n[First Sector=%xh,Last Sector=%xh]\r\n",first_block,last_block);

  
  return(spi_upgrade(first_block,last_block));
  
}

static short generic_block_erase(int block_num)
{
  char value;
  unsigned char AD1,AD2,AD3;
  unsigned long addr = dev->block_size * block_num ;
  
  AD1 =(char)( addr & 0x000000FF );
  AD2= (char)((addr & 0x0000FF00) >>8);
  AD3= (char)((addr & 0x00FF0000) >>16);

  //diag_printf("AD1=%x,AD2=%x,AD3=%x",AD1,AD2,AD3);
  //diag_printf("Erase_cmd=%x",dev->cmd_erase);
  CS_DISABLE ;
  HAL_WRITE_UINT8(CTR_BASE, 0x34);  
  SECTOR_ERASE(dev->cmd_erase,AD1,AD2,AD3); 

  SPI_CHECK_BUSY ;
}

static short generic_program(unsigned long src,unsigned long dst,unsigned long len)
{
        int i;
	unsigned char AD1,AD2,AD3	;
	unsigned long temp_multi,offset,tmp;
	unsigned char  *tmp_src = (unsigned char *)src ;
	unsigned long  tmp_dst= dst;
	
        //diag_printf("\r\n[generic_program]\r\n");
	
	temp_multi = len / MAX_CYCLE ;
	
	CS_DISABLE;
	HAL_WRITE_UINT8(CTR_BASE,0x31);             //FIFO used
	
        for(i=0 ; i < temp_multi ; i++,tmp_dst+=MAX_CYCLE)
	{
	   int count=0 ; 
	     
 	   offset = tmp_dst  - dev->flash_base;
	   AD1=(unsigned char)( offset & 0x000000FF )  ;
	   AD2=(unsigned char)(( offset & 0x0000FF00 ) >> 8);
	   AD3=(unsigned char)(( offset & 0x00FF0000 ) >> 16);
	   
	   //diag_printf("[AD1=%x,AD2=%x,AD3=%x,cmd=%x]",AD1,AD2,AD3,dev->cmd_write);
	   SPI_WRITE(dev->cmd_write,AD1,AD2,AD3);
           
	   while(1)
           {		  	         	   
	    	HAL_WRITE_UINT8(OUTPORT,*tmp_src++);
		
	   	if(( count & (FIFO_SIZE-1))==(FIFO_SIZE-1))
	     	{
		  SPI_CHECK_OUT;
		
	        }

		if( (count & (MAX_CYCLE-1)) == (MAX_CYCLE-1) )
	        {
		  SPI_CHECK_BUSY;     
		  CS_DISABLE    ;
		  break ;
                }
		
		count ++;
	   }
	 }

	if( len % 256 )
	{   
	   tmp = len - MAX_CYCLE * temp_multi ;
	   
	   
 	   offset = tmp_dst - dev->flash_base;
	   AD1=(unsigned char)( offset & 0x000000FF )  ;
	   AD2=(unsigned char)(( offset & 0x0000FF00 ) >> 8);
	   AD3=(unsigned char)(( offset & 0x00FF0000 ) >> 16);
           
	   SPI_WRITE(dev->cmd_write,AD1,AD2,AD3);
	   
	   for(i=0 ; i < tmp ;i++)
           {
	    	HAL_WRITE_UINT8(OUTPORT,*tmp_src++);		
		SPI_CHECK_OUT;
           }
	  
	   CS_DISABLE;
	   
	}	   
}

static short SST_program(unsigned long src,unsigned long dst,unsigned long len)
{
	
        int i;
	//unsigned char *data = *(unsigned char *)src ;
	unsigned char AD1,AD2,AD3	;
	unsigned long offset;
	unsigned char  *tmp_src = (unsigned char *)src ;
	unsigned long  tmp_dst= dst;
	
 	offset = tmp_dst  - dev->flash_base;
	AD1=(unsigned char)( offset & 0x000000FF )  ;
	AD2=(unsigned char)(( offset & 0x0000FF00 ) >> 8);
	AD3=(unsigned char)(( offset & 0x00FF0000 ) >> 16);
	
	CS_DISABLE;
	HAL_WRITE_UINT8(CTR_BASE,0x31);             //FIFO used

        SST_AAI_START(AD1,AD2,AD3,*tmp_src++);
	

	for(i =0;i <(len -1);i++)
	{
	    CS_ENABLE
	  
	    HAL_WRITE_UINT8(OUTPORT,0xAF);
	    SPI_CHECK_OUT ;

	    HAL_WRITE_UINT8(OUTPORT,*tmp_src++);
	    SPI_CHECK_OUT

            SPI_CHECK_BUSY
	}
	
	SST_AAI_STOP;
}

static short spi_info(char CMD,char SST)
{
  unsigned char manufacture_id,memory_id,device_id;
  int i;

  CS_DISABLE;
  HAL_WRITE_UINT8(CTR_BASE,0x31);

  CS_ENABLE;
  SPI_RDID(CMD);
  SPI_CHECK_OUT;

  if(SST)
      {
      HAL_WRITE_UINT8(OUTPORT,0);
      SPI_CHECK_OUT;
      
      HAL_WRITE_UINT8(OUTPORT,0);
      SPI_CHECK_OUT;

      HAL_WRITE_UINT8(OUTPORT,0);
      SPI_CHECK_OUT;
      }
  
  SPI_CHECK_IN;
  HAL_READ_UINT8(INPORT,manufacture_id);

  SPI_CHECK_IN;
  HAL_READ_UINT8(INPORT,memory_id);

  SPI_CHECK_IN;
  HAL_READ_UINT8(INPORT,device_id);	

  CS_DISABLE;

  if(SST)
      device_id = memory_id ;
  
  for(i=0;SPI_FLASH_TYPE[i].manufacture_id != 0xFF ;i++)
      {
        if(SPI_FLASH_TYPE[i].manufacture_id == manufacture_id )
	    {
            if(SPI_FLASH_TYPE[i].device_id == device_id )
	        {
                diag_printf("\r\nManfacture=%x,Deivce ID=%x\r\n",manufacture_id,device_id);
		dev->erase=&generic_block_erase;
		if(SST)
		    dev->write=&SST_program;
		else
		    dev->write=&generic_program;
                dev->cmd_erase=SPI_FLASH_TYPE[i].cmd_erase;
                dev->cmd_write=SPI_FLASH_TYPE[i].cmd_write;
                dev->flash_base=SPI_FLASH_TYPE[i].flash_base;
                dev->block_size=SPI_FLASH_TYPE[i].block_size;
		return 0;
                }
            }
     }
  
  diag_printf("\r\nManfacture=%x,Deivce ID=%x\r\n",manufacture_id,device_id);
  return 1;
}

static short flash_info()
{
  if(spi_info(0x9F,0))
      {
      if(spi_info(0x15,0))
	  {
          if(spi_info(0x90,1))
              return 1;
	  }      
      }
  return 0;
}  
  




















  
	  
