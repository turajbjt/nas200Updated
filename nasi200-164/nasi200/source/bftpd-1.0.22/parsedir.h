#ifndef _PARSEDIR_H_
#define _PARSEDIR_H_
#include "user.h"
#include "group.h"
#include "share.h"

typedef struct usershare{
 char *share;
 char *dir;
 struct usershare *next;
}usershare;

void transfer(unsigned char *input,int flag);

char *convertDir(char *dirname,usershare *share,char *current_share);
#ifndef NO_GROUP 
int userInGroup(char *usr,char *group);
#endif
int getUserShare(char *usr,usershare **share);
void freeUserShare(usershare *share);
int getShareDir(char *sharename,char *dir);
int folderIsShare(char *folder,usershare *shares);
void getUpDir(char *dir);
int checkFolder(char *filename,usershare *shares,int *readonly, int *convert, int flag);

#endif
