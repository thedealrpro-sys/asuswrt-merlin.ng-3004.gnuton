#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
static const char *const expected[]={"ps -l","cat /proc/buddyinfo","cat /proc/meminfo","free","cat /proc/slabinfo | grep kmalloc"};
static int opened,closed,lines,fail_at=-1;
FILE *fake_popen(const char *command,const char *mode){int at=opened++;assert(at<5);assert(strcmp(command,expected[at])==0);assert(strcmp(mode,"r")==0);if(at==fail_at)return NULL;FILE*f=tmpfile();assert(f);fputs("diagnostic data with %n and %s\n",f);rewind(f);return f;}
int fake_pclose(FILE*f){closed++;return fclose(f);}
void logmessage_normal(char *tag,char *format,...){assert(strcmp(tag,"dbg")==0);va_list ap;va_start(ap,format);if(strcmp(format,"%s")==0){assert(strcmp(va_arg(ap,char*),"diagnostic data with %n and %s\n")==0);lines++;}else if(strcmp(format,"command: %s\n")==0){assert(va_arg(ap,char*)!=NULL);}else{assert(strchr(format,'%')==NULL);}va_end(ap);}
void memleakdbg(void);
int main(void){memleakdbg();assert(opened==5&&closed==5&&lines==5);opened=closed=lines=0;fail_at=2;memleakdbg();assert(opened==5&&closed==4&&lines==4);puts("Memory diagnostics: command order, literal data logging, pipe cleanup and failed-command recovery passed");}
