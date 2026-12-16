// 回血丹：南城客栈出售，20 文一颗。
// 入口即化，气血、精神瞬间回满，内力、法力补满后再额外灌 2000 点「充盈」（可超上限），
// 内伤一并治好，食物饮水补到养身丹的水平。不会过期变质，可以装进布袋随身携带。

#include <ansi.h>

inherit ITEM;

void create()
{
	set_name("回血丹", ({"huixue dan", "huixuedan", "dan"}));
	set_weight(20);
	if (clonep())
		set_default_object(__FILE__);
	else {
		set("unit", "颗");
		set("long", "一颗暗红色的丹药，捏在手里微微发烫，丹香清冽。\n"
			"据说入口即化，气血、精神、内力、法力顷刻复原，"
			"连内伤都能一并治好。\n");
		set("value", 20);
		set("no_sell", 1);
		set("drug_type", "补品");
	}
	setup();
}

void init()
{
	add_action("do_eat", "eat");
}

int do_eat(string arg)
{
	object me = this_player();
	int maxkee, maxsen, maxforce, maxmana, extra;

	if (!id(arg))
		return 0;

	message_vision(HIG "$N捏起一颗回血丹送进嘴里，丹药入口即化。\n" NOR, me);

	// 气血：eff_kee 是治好内伤后的上限，一起拉满。
	// 只补不削——打坐/加力之后当前值可能已经超过上限，直接覆盖反而会扣血。
	maxkee = me->query_maxkee();
	if (me->query("eff_kee") < maxkee)
		me->set("eff_kee", maxkee);
	if (me->query("kee") < maxkee)
		me->set("kee", maxkee);
	// 精神同理
	maxsen = me->query_maxsen();
	if (me->query("eff_sen") < maxsen)
		me->set("eff_sen", maxsen);
	if (me->query("sen") < maxsen)
		me->set("sen", maxsen);
	// 内力、法力：先补满，再额外灌 2000 点「充盈」，允许高于上限
	// （系统对内力/法力的硬上限是两倍，见 adm/daemons/updated.c）
	maxforce = me->query_maxforce();
	maxmana = me->query_maxmana();
	extra = maxforce + 2000;
	if (extra > maxforce * 2) extra = maxforce * 2;
	if (me->query("force") < extra)
		me->set("force", extra);
	extra = maxmana + 2000;
	if (extra > maxmana * 2) extra = maxmana * 2;
	if (me->query("mana") < extra)
		me->set("mana", extra);
	// 食物、饮水补到养身丹的水平
	me->set("food", me->max_food_capacity() * 3);
	me->set("water", me->max_water_capacity() * 3);

	tell_object(me, HIG "一股热流自丹田游走全身，气血、精神尽复，内力法力充盈欲溢！\n" NOR);
	destruct(this_object());
	return 1;
}
