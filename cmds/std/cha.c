// cha.c
// 查看当前房间里目标（尤其是李靖任务妖怪）的等级和战斗面板摘要。
// 不消耗法力，也没有千里眼那种冷却；只是把 hp <对象> 里最关键的几项
// 用一行短格式打出来，方便玩家/机器人确认妖怪强度。
#include <ansi.h>

inherit F_CLEAN_UP;

int main(object me, string target)
{
	object env, ob;
	int kee, max_kee;

	env = environment(me);
	if( !env ) return 0;
	if( !target ) return notify_fail("指令格式：cha <对象 id>\n");

	ob = present(target, env);
	// 任务提示里的 id 首字母大写了，房间里注册的 living id 通常是小写
	if( !ob && target != lower_case(target) ) ob = present(lower_case(target), env);
	if( !objectp(ob) || !living(ob) )
		return notify_fail("这里没有这个人。\n");

	// 不设长冷却，但也不能被脚本拿来刷屏
	if( time() < me->query_temp("cha_end") + 2 )
		return notify_fail("你正看着对方，歇一下再查吧。\n");
	me->set_temp("cha_end", time());

	kee = (int)ob->query("kee");
	max_kee = (int)ob->query_maxkee();
	if( max_kee < 1 ) max_kee = 1;

	tell_object(me,
		HIY"【查看】"NOR + (string)ob->name() + "(" + (string)ob->query("id") + ")" +
		HIY"  等级 " + (int)ob->query_level() +
		HIY"，气血 " + kee + "/" + max_kee +
		HIY"，物攻 " + (int)ob->query_combat_damage() +
		HIY"，法攻 " + (int)ob->query_spells_damage() +
		HIY"。\n"NOR
	);
	return 1;
}

int help(object me)
{
	write(@HELP
指令格式 : cha <对象 id>

查看当前房间里某个对象（含妖怪 NPC）的等级、气血和物攻/法攻摘要。
不会攻击目标，也不消耗法力；适合接到灭妖任务后先确认妖怪强度。
HELP
	);
	return 1;
}
