#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shared.h"
static char registers[3][4][30];static int reads,writes,activate;
static void position(const char *p,int *led,int *cfg){int n=0;assert(sscanf(p,"/proc/bcm_cled/led%d/config%d%n",led,cfg,&n)==2);assert(p[n]==0);assert(*led>=14&&*led<=16);assert(*cfg>=0&&*cfg<4);*led-=14;}
int f_read_string(const char*p,char*b,int n){int l,c;position(p,&l,&c);snprintf(b,n,"%s",registers[l][c][0]?registers[l][c]:"0\n");reads++;return strlen(b);}
int f_write_string(const char*p,const char*v,unsigned int f,unsigned int m){assert(f==0&&m==0);writes++;if(strcmp(p,"/proc/bcm_cled/activate")==0){assert(strcmp(v,"0x0001C000")==0);activate++;return 0;}int l,c;position(p,&l,&c);snprintf(registers[l][c],sizeof(registers[l][c]),"%lx\n",strtoul(v,NULL,16));return 0;}
int bcm_cled_ctrl(int,int);
int main(void){
 assert(bcm_cled_ctrl(BCM_CLED_RED,-1)==0);assert(bcm_cled_ctrl(BCM_CLED_END,0)==0);assert(reads==0&&writes==0);
 assert(bcm_cled_ctrl(BCM_CLED_RED,BCM_CLED_STEADY_NOBLINK)==1);assert(activate==1);assert(strcmp(registers[0][0],"3e000\n")==0);assert(strcmp(registers[1][0],"0\n")==0);assert(strcmp(registers[2][0],"0\n")==0);
 int previous=writes;assert(bcm_cled_ctrl(BCM_CLED_RED,BCM_CLED_STEADY_NOBLINK)==0);assert(writes==previous);
 assert(bcm_cled_ctrl(BCM_CLED_BLUE,BCM_CLED_STEADY_BLINK)==1);assert(activate==2);assert(strcmp(registers[2][0],"3e018\n")==0);assert(strcmp(registers[0][0],"0\n")==0);
 assert(bcm_cled_ctrl(BCM_CLED_OFF,BCM_CLED_STEADY_NOBLINK)==1);assert(strcmp(registers[2][0],"0\n")==0);
 puts("ET8PRO CLED: bounds, LED14-16 paths, activation, colors and idempotence passed");}
