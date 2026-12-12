// 五雷轰顶：蜀山穿云掌的自用外功
// 无等级/门派/内力/冷却限制，连发五掌；
// 每掌命中后削减对手 200 气血上限、200 精神上限，并 busy 1 秒。
#include <ansi.h>
#include <combat.h>
inherit SSERVER;

int perform(object me, object target)
{
	string msg;
	int i, damage, reduce;

	if( !target ) target = offensive_target(me);
	if( !target || !target->is_character()
	 || target->is_corpse()
	 || target == me
	 || !me->is_fighting(target) )
		return notify_fail("你要对谁施展「五雷轰顶」？\n");

	msg = HIM"$N双掌一翻，掌心隐隐有紫电游走，沉声喝道："HIW"「五雷轰顶」"HIM"！\n"NOR;
	message_vision(msg, me);

	// 作弊用：每掌固定 95% 命中，无视等级压制和闪避
	me->set_temp("pfm_force_hit", 95);
	// 关闭系统默认的动作/闪避描述，命中与落空改用本外功自己的配色
	me->set_temp("pfm_msg", 1);
	// 本次外功期间免除对手的伤害反弹，避免五掌连击被高内力对手震死
	me->set_temp("pfm_no_re_damage", 1);

	for( i = 0; i < 5; i++ )
	{
		if( !target || target->is_corpse() || target->query("kee") <= 0 )
			break;

		switch(i)
		{
		case 0:
			msg = HIM"$N第一掌"HIY"「雷动九天」"HIM"，挟着滚滚雷音拍向$n的$l！\n"NOR;
			break;
		case 1:
			msg = HIM"$N第二掌"HIY"「电掣星驰」"HIM"，掌风如电，直取$n的$l！\n"NOR;
			break;
		case 2:
			msg = HIM"$N第三掌"HIY"「雷惊天地」"HIM"，紫电绕掌，狠狠轰向$n的$l！\n"NOR;
			break;
		case 3:
			msg = HIM"$N第四掌"HIY"「紫电穿云」"HIM"，掌劲透体，震向$n的$l！\n"NOR;
			break;
		default:
			msg = HIM"$N第五掌"HIY"「五雷灭世」"HIM"，五道雷光齐落，齐齐轰在$n的$l！\n"NOR;
			break;
		}

		damage = COMBAT_D->do_attack(
			me, target, 0, TYPE_PERFORM, msg,
			HIR"雷光炸裂，$n被雷劲震得气血翻腾，闷哼一声！\n"NOR,
			({ "头部", "胸口", "小腹", "后心" })[random(4)],
			500
		);

		if( damage <= 0 )
		{
			message_vision(
				CYN"$n身形急闪，雷光擦着$p的身子掠过，堪堪避开了这一掌！\n"NOR,
				me, target
			);
			continue;
		}

		// 每掌命中，削减 200 气血上限、200 精神上限
		reduce = 200;
		if( target->query("max_kee") > reduce )
			target->add("max_kee", -reduce);
		else
			target->set("max_kee", 1);

		if( target->query("max_sen") > reduce )
			target->add("max_sen", -reduce);
		else
			target->set("max_sen", 1);

		if( target->query("kee") > target->query("max_kee") )
			target->set("kee", target->query("max_kee"));
		if( target->query("sen") > target->query("max_sen") )
			target->set("sen", target->query("max_sen"));
		if( target->query("eff_kee") > target->query("max_kee") )
			target->set("eff_kee", target->query("max_kee"));
		if( target->query("eff_sen") > target->query("max_sen") )
			target->set("eff_sen", target->query("max_sen"));

		// 每掌让对手 busy 一秒，无法还手
		if( target->query("kee") > 0 )
			target->start_busy(1);
	}

	me->delete_temp("pfm_msg");
	me->delete_temp("pfm_force_hit");
	me->delete_temp("pfm_no_re_damage");
	return 1;
}

int help(object me)
{
	string str;
	if( !me ) return 0;
	str = @LONG
        外功名称：五雷轰顶
        外功所属：穿云掌
        外功效果：连发五掌
                  每掌 95% 概率命中，无视等级压制和闪避
                  每掌命中削减对手 200 气血上限、200 精神上限
                  每掌命中令对手 busy 1 秒
                  施展期间不受对手伤害反弹
                  只打晕，不补刀
        外功条件：
                  无（自用调试外功）
LONG;
	me->start_more(str);
	return 1;
}
