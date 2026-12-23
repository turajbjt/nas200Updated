#ifndef __USER_SMB_H__
#define	__USER_SMB_H__

int AddOneUserSMB(char *pUser);
int DelOneUserSMB(char *pUser);

int UpdateUserSMBWithG(char *pGroup, int nAction); //nAction: 0 - Del group, 1 - Add group
int UpdateUserSMBWithU2G(char *pUser, char *pGroup, int nAction); //nAction: 0 - Del user from group, 1 - Add user to group

int UpdateUserSMBWithSh(char *pShare, int nAction); //nAction: 0 - Del share, 1 - Add share
int UpdateUserSMBWithG2Sh(char *pGroup, char *pShare, int nAction); //nAction: 0 - Del group from share, 1 - Add group to share
int RemoveAllShFromUserSMB(void);
int RemoveOneShFromAllUserSMB(char *pShare);
int UpdateShInAllUserSMB(char *pOld, char *pNew);
int UpdateOneUserSMBWithU(char *pOld,  char *pNew);
void RemoveAllUserSMBExceptAdmin(void);
int CreateAllUserSMB(void);
int UpdateUserSMBWithShHide(char *pShare, int nHide);
#endif
