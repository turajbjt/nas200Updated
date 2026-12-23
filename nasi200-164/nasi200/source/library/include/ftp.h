#ifndef _FTP_H_
#define _FTP_H_
#include "constant.h"

#define MAX_UPNP_NAME_LEN	32
#define MAX_AV_PATH_LEN		256
#define	FOLDER_NUM			4
typedef struct upnp_av{
	int		upnp_av;
	char	upnp_name[MAX_UPNP_NAME_LEN+1];
	int		upnp_av_folder[FOLDER_NUM];
	char	upnp_av_share[FOLDER_NUM][FSH_MaxShareLen+1];
	char	upnp_av_path[FOLDER_NUM][MAX_AV_PATH_LEN+1];	
	int 	content_type[FOLDER_NUM];
	int		content_scan;
	unsigned long scan_interval;
}UPNP_AV;

typedef struct ftp_conf{
    int ftp_server;
    int ftp_change;
    int ftp_anon;
    int ftp_lang;
    int ftp_port;
}FTP_SERVER;

int ReadFTPConf(FTP_SERVER *pconf);
int SaveFTPConf(FTP_SERVER *pconf);
int ResetFTP(void);
int ResetBroadcast(void);
int ResetUPnPAV(void);
int ResetItune(void);
int StopMediaProcess(int hard_index, char *sh_prefix, int disable);
void StartMediaProcess(int num);
int ReadUPnPAVConf(UPNP_AV *pConf);
int SaveUPnPAVConf(UPNP_AV *pConf);
int StripShareAndFolder(char *pSrc, char *pShare, char *pDir, int checkonly);
void ResetUPnPAV2Def(void);
#endif
