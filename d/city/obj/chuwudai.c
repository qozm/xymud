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
