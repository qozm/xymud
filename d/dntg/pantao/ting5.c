// created by snowcat.c 5/23/1997
// room: /d/pantao/ting5.c

inherit ROOM;

void create ()
{
  set ("short", "青霞亭");
  set ("long", @LONG

只见得霞光耀眼瑞气飘飘，亭内仙花盛开香气缭绕。正中放有
一方皎玉镶金供桌，上有紫芝瑶草。霞亭由四根盘龙柱高高擎
起，周围层层云雾环绕。

LONG);

  set("exits", ([
        "north"     : __DIR__"ting4",
        "south"     : __DIR__"ting6",
        "northeast" : __DIR__"pan2a",
        "southeast" : __DIR__"pan3a",
      ]));

  set("objects", ([
         __DIR__"npc/xiannu5"  : 1,
     ]));

  setup();
}


void init()
{
  object who = this_player();
  object fairy;
  if (!objectp(who) || !userp(who)) return;
  if (who->query("dntg/pantao") == "done") return;
  if (present("xian", this_object())) return;
  if (who->query_temp("pantao/青衣仙女")) return;
  fairy = new(__DIR__"npc/xiannu5");
  if (fairy) fairy->move(this_object());
}
