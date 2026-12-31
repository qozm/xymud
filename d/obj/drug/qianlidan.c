// 潜力丹：南城客栈出售，服用后增加 1000 点潜能

#include <ansi.h>

inherit ITEM;

void create()
{
  set_name("潜力丹", ({"qianli dan", "qianlidan", "dan"}));
  set_weight(20);
  if (clonep())
    set_default_object(__FILE__);
  else {
    set("unit", "颗");
    set("long", "一颗泛着淡淡莹光的丹药，服下之后可以增长 1000 点潜能。\n");
    set("value", 100000);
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

  if (!id(arg))
    return 0;

  message_vision(HIG "$N捏起一颗潜力丹送进嘴里吞下。\n" NOR, me);
  tell_object(me, HIG "你觉得脑中一片清明，潜能大涨！\n" NOR);
  me->add("potential", 1000);
  destruct(this_object());
  return 1;
}
