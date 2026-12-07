// Room: /changan/mufa.c

inherit ROOM;

void create ()
{
  set ("short", "海中孤筏");
  set ("long", @LONG

孤筏在海中漂流，四周是白茫茫的一片汪洋。
LONG);

  set("exits", ([ /* sizeof() == 1 */
  "out" : __DIR__"aolaiws.c",
]));
set("zuo_trigger", 0);
  set("outdoors", 1);

  setup();
}

void init()
{
    add_action("do_out", "out");
}

int do_out()
{
    object me = this_player();

    // 正常有出口时交给移动系统处理
    if( query("exits/out") )
        return 0;

    // 木筏过期/异常时兜底：游回傲来国西海岸
    tell_object(me, "木筏缓缓漂回岸边，你赶紧跳上了岸。\n");
    me->move(__DIR__"aolaiws");
    return 1;
}

void reset()
{
    ::reset();
    // 兜底恢复出口，避免玩家永久卡在海上
    if( !query("exits/out") )
        set("exits/out", __DIR__"aolaiws");
}
