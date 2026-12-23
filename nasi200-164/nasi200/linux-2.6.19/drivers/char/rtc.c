/*
 *  
 * changed from 1226 by howell

 * Modified by bob ,port from 2.4 to 2.6 , 20061009
 * mainly :
 * 1> can't use MOD_INC_USE_COUNT and MOD_DEC_USE_COUNT
 * 2> use module_param() instead of MODULE_PARM() 
 * 3> i2c structure in 2.6.x has been changed,adjust it in RTC driver 
 * 4> replace drivers/i2c/busses/i2c-algo-bit.c in 2.6.x with drivers/i2c/i2c-a
 *    lgo-bit.c of ND51 ,adjust it base on 2.6.x
 * 5> add drivers/i2c/busses/i2c-velleman.c which is from ND51 supported for i2c bus 
 */
//#include <linux/config.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/types.h>
#include <linux/miscdevice.h>
#include <linux/fcntl.h>
#include <linux/poll.h>
#include <linux/fs.h>
#include <linux/init.h>

#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/rtc.h>
#include <linux/proc_fs.h>
#include <linux/spinlock.h>
#include <asm/uaccess.h>
#include <asm/system.h>
#define I2C_M_WR      0x00
#define DEBUG_X1226

#ifdef DEBUG_X1226
#define	dbg(fmt, args...) printk(KERN_DEBUG "%s: " fmt, __func__, ## args)
#else
#define	dbg(fmt, args...)
#endif

#define X1226_MODULE_NAME "X1226"
#define PFX X1226_MODULE_NAME

#define err(format, arg...) printk(KERN_ERR PFX ": " format , ## arg)
#define info(format, arg...) printk(KERN_INFO PFX ": " format , ## arg)
#define warn(format, arg...) printk(KERN_WARNING PFX ": " format , ## arg)
#define emerg(format, arg...) printk(KERN_EMERG PFX ": " format , ## arg)

#define EPOCH 2000
#define SYS_EPOCH 1900

#undef BCD_TO_BIN
#define BCD_TO_BIN(val) (((val)&15) + ((val)>>4)*10)

#undef BIN_TO_BCD
#define BIN_TO_BCD(val) ((((val)/10)<<4) + (val)%10)

#define X1226_RTC_SR      0x3f
#define   RTC_SR_WEL  (1<<1)
#define   RTC_SR_RWEL (1<<2)

#define X1226_RTC_BASE    0x30

#define ADJUST_TIME 0X1
/* This is an image of the RTC registers starting at offset 0x30 */
struct rtc_registers {
	unsigned char year;  
        unsigned char mon; 
        unsigned char day; 
        unsigned char dayofweek;  
        unsigned char hours;   
        unsigned  char mins;  
        unsigned char secs; 
};
struct alarm_time {
	int tm_hour;
	int tm_min;
};
struct alarm_time_reg{
	unsigned char hours;
	unsigned char mins;
};
#define X1226_CONTROL_DTR  0x13
#define X1226_CONTROL_ATR  0x12
#define X1226_CONTROL_INT  0x11
#define X1226_CONTROL_BL   0x10

#define ALARM1_CMD	   0x34
#define ALARM2_CMD	   0x35
#define RESET_CMD	   0x30
#define STAT_CMD           0x30
#define DEVID_RTC	   0x32
#define TEST_END	   0x37
//#define DEVID_RTC	   0x82	
#define DEVID_NVRAM        0x57

#define ABITS           9
#define EESIZE          (1 << ABITS)    /* size in bytes */

#define NVSIZE          512             /* we use 512 bytes */
#define NVOFFSET        (EESIZE-NVSIZE) /* at end of EEROM */

static struct i2c_driver x1226_driver;

static int x1226_use_count = 0;

static struct i2c_client *this_client = NULL;

static int rtc_read_proc(char *page, char **start, off_t off,
                         int count, int *eof, void *data);

int msb2lsb(unsigned char old){
	
#if 1	
	int i=7;
	int val=0;
	while(i>=0){
		val=val+((old&(1<<i))>>i)*(1<<(7-i));
		i--;
        }	
        return val;
#endif        

      
}	
static int x1226_read (struct i2c_client *client,
			 u8 reg_offset, u8* buf, int len)
{
	int ret;
	struct rtc_registers *rtc;
	struct i2c_msg random_addr_read[1] = {
		
		{
			client->addr,
			client->flags | I2C_M_RD,
			len,
			buf
		}
	};
	if ((ret = i2c_transfer(client->adapter, random_addr_read, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}
	rtc=(struct rtc_registers *)buf;

	return ret;
}



static int x1226_write (struct i2c_client *client,
			u8 reg_offset, u8* buf, int len)
{
	int ret;
	struct i2c_msg page_write = {
		client->addr,
		client->flags | I2C_M_WR,
		len,
		buf
	};
	printk(" x1226-write:len=%d\n",len);
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}

	return ret;
}

#if 0
static int ccr_write_enable(struct i2c_client *client)
{
	u8 sr = RTC_SR_WEL;
	int ret;
	sr=msb2lsb(sr);
	if ((ret = x1226_write(client, X1226_RTC_SR, &sr, 1)) < 0)
		return ret;
	sr=msb2lsb(sr);	
	sr |= RTC_SR_RWEL;
	sr=msb2lsb(sr);
	if ((ret = x1226_write(client, X1226_RTC_SR, &sr, 1)) < 0)
		return ret;
	sr = 0;
	if ((ret = x1226_read(client, X1226_RTC_SR, &sr, 1)) < 0)
		return ret;
	sr=msb2lsb(sr);
	sr &= (RTC_SR_RWEL | RTC_SR_RWEL);
	if (sr != (RTC_SR_RWEL | RTC_SR_RWEL)) {
		dbg("verify SR failed\n");
		return -ENXIO;
	}

	return 0;
}

static int ccr_write_disable(struct i2c_client *client)
{
	int ret;
	u8 sr = 0;
	sr=msb2lsb(sr);
	if ((ret = x1226_write(client, X1226_RTC_SR, &sr, 1)) < 0)
		return ret;
	if ((ret = x1226_read(client, X1226_RTC_SR, &sr, 1)) < 0)
		return ret;
	sr=msb2lsb(sr);	
	if (sr != 0) {
		dbg("verify SR failed\n");
		return -ENXIO;
	}

	return 0;
}
#endif

static int set_status (struct i2c_client *client,
			 u8* buf, int len)
{
	int ret;
	struct i2c_msg page_write = {
		STAT_CMD,
		client->flags | I2C_M_WR,
		len,
		buf
	};
	
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}

	return ret;
}

static int test_mode_end (struct i2c_client *client
			 )
{
	int ret;
	unsigned char buf[1];
	struct i2c_msg page_write = {
		STAT_CMD,
		client->flags | I2C_M_RD,
		1,
		buf
	};
/*	
	printk("issuse STAT_CMD by i2c_transfer\n");
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}
	*buf=msb2lsb(*buf);
*/	
//	if((*buf)&0x80){
		page_write.addr=TEST_END;
		page_write.len=0;
		page_write.buf=NULL;
		printk("issuse test ending  by i2c_transfer\n");
		if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
			err("i2c_transfer failed, ret=%d\n", ret);
			ret = -ENXIO;
		}
//	}	
	
	return ret;
	
	
}
	
static int reset (struct i2c_client *client
			 )
{
	int ret;
	unsigned char buf[1];
	struct i2c_msg page_write = {
		STAT_CMD,
		client->flags | I2C_M_RD,
		1,
		buf
	};
/*	
	printk("issuse STAT_CMD by i2c_transfer\n");
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}
	*buf=msb2lsb(*buf);
*/	
//	if((*buf)&0x80){
		page_write.addr=RESET_CMD;
		page_write.len=0;
		page_write.buf=NULL;
		printk("issuse RESET_CMD by i2c_transfer\n");
		if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
			err("i2c_transfer failed, ret=%d\n", ret);
			ret = -ENXIO;
		}
//	}	
	
	return ret;
	
	
}	
#if 0
static int set_alarm1 (struct i2c_client *client,
			 u8* buf, int len)
{
	int ret;
	struct i2c_msg page_write = {
		ALARM1_CMD,
		client->flags | I2C_M_WR,
		len,
		buf
	};
	
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}

	return ret;
}
#endif
static int set_alarm2 (struct i2c_client *client,
			 u8* buf, int len)
{
	int ret;
	struct i2c_msg page_write = {
		ALARM2_CMD,
		client->flags | I2C_M_WR,
		len,
		buf
	};
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}

	return ret;
}	
#if 1
static int get_alarm2 (struct i2c_client *client
			 )
{
	int ret;
	unsigned char buf[2];
	struct i2c_msg page_write = {
		ALARM2_CMD,
		client->flags | I2C_M_RD,
		2,
		buf
	};
	
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}
	*buf=msb2lsb(*buf);
	*(buf+1)=msb2lsb(*(buf+1));
	return ret;
}		
static int get_status(struct i2c_client *client){
	int ret;
	unsigned char buf[1];
	struct i2c_msg page_write = {
		STAT_CMD,
		client->flags | I2C_M_RD,
		1,
		buf
	};
	printk("todo get_status\n");
	if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
		err("i2c_transfer failed, ret=%d\n", ret);
		ret = -ENXIO;
	}
	*buf=msb2lsb(*buf);
	return ret;
}	
#endif	
static int
x1226_get_time(struct i2c_client *client, struct rtc_time *tm)
{	
	struct rtc_registers rtc;
	int ret;
	
	if ((ret = x1226_read(client, X1226_RTC_BASE, (u8*)&rtc,
			      sizeof(struct rtc_registers))) < 0) {
		dbg("couldn't read RTC\n");
		return ret;
	}
	rtc.year=msb2lsb(rtc.year);
	rtc.mon=msb2lsb(rtc.mon);
	rtc.day=msb2lsb(rtc.day);
	rtc.dayofweek=msb2lsb(rtc.dayofweek);
	rtc.hours=msb2lsb(rtc.hours);
	rtc.mins=msb2lsb(rtc.mins);
	rtc.secs=msb2lsb(rtc.secs);
	
	tm->tm_year = BCD_TO_BIN(rtc.year); // 0-99
	tm->tm_year += (EPOCH-SYS_EPOCH);
	tm->tm_mon = BCD_TO_BIN(rtc.mon);   // 1 - 12
	if (tm->tm_mon)
		tm->tm_mon--;               /* tm_mon is 0 to 11 */
	tm->tm_mday = BCD_TO_BIN(rtc.day);  // 1 - 31
	if (!tm->tm_mday)
		tm->tm_mday = 1;
	#if 1
	if (rtc.hours & 0x40) 
		tm->tm_hour=BCD_TO_BIN(rtc.hours & ~0x40)+12;
	else
		tm->tm_hour=BCD_TO_BIN(rtc.hours & ~0x40);
	#endif
	tm->tm_min = BCD_TO_BIN(rtc.mins);
	tm->tm_sec = BCD_TO_BIN(rtc.secs);

	return 0;
}

static int 
x1226_set_time(struct i2c_client *client, const struct rtc_time *tm)
{
	struct rtc_registers rtc;
	int ret;
	
	//bob debug
	printk("tm->tm_sec=%d\n",tm->tm_sec);
	printk("tm->tm_min=%d\n",tm->tm_min);
	printk("tm->tm_hour=%d\n",tm->tm_hour);
	printk("tm->tm_mon=%d\n",tm->tm_mon);
	printk("tm->tm_year=%d\n",tm->tm_year);
	
	//
	rtc.year  = BIN_TO_BCD(tm->tm_year + SYS_EPOCH - EPOCH);
	rtc.mon   = BIN_TO_BCD(tm->tm_mon + 1); /* tm_mon is 0 to 11 */
	rtc.day   = BIN_TO_BCD(tm->tm_mday);
	rtc.dayofweek = 0; // ignore day of week
#if 1
	if(tm->tm_hour > 11){
		//printk("rtc.hours >12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		rtc.hours = BIN_TO_BCD(tm->tm_hour-12) | 0x40; /* 12 hour format */
	}
	else{
		//printk("rtc.hours<12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		rtc.hours = BIN_TO_BCD(tm->tm_hour) & 0x3f;
	}
#endif	
	rtc.mins  = BIN_TO_BCD(tm->tm_min);
	rtc.secs  = BIN_TO_BCD(tm->tm_sec);
	rtc.year=msb2lsb(rtc.year);
	rtc.mon	=msb2lsb(rtc.mon);
	rtc.day=msb2lsb(rtc.day);
	rtc.dayofweek=msb2lsb(rtc.dayofweek);
	rtc.hours=msb2lsb(rtc.hours);
	rtc.mins=msb2lsb(rtc.mins);
	rtc.secs=msb2lsb(rtc.secs);
	
	if ((ret = x1226_write(client, X1226_RTC_BASE, (u8*)&rtc,
			       sizeof(struct rtc_registers))) < 0) {
		printk("couldn't write RTC\n");
		return ret;
	}
	
	return 0;
}
static int 
x1226_set_alarm_and_time(struct i2c_client *client,  struct rtc_time *tm,const struct alarm_time *alarm_tm)
{
	struct rtc_registers rtc;
	struct alarm_time_reg alarm_time;
	int ret;
	unsigned char stat=0x10;
	unsigned char clr_stat=0x0;
	
//	*IXP425_GPIO_GPOER |= (1 << 5);
//	*IXP425_GPIO_GPOER &= ~(1 << 5);
	clr_stat=msb2lsb(clr_stat);
	if((ret=set_status(client,&clr_stat,1))<0){
		printk("set status error\n");
		return ret;
	}
	
	rtc.year  = BIN_TO_BCD(tm->tm_year + SYS_EPOCH - EPOCH);
	rtc.mon   = BIN_TO_BCD(tm->tm_mon + 1); /* tm_mon is 0 to 11 */
	rtc.day   = BIN_TO_BCD(tm->tm_mday);
	rtc.dayofweek = 0; // ignore day of week
#if 1
	if(tm->tm_hour > 11){
		//printk("rtc.hours >12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		rtc.hours = BIN_TO_BCD(tm->tm_hour-12) | 0x80; /* 12 hour format */
	}
	else{
		//printk("rtc.hours<12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		rtc.hours = BIN_TO_BCD(tm->tm_hour) & 0x7f;
	}
#endif	
	//rtc.hours = BIN_TO_BCD(tm->tm_hour) ;	
	//printk("rtc.hours:%x\n",rtc.hours);
	rtc.mins  = BIN_TO_BCD(tm->tm_min);
#if 1
	if(alarm_tm->tm_hour > 11){
		//printk("rtc.hours >12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		alarm_time.hours = BIN_TO_BCD(alarm_tm->tm_hour-12) | 0x80; /* 12 hour format */
	}
	else{
		//printk("rtc.hours<12,bcd:%x\n",BIN_TO_BCD(tm->tm_hour));
		alarm_time.hours = BIN_TO_BCD(alarm_tm->tm_hour) & 0x7f;
	}
#endif	
	
	alarm_time.hours=msb2lsb(alarm_time.hours);
	alarm_time.mins=BIN_TO_BCD(alarm_tm->tm_min);
	alarm_time.mins=msb2lsb(alarm_time.mins); 
	rtc.secs  = BIN_TO_BCD(tm->tm_sec);
	rtc.year=msb2lsb(rtc.year);
	rtc.mon	=msb2lsb(rtc.mon);
	rtc.day=msb2lsb(rtc.day);
	rtc.dayofweek=msb2lsb(rtc.dayofweek);
	rtc.hours=msb2lsb(rtc.hours);
	rtc.mins=msb2lsb(rtc.mins);
	rtc.secs=msb2lsb(rtc.secs);
	
	if((ret=set_alarm2(client,(u8*)&alarm_time,2))<0){
		printk("couldn't set RTC alarm2\n");
		return ret;
	}
	if ((ret = x1226_write(client, X1226_RTC_BASE, (u8*)&rtc,
			       sizeof(struct rtc_registers))) < 0) {
		printk("couldn't write RTC\n");
		return ret;
	}
	
	stat=msb2lsb(stat);
	if((ret=set_status(client,&stat,1))<0){
		printk("set status error\n");
		return ret;
	}
//	*IXP425_GPIO_GPOER |= (1 << 5);
		
	return 0;
}
static int
x1226_set_alarm_2(struct i2c_client *client, const struct alarm_time *alarm_tm)
{	
	struct rtc_time *tm;
	int ret=0;
	
	tm=kmalloc(sizeof(struct rtc_time),GFP_KERNEL);
	if(!tm){
		printk("malloc error\n");
		return -1;
	}
	ret=x1226_get_time(client,tm);
	if(ret){
		printk("x1226_get_time error\n");
		return -1;
	}
		
	ret=x1226_set_alarm_and_time(client,tm,alarm_tm);
	if(ret){
		printk("x1226_set_alarm_and_time error\n");
		return -1;
	}	
	kfree(tm);
	return 0;
}	

static int
clr_status(struct i2c_client *client){
	
	unsigned char clr_stat=0x0;
	int ret;
	clr_stat=msb2lsb(clr_stat);
	if((ret=set_status(client,&clr_stat,1))<0){
		printk("set status error\n");
		return ret;
	}
	return 0;
}
	
#if 0
static int 
x1226_set_alarm(struct i2c_client *client, const struct alarm_time *alarm_tm)
{
	struct alarm_time_reg alarm_time;
	int ret;
	unsigned char stat=0x10;//set alarm 2 on
	if((ret=clr_status(client))<0){
		printk("clear status error\n");
		return ret;
	}
#if 1
	if(alarm_tm->tm_hour > 11){
		alarm_time.hours = BIN_TO_BCD(alarm_tm->tm_hour-12) | 0x80; /* 12 hour format */
	}
	else{
		alarm_time.hours = BIN_TO_BCD(alarm_tm->tm_hour) & 0x7f;
	}
#endif	
	alarm_time.hours=msb2lsb(alarm_time.hours);
	alarm_time.mins=BIN_TO_BCD(alarm_tm->tm_min);//set alarm time 2 more mins than clock mins
	alarm_time.mins=msb2lsb(alarm_time.mins);
	if((ret=set_alarm2(client,(u8*)&alarm_time,2))<0){
		printk("couldn't set RTC alarm2\n");
		return ret;
	}
	stat=msb2lsb(stat);
	if((ret=set_status(client,&stat,1))<0){
		printk("set status error\n");
		return ret;
	}	
	return 0;
}
#endif
static int
hand_test_flag(struct i2c_client *client){
	int ret;
	struct rtc_registers rtc;
	struct i2c_msg page_write = {
		RESET_CMD,
		client->flags | I2C_M_RD,
		0,
		NULL
	};
	
	if ((ret = x1226_read(client, X1226_RTC_BASE, (u8*)&rtc,
			      sizeof(struct rtc_registers))) < 0) {
		dbg("couldn't read RTC\n");
		return ret;
	}	
	rtc.secs=msb2lsb(rtc.secs);
	if(rtc.secs&0x80){
			printk("test flag exist,do RESET_CMD\n");
			if ((ret = i2c_transfer(client->adapter, &page_write, 1)) != 1) {
				err("i2c_transfer failed, ret=%d\n", ret);
				ret = -ENXIO;
			}		
	}
	return 0;
}    
static int
x1226_probe(struct i2c_adapter *adap)
{
	
	int ret;
	struct rtc_time dummy_tm;
	unsigned char clr_stat=0x01;
	printk("<0>to do probe\n");
	
	if (this_client != NULL)
		return -EBUSY;
	
	this_client = kmalloc(sizeof(*this_client), GFP_KERNEL);
	if (this_client == NULL) {
		return -ENOMEM;
	}

	strcpy(this_client->name, X1226_MODULE_NAME);
	//this_client->id		= x1226_driver.id;  //no id
	this_client->flags	= 0;
	this_client->addr	= DEVID_RTC; //0x32
	this_client->adapter	= adap;
	this_client->driver	= &x1226_driver;
	//this_client->data	= NULL;

	/*
	 * use x1226_get_time() to probe for an X1226 on this bus.
	 */
	 
#if 0	 
	if((ret=reset(this_client))<0){
		printk("reset fail\n");

		return ret;
	} 
#endif
#if 0	
	if((ret=test_mode_end(this_client))<0){
		printk("reset fail\n");

		return ret;
	} 
#endif 	
#if 0	
	clr_stat=msb2lsb(clr_stat);
        if((ret=set_status(this_client,&clr_stat,1))<0){
                printk("set status error\n");
                return ret;
        }
#endif 	
#if 0	
	 if((ret=get_status(this_client))<0){
		printk("get_status fail\n");
		return ret;
	} 
#endif	
	if ((ret=hand_test_flag(this_client))<0)
		return ret;
	
	printk("todo x1226_get_time in probe ,line %d\n",__LINE__);
	if ((ret = x1226_get_time(this_client, &dummy_tm)) < 0) {
		kfree(this_client);
		this_client = NULL;
		return ret;
	}
	
	
	/* attach it. */
	printk("todo i2c_attach_client ,line %d\n",__LINE__);
	return i2c_attach_client(this_client);
}

static int
x1226_detach(struct i2c_client *client)
{
	i2c_detach_client(client);

	if (this_client != NULL) {
		kfree(this_client);
		this_client = NULL;
	}
	return 0;
}

int rtc_open(struct inode *minode, struct file *mfile)
{
	/*if(MOD_IN_USE)*/
	if(x1226_use_count > 0) {
		return -EBUSY;
	}
	//MOD_INC_USE_COUNT;
	++x1226_use_count;
	return 0;
}

int rtc_release(struct inode *minode, struct file *mfile)
{
	//MOD_DEC_USE_COUNT;
	--x1226_use_count;
	return 0;
}

static loff_t rtc_llseek(struct file *mfile, loff_t offset, int origint)
{
	return -ESPIPE;
}

static int
x1226_command(struct i2c_client *client, unsigned int cmd, void *arg)
{
	return -EINVAL;
}

static int rtc_ioctl(struct inode *inode, struct file *file, unsigned int cmd,
		     unsigned long arg)
{
	struct rtc_time rtc_tm;
	struct alarm_time alarm_tm;
	int ret;
	switch (cmd) {
	case RTC_RD_TIME:	/* Read the time/date from RTC  */
		//printk("RTC_RD_TIME\n");
		memset(&rtc_tm, 0, sizeof(rtc_tm));
		if ((ret = x1226_get_time(this_client, &rtc_tm)) < 0)
			return ret;
		return copy_to_user((void *)arg, &rtc_tm, sizeof(rtc_tm)) ? 
			-EFAULT : 0;
	case RTC_SET_TIME:	/* Set the RTC */
		//printk("RTC_ST_TIME\n");
		if (!capable(CAP_SYS_TIME))
			return -EACCES;

		if (copy_from_user(&rtc_tm, 
				   (struct rtc_time *) arg,
		                   sizeof(struct rtc_time))) 
			return -EFAULT;
		printk("<0> will x1226_set_time \n");
		return x1226_set_time(this_client, &rtc_tm);
	case RTC_ALM_SET: /*set the alarm time*/
		if (!capable(CAP_SYS_TIME)){
			printk("capable() fail\n");
			return -EACCES;
		}

		if (copy_from_user(&alarm_tm, 
				   (struct alarm_time *) arg,
		                   sizeof(struct alarm_time))){
			printk("copy_from_user() fail\n");
			return -EFAULT;
		}
		return x1226_set_alarm_2(this_client, &alarm_tm);
	case RTC_AIE_OFF:
		if (!capable(CAP_SYS_TIME))
			return -EACCES;
		return clr_status(this_client);
			
	default:
		return -EINVAL;
	}
}

#define I2C_DRIVERID_X1226 85		//bob add
static struct i2c_driver x1226_driver = {
	//in linux kernel 2.4.x
	//name:		X1226_MODULE_NAME,
	//id:		I2C_DRIVERID_X1226,
	//flags:		I2C_DF_NOTIFY,
	.driver		= {		//in linux kernel 2.6.x
		.name	= X1226_MODULE_NAME,
	},
	id:		I2C_DRIVERID_X1226,
	attach_adapter:	x1226_probe,
	detach_client:	x1226_detach,
	//command:	x1226_command
};

static struct file_operations rtc_fops = {
	owner:		THIS_MODULE,
	llseek:		rtc_llseek,
	ioctl:		rtc_ioctl,
	open:		rtc_open,
	release:	rtc_release,
};

static struct miscdevice x1226rtc_miscdev = {
	RTC_MINOR,
	"rtc",
	&rtc_fops
};

static __init int x1226_init(void)
{
	int ret;

	info("I2C based RTC driver.\n");
	ret = i2c_add_driver(&x1226_driver); //bob, this function will call probe function 
	info("ret of i2c_add_driver() = %d\n",ret);
	if (ret) {
		err("Register I2C driver failed, errno is %d\n", ret);
		return ret;
	}
	ret = misc_register(&x1226rtc_miscdev);
	if (ret) {
		err("Register misc driver failed, errno is %d\n", ret);
		ret = i2c_del_driver(&x1226_driver);
		if (ret) {
			err("Unregister I2C driver failed, errno is %d\n",
			    ret);
		}
		return ret;
	}
	info("todo create_proc_read_entry() \n");
	create_proc_read_entry("driver/rtc", 0, 0, rtc_read_proc, NULL);

	return 0;
}

static void __exit x1226_exit(void)
{
        remove_proc_entry("driver/rtc", NULL);
        misc_deregister(&x1226rtc_miscdev);
	i2c_del_driver(&x1226_driver);
}


module_init(x1226_init);
module_exit(x1226_exit);

/*
 *	Info exported via "/proc/driver/rtc".
 */

static int rtc_proc_output(char *buf)
{
	char *p;
	struct rtc_time tm;
	int ret;
	
	if(this_client == NULL) {
		printk("bob debug: in rtc_proc_output , this_client =NULL \n");
	}
	if ((ret = x1226_get_time(this_client, &tm)) < 0)
		return ret;

	p = buf;

	/*
	 * There is no way to tell if the luser has the RTC set for local
	 * time or for Universal Standard Time (GMT). Probably local though.
	 */
	p += sprintf(p,
		     "rtc_time\t: %02d:%02d:%02d\n"
		     "rtc_date\t: %04d-%02d-%02d\n"
		     "rtc_epoch\t: %04d\n",
		     tm.tm_hour, tm.tm_min, tm.tm_sec,
		     tm.tm_year+SYS_EPOCH , tm.tm_mon + 1,
		     tm.tm_mday, EPOCH);

	return p - buf;
}

static int rtc_read_proc(char *page, char **start, off_t off,
			 int count, int *eof, void *data)
{
	int len = 0; 
	
	info("will rtc_proc_output() \n");
	len = rtc_proc_output(page);
	info("len=%d\n",len);
	if (len <= off + count)
		*eof = 1;
	*start = page + off;
	len -= off;
	if (len > count)
		len = count;
	if (len < 0)
		len = 0;
	return len;
}

MODULE_AUTHOR("Steve Longerbeam");
MODULE_LICENSE("GPL");

