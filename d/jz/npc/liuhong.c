//Cracked by Roath
inherit NPC;
#include <ansi.h>
#include "/d/qujing/obstacle_award.h"

void create()
{
        set_name("刘洪", ({"liu hong","liuhong","liu"}));
        set_level(25);
        set("gender", "男性");
        set("age", 38);
        set("title","江州知府");
        set("long","一个看起来让人很不舒服的知府。");
        set("per", 20);
        set_skill("unarmed",250);
        set_skill("parry",250);
        set_skill("sword",250);
        set_skill("pomopima-jian",250);
        set_skill("dodge",250);
	set_skill("changquan",250);
        map_skill("unarmed","changquan");
        map_skill("parry","pomopima-jian");
        map_skill("sword","pomopima-jian");
        set("inquiry", ([
                "陈光蕊": (: kill_ob(this_player()) :),
                "殷温娇": "她是我的结发妻子",
	]));
        setup();
        carry_object(0,"sword",random(2))->wield();
        carry_object(0,"cloth",random(2))->wear();
        carry_object(0,"kui",random(2))->wear();
        carry_object(0,"shoes",random(2))->wear();
}

// 江州取经结算：刘洪、李彪都被击杀后 +1 取经进度。
// 原来这两个 die() 只 destruct，从不置 jz_libiao_killed/jz_liuhong_killed，
// 导致 pusa.c 的结算永远走不到，本关是死代码。这里用 yin.c 设的 my_killer 补上。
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
		who->set_temp("obstacle/jz_liuhong_killed",1);
		jz_finish(who);
	}
	if( environment() )
	{
		message("vision","\n"+name()+"恶狠狠的说道：哼，本官乃朝廷钦派。\n"+name()+"见势不妙，丢盔卸甲，抱头鼠窜。\n",environment());
		lose_inventory();
	}	
	destruct(this_object());
}

void unconcious ()
{
	die ();
}