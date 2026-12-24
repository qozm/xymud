// 五雷轰顶：蜀山穿云掌的自用外功
// 无等级/门派/内力/冷却限制，连发五掌；
// 前两掌 100% 命中，各打掉「当前」气血/精神的 50%，与保底 1000/2000
// 取最大值（当前值和上限一起扣，小妖一掌归零）；
// 第三、四掌只打气血不打精神（同样五成/保底 3000/4000）；
// 第五掌 99% 命中直接打掉 99999 点气血，
// 每掌命中并 busy 对手 1 秒；
// 五掌在同一命令里同步打完，中间不因对手没血而中断——全部五掌都会
// 发出来，打晕判定在五掌全部打完后统一进行：
// 五掌打完若对手气血归零，一律打晕（昏迷），绝不击杀——
// 玩家走系统昏迷；NPC 内联打晕（不能调 unconcious()：不少任务妖怪
// 把它覆写成 unconcious(){die();}，隐雾山的山妖/妖精/妖王都是，
// 一晕就死），挂 disabled 标记让战斗引擎把对手当「非活物」，
// 三十到一百多秒后自动醒转。
#include <ansi.h>
#include <combat.h>
inherit SSERVER;

int perform(object me, object target)
{
	string msg, hit_msg;
	int i, damage, kee_max, sen_max, old_kee, old_sen;
	int bottom, kee_cut, sen_cut, now_v;

	if( !target ) target = offensive_target(me);
	// 2026-12-19：被妖怪偷袭/刚开打的瞬间经常施展失败（报「没有这种功能」）。
	// 原因：combatd::fight() 里 NPC 掷中 guard 分支时只报
	// 「XX正盯着你的一举一动，随时准备发动攻势」，此时 NPC 在盯人但
	// 还没真正出手——victim->fight_ob(me) 没被调用，玩家自己的 enemy
	// 列表是空的，offensive_target(me) 返回 0，直接走到
	// 「你要对谁施展」失败分支；perform.c 又往下走普通外功分支，
	// 最终报出误导性的「你所使用的外功中没有这种功能」。
	// 作弊技能要求随时可用：自己列表里没目标时，扫一遍房间找
	// 正在攻击我的活物，主动 fight_ob 应战（对方 kill_ob 过我，
	// 它的列表里有我，is_fighting(me) 能找到），再继续五掌流程。
	if( !target )
	{
		object ob;
		if( environment(me) )
			ob = first_inventory(environment(me));
		while( ob )
		{
			if( ob != me && living(ob) && ob->is_character()
			 && !ob->is_corpse() && ob->is_fighting(me) )
			{
				target = ob;
				break;
			}
			ob = next_inventory(ob);
		}
		if( target )
			me->fight_ob(target);	// 主动应战，把对方挂进自己的 enemy 列表
	}
	if( !target || !target->is_character()
	 || target->is_corpse()
	 || target == me
	 || !me->is_fighting(target) )
		return notify_fail("你要对谁施展「五雷轰顶」？\n");

	// 2026-12-19：白雷主题重做。原因：白色文字的武功看起来最厉害，
	// 以白色为主；13:01 反馈全粗体太满，改为普通白(WHT)做描述文字，
	// 只有重点用粗体亮白(HIW)：真言/掌名徽章(红底白字 HBRED+HIW)/命中要点/
	// 伤害数字/打晕瞬间；第五掌(灭世雷)名号与天雷灭世加闪烁(FLA)
	msg = WHT"\n"
		"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n"NOR
		+ WHT"$N"WHT"垂眉凝神，掌心白雷盘绕成轮，低诵真言："HIW"「雷部诸神，听我号令」"WHT"！\n"NOR
		+ WHT"$N"WHT"双掌一翻，漫天雷云倏然压顶，沉声喝道："HBRED HIW" 五 雷 轰 顶 "NOR WHT"！\n"NOR
		+ WHT"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n"NOR;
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
			msg = WHT"$N"WHT"袍袖一展，朗声念道："HIW"「大威天龙，万邪俯首！」\n"NOR
				+ WHT"══════════" HBRED HIW" 第一掌 · 大威天龙 "NOR WHT"══════════\n"NOR
				+ WHT"$N"WHT"第一掌拍出，金光掌影挟着滚滚雷音直取$n的$l！\n"NOR;
			hit_msg = HIW"雷光炸裂！"NOR WHT"$n被雷劲震得气血翻腾，闷哼一声！\n"NOR;
			break;
		case 1:
			msg = WHT"$N"WHT"掐诀中线，疾喝："HIW"「大雷法咒，逐影追风！」\n"NOR
				+ WHT"══════════" HBRED HIW" 第二掌 · 大雷法咒 "NOR WHT"══════════\n"NOR
				+ WHT"$N"WHT"第二掌推出，掌风如电，千百道白雷齐取$n的$l！\n"NOR;
			hit_msg = HIW"电蛇缠体！"NOR WHT"$n浑身麻痹，骨节噼啪作响！\n"NOR;
			break;
		case 2:
			msg = WHT"$N"WHT"掌心翻转，白雾升腾，诵道："HIW"「般若诸佛，雷音灌顶！」\n"NOR
				+ WHT"══════════" HBRED HIW" 第三掌 · 般若诸佛 "NOR WHT"══════════\n"NOR
				+ WHT"$N"WHT"第三掌拍落，一道天雷自云中垂落，狠狠轰向$n的$l！\n"NOR;
			hit_msg = HIW"白雷贯顶！"NOR WHT"$n头顶青烟直冒，摇摇欲坠！\n"NOR;
			break;
		case 3:
			msg = WHT"$N"WHT"双目精光爆射，厉声喝道："HIW"「般若巴嘛空，裂地惊天！」\n"NOR
				+ WHT"══════════" HBRED HIW" 第四掌 · 般若巴嘛空 "NOR WHT"══════════\n"NOR
				+ WHT"$N"WHT"第四掌拍出，白雷如柱透体而入，直震$n的$l！\n"NOR;
			hit_msg = HIW"雷劲透体！"NOR WHT"$n闷哼着连退数步，嘴角渗血！\n"NOR;
			break;
		default:
			msg = WHT"$N"WHT"双手合十，缓缓举过头顶，天地雷云尽数收拢于掌心，大喝一声："HIW"「菠萝菠萝蜜！」\n"NOR
				+ WHT"══════════" FLA HBRED HIW" 第五掌 · 菠萝菠萝蜜 "NOR WHT"══════════\n"NOR
				+ WHT"$N"WHT"第五掌拍落，五道天雷齐落，齐齐轰在$n的$l！\n"NOR;
			hit_msg = FLA HIW"天雷灭世！"NOR WHT"$n整个人被轰得倒飞出去，重重砸落！\n"NOR;
			break;
		}

		// 前三掌 100% 命中，第四、五掌 99%
		me->set_temp("pfm_force_hit", (i < 3) ? 100 : 99);

		damage = COMBAT_D->do_attack(
			me, target, 0, TYPE_PERFORM, msg,
			hit_msg,
			({ "头部", "胸口", "小腹", "后心" })[random(4)],
			500
		);

		if( damage <= 0 )
		{
			message_vision(
				WHT"$n"WHT"身形急闪，白雷擦着$p"WHT"的身子掠过，堪堪避开了这一掌！\n"NOR,
				me, target
			);
			continue;
		}

		// 前两掌各打掉「当前」气血/精神的 50%，与保底 1000/2000 取最大值
		// ——当前值和上限一起扣；第三、四掌只打气血不打精神；第五掌直接
		// 打掉 99999 点气血
		old_kee = target->query("max_kee");
		old_sen = target->query("max_sen");
		if( i < 4 )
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

			if( i < 2 )
			{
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
			}
			else	sen_cut = 0;

			// 给施展者结算：保底/五成后实际打掉多少、还剩多少
			// （第三、四掌不打精神，只报气血）；标题与数字粗体，描述普通白
			tell_object(me, HIW"【五雷轰顶】第" + chinese_number(i + 1) + "掌命中："NOR
				+ WHT"打掉气血 " + HIW + kee_cut + "（余 " + target->query("kee")
				+ " / " + old_kee + "）" + NOR
				+ (sen_cut > 0
					? WHT"，精神 " + HIW + sen_cut + "（余 " + target->query("sen")
					  + " / " + old_sen + "）" + NOR
					: "")
				+ "\n"NOR);
		}
		else
		{
			// 第五掌：直接打掉 99999 点气血
			target->receive_damage("kee", 99999, me);
			tell_object(me, FLA HIW"【五雷轰顶】第五掌命中："NOR
				+ WHT"直伤 " + HIW + damage + " + " + 99999 + " 点气血"NOR
				+ WHT"（剩余 " + HIW + target->query("kee") + " / " + old_kee
				+ "）\n"NOR);
		}

		// 每掌让对手 busy 无法还手。注意 start_busy 是覆盖不是累加
		// （busy = new_busy），五掌又在同一命令里同步打完，每掌都传 1 的
		// 话最终只锁 1 拍——这里逐掌抬到 1/2/3/4/5 拍，五掌全中锁满五拍，
		// 期间妖怪心跳走不到 wimpy 逃跑分支（heart_beat 里 is_busy 直接
		// return），想跑也跑不掉。
		target->start_busy(i + 1);
	}

	// 只打晕不打死：五掌打完后对手气血归零，一律打晕（昏迷），绝不击杀。
	// 玩家直接走系统昏迷（user.c 没有覆写 unconcious）。
	// NPC 不能直接调 target->unconcious()——不少任务妖怪把它覆写成
	// unconcious(){die();}（隐雾山的山妖/妖精/妖王都是），一晕就死；
	// disable_player 又有 euid 保护（只认 ROOT_UID 和对象自己），外部
	// 调不动。所以对 NPC 内联做一次「打晕」，绕开对象自己的实现：
	//   - temp 标记 disabled：simul_efun 的 living() 对 disabled 的对象
	//     返回 0，战斗引擎视其为非活物，它打不了人，别人也打不了它
	//     （隐雾山的法简正是靠 query_temp("disabled") 判断小妖是否被
	//     打晕来让它现原形的）；
	//   - disable_type 挂上「昏迷不醒」，look 出来带昏迷字样；
	//   - kee/sen 归零：心跳只在 <0 时才触发昏迷/死亡判定，0 不会被
	//     系统补刀；
	//   - busy 锁满昏迷时长（三十到一百多秒），到点由 wake_up 解除。
	// 同时把我这边的敌人列表摘掉，免得普通攻击跟着把晕着的对手打死。
	if( target && living(target) && target->query("kee") <= 0 )
	{
		int con, t;
		message_vision(
			HIW"漫天白雷贯体而入，"NOR WHT"$n"WHT"惨吼一声，双目翻白，一头栽倒昏了过去！\n"NOR,
			me, target
		);
		if( userp(target) )
		{
			target->unconcious();
		}
		else if( target->query("dntg_wang") )
		{
			// 十殿阎王以“投降”代替死亡，五雷打晕即触发其 die() 让出线索
			target->unconcious();
		}
		else
		{
			me->remove_enemy(target);
			target->remove_all_enemy();
			target->set("disable_type", " <昏迷不醒>");
			target->set_temp("disabled", 1);
			target->set("kee", 0);
			target->set("sen", 0);
			con = 100 - target->query("con");
			if( con < 1 ) con = 1;
			t = random(con) + 30;
			target->start_busy(t);
			call_out("wake_up", t, target);
		}
	}

	// 收势：白雷渐息，余韵收功（描述普通白，掌名徽章粗体）
	message_vision("\n", me);
	message_vision(
		WHT"$N"WHT"低吟一声「阿弥陀佛」，掌心白雷渐息，"HBRED HIW" 五雷轰顶 "NOR WHT"五式已毕。\n"NOR,
		me
	);

	me->delete_temp("pfm_msg");
	me->delete_temp("pfm_force_hit");
	me->delete_temp("pfm_no_re_damage");
	return 1;
}

// 打晕醒转：到点解除昏迷标记和 busy。若对象中途被人打死（destruct
// 掉）或已离开游戏，objectp 检查直接跳过，不做任何事。
void wake_up(object target)
{
	if( !objectp(target) ) return;
	target->delete_temp("disabled");
	target->delete("disable_type");
	target->stop_busy();
	message_vision(
		HIY"$N身子动了动，口中呻吟了几声，悠悠醒转，一骨碌爬了起来。\n"NOR,
		target
	);
}

int help(object me)
{
	string str;
	if( !me ) return 0;
	str = @LONG
        外功名称：五雷轰顶
        外功所属：穿云掌
        外功效果：连发五掌，五掌必定全部发出，中途不因对手没血而中断
                  第一掌 100% 命中，打掉对手一半气血、精神上限
                  第二掌 100% 命中，再打掉剩余一半的气血、精神上限
                  第三掌 99% 命中，只打气血：打掉当前气血上限的一半
                  第四掌 99% 命中，只打气血：打掉当前气血上限的一半
                  第五掌 99% 命中，直接打掉 99999 点气血
                  每掌命中令对手 busy 1 秒
                  五掌打完后若对手气血归零：一律打晕（昏迷），绝不打死
                  昏迷的对手约三十到一百多秒后自动醒转
                  施展期间不受对手伤害反弹
        外功条件：
                  无（自用调试外功）
LONG;
	me->start_more(str);
	return 1;
}
