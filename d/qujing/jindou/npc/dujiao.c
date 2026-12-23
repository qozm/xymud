// created 12/18/1997 by snowcat

#include <ansi.h>
#include "/d/qujing/obstacle_award.h"

inherit NPC;

void create()
{
  set_name("独角兕大王", ({ "dujiaosi dawang", "dujiaosi", "dawang", "wang" }));
  set("title", "金兜洞");   
  set("long", "一位身材壮实的大块头妖王，头上长着一只角。\n");
  set("gender", "男性");
  set_level(88);
  set("age", 70);
  set("attitude", "heroism");
  set("per", 30);

  set_skill("spells",880);
  set_skill("dao",880);
  set_skill("unarmed", 880);
  set_skill("puti-zhi", 880);
  set_skill("dodge",880);
  set_skill("jindouyun",880);
  set_skill("parry", 880);
  set_skill("force",880);
  set_skill("spear",880);
  set_skill("wuxiangforce",880);
  set_skill("bawang-qiang",880);
  map_skill("spells", "dao");
  map_skill("unarmed", "puti-zhi");
  map_skill("spear", "bawang-qiang");
  map_skill("parry", "bawang-qiang");
  map_skill("dodge", "jindouyun");
  map_skill("force", "wuxiangforce");
  setup();
  carry_object("/d/obj/cloth/shoupiqun")->wear();
  carry_object("/d/qujing/jindou/obj/qiang")->wield();
  if ("/d/qujing/jindou/obj/zhuoreal"->in_mud())
    carry_object("/d/qujing/jindou/obj/zhuofake");
  else
    carry_object("/d/qujing/jindou/obj/zhuoreal");
}

void die ()
{
  object me = this_object();
  object killer = query_temp("last_damage_from");
  int reward;

  message_vision ("\n一阵风吹来，传来天上李老君的声音：牛儿回家也！\n",me);
  message_vision ("\n$N闻声现了原身，果然是一头大青牛。\n",me);
  message_vision ("大青牛沿着李老君声音的方向奔去",me);
  // 2026-12-22：原来打死金兜洞大王没有任何结算，取经第 7 关永远不算完成；
  // 击败后记 obstacle/jindou done（obstacles 指令/score 按此计劫难数）并结算奖励。
  if( objectp(killer) && userp(killer) && killer->query("obstacle/jindou")!="done" )
  {
    reward = 200000 + random(100000);
    qujing_mark_done(killer, "jindou");
    killer->set("obstacle/jindou", "done");
    killer->add("obstacle/number", 1);
    killer->add("daoxing", 3000 + random(600));
    killer->add("combat_exp", reward);
    tell_object(killer, HIY"【系统】你击败了独角兕大王，顺利闯过西行又一关！\n"NOR);
    killer->save();
  }
  destruct (me);
}

void unconcious ()
{
  die ();
}
