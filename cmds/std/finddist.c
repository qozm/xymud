// finddist.c
// 天眼通测距：用房间出口做 BFS，报告目标距当前位置多少步，方便逐步逼近。
// 输出刻意不用「千里眼告诉你：...在...。」的句式，免得机器人的 find 解析器误读。
#include <ansi.h>
#include <skill.h>

inherit F_CLEAN_UP;

#define FD_MAX_DEPTH 50
#define FD_MAX_ROOMS 1600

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
	string *visited;
	object *queue;
	int *depths;
	int *parents;
	string *dir_used, *path_dirs;
	mapping exits;
	mixed dest;
	string *dirs;
	string d, compass, first_dir, place;
	int front, i, steps, k, sz, dx, dy;

	env = environment(me);
	if( !env ) return 0;
	if( me->is_busy() || me->is_fighting() )
		return notify_fail("你现在正忙着呢。\n");
	if( env->query("no_fight") || env->query("no_magic") )
		return notify_fail("安全区内不能用天眼通。\n");
	if( !target ) return notify_fail("你想测谁的距离？\n");
	if( me->query_level()<40 )
		return notify_fail("此功能40级后开放。\n");
	if( me->query("mana")<50 )
		return notify_fail("你的法力不够了。\n");
	if( time()<me->query_temp("find_end")+6 )
		return notify_fail("你不能频繁使用这个命令。\n");

	me->set_temp("find_end", time());
	me->add("mana", -50);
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

	visited = ({ fd_room_path(env) });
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
			if( !name || member_array(name, visited)!=-1 ) continue;
			visited += ({ name });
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
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"太远了，算不出步数。\n"NOR);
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
40 级后开放，每次消耗 50 点法力，和 find 共用冷却。
HELP
	);
	return 1;
}
