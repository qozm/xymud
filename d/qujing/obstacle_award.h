#ifndef __OBSTACLE_AWARD_H__
#define __OBSTACLE_AWARD_H__

#include <ansi.h>

// 取经关卡结算：击败关键 NPC 后标记 obstacle/<key> done 并累计劫难数/奖励。
void qujing_award(object killer, string key, string label)
{
  if( !objectp(killer) || !userp(killer) ) return;
  if( killer->query("obstacle/"+key) == "done" ) return;
  killer->set("obstacle/"+key, "done");
  killer->add("obstacle/number", 1);
  killer->add("daoxing", 3000 + random(600));
  killer->add("combat_exp", 200000 + random(100000));
  tell_object(killer, HIY"【系统】你击败了"+label+"，顺利闯过西行又一关！\n"NOR);
  killer->save();
}

// 多阶段关卡：先记分步标记，全部完成才结算整关。
void qujing_part(object killer, string key, string flag, string *flags, string label)
{
  int i;
  if( !objectp(killer) || !userp(killer) ) return;
  if( killer->query("obstacle/"+key) == "done" ) return;
  killer->set("obstacle/"+flag, 1);
  for( i = 0; i < sizeof(flags); i++ )
    if( !killer->query("obstacle/"+flags[i]) ) return;
  qujing_award(killer, key, label);
}

#endif
