#ifndef __CFG_SLAVELIST_H__
#define __CFG_SLAVELIST_H__

#include <json.h>

#include "cfg_slavelist_types.h"

extern int cm_checkReListExist(char *Mac);
extern int cm_checkReListUpdate(char *newReMac, char *sta2gMac, char *sta5gMac, char *sta6gMac, int action);
extern void cm_updateReList(char *newReMac, char *sta2gMac, char *sta5gMac, char *sta6gMac, int action);
extern void cm_handleReListUpdate(unsigned char *decodeMsg);
extern int cm_isReWifiUpstreamMac(char *staMac);
extern int cm_prepareReListMsg(char *msg, int msgLen);
extern void cm_generateReList();
extern void cm_updateReListTimestamp(unsigned char *decodeMsg);
extern int cm_isSlaveOnline(time_t startTime);
#ifdef RTCONFIG_BCN_RPT
extern void cm_handleAPListUpdate(unsigned char *decodeMsg);
extern int cm_prepareAPListMsg(char *msg, int msgLen);
#endif
extern void cm_updateTribandReList(const char *newReMac, int bandNum, char *modelName, int action, int commit);
#ifdef RTCONFIG_BHCOST_OPT
extern json_object *cm_recordReListArray(CM_CLIENT_TABLE *clientTbl, char *reMac);
#endif
extern void cm_setReOffline(time_t *startTime);
extern int cm_getReMacByIp(CM_CLIENT_TABLE *clientTbl, char *reIp, char *reMac, int macLen);
extern int cm_getReTrafficMacByIp(CM_CLIENT_TABLE *clientTbl, char *reIp, char *reMac, int macLen);
extern int cm_getReIpByReMac(CM_CLIENT_TABLE *clientTbl, char *reMac, char *reIp, int ipLen);
extern int cm_getReTrafficMacByReMac(CM_CLIENT_TABLE *clientTbl, char *reMac, char *reTrafficMac, int macLen);
extern int cm_getReMacBy2gMac(CM_CLIENT_TABLE *clientTbl, char *mac2g, char *reMac, int macLen);
#ifdef ONBOARDING_VIA_VIF
extern int cm_checkObVifReListUpdate(char *newReMac);
extern int cm_getObVifReByNewReMac(char *newReMac, char *obReMac, int macLen);
extern void cm_updateObVifReList(char *newReMac, char *obReMac, int action);
#endif
extern void cm_reorganizeReList();
#ifdef RTCONFIG_AMAS_CENTRAL_CONTROL
extern void cm_updateReObList(char *reMac, int action, int commit);
#endif
extern int cm_checkReKeyListExist(char *mac);
extern void cm_updateReKeyList(char *mac, int action);
extern int cm_checkJoinData(unsigned char *msg, int role);
extern int cm_checkKeyData(unsigned char *msg, char *key);
extern void cm_sortReLevel(json_object *reListObj, json_object *sortedReListObj);
extern int cm_checkIdData(unsigned char *msg, int index);

#endif /* __CFG_SLAVELIST_H__ */
/* End of cfg_slavelist.h */
