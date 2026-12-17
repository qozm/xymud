// 五雷轰顶：蜀山穿云掌的自用外功
// 无等级/门派/内力/冷却限制，连发五掌；
// 第一掌 100% 命中打掉一半气血/精神上限，第二掌 98% 命中再打掉剩余一半，
// 第三四掌 95% 命中各打掉「剩余气血」的一半，第五掌 95% 命中直接打掉 5000 点气血，
// 每掌命中并 busy 对手 1 秒。
#include <ansi.h>
#include <combat.h>
inherit SSERVER;

int perform(object me, object target)
{
	string msg;
	int i, damage, reduce, kee_max, sen_max, old_kee, old_sen;

	if( !target ) target = offensive_target(me);
	if( !target || !target->is_character()
	 || target->is_corpse()
	 || target == me
	 || !me->is_fighting(target) )
		return notify_fail("你要对谁施展「五雷轰顶」？\n");

	msg = HIM"$N双掌一翻，掌心隐隐有紫电游走，沉声喝道："HIW"「五雷轰顶」"HIM"！\n"NOR;
	message_vision(msg, me);

	// 作弊用：命中率无视等级压制和闪避（各掌不同，循环里按掌设置）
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

		// 第一掌 100% 命中，第二掌 98%，第三到五掌 95%
		me->set_temp("pfm_force_hit", (i == 0) ? 100 : (i == 1) ? 98 : 95);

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

		// 第一掌打掉一半气血/精神上限，第二掌再打掉「剩下的一半」上限；
		// 第三、四掌各打掉剩余气血的一半，第五掌直接打掉 5000 点气血
		old_kee = target->query("max_kee");
		old_sen = target->query("max_sen");
		if( i < 2 )
		{
			kee_max = old_kee;
			sen_max = old_sen;
			reduce = kee_max / 2;
			kee_max -= reduce;
			reduce = sen_max / 2;
			sen_max -= reduce;
			if( kee_max < 1 ) kee_max = 1;
			if( sen_max < 1 ) sen_max = 1;
			target->set("max_kee", kee_max);
			target->set("max_sen", sen_max);

			if( target->query("kee") > target->query("max_kee") )
				target->set("kee", target->query("max_kee"));
			if( target->query("sen") > target->query("max_sen") )
				target->set("sen", target->query("max_sen"));
			if( target->query("eff_kee") > target->query("max_kee") )
				target->set("eff_kee", target->query("max_kee"));
			if( target->query("eff_sen") > target->query("max_sen") )
				target->set("eff_sen", target->query("max_sen"));

			// 给施展者结算：直伤多少、上限削了多少、还剩多少
			tell_object(me, HIW"【五雷轰顶】第" + chinese_number(i + 1) + "掌命中："
				+ HIR"直伤 " + damage + " 点气血"
				+ HIW"，气血上限 -" + (old_kee - kee_max) + "（余 " + kee_max + "）"
				+ HIW"，精神上限 -" + (old_sen - sen_max) + "（余 " + sen_max + "）\n"NOR);
		}
		else if( i < 4 )
		{
			// 第三、四掌：各打掉剩余气血的一半
			reduce = target->query("kee") / 2;
			if( reduce > 0 )
				target->receive_damage("kee", reduce, me);
			tell_object(me, HIW"【五雷轰顶】第" + chinese_number(i + 1) + "掌命中："
				+ HIR"直伤 " + damage + " + " + reduce + " 点气血"
				+ HIW"（剩余 " + target->query("kee") + " / " + old_kee + "）\n"NOR);
		}
		else
		{
			// 第五掌：直接打掉 5000 点气血
			target->receive_damage("kee", 5000, me);
			tell_object(me, HIW"【五雷轰顶】第五掌命中："
				+ HIR"直伤 " + damage + " + 5000 点气血"
				+ HIW"（剩余 " + target->query("kee") + " / " + old_kee + "）\n"NOR);
		}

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
                  第一掌 100% 命中，打掉对手一半气血、精神上限
                  第二掌 98% 命中，再打掉剩余一半的气血、精神上限
                  第三掌 95% 命中，打掉剩余气血的一半
                  第四掌 95% 命中，打掉剩余气血的一半
                  第五掌 95% 命中，直接打掉 5000 点气血
                  每掌命中令对手 busy 1 秒
                  施展期间不受对手伤害反弹
                  只打晕，不补刀
        外功条件：
                  无（自用调试外功）
LONG;
	me->start_more(str);
	return 1;
}
