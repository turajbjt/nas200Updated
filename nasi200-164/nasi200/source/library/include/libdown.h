#ifndef __LIBDOWN_H__
#define __LIBDOWN_H__

#include "constant.h"

#define	MAX_URL_LEN			256
#define	MAX_SH_LEN			20
#define	MAX_SUB_DIR_LEN		128
#define	MAX_FILENAME_LEN	64
#define	MAX_ENABLE_LEN		4
#define	MAX_ACCOUNT_LEN		64
#define	MAX_PASS_LEN		64
#define	MAX_RESULT_LEN		128
#define	MAX_FIN_SIZE_LEN	32
#define	MAX_SPEED_LEN		24

#define	DOWN_FILE			".download"
#define	DOWN_TASK_CONF		"/etc/down.conf"
#define TASK_PID_FOLDER		"/var/run/down"
#define	MANAGER_PID			"/var/run/down_manager.pid"
#define	TORRENT_FOLDER_HDD		"/tmp"
#define	TORRENT_FOLDER_FLASH		"/tmp"
#define	MAX_DOWN_JOB_NUM			128
#define	MAX_RUNNING_JOB_NUM	1
#define	MAX_COM_JOB_NUM		50

/*****

[URL]
share_name=		
subdirectory=	
bt_file=
file_name=
auth_enable=
account=
password=
total_size=
finish_size=
result=
task_status=
speed=
*******/
#define	TASK_ONGOING	0
#define	TASK_STOPPED	1
#define	TASK_FINISHED	2
#define	TASK_FAILED		3
typedef struct down_task{
	char owner[FSH_MaxUserLen+1];
	int proto;		//0-FTP/HTTP, 1-BT
	char url[MAX_URL_LEN+1];
	char sh_name[MAX_SH_LEN+1];
	char sub_dir[MAX_SUB_DIR_LEN+1];
	char file_name[MAX_FILENAME_LEN+1];
	char bt_file[MAX_URL_LEN+1];
	char auth_enable[MAX_ENABLE_LEN+1];
	char account[MAX_ACCOUNT_LEN+1];
	char pass[MAX_PASS_LEN+1];
	char total_size[MAX_FIN_SIZE_LEN+1]; 
	char finish_size[MAX_FIN_SIZE_LEN+1]; 
	char result[MAX_RESULT_LEN+1];	
	char speed[MAX_SPEED_LEN+1];	
	int	 task_status;//0-Ongoing, 1-Stopped, 2-Deleted
	struct down_task *next;
}down_task;
	

typedef struct sys_download{
	int down_enable;
	int ftp_mode;//0-Passive, 1-Port
	int threads;//1~10
	int max_task;//30
	int max_run;//1~10
	int down_schl;
	int down_day;//0~7
	int start_hour;//1~12
	int start_min;//0~59
	int stop_hour;//1~12
	int stop_min;//0~59	
	unsigned long max_speed;
	int down_lang;
}sys_download;
//Functions for data backup

int DownManagerEnabled(void);
int ReadDownInfo(sys_download *pInfo);
int SaveDownInfo(sys_download *pInfo);
int ResetDownSchl(sys_download *pInfo);
int TimeReady(sys_download *pInfo);
int GetDownTaskListFromFile(down_task **ppTask,int *jobnum, char *pFileName);
int GetFinDownTaskList(down_task **ppTask,int *jobnum);
int GetDownTaskList(down_task **,int *);
int MoveTaskToComConf(char *pURL);
int AddDownTask(down_task *);
int DelDownTask(char *pURL);
void FreeDownTask(down_task *);
int IsDownTaskExist(char *pURL);
int IsDownTaskDoing(char *pURL);
void NotifyManager(void);
void StopAllTasks();
void StopTask(char *pURL);
void StopUSBTask(char *pPrefix);
void RunTask(down_task *pTask);
int NumOfFinDownTasks(void);
int NumOfLeftDownTasks(void);
int NumOfDownTasks(void);
int NumofRunTasks();
int MaxTasks(void);
int MaxRunTasks(void);
void StopDownTask(char *pURL);
int GetManagerPid();
int DOWN_ModTaskStatus(char *pURL, int task_status);
int GetDownTaskInfo(down_task *pTask, char *pUrl);
int String2HexStr(char *pSrc, char *pDest);
int HexStr2String(char *pSrc, char *pDest);
int user_acc_share(char *user,char *share);

#define ERR_OPENFILE	1	//Error: Faill to open configuration file.
#define	ERR_READFILE	2	//Error: Faill to read configuration file.
#define	ERR_MEMALLOC	3	//Error: Out of memory.
#define	ERR_EXIST		4	//Error: Task of the same URL already exist, cannot add it.
#define	ERR_NOT_EXIST	5	//Error: Task does't exist.
#define	ERR_DOWN_WRITEFILE	6	//Error: Faill to write configuration file.
#define	ERR_PERM		7	//Error: Permission denied.
#define	ERR_MAX_JOBS	8	//Error: Maxmium tasks reach, cannot add more.
#define	ERR_ILLEGAL_SUBDIR	9	//Error: Illegal character or characters in the subdiretory.
#define	ERR_DOWN_DISABLED	10	//Download Manager is disabled.
#define	ERR_BAD_URL					11
#define	ERR_BAD_DESTINATION			12

#endif
