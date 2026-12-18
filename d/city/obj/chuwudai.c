// 储物袋：南城客栈出售的大容量随身容器。
// 每人只能随身带一个；能装 100 样物品（同类物品堆叠只算一样，
// 100 颗还是 9999 颗回血丹在袋里都只是一个对象），且袋里的东西
// 不计入玩家负重（feature/move.c 认 no_weight）。
//
// 存档机制：玩家 save 时（quit/断线自动退出都走 obj/user.c::save），
// feature/autoload.c::save_autoload 只认 is_save() 为真的物品——防具/武器、
// query("changed")、query_autoload()。储物袋原本三者皆无，一退出就消失，
// 连带袋里的回血丹一起没。这里做两件事让它跟着玩家存档走：
//   1. set("changed", 1) 让袋子本体进入存档；
//   2. 覆写 query_entire_dbase()，把袋内物品快照写进 dbase["bag_content"]；
//      restore_autoload 恢复存档时会逐键 set() 回来，set() 里检测到
//      bag_content 就把袋内物品原样重建（堆叠类恢复数量）。

inherit ITEM;

nosave int restoring;

// 原型声明：本驱动编译不扫后文，set() 里先调用了后定义的 restore_contents()
void restore_contents();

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
                set("long", "这是相记钱庄特制的储物袋，能装下一百样杂物（同类\n"
                        "物品堆叠只算一样），却不压身。每人只能随身带一个。\n");
                set("value", 1000);
                set("max_items", 100);
                set("no_weight", 1);
                // 别被当铺当二手货收走，也别被随手卖掉
                set("no_sell", 1);
        }
        // 让玩家存档时把袋子一起存下来（feature/autoload.c is_save 认 changed）
        set("changed", 1);
}

int is_container() { return 1; }

nosave int _merge_self_destruct;

void self_destruct()
{
	if( objectp(this_object()) && environment() )
		message_vision("$N「噗」地缩成一团，化作一缕青烟散去了。\n", this_object());
	destruct(this_object());
}

// 每人只能随身携带一个储物袋：有第二只袋子往角色身上移动时，
// 自动把袋里的东西逐件倒进原有袋子（同类堆叠物品自动合并数量），
// 然后销毁第二只——身上永远只有一个袋子。老玩家身上存着多只袋子
// 的，重登恢复 autoload 时也会在这里无损合并，不会丢东西。
// （vendor 买下后马上读 ob->name()，所以销毁用 call_out 延后一拍。）
varargs int move(mixed dest, int silently)
{
	object twin, *inv, *contents, ob;
	int i;

	if( objectp(dest) && dest->is_character() )
	{
		inv = all_inventory(dest);
		for( i = 0; i < sizeof(inv); i++ )
		{
			if( inv[i] != this_object()
			 && base_name(inv[i]) == base_name(this_object()) )
			{
				twin = inv[i];
				break;
			}
		}
	}
	if( !objectp(twin) )
		return ::move(dest, silently);

	contents = all_inventory();
	for( i = 0; i < sizeof(contents); i++ )
	{
		ob = contents[i];
		if( ob->move(twin) )
			continue;
		// 原袋装不下了：这只袋子原样保留，让玩家自己取舍
		if( interactive(dest) && silently != 1 )
			tell_object(dest, "你原来的储物袋装不下这只袋里的" + ob->name() + "，两只袋子先都留着吧。\n");
		return 0;
	}
	if( interactive(dest) && silently != 1 )
		tell_object(dest, "你把这只储物袋里的东西都并进原来的储物袋。\n");
	if( !_merge_self_destruct )
	{
		_merge_self_destruct = 1;
		call_out("self_destruct", 1);
	}
	return 1;
}

// 兼容老版 cmds/std/get.c：那边写的是 old_env->no_get(this_player())，
// 而 no_get() 这个函数全服没有定义，取袋子里的东西会运行时报错、静默失败。
// 这里补一个恒返回 0 的同名函数，老代码也能正常从储物袋里取东西。
// （新版 get.c 已改成 query("no_get")，这个函数不影响它。）
int no_get() { return 0; }

// save_autoload/restore_autoload 对每个入档物品都会调 query_amount()，
// 普通物品没有这个函数会直接运行时报错、整个存档中断，这里补一个空实现。
int query_amount() { return 0; }

// 存档快照：把袋内物品清单（文件名 + 堆叠数量）并进 dbase 一起保存。
mapping query_entire_dbase()
{
        mapping db;
        object *inv;
        mixed *items;
        int i, num;

        db = ::query_entire_dbase();
        if( !clonep() ) return db;

        inv = all_inventory();
        items = ({ });
        for( i = 0; i < sizeof(inv); i++ ) {
                if( inv[i]->is_character() ) continue;
                num = 0;
                if( function_exists("query_amount", inv[i]) )
                        num = inv[i]->query_amount();
                items += ({ ([
                        "file" : base_name(inv[i]),
                        "num"  : num,
                ]) });
        }
        db["bag_content"] = items;
        return db;
}

// restore_autoload 逐键恢复 dbase，set("bag_content") 时重建袋内物品。
mixed set(string prop, mixed data)
{
        if( prop == "bag_content" ) {
                ::set(prop, data);
                restore_contents();
                return data;
        }
        return ::set(prop, data);
}

void restore_contents()
{
        mixed *items;
        object ob;
        int i, num;

        if( restoring ) return;
        restoring = 1;
        items = query("bag_content", 1) || ({ });
        for( i = 0; i < sizeof(items); i++ ) {
                if( !stringp(items[i]["file"]) ) continue;
                ob = new(items[i]["file"]);
                if( !objectp(ob) ) continue;
                num = items[i]["num"];
                if( num > 0 && function_exists("set_amount", ob) )
                        ob->set_amount(num);
                if( !ob->move(this_object()) )
                        destruct(ob);
        }
        restoring = 0;
}
