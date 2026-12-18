// finddist.c
// 天眼通测距：用房间出口做 BFS，报告目标距当前位置多少步，方便逐步逼近。
// 输出刻意不用「千里眼告诉你：...在...。」的句式，免得机器人的 find 解析器误读。
#include <ansi.h>
#include <skill.h>

inherit F_CLEAN_UP;

// 1000 步/8000 房基本覆盖全服地图：任何角落的目标都能报出步数+方位。
// 找到目标即 break，全图开销只在「测不到」的兜底场景发生；
// visited 用 mapping 哈希查找（数组 member_array 在几千房时是 O(n²)）。
#define FD_MAX_DEPTH 1000
#define FD_MAX_ROOMS 8000

string fd_room_path(object ob)
{
	string name;
	if( !objectp(ob) ) return "";
	name = base_name(ob);
	if( !name ) name = file_name(ob);
	return name;
}

int main(object me, string target)
{
	object env, ob, where, cur, next;
	string troom;
	string name;
	string *dir_used, *path_dirs;
	mapping exits;
	mapping visited;
	mixed dest;
	string *dirs;
	object *queue;
	int *depths;
	int *parents;
	string d, compass, first_dir, place;
	int front, i, steps, k, sz, dx, dy;

	env = environment(me);
	if( !env ) return 0;
	if( me->is_busy() || me->is_fighting() )
		return notify_fail("你现在正忙着呢。\n");
	if( env->query("no_fight") || env->query("no_magic") )
		return notify_fail("安全区内不能用天眼通。\n");
	if( !target ) return notify_fail("你想测谁的距离？\n");
	// 全民开放：不设等级门槛、不耗法力，刚注册的新手也能用
	if( time()<me->query_temp("find_end")+6 )
		return notify_fail("你不能频繁使用这个命令。\n");

	me->set_temp("find_end", time());
	message_vision(HIY"$N"HIY"口中念了几句咒文，眼中突然精光一闪，大喝一声“千里眼何在！”\n"NOR, me);

	ob = find_player(target);
	if( !ob ) ob = find_living(target);
	// 和 find.c 一样：任务提示把 id 首字母大写了，living name 却是小写
	if( !ob && target!=lower_case(target) ) ob = find_living(lower_case(target));
	if( !ob || ob->is_yinshen() )
		return notify_fail(HIY"千里眼掐指一算：没听说过这个人。\n"NOR);
	where = environment(ob);
	if( !where )
		return notify_fail(HIY"千里眼掐指一算：没听说过这个人。\n"NOR);
	if( present("jin gu bang", ob) )
		return notify_fail(HIY"千里眼掐指一算：那家伙带着金箍棒，说不得。\n"NOR);

	troom = fd_room_path(where);
	if( !troom )
		return notify_fail(HIY"千里眼掐指一算：说不清那人到底在哪。\n"NOR);

	visited = ([ fd_room_path(env) : 1 ]);
	queue = ({ env });
	depths = ({ 0 });
	parents = ({ -1 });
	dir_used = ({ "" });
	front = 0;
	steps = -1;
	first_dir = "";
	compass = "";
	while( front<sizeof(queue) && sizeof(queue)<FD_MAX_ROOMS )
	{
		reset_eval_cost();
		cur = queue[front];
		if( fd_room_path(cur)==troom )
		{
			steps = depths[front];
			// 沿 parent 链回溯出这一步步的方向：起始方向给「先往哪走」，
			// 全程位移给东南西北的方位，机器人可以借此缩小候选房间。
			path_dirs = ({});
			k = front;
			while( k>0 )
			{
				path_dirs += ({ dir_used[k] });
				k = parents[k];
			}
			sz = sizeof(path_dirs);
			if( sz ) first_dir = path_dirs[sz-1]; // 回溯是倒序，首步在末尾
			dx = 0;
			dy = 0;
			for(i=0;i<sz;i++)
			{
				d = path_dirs[i];
				if( strsrch(d,"south")!=-1 ) dy++;
				if( strsrch(d,"north")!=-1 ) dy--;
				if( strsrch(d,"east")!=-1 )  dx++;
				if( strsrch(d,"west")!=-1 )  dx--;
			}
			if( dx>0 && dy>0 )      compass = "东南";
			else if( dx>0 && dy<0 ) compass = "东北";
			else if( dx<0 && dy>0 ) compass = "西南";
			else if( dx<0 && dy<0 ) compass = "西北";
			else if( dx>0 )         compass = "东";
			else if( dx<0 )         compass = "西";
			else if( dy>0 )         compass = "南";
			else if( dy<0 )         compass = "北";
			break;
		}
		if( depths[front]>=FD_MAX_DEPTH )
		{
			front++;
			continue;
		}
		exits = cur->query("exits");
		if( !mapp(exits) )
		{
			front++;
			continue;
		}
		dirs = keys(exits);
		for(i=0;i<sizeof(dirs);i++)
		{
			dest = exits[dirs[i]];
			if( objectp(dest) )
				next = dest;
			else if( stringp(dest) )
			{
				// LPC 的 || 返回整数，不能拿 0/1 当房间对象用
				next = find_object(dest);
				if( !objectp(next) ) next = load_object(dest);
			}
			else
				continue;
			if( !objectp(next) ) continue;
			name = fd_room_path(next);
			if( !name || !undefinedp(visited[name]) ) continue;
			visited[name] = 1;
			queue += ({ next });
			depths += ({ depths[front]+1 });
			parents += ({ front });
			dir_used += ({ dirs[i] });
		}
		front++;
	}

	name = (string)ob->name() + "(" + geteuid(ob) + ")";
	place = MISC_D->find_place(where);
	if( steps<0 )
		// 超出测距范围（BFS 50步/1600房）也把妖怪所在的大致位置报出来：
		// 只回「太远了」连在哪里都不说，玩家和机器人只能瞎猜区域干转
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"太远了，算不出步数，"
			HIY"不过大致在"+place+HIY"一带。\n"NOR);
	else if( !compass )
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"距你 "+steps+" 步，位于"
			+place+HIY"，就在身边。\n"NOR);
	else
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"距你 "+steps+" 步，位于"
			+place+HIY"，在你"+compass+HIY"方（先往 "+first_dir+HIY"）。\n"NOR);
	return 1;
}

int help(object me)
{
	write(@HELP
指令格式 : finddist <某人>

天眼通测距：告诉你目标距当前位置多少步（按房间出口计算），
以及大致方位（东南西北）和第一步该往哪个方向走，方便一步步逼近。
全民开放：不限等级、不耗法力，和 find 共用 6 秒冷却。
HELP
	);
	return 1;
}
