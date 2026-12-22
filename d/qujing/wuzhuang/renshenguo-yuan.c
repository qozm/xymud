//Cracked by Roath
//renshenguo-yuan.c

inherit ROOM;

void create ()
{
	set ("short", "人参果园");
	set ("long", @LONG

好大的一遍人参果园！巨大的果树上吊着一枚枚令人垂涎欲滴的
人参果。只是不知道怎样才能弄将下来。据说这人参果娇贵无比，
要是乱摘一气什么都吃不上。
LONG);

	set("exits", 
	([ //sizeof() == 4
	]));
	
	set("objects", 
	([ //sizeof() == 1
	]));

	set("outdoors", "wuzhuang");
	set("alternative_die",1);

	setup();
}

void init()
{
	add_action("do_zhai", "zhai");
}

int do_zhai(string arg)
{
	object me = this_player();
	object guo;

	if (!arg || (arg != "guo" && arg != "renshen guo" && arg != "renshenguo"))
		return notify_fail("你要摘什么？\n");
	if (present("renshen guo", me))
		return notify_fail("你身上已经有一枚人参果了。\n");
	guo = new("/d/obj/drug/renshen-guo");
	if (!guo->move(me))
	{
		destruct(guo);
		return notify_fail("你拿不动。\n");
	}
	message_vision("$N小心地从树上摘下一枚人参果。\n", me);
	return 1;
}