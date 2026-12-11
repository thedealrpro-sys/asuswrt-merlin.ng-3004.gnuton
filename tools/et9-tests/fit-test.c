#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "et8pro_fit.h"
static unsigned next_random(unsigned *s){*s=*s*1664525u+1013904223u;return *s;}
int main(int argc,char**argv){
 assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f);unsigned char data[65536];size_t n=fread(data,1,sizeof(data),f);fclose(f);assert(n==sizeof(data));
 assert(et8pro_check_pkgtb_boardid(data,n,"ET8PRO")==1);
 assert(et8pro_check_pkgtb_boardid(data,n,"ET8PRO_GPY211")==1);
 assert(et8pro_check_pkgtb_boardid(data,n,"XT12")==-1);
 assert(et8pro_check_pkgtb_boardid(data,n,NULL)==-1);
 assert(et8pro_check_pkgtb_boardid(NULL,n,"ET8PRO")==-1);
 size_t short_sizes[]={0,4,39,40,100,512,1024,10000};
 for(size_t i=0;i<sizeof(short_sizes)/sizeof(short_sizes[0]);i++)assert(et8pro_check_pkgtb_boardid(data,short_sizes[i],"ET8PRO")==-1);
 size_t outer_total=((size_t)data[4]<<24)|((size_t)data[5]<<16)|((size_t)data[6]<<8)|data[7];
 size_t boot_position=(outer_total+3)&~(size_t)3;
 size_t inner_total=((size_t)data[boot_position+4]<<24)|((size_t)data[boot_position+5]<<16)|((size_t)data[boot_position+6]<<8)|data[boot_position+7];
 assert(et8pro_check_pkgtb_boardid(data,boot_position+inner_total-1,"ET8PRO")==-1);
 unsigned char saved=data[4];memset(data+4,255,4);assert(et8pro_check_pkgtb_boardid(data,n,"ET8PRO")==-1);(void)saved;
 f=fopen(argv[1],"rb");assert(fread(data,1,sizeof(data),f)==sizeof(data));fclose(f);
 int changed=0;for(size_t i=0;i+11<n;i++)if(!memcmp(data+i,"fdt_ET8PRO",10)&&data[i+10]==0){data[i]='x';changed=1;break;}assert(changed);assert(et8pro_check_pkgtb_boardid(data,n,"ET8PRO")==-1);
 f=fopen(argv[1],"rb");assert(fread(data,1,sizeof(data),f)==sizeof(data));fclose(f);
 unsigned random=1;
 for(int i=0;i<2000;i++){
  size_t size=next_random(&random)%sizeof(data);unsigned char *p=malloc(size?size:1);assert(p);memcpy(p,data,size);
  for(int j=0;j<8&&size;j++){size_t at=next_random(&random)%size;p[at]^=(unsigned char)next_random(&random);}
  int result=et8pro_check_pkgtb_boardid(p,size,"ET8PRO");assert(result==1||result==-1);free(p);
 }
 puts("FIT validator: public stock board variants, wrong board, truncation, malformed header/reference and 2000 bounded mutation cases passed");
}
