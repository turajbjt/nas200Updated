#ifndef _CGI_ERR_H_
#define _CGI_ERR_H_

#define         ERRMSG_FILE                             "/etc/cgi_msg"
#define         SYSMSG_FILE                             "/etc/sys_msg"
#define         DISKSTATUS_FILE                         "/etc/disk.status"




/*******************************************************************/
#define         ACTION                                  "ACTION"
#define         AM_PM                                   "AM_PM"
#define         BACKUP_MSG                              "BACKUP_MSG"
#define         CHANGE_PASS                             "CHANGE_PASS"
#define         COMMON_ERR                              "CGI_COMMON"
#define         DELAY_ACTION                            "DELAY_ACTION"
#define         DAYS_MSG                                "DAYS_MSG"
#define         DISK_NAME                               "DISK_NAME"
#define         DISK_NUMBER                             "DISK_NUMBER"
#define         DISK_TYPE                               "DISK_TYPE"
#define         GROUP_ERR                               "GROUP_ERR"
#define         HD_LIST                                 "DISK_NAME"
#define         LANGUAGE                                "LANGUAGE"
#define         MONTH                                   "MONTH"
#define         PRINTER_STATUS                          "PRINTER_STATUS"
#define         SCANDISK_STATUS                         "SCANDISK_STATUS"
#define         SERVER_STATUS                           "SERVER_STATUS"
#define         SETUP_ERR                               "SETUP_ERR"
#define         SHARE_ERR                               "SHARE_ERR"
#define         SHOW_DEFRAG                             "SHOW_DEFRAG"
#define         SHOW_PREPARE                            "SHOW_PREPARE"
#define         SHOW_SCANDISK                           "SHOW_SCANDISK"
#define         SHOW_SMART                              "SHOW_SMART"
#define         SHUTDOWN_HDD                            "SHUTDOWN_HDD"
#define         SYSTEM_LOG                              "SYSTEM_LOG"
#define         TELNET_STATUS                           "TELNET_STATUS"
#define         TIMEZONE                                "TIMEZONE"
#define         UPGRADE_STATUS                          "UPGRADE_STATUS"
#define         USER_ERR                                "USER_ERR"
#define         WEB_SHARE                               "WEB_SHARE"
#define         DISK_SPACE                              "DISK_SPACE"
#define         NTP_SECTION                             "NTP_MSG"
                                                
                                                
//------------- Error message index in cgi_msg  file -------------
//[ACTION]                                      
#define         SCANNING                                1
#define         UPGRAGING                               2
#define         PREPARING                               3
#define         SMARTING                                4
#define         BACKUPING                               5
#define         DEFRAGING                               6
#define         MOVING                                  7
#define         NoHardDisk                              8
                                                
//[AM_PM]                                       
#define         Am                                      1
#define         Pm                                      2
                                                
//[BACKUP_MSG]                                  
#define         NO_HARDDISK                             1
#define         HD_INVALID                              2
#define         BACKUPSTART                             3
#define         BACKUPCOMPLETED                         4
#define         UPGRADINGWARNING                        5
#define         PREPARINGWARNING                        6
#define         SMARTINGWARNING                         7
#define         SCANNINGWARNING                         8
#define         DEFRAGINGWARNING                        9
#define         MOVINGWARNING                           10
                                                        
//[CHANGE_PASS]                                         
#define         ChangeSuccess                           1
#define         InvailName                              2
#define         OldPasswdWrong                          3
#define         VerifyPasswdFail                        4
#define         ChangePasswdFail                        5
#define         CannotChangePasswd	                       6

//[COMMON_ERR]
#define         UnknownErr                              1
#define         HtmlStrTooLarge                         2
#define         HtmlTooLarge                            3
#define         IllegalIP                               4
#define         IllegalVal                              5
#define         MemErr                                  6
#define         PostFunErr                              7
#define         ProcErr                                 8
#define         ReadFileErr                             9
#define         OpenFileErr                             10
#define         FileNotFoundErr                         11
#define         SaveFileErr                             12
#define         SaveOK                                  13
#define         DecodeErr                               14
#define         NoDiskSpaceErr                          15
#define         USBAccessing                            16

//[DELAY_ACTION]
#define         None                                    1
#define         Reboot                                  2
#define         Shutdown                                3

//[DAYS_MSG]
#define         EVERYMONDAY                             1
#define         EVERYTUESDAY                            2
#define         EVERYWEDNESDAY                          3
#define         EVERYTHURSDAY                           4
#define         EVERYFRIDAY                             5
#define         EVERYSATURDAY                           6
#define         EVERYSUNDAY                             7
#define         EVERYDAY                                8
#define         NEVER                                   9

//[DISK_NUMBER]
#define         Disk1                                   1

//[DISK_TYPE]
#define         HAVE_NO_DISK                            1
#define         DISK_READY                              2
#define         DISK_NOT_PREPARED                       3

//[GROUP_ERR]
#define         GetGroupListErr                         1
#define         GetGroupNumErr                          2
#define         GetGrpShareErr                          3
#define         GetGrpMemberErr                         4
#define         AddGrpMembersErr                        5
#define         DelGrpMembersErr                        6
#define         AddGrpSharesErr                         7
#define         DelGrpSharesErr                         8
#define         AddGroupErr                             9
#define         DelGroupErr                             10
#define         UpdateGroupErr                          11
#define         DelReservedGrpErr                       12
#define         RenReservedGrpErr                       13
#define         IllegalGrpCharErr                       14
#define         ExistedGroupErr                         15
#define         TooManyGroupErr                         16
#define         DelGrpReservedUsrErr                    17
#define         DelDefaultGrpErr                        18
#define         ChangeAdminGrpErr                       19

//[HD_LIST]
#define         NoDisk                                  1
#define         PrimaryDisk                             2
#define         SecondaryDisk                           3

#define         NONE                                    1
#define         FIRST                                   2
#define         SECOND                                  3
#define         BOTH                                    4
                                    
//[LANGUAGE]
#define         Language437                             1
#define         Language737                             2
#define         Language850                             3
#define         Language852                             4
#define         Language861                             5
#define         Language866                             6
#define         Language932                             7
#define         Language936                             8
#define         Language949                             9
#define         Language950                             10

//[MONTH]
#define         Jan                                     1
#define         Feb                                     2
#define         Mar                                     3
#define         Apr                                     4
#define         May                                     5
#define         Jun                                     6
#define         Jul                                     7
#define         Aug                                     8
#define         Sep                                     9
#define         Oct                                     10
#define         Nov                                     11
#define         Dec                                     12

//[PRINTER_STATUS]
#define         OnLine                                  1
#define         OffLine                                 2
#define         PaperPrinterErr                         3
#define         OpenPortfail                            4
#define         LseekFail                               5
#define         Unknown                                 6
#define         OpenSpoolDirFail                        7
#define         UsingLPRPrinter                         8

//[SCANDISK_STATUS]
#define         CannotScan                              1
#define         ScandiskStopped                         2
#define         ScandiskTerminated                      3   
#define         ScandiskCompletedNoError                4
#define         PrepareErr                              5
#define         PrepareOk                               6
#define         ScanNoEnoughSpace                       7

//[SERVER_STATUS]
#define         UnavailableBusy                         1
#define         Unavailable                             2               
#define         Available                               3
                                                        
//[SETUP_ERR]                                           
#define         READ_TCPIP_ERR                          1
#define         READ_DHCP_ERR                           2
#define         READ_SAMBA_ERR                          3
#define         READ_SYSINFO_ERR                        4               
#define         READ_SYSTIME_ERR                        5               
#define         READ_NOTIFY_ERR                         6
#define         READ_SYSSCHL_ERR                        7               
#define         READ_SYSSHUT_ERR                        8               
#define         READ_IDLEHD_ERR                         9
#define         READ_DISKNO_ERR                         10
#define         READ_DISKINFO_ERR                       11              
#define         READ_PRATITION_ERR                      12              
#define         READ_DISKSTATUS_ERR                     13              
#define         READ_PRINTER_ERR                        14              
#define         READ_PNINTERSTATUS_ERR                  15              
                                                                        
#define         SAVE_TCPIP_ERR                          16
#define         SAVE_DHCP_ERR                           17
#define         SAVE_SAMBA_ERR                          18
#define         SAVE_SERVERNAME_ERR                     19
#define         SAVE_SYSTIME_ERR                        20
#define         SAVE_NOTIFY_ERR                         21
#define         SAVE_SYSSCHL_ERR                        22
#define         SAVE_SYSSHUT_ERR                        23
#define         SAVE_IDLEHD_ERR                         24
                                                        
#define         INPUT_ERR                               25
#define         RUN_DEAMON_ERR                          26
                                                        
#define         SAVE_IP_BLANK                           27
#define         SAVE_IP_INVALID                         28
#define         SAVE_MASK_BLANK                         29
#define         SAVE_MASK_INVALID                       30
#define         SAVE_GW_INVALID                         31
#define         SAVE_DNS1_INVALID                       32
#define         SAVE_DNS2_INVALID                       33
#define         SAVE_DNS3_INVALID                       34
#define         SAVE_DHCP_START_INVALID                 35
#define         SAVE_DHCP_END_INVALID                   36
#define         SAVE_DHCP_BLANK                         37
#define         SAVE_DHCP_RANGE                         38
#define         SERVER_NAME_ERR                         39
#define         SERVER_NAME_BLANK                       40
#define         SERVER_NAME_NUM                         41
#define         SERVER_NAME_DBCS                        52
                                                        
#define         SERVER_COMMENT_ERR                      42
#define         SERVER_COMMENT_DBCS                     52
            
#define         WORKGROUP_ERR                           43
#define         WORKGROUP_BLANK                         44
#define         WORKGROUP_DBCS                          52
                                                        
#define         PRN_NAME_ERR                            45
#define         PRN_NAME_BLANK                          46
#define         PRN_NAME_DBCS                           52
                                                        
#define         WINS_IP_BLANK                           47
#define         WINS_IP_ERR                             48
            
#define         EMAIL_ADDR_FORMAT                       49
#define         EMAIL_ADDR_ERR                          50
#define         EMAIL_ADDR_DBCS                         52
                                                        
#define         EMAIL_SUBJ_ERR                          51
#define         EMAIL_SUBJ_DBCS                         52
            
#define         INVALID_PORT_NUM                        53
#define         PORT_RANGE_ERR                          54
#define         SAVE_WEB_ERR                            55
#define         PORT_RESERVED_ERR                       56
            
#define         SAVE_GUEST_ERR                          57
#define         SAVE_PRINTER_ERR                        58
            
#define         READ_SHUT_SCHL_ERR                      59
#define         SAVE_SHUT_SCHL_ERR                      60
                                                        
#define         READ_RESTART_SCHL_ERR                   61
#define         SAVE_RESTART_SCHL_ERR                   62
            
#define         SAVE_FTP_SERVER_ERR                     63
#define         SAVE_UPNP_ERR                           64
#define         SAVE_HTTPS_ERR                          65
            
#define         READ_NTP_ERR                            63
#define         SAVE_NTP_ERR                            64

//[SHARE_ERR]
#define         GetShareListErr                         1
#define         GetShareNumErr                          2
#define         GetShareGrpErr                          3
#define         AddShareErr                             4
#define         UpdateShareErr                          5
#define         DelShareErr                             6
#define         AddShareGrpsErr                         7
#define         DelShareGrpsErr                         8
#define         DelReservedShErr                        9
#define         RenReservedShErr                        10
#define         ExistedShareErr                         11
#define         IllegalShareCharErr                     12
#define         IllegalShareCommCharErr                 13
#define         IllegalShareDirCharErr                  14
#define         FolderSharedErr                         15
#define         ShareDirTooLongErr                      16
#define         NameReservedErr                         17
#define         TooManyShareErr                         18
#define         ModHDDShareErr                          19
#define         DelDefaultShErr                         20
#define         DISK2IsFlashErr                         22

//[SHOW_DEFRAG]
#define         NoDefragInProgress                      1
#define         DefragCompleted                         2
#define         DefragTerminated                        3
#define         DefragInProgress                        4
#define         DefragNA                                5
#define         DefragError                             6
#define         DefragAborted                           7

//[SHOW_PREPARE]
#define         DiskNotInstall                          1
#define         DiskNotPrepared                         2
#define         DiskPrepared                            3
#define         DiskPrepareInProgress                   4
#define         DiskPrepareError                        5

//[SHOW_SCANDISK]
#define         ShowScandiskNA                          1
#define         ShowNoScanInProgress                    2
#define         ShowScandiskCompleted                   3
#define         ShowScandiskTerminated                  4
#define         ShowScandiskInProgress                  5

//[SHOW_SMART]
#define         ShowSmartNA                             1
#define         ShowSmartNotTested                      2
#define         ShowSmartTestOk                         3
#define         ShowSmartErrors                         4
#define         ShowSmartTesting                        5

//[SHUTDOWN_HDD]
#define         Never                                   1
#define         Idle10m                                 2
#define         Idle30m                                 3
#define         Idle1h                                  4
#define         Idle2h                                  5

//[SYSTEM_LOG]
#define         LOG_REBOOT                              1
#define         LOG_SHUTDOWN                            2
#define         LOG_RESTORE                             3

//[TELNET_STATUS]
#define         TelnetEnabled                           1
#define         TelnetDisabled                          2
#define         EnableTelnet                            3
#define         DisableTelnet                           4

//[TIMEZONE]
#define         TimeZone0                               1
#define         TimeZone1                               2
#define         TimeZone2                               3
#define         TimeZone3                               4
#define         TimeZone4                               5
#define         TimeZone5                               6
#define         TimeZone6                               7
#define         TimeZone7                               8
#define         TimeZone8                               9
#define         TimeZone9                               10
#define         TimeZone10                              11
#define         TimeZone11                              12
#define         TimeZone12                              13
#define         TimeZone13                              14
#define         TimeZone14                              15
#define         TimeZone15                              16
#define         TimeZone16                              17
#define         TimeZone17                              18
#define         TimeZone18                              19
#define         TimeZone19                              20
#define         TimeZone20                              21
#define         TimeZone21                              22
#define         TimeZone22                              23
#define         TimeZone23                              24
#define         TimeZone24                              25
#define         TimeZone25                              26
#define         TimeZone26                              27
#define         TimeZone27                              28
#define         TimeZone28                              29
#define         TimeZone29                              30
#define         TimeZone30                              31
#define         TimeZone31                              32
#define         TimeZone32                              33
#define         TimeZone33                              34
#define         TimeZone34                              35
#define         TimeZone35                              36
#define         TimeZone36                              37
#define         TimeZone37                              38
#define         TimeZone38                              39
#define         TimeZone39                              40
#define         TimeZone40                              41
#define         TimeZone41                              42
#define         TimeZone42                              43
#define         TimeZone43                              44
#define         TimeZone44                              45
#define         TimeZone45                              46
#define         TimeZone46                              47
#define         TimeZone47                              48
#define         TimeZone48                              49
#define         TimeZone49                              50
#define         TimeZone50                              51
#define         TimeZone51                              52
#define         TimeZone52                              53
#define         TimeZone53                              54
#define         TimeZone54                              55
#define         TimeZone55                              56
#define         TimeZone56                              57
#define         TimeZone57                              58
#define         TimeZone58                              59
#define         TimeZone59                              60
#define         TimeZone60                              61
#define         TimeZone61                              62
#define         TimeZone62                              63

//[UPGRADE_STATUS]
#define         UpgradingNow                            1
#define         Uploading                               2
#define         Uploading100                            3
#define         ErrorInUpgrading                        4
#define         BadFileName                             5       
#define         UpgradeOK                               6
#define         RestoreOk                               7
#define         RestartServer                           8
#define         UploadFile                              9
#define         SystemBusy                              10
#define         UploadNoEnoughSpace                     11

//[USER_ERR]
#define         GetUserListErr                          1
#define         GetUserNumErr                           2
#define         GetUserGroupSErr                        3
#define         AddUserToGrpsErr                        4
#define         DelUserFromGrpsErr                      5
#define         AddUserErr                              6
#define         DelUserErr                              7
#define         UpdateUserErr                           8
#define         DelReservedUserErr                      9
#define         RenReservedUserErr                      10
#define         IllegalUserCharErr                      11
#define         IllegalCommCharErr                      12
#define         ExistedUserErr                          13
#define         TooManyUserErr                          14
#define         DelUsrReservedGrpErr                    15
#define         GuestUserErr                            16
#define         UserPassErr                             17
#define         IllegalQuotaCharErr                     18
#define         SpaceErr                                19
#define         ChangeDriverErr                         20
#define         NestyShareErr                           21
#define         SameDestShareExistErr                   22
#define         SameGroupExistErr                       23
#define         SameShareExistErr                       24
#define         RenameUserName                          25
#define         NestyDestShareErr                       26

//[WEB_SHARE]
#define         DirTooLong                              1
#define         DirNotExist                             2
#define         TYPE_FOLDER                             3
#define         TYPE_SHARE                              4
#define         TYPE_FILE                               5
#define         IMAGE_ALT                               6
#define         BADUSER                                 7

//[NTP_SECTION]
#define MEMORY_ERR                                      1       //No more memory
#define RESOLVE_HOST_ERR                                2       //get host failed
#define OPEN_SOCKET_ERR                                 3       //socket failed
#define BIND_SOCKET_ERR                                 4       //can't bind the socket to the NTP port
#define SET_NONBLOCKING_ERR                             5       //set non-blocking failed
#define ADJUST_TIME_ERR                                 6       //no suitable server found for synchronization
#define NO_SERVER_ERR                                   7       //No servers found
#define SYNC_FAIL                                       8       //Sync fal 
#define SYNC_OK                                         9
#define NTP_NOT_ENABLE                                  10
#define SERVER_ILLEGAL_CHAR                             11

     

//[DISKSTATUS]                            
#define         DISKSTATUS                              "status"
#define         SCAN_STATUS1                            "scandisk_1"
#define         SCAN_STATUS2                            "scandisk_2"
#define         SMART_STATUS1                           "smart_1"
#define         SMART_STATUS2                           "smart_2"
#define         DEFRAG_STATUS1                          "defrag_1"
#define         DEFRAG_STATUS2                          "defrag_2"
#define         UNDO                                    0
#define         DOING                                   1
#define         COMPLETED                               2
#define         ERROR                                   3
#define         TERMINATED                              4
                                          
                                          
//------------- Error message index in     sys_msg  file -------------
//[DISK_SPACE]                            
#define         DSK_STATFS_ERR                          1
#define         DSK_OPEN_FILE_ERR                       2
#define         DSK_WRITE_FILE_ERR                      3
#define         DSK_ALMOST_FULL                         4
#define         DSK_DISK_FULL                           5
                                          
#endif  /*  */                            
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
                                          
