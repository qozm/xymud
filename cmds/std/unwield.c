// unwield.c

inherit F_CLEAN_UP;

int main(object me, string arg)
{
	object ob, *inv;
	string str;
	int i;

	if( !arg ) return notify_fail("你要脱掉什么？\n");

	if( !objectp(ob = present(arg, me)) )
		return notify_fail("你身上没有这样东西。\n");
	if (me->is_busy())
          return notify_fail("你正忙着呢。\n");

	// 2026-12-20：同 id 兵器会互相遮挡。新手长剑和辟谷剑的 id 都含
	// "sword"/"jian"，present() 只返回背包里靠前的那把——握在手里的
	// 新手长剑永远匹配不到，unwield 一直报「你并没有装备这样东西作为
	// 武器」。这里优先在全部物品里找已装备(armed)且匹配的目标。
	if( (string)ob->query("equipped")!="wielded" ) {
		inv = all_inventory(me);
		for( i=0; i<sizeof(inv); i++ )
			if( (string)inv[i]->query("equipped")=="wielded"
			&&  inv[i]->id(arg) ) {
				ob = inv[i];
				break;
			}
		if( (string)ob->query("equipped")!="wielded")
			return notify_fail("你并没有装备这样东西作为武器。\n");
	}

	if( ob->unequip() ) {
		if( !stringp(str = ob->query("unwield_msg")) )
			str = "$N放下手中的$n。\n";
		message_vision(str, me, ob);
		return 1;
	} else
		return 0;
}

int help(object me)
{
  write(@HELP
指令格式 : unwield|fangxia <物品名>
 
这个指令让你放下手中的武器。
 
HELP
    );
    return 1;
}
 
