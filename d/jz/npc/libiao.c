//Cracked by Roath

inherit NPC;
#include <ansi.h>
#include "/d/qujing/obstacle_award.h"
void create()
{
        set_name("李彪", ({"li biao","libiao","li"}));
        set("gender", "男性");
        set_level(20);
        set("age", 38);
        set("title","江州知爷");
        set("long","一个身强力壮的男人，怎么看也不象知爷。");
        set("attitude", "friendly");
        set("per", 10);
        set_skill("unarmed",200);
        set_skill("parry",200);
        set_skill("sword",200);
        set_skill("pomopima-jian",200);
        set_skill("dodge",200);
	set_skill("changquan",200);
        map_skill("unarmed","changquan");
        map_skill("parry","pomopima-jian");
        map_skill("sword","pomopima-jian");
        setup();
        carry_object(0,"sword",random(2))->wield();
        carry_object(0,"cloth",random(2))->wear();
        carry_object(0,"kui",random(2))->wear();
        carry_object(0,"shoes",random(2))->wear();
        
}
// 江州取经结算：与 liuhong.c 相同，补齐击杀标记并在双杀后 +1 取经进度。
void jz_finish (object who)
{
	int i;

	if (!who) return;
	if (who->query("obstacle/jz") == "done") return;
	if (who->query("combat_exp") < 10000) return;
	if (! who->query_temp("obstacle/jz_liuhong_killed")) return;
	if (! who->query_temp("obstacle/jz_libiao_killed")) return;

	i = random(700);
	who->add("obstacle/number",1);
	qujing_mark_done(who, "jz");
	who->set("obstacle/jz","done");
	who->add("daoxing",i+3000);
	if (environment(who))
		message("vision", "\n"+who->query("name")+"杀死刘洪等人，救出光蕊。\n", environment(who));
	tell_object(who,"你赢得了"+chinese_number(3)+"年"+
	            chinese_number(i/4)+"天"+
	            chinese_number((i-(i/4)*4)*3)+"时辰的道行！\n");
	who->save();
}

void die ()
{
	object who = query_temp("my_killer");

	if (who)
	{
		who->set_temp("obstacle/jz_libiao_killed",1);
		jz_finish(who);
	}
	if( environment() )
	{
		EMOTE_D->do_emote(this_object(), "pei",0,CYN,0,0,0);
		message("vision","\n"+name()+"见势不妙，丢盔卸甲，抱头鼠窜。\n",environment());
		lose_inventory();
	}	
	destruct(this_object());
}

void unconcious ()
{
	die ();
}