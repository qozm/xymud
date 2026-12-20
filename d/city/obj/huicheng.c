#include <skill.h>
#include <ansi.h>
inherit COMBINED_ITEM;

void create()
{
set_name("回城符", ({"huicheng seal", "seal", "fu"}));
set("unit","些");
set("base_unit","张");
set_weight(100);
if(clonep())
        set_default_object(__FILE__);
else    {
        set("long","一张画上了符咒的桃符纸，中央有个大大的“回城”字。\n");
        set("value", 500);
        set("no_put",1);
        set("no_sell",1);
        }
setup();
set_amount(1);
}

void init()
{
   if( this_player()->is_character() && present(this_object(),this_player()) )
add_action("do_ji","ji");
}

int do_ji(string arg)
{
object fu,seal=this_object();
object me=this_player();
object where=environment(me);

if(!arg )
        return notify_fail("你要祭什么？\n");
fu = present(arg,me);
if ( !fu || fu!=seal )
        return notify_fail("你要祭什么？\n");       
if ( me->is_busy() )
        return notify_fail("你正忙着呢，无法祭回城符。\n");
if( where->query("no_magic") || where->query("no_huicheng") )
        return notify_fail("这里不能祭回城符。\n");
if(me->query_temp("in_tiaozhan"))
        return notify_fail("你还在挑战中，怎么能离开呢？\n");
message_vision(HIC"\n$N大喊一声“走”，手一挥，祭出了一张回城符。。。\n"NOR, me);
message_vision(HIC"只见风沙乍起，$N化做一阵狂风,呼啸而去。\n"NOR, me);
	// 2026-12-19：取消 mana<100/sen<100 祭符门槛（原「法力不能控制回城符」
	// 会导致低法力小号被回城符卡住），也不再祭符抽干法力——零门槛零消耗。

	// 2026-12-20：祭符不再 start_busy——落地后的下一步动作（fly/寻路）
	// 会紧接着发出，2~3 秒忙碌期把机器人卡成「正忙着，改步行」。
me->move("/d/city/kezhan",1);
message("vision", HIC"一阵飞沙走石过后，"+me->name()+"的身影突然出现在你面前。\n"NOR,environment(me), me);
tell_object(me, HIC"狂风过后，你总算是回来了。\n"NOR);
if( query_amount()>1 )  add_amount(-1);
else  destruct(this_object());
return 1;
}
