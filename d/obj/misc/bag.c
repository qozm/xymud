
inherit ITEM;

void create()
{
        set_name("布袋", ({ "bag" }) );
        set_weight(500);
        set_max_encumbrance(8000);
        if( clonep() )
                set_default_object(__FILE__);
        else {
                set("unit", "口");
                set("long", "这是一口寻常的布袋，可以用来装一些杂物。\n");
                set("value", 50);
                // 容器默认最多塞 5 件（cmds/std/put.c 缺省值），布袋放宽到 20 件，
                // 方便大量买丹药/杂物后随身携带，不用占身上的格数。
                set("max_items", 60);
        }
}

int is_container() { return 1; }

