
// 神话世界·西游记·版本４．５０
/* <SecCrypt CPL V3R05> */
 
// create by snowcat.c 2/8/1997

#include <ansi.h>

#define DEBUG 0

#define REWARD 19

#define STEP_PREPARE 0
#define STEP_FIGHT   1
#define STEP_FINISH  2

#define MODE_SINGLE_SD 0
#define MODE_SINGLE_LT 1
#define MODE_TEAM_LT   2
#define MODE_TEAM_DZ   3
#define MODE_TEAM_XH   4
// 注意：modes/mode_hints/families 三个全局变量定义在 ground0.c（继承链根），
// 这里只保留宏定义——header 里定义变量会让 ground1/2/3/c 沿继承链重复声明，
// 触发 FluffOS「Redeclaration of global variable」警告。

#define FAMILY_NONE     0
#define FAMILY_FANGCUN  1
#define FAMILY_MOON     2
#define FAMILY_PUTUO    3
#define FAMILY_HELL     4
#define FAMILY_JJF      5
#define FAMILY_LONGGONG 6
#define FAMILY_WUDIDONG 7
#define FAMILY_XUESHAN  8
#define FAMILY_SHUSHAN  9
#define FAMILY_PANSI  10
#define FAMILY_HYD  11

