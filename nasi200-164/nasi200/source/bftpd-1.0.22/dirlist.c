#include <config.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef HAVE_SYS_TYPES_H
#include <sys/types.h>
#endif
#ifdef HAVE_SYS_SOCKET_H
#include <sys/socket.h>
#endif

#ifdef HAVE_DIRENT_H
#  include <dirent.h>
#else
#    define dirent direct
#    define NAMLEN(dirent) (dirent)->d_namlen
#  ifdef HAVE_SYS_NDIR_H
#    include <sys/ndir.h>
#  endif
#  ifdef HAVE_SYS_DIR_H
#    include <sys/dir.h>
#  endif
#  ifdef HAVE_NDIR_H
#    include <ndir.h>
#  endif
#endif

#include <unistd.h>
#ifdef HAVE_SYS_STAT_H
#include <sys/stat.h>
#endif
#include <stdarg.h>
#include <string.h>
#include <mystring.h>
#ifdef HAVE_SYS_TIME_H
#include <sys/time.h>
#endif
//#ifdef HAVE_TIME_H
#include <time.h>
//#endif
#include <pwd.h>
#include <grp.h>
#include <errno.h>
#include <glob.h>

#include "options.h"
#include "main.h"
#include "login.h"
#include "logging.h"
#include "parsedir.h"

int utf8_support=0;

#include <iconv.h>

extern iconv_t libiconv_open (const char* tocode, const char* fromcode);
extern size_t libiconv (iconv_t cd,  char* * inbuf, size_t *inbytesleft, char* * outbuf, size_t *outbytesleft);
extern int libiconv_close (iconv_t cd);
extern int code_page;

static size_t do_convert(const char* to_ces, const char* from_ces, 
			 char *inbuf,  size_t inbytesleft,
			 char *outbuf, size_t outbytesleft)
{
	iconv_t cd  = libiconv_open(to_ces, from_ces);
	if(cd<=0)
		return -1;
	size_t ret = libiconv(cd, &inbuf, &inbytesleft, &outbuf, &outbytesleft);
	libiconv_close(cd);
	return ret;
}

#ifdef __USE_UNICODE__
void to_utf8(char *file_name)
{
	if(utf8_support)
		return;
#ifdef DEBUG	
	bftpd_log("%s: %s\n",__FUNCTION__, file_name);
#endif	
	if(file_name && strlen(file_name)<MAX_FILE_LENGTH){
		char codepage_str[8]={0}, converted_text[3*MAX_FILE_LENGTH+1]={0};
		int ret=0;
			
		if(code_page==437 || code_page==850)
			ret=do_convert("UTF-8", "CP1252", file_name, strlen(file_name), converted_text, sizeof(converted_text));	
		else{
			sprintf(codepage_str, "CP%d", code_page);
			ret=do_convert("UTF-8", codepage_str, file_name, strlen(file_name), converted_text, sizeof(converted_text));	
		}
#ifdef DEBUG		
		bftpd_log("%s: %d\n",__FUNCTION__, ret);
#endif		
		if(!ret){
			strcpy(file_name, converted_text);
		}
#ifdef DEBUG		
		bftpd_log("%s: %s\n",__FUNCTION__, file_name);
#endif		
	}
}		

void from_utf8(char *file_name)
{
	if(utf8_support)
		return;
#ifdef DEBUG
	bftpd_log("%s: file_name=%s\n",__FUNCTION__, file_name);
#endif	
	if(file_name && strlen(file_name)<MAX_FILE_LENGTH){
		char codepage_str[8]={0},converted_text[MAX_FILE_LENGTH+1] = {0};
		int ret=0;
			
		if(code_page==437 || code_page==850)
			ret=do_convert("CP1252", "UTF-8", file_name, strlen(file_name), converted_text, sizeof(converted_text));	
		else{
			sprintf(codepage_str, "CP%d", code_page);
			ret=do_convert(codepage_str, "UTF-8", file_name, strlen(file_name), converted_text, sizeof(converted_text));	
		}
#ifdef DEBUG		
		bftpd_log("%s: ret=%d\n",__FUNCTION__, ret);
		bftpd_log("%s: converted_text=%s\n",__FUNCTION__, converted_text);
#endif		
		if(!ret)
			strcpy(file_name, converted_text);
	}
}		
#else
void to_utf8(char *file_name)
{
	if((code_page==437 || code_page==850) && file_name && strlen(file_name)<MAX_FILE_LENGTH){
		char converted_text[2*MAX_FILE_LENGTH+1] = {0},str_file[MAX_FILE_LENGTH+2]={0};
		int ret=0;
			
		ret=do_convert("UTF-8", "ISO-8859-15", file_name, strlen(file_name), converted_text, 512);	
		if(!ret){
			ret=do_convert("CP1252", "UTF-8", converted_text, strlen(converted_text), str_file, 255);	
			if(!ret)
				strcpy(file_name, str_file);
		}
	}
}		

void from_utf8(char *file_name)
{
	if((code_page==437 || code_page==850) && file_name && strlen(file_name)<MAX_FILE_LENGTH){
		char converted_text[2*MAX_FILE_LENGTH+1] = {0},str_file[MAX_FILE_LENGTH+2]={0};
		int ret=0;
			
		ret=do_convert("UTF-8", "CP1252", file_name, strlen(file_name), converted_text, sizeof(converted_text)-1);	
		if(!ret){
			ret=do_convert("ISO-8859-15", "UTF-8", converted_text, strlen(converted_text), str_file, sizeof(str_file));	
			if(!ret)
				strcpy(file_name, str_file);
		}
	}
}		
#endif
void bftpd_stat(char *name, FILE * client)
{
    struct stat statbuf;
	char temp[MAXCMD + 3], linktarget[MAXCMD + 5], perm[11], timestr[17],
		uid[USERLEN + 1], gid[USERLEN + 1];
    struct tm filetime;
    time_t t;
    
    if (lstat(name, (struct stat *) &statbuf) == -1) { // used for command_stat
        fprintf(client, "213-Error: %s.\n", strerror(errno));
        return;
    }
#ifdef S_ISLNK
	if (S_ISLNK(statbuf.st_mode)) {
		strcpy(perm, "lrwxrwxrwx");
		temp[readlink(name, temp, sizeof(temp) - 1)] = '\0';
		sprintf(linktarget, " -> %s", temp);
	} else {
#endif
		strcpy(perm, "----------");
		if (S_ISDIR(statbuf.st_mode))
			perm[0] = 'd';
		if (statbuf.st_mode & S_IRUSR)
			perm[1] = 'r';
		if (statbuf.st_mode & S_IWUSR)
			perm[2] = 'w';
		if (statbuf.st_mode & S_IXUSR)
			perm[3] = 'x';
		if (statbuf.st_mode & S_IRGRP)
			perm[4] = 'r';
		if (statbuf.st_mode & S_IWGRP)
			perm[5] = 'w';
		if (statbuf.st_mode & S_IXGRP)
			perm[6] = 'x';
		if (statbuf.st_mode & S_IROTH)
			perm[7] = 'r';
		if (statbuf.st_mode & S_IWOTH)
			perm[8] = 'w';
		if (statbuf.st_mode & S_IXOTH)
			perm[9] = 'x';
		linktarget[0] = '\0';
#ifdef S_ISLNK
	}
#endif
    memcpy(&filetime, localtime(&(statbuf.st_mtime)), sizeof(struct tm));
    time(&t);
    if (filetime.tm_year == localtime(&t)->tm_year)
    	mystrncpy(timestr, ctime(&(statbuf.st_mtime)) + 4, 12);
    else
        strftime(timestr, sizeof(timestr), "%b %d  %G", &filetime);
    mygetpwuid(statbuf.st_uid, passwdfile, uid)[8] = 0;
    mygetpwuid(statbuf.st_gid, groupfile, gid)[8] = 0;
    transfer(name,1);
#ifdef __USE_UNICODE__
    from_utf8(name);
#else
    to_utf8(name);
#endif 
    fprintf(client, "%s %3i %-8s %-8s %8llu %s %s%s\r\n", perm,
			(int) statbuf.st_nlink, uid, gid,
			(unsigned long long) statbuf.st_size,
			timestr, name, linktarget);
}

void dirlist(char *name, FILE * client, char verbose,int convert)
{
    DIR *directory;
    char cwd[MAX_FILE_LENGTH],modtime[16];
    int i;
    glob_t globbuf;
    char *name1=NULL;
    usershare *current;
    time_t dt;
    struct tm dc;
	
    if ((strstr(name, "/.")) && strchr(name, '*'))
		return; /* DoS protection */
    getcwd(cwd, sizeof(cwd) - 1);   
    if((!strcmp(cwd,"/")&&!strcmp(name,"*"))||strcmp(name,"/")==0||(!strcmp(cwd,"/")&&!strcmp(name,"."))||(!strcmp(cwd,"/")&&!strcmp(name,"./"))){  
		current=share; 
		time(&dt);
		localtime_r(&dt,&dc);
		if(strftime(modtime,16,"%b %d %H:%M",&dc)!=12)
			strcpy(modtime,"Jan 1 00:00");    
   	 while(current){ 
#ifndef NO_GROUP   	 	    
            fprintf(client, "%s %3i %-8s %-8s %8lu %s %s\r\n","drwxrwxr-x",1, user, "everyone",(unsigned long)4096,modtime,current->share);
#else
            fprintf(client, "%s %3i %-8s %-8s %8lu %s %s\r\n","drwxrwxr-x",1, user, "root",(unsigned long)4096,modtime,current->share);
#endif            
            current=current->next;
         }
         return;
    }
#ifdef __USE_UNICODE__
    to_utf8(name);
#endif     
    if(convert){
		if(!strcmp(cwd,"/")||name[0]=='/') 
			name1=convertDir(name,share,NULL);
	}
    else
       name1=NULL;   
    if(!name1)
          name1=name;
    if((directory = opendir(name1))) {
		closedir(directory);
        chdir(name1);
        glob("*", 0, NULL, &globbuf);
    }
    else{
    	glob(name, 0, NULL, &globbuf);
    }
    
    for (i = 0; i < globbuf.gl_pathc; i++){
    	if((!strcmp(cwd,"/volume_1/data") || !strcmp(cwd,"/volume_2/data") || !strcmp(cwd,"/volume_3/data")) && (!strcmp(globbuf.gl_pathv[i],"lost+found")))
    		continue;    	
    	if((strstr(cwd,"/volume_6/data/HDD_")==cwd) && strlen(cwd)<=strlen("/volume_6/data/HDD_1_1") && (!strcmp(globbuf.gl_pathv[i],"System Volume Information")))
    		continue;
        if (verbose)
            bftpd_stat(globbuf.gl_pathv[i], client);
        else{	
			transfer(globbuf.gl_pathv[i],1);
#ifdef __USE_UNICODE__
    from_utf8(globbuf.gl_pathv[i]);
#else
    to_utf8(globbuf.gl_pathv[i]);
#endif 
			fprintf(client, "%s\r\n", globbuf.gl_pathv[i]);
		}
    }
    chdir(cwd);
    globfree(&globbuf);
    if(name1!=name)
        free(name1);
}

