// 五雷轰顶：蜀山穿云掌的自用外功
// 无等级/门派/内力/冷却限制，连发五掌；
// 第一到三掌 100%/98%/95% 命中，各打掉「当前」气血/精神的 50%，
// 与保底 1000/2000/3000 取最大值（当前值和上限一起扣，小妖一掌归零当场击杀），
// 第四掌 95% 命中打掉「当前」上限的一半，第五掌 95% 命中直接打掉 99999 点气血，
// 每掌命中并 busy 对手 1 秒；对手气血被打到 0 以下当场击杀——
// 否则死亡要等下一次心跳，心跳里 wimpy 逃跑先触发，对手会「落荒而逃」
// 跑出去回血再来，永远杀不死。
#include <ansi.h>
#include <combat.h>
inherit SSERVER;

int perform(object me, object target)
{
	string msg, hit_msg;
	int i, damage, reduce, kee_max, sen_max, old_kee, old_sen;
	int bottom, kee_cut, sen_cut, now_v;
	int killed = 0;

	if( !target ) target = offensive_target(me);
	if( !target || !target->is_character()
	 || target->is_corpse()
	 || target == me
	 || !me->is_fighting(target) )
		return notify_fail("你要对谁施展「五雷轰顶」？\n");

	// 仿南海普陀「慈光普渡」的展现方式：先念真言，再逐式报幕，每式一色
	msg = HIG"\n"HIG"$N"HIG"垂眉凝神，掌心"HIM"紫电"HIG"盘绕如印，低诵真言："HIC"「雷部诸神，听我号令」"HIG"！\n"NOR
		+ HIW"$N"HIW"双掌一翻，漫天雷云倏然压顶，沉声喝道："HIY"「五雷轰顶」"HIM"！\n"NOR;
	message_vision(msg, me);

	// 作弊用：命中率无视等级压制和闪避（各掌不同，循环里按掌设置）
	// 关闭系统默认的动作/闪避描述，命中与落空改用本外功自己的配色
	me->set_temp("pfm_msg", 1);
	// 本次外功期间免除对手的伤害反弹，避免五掌连击被高内力对手震死
	me->set_temp("pfm_no_re_damage", 1);

	for( i = 0; i < 5; i++ )
	{
		if( !target || target->is_corpse() )
			break;

		// 每掌前后各空一行，五段在屏幕上分得清清楚楚
		message_vision("\n", me);

		switch(i)
		{
		case 0:
			msg = HIG"$N"HIG"袍袖一展，朗声念道："HIY"「大威天龙，万邪俯首！」\n"NOR
				+ HIG"------"HIY"大威天龙"HIG"------\n"NOR
				+ HIG"$N"HIG"第一掌"HIY"「大威天龙」"HIG"，金光掌影挟着滚滚雷音拍向$n"HIG"的$l！\n"NOR;
			hit_msg = HIY"雷光炸裂，"HIW"$n"HIY"被雷劲震得气血翻腾，闷哼一声！\n"NOR;
			break;
		case 1:
			msg = HIC"$N"HIC"掐诀中线，疾喝："HIW"「大雷法咒，逐影追风！」\n"NOR
				+ HIC"------"HIW"大雷法咒"HIC"------\n"NOR
				+ HIC"$N"HIC"第二掌"HIW"「大雷法咒」"HIC"，掌风如电，千百道细雷直取$n"HIC"的$l！\n"NOR;
			hit_msg = HIW"电蛇缠体，"HIC"$n"HIC"浑身麻痹，骨节噼啪作响！\n"NOR;
			break;
		case 2:
			msg = HIM"$N"HIM"掌心翻转，紫雾升腾，诵道："HIC"「般若诸佛，雷音灌顶！」\n"NOR
				+ HIM"------"HIC"般若诸佛"HIM"------\n"NOR
				+ HIM"$N"HIM"第三掌"HIC"「般若诸佛」"HIM"，一道紫雷自云中垂落，狠狠轰向$n"HIM"的$l！\n"NOR;
			hit_msg = HIM"紫雷贯顶，"HIC"$n"HIM"头顶青烟直冒，摇摇欲坠！\n"NOR;
			break;
		case 3:
			msg = HIR"$N"HIR"双目精光爆射，厉声喝道："HIW"「般若巴嘛空，裂地惊天！」\n"NOR
				+ HIR"------"HIM"般若巴嘛空"HIR"------\n"NOR
				+ HIR"$N"HIR"第四掌"HIM"「般若巴嘛空」"HIR"，血色雷柱透体而入，直震$n"HIR"的$l！\n"NOR;
			hit_msg = HIR"血雷透体，"HIM"$n"HIR"闷哼着连退数步，嘴角渗血！\n"NOR;
			break;
		default:
			msg = HIY"$N"HIY"双手合十，缓缓举过头顶，天地雷云尽数收拢于掌心，大喝一声："HIR"「菠萝菠萝蜜！」\n"NOR
				+ HIY"------"HIR"菠萝菠萝蜜"HIY"------\n"NOR
				+ HIY"$N"HIY"第五掌"HIR"「菠萝菠萝蜜」"HIY"，五道天雷齐落，齐齐轰在$n"HIY"的$l！\n"NOR;
			hit_msg = HIR"天雷灭世，"HIY"$n"HIR"整个人被轰得倒飞出去，重重砸落！\n"NOR;
			break;
		}

		// 第一掌 100% 命中，第二掌 98%，第三到五掌 95%
		me->set_temp("pfm_force_hit", (i == 0) ? 100 : (i == 1) ? 98 : 95);

		damage = COMBAT_D->do_attack(
			me, target, 0, TYPE_PERFORM, msg,
			hit_msg,
			({ "头部", "胸口", "小腹", "后心" })[random(4)],
			500
		);

		if( damage <= 0 )
		{
			message_vision(
				CYN"$n"CYN"身形急闪，雷光擦着$p"CYN"的身子掠过，堪堪避开了这一掌！\n"NOR,
				me, target
			);
			continue;
		}

		// 前三掌各打掉「当前」气血/精神的 50%，与保底 1000/2000/3000 取
		// 最大值——当前值和上限一起扣（小妖一掌归零当场击杀，高血量的
		// 按 50% 一路砍）；第四掌打掉「当前」上限的一半，第五掌直接打掉
		// 99999 点气血
		old_kee = target->query("max_kee");
		old_sen = target->query("max_sen");
		if( i < 3 )
		{
			bottom = (i + 1) * 1000;

			kee_cut = target->query("kee") / 2;
			if( kee_cut < bottom ) kee_cut = bottom;
			now_v = target->query("kee") - kee_cut;
			if( now_v < 0 ) now_v = 0;
			kee_max = old_kee - kee_cut;
			if( kee_max < 1 ) kee_max = 1;
			if( now_v > kee_max ) now_v = kee_max;
			target->set("kee", now_v);
			target->set("max_kee", kee_max);
			if( target->query("eff_kee") > kee_max )
				target->set("eff_kee", kee_max);

			sen_cut = target->query("sen") / 2;
			if( sen_cut < bottom ) sen_cut = bottom;
			now_v = target->query("sen") - sen_cut;
			if( now_v < 0 ) now_v = 0;
			sen_max = old_sen - sen_cut;
			if( sen_max < 1 ) sen_max = 1;
			if( now_v > sen_max ) now_v = sen_max;
			target->set("sen", now_v);
			target->set("max_sen", sen_max);
			if( target->query("eff_sen") > sen_max )
				target->set("eff_sen", sen_max);

			// 给施展者结算：保底/五成后实际打掉多少、还剩多少
			tell_object(me, HIW"【五雷轰顶】第" + chinese_number(i + 1) + "掌命中："
				+ HIR"打掉气血 " + kee_cut + "（余 " + target->query("kee")
				+ " / " + old_kee + "）"
				+ HIW"，精神 " + sen_cut + "（余 " + target->query("sen")
				+ " / " + old_sen + "）\n"NOR);
		}
		else if( i < 4 )
		{
			// 第四掌：打掉当前气血、精神上限的一半（上限跟着砍半，当前值一并封顶）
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

			if( target->query("kee") > kee_max )
				target->set("kee", kee_max);
			if( target->query("sen") > sen_max )
				target->set("sen", sen_max);
			if( target->query("eff_kee") > kee_max )
				target->set("eff_kee", kee_max);
			if( target->query("eff_sen") > sen_max )
				target->set("eff_sen", sen_max);

			tell_object(me, HIW"【五雷轰顶】第" + chinese_number(i + 1) + "掌命中："
				+ HIR"直伤 " + damage + " 点气血"
				+ HIW"，气血上限 -" + (old_kee - kee_max) + "（余 " + kee_max + "）"
				+ HIW"，精神上限 -" + (old_sen - sen_max) + "（余 " + sen_max + "）\n"NOR);
		}
		else
		{
			// 第五掌：直接打掉 99999 点气血
			target->receive_damage("kee", 99999, me);
			tell_object(me, HIW"【五雷轰顶】第五掌命中："
				+ HIR"直伤 " + damage + " + 99999 点气血"
				+ HIW"（剩余 " + target->query("kee") + " / " + old_kee + "）\n"NOR);
		}

		// 每掌让对手 busy 一秒，无法还手
		if( target->query("kee") > 0 )
			target->start_busy(1);

		// 气血被打到 0 及以下：对象本身没有死，真正的死亡判定要等下一次
		// 心跳（kee<0 才昏迷）；而同一个心跳里 wimpy 逃跑检查更先执行，
		// 气血比例归零必触发 do_flee「落荒而逃」，逃出去 heal_up 回满血又
		// 卷土重来——不补刀的话这个对手永远杀不死。这里当场击杀：
		// NPC 走 die()（奖励按 last_damage_from 正常结算），玩家走昏迷。
		if( target->query("kee") <= 0 && living(target) )
		{
			message_vision(
				HIR"漫天雷劲贯体而入，$n"HIR"惨吼一声，直挺挺地倒了下去！\n"NOR,
				me, target
			);
			if( userp(target) )
				target->unconcious();
			else
			{
				target->die();
				target = 0;
			}
			killed = 1;
			break;
		}
	}

	// 收势：仿观音「慈光普渡」的低吟收功（当场击杀则不再收势）
	if( !killed )
	{
		message_vision("\n", me);
		message_vision(
			HIW"$N"HIW"低吟一声「阿弥陀佛」，掌心紫雷渐息，"HIM"「五雷轰顶」"HIW"五式已毕。\n"NOR,
			me
		);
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
                  第三掌 95% 命中，打掉当前气血、精神上限的一半
                  第四掌 95% 命中，打掉当前气血、精神上限的一半
                  第五掌 95% 命中，直接打掉 99999 点气血
                  每掌命中令对手 busy 1 秒
                  施展期间不受对手伤害反弹
                  只打晕，不补刀
        外功条件：
                  无（自用调试外功）
LONG;
	me->start_more(str);
	return 1;
}
