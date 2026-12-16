// 储物袋：南城客栈出售的大容量随身容器。
// 能装 100 件杂物，且袋里的东西不计入玩家负重（feature/move.c 认 no_weight）。

inherit ITEM;

void create()
{
        set_name("储物袋", ({ "chuwudai", "storage bag" }) );
        set_weight(0);
        set_max_encumbrance(1000000);
        set_max_items(100);
        if( clonep() )
                set_default_object(__FILE__);
        else {
                set("unit", "个");
                set("long", "这是相记钱庄特制的储物袋，据说能装下一百件杂物，却不压身。\n");
                set("value", 1000);
                set("max_items", 100);
                set("no_weight", 1);
                // 别被当铺当二手货收走，也别被随手卖掉
                set("no_sell", 1);
        }
}

int is_container() { return 1; }

// 兼容老版 cmds/std/get.c：那边写的是 old_env->no_get(this_player())，
// 而 no_get() 这个函数全服没有定义，取袋子里的东西会运行时报错、静默失败。
// 这里补一个恒返回 0 的同名函数，老代码也能正常从储物袋里取东西。
// （新版 get.c 已改成 query("no_get")，这个函数不影响它。）
int no_get() { return 0; }
