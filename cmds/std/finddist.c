// finddist.c
// 天眼通测距：用房间出口做 BFS，报告目标距当前位置多少步，方便逐步逼近。
// 输出刻意不用「千里眼告诉你：...在...。」的句式，免得机器人的 find 解析器误读。
//
// 性能：BFS 绝不 load_object 现场编译冷房间（那样千里眼要好几秒才回话，
// 还会把整个驱动卡住）。出口一律问 tianyand 缓存 daemon：
// 已加载的房间用实时出口，未加载的用缓存；没缓存的房间记入后台补缓存
// 队列，千里眼先把「太远了+大致位置」秒回，后台补完后下一次提问就有步数。
// 隐藏通路（潜水 dive、跳涧 jump 等 add_action 的动作边）由 tianyand 的
// 动作边表补进出口表，所以潭里/洞里的目标也能算出步数与首步方向。
#include <ansi.h>

inherit F_CLEAN_UP;

// 1000 步/8000 房基本覆盖全服地图：任何角落的目标都能报出步数+方位。
// 纯字符串 BFS（mapping 哈希查找），开销毫秒级，不用再设保守上限。
#define FD_MAX_DEPTH 1000
#define FD_MAX_ROOMS 8000

#define TIAN_D "/adm/daemons/tianyand"

string fd_room_path(object ob)
{
	string name;
	if( !objectp(ob) ) return "";
	name = base_name(ob);
	if( !name ) name = file_name(ob);
	return name;
}

// 剥掉克隆号后缀，和缓存 daemon 的键保持一致
string fd_norm(string p)
{
	int idx;

	if( !p || p == "" ) return "";
	idx = strsrch(p, "#");
	if( idx > 0 ) p = p[0..idx-1];
	return p;
}

// 首步方向的中文注解：动作边（dive/jump…）不是普通出口，标一下更直观。
// 机器人解析的仍是英文原词（先往 dive），注解只给人看。
string fd_dir_label(string d)
{
	if( !d ) return "";
	if( d=="dive" )  return "dive（潜水）";
	if( d=="jump" )  return "jump（跳）";
	if( d=="swim" )  return "swim（游）";
	if( d=="climb" ) return "climb（攀）";
	if( d=="knock" ) return "knock（敲）";
	if( d=="jump bridge" ) return "jump bridge（跳桥）";
	if( d=="open guancai" ) return "open guancai（开棺）";
	return d;
}

int main(object me, string target)
{
	object env, ob, where, td;
	string troom;
	string name;
	string cur_path, next_path;
	string *dir_used;
	mapping exits;
	mapping visited;
	mixed dest;
	string *dirs, *path_dirs, *miss;
	string *queue;
	int *depths;
	int *parents;
	string d, compass, first_dir, place, target_id;
	int front, i, steps, k, sz, dx, dy;

	env = environment(me);
	if( !env ) return 0;
	// 战斗中/busy 也可用：测距是纯字符串 BFS，不加载房间、不占战斗回合
	// 2026-12-19：安全区也不再拒绝。天眼通测距只是读地图算步数，不施法、
	// 不耗蓝、不产生战斗效果；机器人常驻南城客栈补给，安全区拒绝会让它在
	// 「走一步→finddist→再走一步」的逼近状态机里每秒重发同一条命令，
	// 触发卡住检测反复 look/hp 重置。全民开放就彻底取消场景门槛。
	if( !target ) return notify_fail("你想测谁的距离？\n");
	// 全民开放：不设等级门槛、不耗法力、无冷却，随时可用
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

	td = find_object(TIAN_D);
	if( !objectp(td) ) td = load_object(TIAN_D);
	if( !objectp(td) )
		return notify_fail(HIY"千里眼掐指一算：天机混乱，算不出来。\n"NOR);

	visited = ([ fd_room_path(env) : 1 ]);
	queue = ({ fd_room_path(env) });
	depths = ({ 0 });
	parents = ({ -1 });
	dir_used = ({ "" });
	miss = ({});
	front = 0;
	steps = -1;
	first_dir = "";
	compass = "";
	while( front<sizeof(queue) && sizeof(queue)<FD_MAX_ROOMS )
	{
		reset_eval_cost();
		cur_path = queue[front];
		if( cur_path==troom )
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
		exits = td->query_exits(cur_path);
		if( !mapp(exits) )
		{
			// 没加载也没缓存：交给后台补缓存，下次提问就能走通
			miss += ({ cur_path });
			front++;
			continue;
		}
		dirs = keys(exits);
		for(i=0;i<sizeof(dirs);i++)
		{
			dest = exits[dirs[i]];
			if( objectp(dest) )
				next_path = fd_room_path(dest);
			else if( stringp(dest) )
				next_path = dest;
			else
				continue;
			next_path = fd_norm(next_path);
			if( !next_path || !undefinedp(visited[next_path]) ) continue;
			visited[next_path] = 1;
			queue += ({ next_path });
			depths += ({ depths[front]+1 });
			parents += ({ front });
			dir_used += ({ dirs[i] });
		}
		front++;
	}

	// 补缓存任务交给后台分批加载：不阻塞本次回话，也只补 BFS 前沿
	// 撞到的房间（数量有限），不会满地图乱加载
	if( sizeof(miss) )
		td->request_fill(miss);

	// 显示 finddist 认得的目标 id（如 rizhi jing），而不是克隆对象的 euid
	// （任务妖 euid 常是召唤者玩家 id qozms，看起来像日雉精(qozms)）。
	target_id = (string)ob->query("id");
	if( !target_id || target_id=="" )
		target_id = geteuid(ob);
	name = (string)ob->name() + "(" + target_id + ")";
	place = MISC_D->find_place(where);
	if( steps<0 )
		// 走不通（真太远，或沿途房间还没缓存，后台补完下次就通了）也把
		// 妖怪所在的大致位置报出来：玩家和机器人不至于瞎猜区域干转
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"太远了，算不出步数，"
			HIY"不过大致在"+place+HIY"一带。\n"NOR);
	else if( !compass )
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"距你 "+steps+" 步，位于"
			+place+HIY"，就在身边。\n"NOR);
	else
		tell_object(me, HIY"千里眼掐指一算："+name+HIY"距你 "+steps+" 步，位于"
			+place+HIY"，在你"+compass+HIY"方（先往 "+fd_dir_label(first_dir)+HIY"）。\n"NOR);
	return 1;
}

int help(object me)
{
	write(@HELP
指令格式 : finddist <某人>

天眼通测距：告诉你目标距当前位置多少步（按房间出口计算），
以及大致方位（东南西北）和第一步该往哪个方向走，方便一步步逼近。
全民开放：不限等级、不耗法力、无冷却，随时可用。
远处的区域千里眼需要先「踩点」记路：第一次问可能只报大致位置，
稍等几秒再问一次就有精确步数了。
潭里、洞里、地府这类隐藏通路（潜水、跳涧、敲小庙门、跳泾水桥、开棺）也算步数，
首步会报「先往 dive」之类。
HELP
	);
	return 1;
}
