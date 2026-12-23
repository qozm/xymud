#ifndef __OBSTACLE_AWARD_H__
#define __OBSTACLE_AWARD_H__

#include <ansi.h>

// 记录过关先后顺序：obstacle/order 是按完成时间追加的关卡 key 数组。
void qujing_mark_done(object who, string key)
{
  mixed order;

  if( !objectp(who) || !stringp(key) || !key ) return;
  order = who->query("obstacle/order");
  if( !arrayp(order) ) order = ({});
  if( member_array(key, order) == -1 )
    {
      order += ({ key });
      who->set("obstacle/order", order);
    }
}

// 取经关卡结算：击败关键 NPC 后标记 obstacle/<key> done 并累计劫难数/奖励。
void qujing_award(object killer, string key, string label)
{
  if( !objectp(killer) || !userp(killer) ) return;
  if( killer->query("obstacle/"+key) == "done" ) return;
  killer->set("obstacle/"+key, "done");
  qujing_mark_done(killer, key);
  killer->add("obstacle/number", 1);
  killer->add("daoxing", 3000 + random(600));
  killer->add("combat_exp", 200000 + random(100000));
  tell_object(killer, HIY"【系统】你击败了"+label+"，顺利闯过西行又一关！\n"NOR);
  killer->save();
}

// 凤仙郡三处仪式各完成九次后结算。
void qujing_fengxian_check(object killer)
{
  if( !objectp(killer) || !userp(killer) ) return;
  if( killer->query_temp("obstacle/fengxian_ketou") >= 9 &&
      killer->query_temp("obstacle/fengxian_zhanbai") >= 9 &&
      killer->query_temp("obstacle/fengxian_nianxiang") >= 9 )
    qujing_award(killer, "fengxian", "凤仙郡求雨");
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
