// 经验丹：南城客栈出售，服用后增加 1000 点武学经验

#include <ansi.h>

inherit ITEM;

void create()
{
  set_name("经验丹", ({"jingyan dan", "jingyandan", "jingyan"}));
  set_weight(20);
  if (clonep())
    set_default_object(__FILE__);
  else {
    set("unit", "颗");
    set("long", "一颗金灿灿的丹药，服下之后可以增长 1000 点武学经验。\n");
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

  message_vision(HIG "$N捏起一颗经验丹送进嘴里吞下。\n" NOR, me);
  tell_object(me, HIG "你觉得浑身真气激荡，武学经验大涨！\n" NOR);
  me->add("combat_exp", 1000);
  destruct(this_object());
  return 1;
}
