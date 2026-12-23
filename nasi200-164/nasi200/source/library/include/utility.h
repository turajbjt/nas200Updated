#ifndef _LIBUTILITY_H_
#define _LIBUTILITY_H_

int SYSTEM(const char *format, ...);
int hdMagicFileExist(int hard_index);
char *generateTempFileName(void);

#define _ARGON_DEBUG_

#ifdef _ARGON_DEBUG_
extern char *argon_glb_dbg_file;
extern char *argon_glb_dbg_func;
extern int argon_glb_dbg_line;
#define glb_dbg   argon_glb_dbg_file=__FILE__,argon_glb_dbg_func=__FUNCTION__,argon_glb_dbg_line=__LINE__,argon_glb_debug
void argon_glb_debug(char *format, ...);
#else
#define glb_dbg(format,...)
#endif				/* _ARGON_DEBUG_ */

#endif				/* _LIBUTILITY_H_ */
