enum {
	BCM_CLED_RED = 0,
	BCM_CLED_GREEN,
	BCM_CLED_BLUE,
	BCM_CLED_YELLOW,
	BCM_CLED_WHITE,
#ifdef RPAX58
	BCM_CLED_PURPLE,
#endif
	BCM_CLED_OFF,
	BCM_CLED_END
};
enum {
	BCM_CLED_STEADY_NOBLINK = 0,
	BCM_CLED_STEADY_NOBLINK_DIM,
	BCM_CLED_STEADY_NOBLINK_DIM_2,
	BCM_CLED_STEADY_BLINK,
	BCM_CLED_PULSATING,
	BCM_CLED_SLOW_BLINK,
	BCM_CLED_MODE_END
};
int f_read_string(const char*,char*,int);
int f_write_string(const char*,const char*,unsigned int,unsigned int);

#define logmessage logmessage_normal
void logmessage_normal(char *, char *, ...);
