/* ET8PRO CLED implementation from ASUS RT-AXE7800 388_25206 GPL
 * shared/sysdeps/api-broadcom.c, selected with ET8PRO + RTCONFIG_BCM_CLED.
 * Only the model-specific LED block is compiled; donor switch APIs remain.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bcmnvram.h>
#include <shutils.h>
#include <shared.h>

typedef struct {
 char config0_path[3][40];
 char config0_val[3][20];
 char config1_path[3][40];
 char config1_val[3][20];
 char config2_path[3][40];
 char config2_val[3][20];
 char config3_path[3][40];
 char config3_val[3][20];
}bcm_cled_rgb_led_s;
int read_cled_value(bcm_cled_rgb_led_s *cur_led)
{
 int i = 0;
 for(i = 0; i < 3; i++){
  f_read_string(cur_led->config0_path[i], cur_led->config0_val[i], sizeof(cur_led->config0_val[i]));
  f_read_string(cur_led->config1_path[i], cur_led->config1_val[i], sizeof(cur_led->config1_val[i]));
  f_read_string(cur_led->config2_path[i], cur_led->config2_val[i], sizeof(cur_led->config2_val[i]));
  f_read_string(cur_led->config3_path[i], cur_led->config3_val[i], sizeof(cur_led->config3_val[i]));
 }
 return 0;
}
int is_cled_value_correct(bcm_cled_rgb_led_s *cur_led, int rgb_id, char *val0, char *val1, char *val2, char *val3)
{
 if(strcmp(cur_led->config0_val[rgb_id], val0) != 0 ||
  strcmp(cur_led->config1_val[rgb_id], val1) != 0 ||
  strcmp(cur_led->config2_val[rgb_id], val2) != 0 ||
  strcmp(cur_led->config3_val[rgb_id], val3) != 0){
  return 0;
 }else{
  return 1;
 }
}
int set_cled_value(bcm_cled_rgb_led_s *cur_led, int rgb_id, char *val0, char *val1, char *val2, char *val3)
{
 f_write_string(cur_led->config0_path[rgb_id], val0, 0, 0);
 f_write_string(cur_led->config1_path[rgb_id], val1, 0, 0);
 f_write_string(cur_led->config2_path[rgb_id], val2, 0, 0);
 f_write_string(cur_led->config3_path[rgb_id], val3, 0, 0);
 return 0;
}
int _bcm_cled_ctrl(int rgb, int cled_mode)
{
 int index;
 int state_changed = 0;
 char LED_BEHAVIOR_WRITE[BCM_CLED_MODE_END][20] =
   {"0x0003e000", "0x0003d000", "0x0003c400", "0x0003e018", "0x0003e002", "0x0003e038"};
 char LED_BEHAVIOR_READ[BCM_CLED_MODE_END][20] =
   {"3e000\n", "3d000\n", "3c400\n", "3e018\n", "3e002\n", "3e038\n"};
 bcm_cled_rgb_led_s led[1] = {{
  .config0_path = {"/proc/bcm_cled/led14/config0", "/proc/bcm_cled/led15/config0", "/proc/bcm_cled/led16/config0"},
  .config0_val = {"0x00000000", "0x00000000", "0x00000000"},
  .config1_path = {"/proc/bcm_cled/led14/config1", "/proc/bcm_cled/led15/config1", "/proc/bcm_cled/led16/config1"},
  .config1_val = {"0x00000000", "0x00000000", "0x00000000"},
  .config2_path = {"/proc/bcm_cled/led14/config2", "/proc/bcm_cled/led15/config2", "/proc/bcm_cled/led16/config2"},
  .config2_val = {"0x00000000", "0x00000000", "0x00000000"},
  .config3_path = {"/proc/bcm_cled/led14/config3", "/proc/bcm_cled/led15/config3", "/proc/bcm_cled/led16/config3"},
  .config3_val = {"0x00000000", "0x00000000", "0x00000000"},
 }};
 if (rgb < 0 || rgb >= BCM_CLED_END || cled_mode < 0 || cled_mode >= BCM_CLED_MODE_END)
  return 0;
 for(index = 0; index < 1; index++) {
  read_cled_value(&led[index]);
  if(rgb == BCM_CLED_RED ){
   if(is_cled_value_correct(&led[index], BCM_CLED_RED, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0 ||
    strtoul(led[index].config0_val[BCM_CLED_GREEN], NULL, 16) != 0 ||
    strtoul(led[index].config0_val[BCM_CLED_BLUE], NULL, 16) != 0) {
    set_cled_value(&led[index], BCM_CLED_RED, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    f_write_string(led[index].config0_path[BCM_CLED_GREEN], "0x00000000", 0, 0);
    f_write_string(led[index].config0_path[BCM_CLED_BLUE], "0x00000000", 0, 0);
    state_changed = 1;
   }
  }else if(rgb == BCM_CLED_GREEN){
   if(is_cled_value_correct(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0 ||
    strtoul(led[index].config0_val[BCM_CLED_RED], NULL, 16) != 0 ||
    strtoul(led[index].config0_val[BCM_CLED_BLUE], NULL, 16) != 0){
    set_cled_value(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    f_write_string(led[index].config0_path[BCM_CLED_RED], "0x00000000", 0, 0);
    f_write_string(led[index].config0_path[BCM_CLED_BLUE], "0x00000000", 0, 0);
    state_changed = 1;
   }
  }else if(rgb == BCM_CLED_BLUE){
   if(is_cled_value_correct(&led[index], BCM_CLED_BLUE, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0 ||
    strtoul(led[index].config0_val[BCM_CLED_RED], NULL, 16) != 0 ||
    strtoul(led[index].config0_val[BCM_CLED_GREEN], NULL, 16) != 0){
    set_cled_value(&led[index], BCM_CLED_BLUE, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    f_write_string(led[index].config0_path[BCM_CLED_RED], "0x00000000", 0, 0);
    f_write_string(led[index].config0_path[BCM_CLED_GREEN], "0x00000000", 0, 0);
    state_changed = 1;
   }
  }else if(rgb == BCM_CLED_YELLOW){
   if(is_cled_value_correct(&led[index], BCM_CLED_RED, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_RED, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_BLUE, "0\n", "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_BLUE, "0x00000000", "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
  }else if(rgb == BCM_CLED_WHITE){
   if(is_cled_value_correct(&led[index], BCM_CLED_RED, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_RED, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_GREEN, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_BLUE, LED_BEHAVIOR_READ[cled_mode], "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_BLUE, LED_BEHAVIOR_WRITE[cled_mode], "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
  }else if(rgb == BCM_CLED_OFF){
   if(is_cled_value_correct(&led[index], BCM_CLED_RED, "0\n", "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_RED, "0x00000000", "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_GREEN, "0\n", "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_GREEN, "0x00000000", "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
   if(is_cled_value_correct(&led[index], BCM_CLED_BLUE, "0\n", "a34a32\n", "c34\n", "0\n") == 0){
    set_cled_value(&led[index], BCM_CLED_BLUE, "0x00000000", "0x00a34a32", "0x00000c34", "0x00000000");
    state_changed = 1;
   }
  }
 }
 return state_changed;
}
int bcm_cled_ctrl(int rgb, int cled_mode)
{
 int state_changed = 0;
 state_changed = _bcm_cled_ctrl(rgb, cled_mode);
 if(state_changed == 1){
  f_write_string("/proc/bcm_cled/activate", "0x0001C000", 0, 0);
 }
 return state_changed;
}
int rc_bcm_cled_ctrl(int rgb, int cled_mode)
{
 int state_changed = 0;
 state_changed = _bcm_cled_ctrl(rgb, cled_mode);
 if(state_changed == 1){
 }
 return state_changed;
}
