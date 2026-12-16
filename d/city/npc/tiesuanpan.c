inherit NPC;
#include <ansi.h>

#define VAULT_D         "/adm/daemons/vaultd"

void create()
{
	set_name("铁算盘", ({"tie suanpan", "tie", "zhanggui"}));
	set("title", HIY"钱庄掌柜"NOR);
	set_level(9);
	set("gender", "男性");
	set("age", 54);
	set("attitude", "friendly");
	set("env/wimpy", 50);
	set_skill("unarmed", 90);
	set_skill("parry", 90);
	set_skill("dodge", 90);
	set_level(5);
	setup();
	carry_object("/d/obj/cloth/choupao")->wear();
	add_money("gold", 1);
	set("max_kee",100000);
	set("max_sen",100000);
	powerup(0,1);
}

void init()
{
	add_action("do_cun", "cun");
	add_action("do_qv", "qv");
	add_action("do_baoxian", "baoxian");
}

// 存入保险箱：每件每天 2 文，从钱庄存款里扣
int do_cun(string arg)
{
	return VAULT_D->deposit_item(this_player(), arg);
}

// 从保险箱取出
int do_qv(string arg)
{
	return VAULT_D->withdraw_item(this_player(), arg);
}

// 查看保险箱账本
int do_baoxian(string arg)
{
	return VAULT_D->list_items(this_player());
}
