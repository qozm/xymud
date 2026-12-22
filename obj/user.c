// user.c
// #pragma save_binary

#include <origin.h>
#include <user.h>
#include <command.h>
#include <ansi.h>

inherit CHARACTER;
inherit F_AUTOLOAD;
inherit F_SAVE;
inherit F_BACKUP;
inherit F_ENCODING;

nosave int last_age_set;

mapping xy_job;
mapping xy_job_level;

//升级设置
mapping Last_level_up;

void create()
{
	::create();
	set_name("使用者物件", ({ "user object", "user", "object" }) );
	if( !xy_job ) xy_job = ([ ]);
	if( !Last_level_up ) Last_level_up = ([ ]);
}

varargs void remove_level_up(int v) //巫师测试用
{
	if( !v || v>5 )
	{
		Last_level_up = ([]);
		return;
	}
	switch(v)
	{
		case 1 :
			if( !undefinedp(Last_level_up["a"]) )
				map_delete(Last_level_up,"a");
			return;
		case 2 :
			if( !undefinedp(Last_level_up["b"]) )
				map_delete(Last_level_up,"b");
			return;
		case 3 :
			if( !undefinedp(Last_level_up["c"]) )
				map_delete(Last_level_up,"c");
			return;
		case 4 :
			if( !undefinedp(Last_level_up["d"]) )
				map_delete(Last_level_up,"d");
			return;
		default :
			if( !undefinedp(Last_level_up["e"]) )
				map_delete(Last_level_up,"e");
			return;
	}
}

void terminal_type(string term_type)
{
	set_temp("terminal_type", term_type);
	message("system", "终端机型态设定为 " + term_type + "。\n", this_object());
}

void reset()
{
	if( (int)query("potential") - (int)query("learned_points") < 10 )
		add("potential", 1);
	if( (int)query("thief") > 0 )
		add("thief", -1 );
}

string query_save_file()
{
	string id;
	id = query("id", 1);
	if( !id ) id = geteuid();
	if( !id ) id = getuid();
	if( !stringp(id) ) return 0;
	return sprintf(DATA_DIR "user/%c/%s", id[0], id);
}

int save(int raw)
{
	int res;

	if(!raw) save_autoload();
	res = ::save();
	if(!raw) clean_up_autoload();		// To save memory
	return res;
}

int backup()
{
	int res;
	save_autoload();
	res = ::backup();
	clean_up_autoload();		// To save memory
	return res;
}

void update_age()
{
        int newtime, life;

    	if(environment()&&environment()->query("no_time"))
    	{
        	last_age_set = time();
        	return;
    	}
	if( !last_age_set ) last_age_set = time();
	add("mud_age", time() - last_age_set);
	last_age_set = time();
	set("age", 14 + (int)query("age_modify")/86400 + (int)query("mud_age")/ 86400);
    	if((int)query("mud_age")%86400 < 10 && query("age") > query("last_birthday_ask") )
	{
    		if(query("age")<16)
    			return;
		message("chat",HIY"【小雨西游】生辰精灵：祝贺"HIR+this_object()->query("name")+HIY"生日快乐！\n"NOR,users());
        	tell_object(this_object(),HIG"祝你生日快乐！恭喜你将获得特别的生日礼物。\n"NOR);
        	tell_object(this_object(),"去精灵楼找生辰精灵要生日礼物去吧。\n");
        	this_object()->set("birthday_ask",1);
        	this_object()->set("last_birthday_ask",query("age"));
	}
//寿元
	life = this_object()->query_life();
	if( life==-1 )
		return;
	if( !query("life/init_life_time") )
	{
         	set("life/life_time",life);
         	set("life/init_life_time",life);
        }
        else if( query("life/init_life_time")>=life )
        	;
        else
	{
		newtime = life-query("life/init_life_time");
		set("life/init_life_time",life);
		add("life/life_time",newtime);
        }
}

void setup()
{

	update_age();

	::setup();
	restore_autoload();
}

private void user_dump(int type)
{

	switch(type)
	{
		case DUMP_NET_DEAD:
			tell_room( environment(), query("name") + "断线超过"+ chinese_number(NET_DEAD_TIMEOUT/60)+ "分钟，自动退出这个世界。\n");
			QUIT_CMD->main(this_object(),"",1);
			break;
		case DUMP_IDLE:
      			if(!wizardp(this_object()) && environment(this_object())->query("short")!="发呆室" )
      			{
				tell_object( this_object(), "对不起，您已经发呆超过 " + IDLE_TIMEOUT/60 + " 分钟了，请下次再来。\n");
				tell_room( environment(), "一阵风吹来，将发呆中的" + query("name")+ "化为一堆飞灰，消失了。\n", ({this_object()}));
				QUIT_CMD->main(this_object(),"",1);
				return;
                      	}
	              	break;
		default: return;
	}
}

private void net_dead()
{
	object link_ob;

	if( objectp(link_ob = query_temp("link_ob")) )
	{
		if(!link_ob->is_character())
		{
	    		link_ob->set("last_on", time());
	    		link_ob->set("last_from", query_ip_number(this_object()));
	    		link_ob->save();
	  	}
        }
	if( userp(this_object()) )
		CHANNEL_D->do_channel(this_object(), "sys", "断线了。",0,1);

	set_temp("netdead_ip", query_ip_number(this_object()));
	remove_call_out("do_net_dead");
    	call_out("do_net_dead",15);
}

private void do_net_dead()
{
	object link_ob;

	if(!this_object())
		return;
	if(interactive(this_object()))
		return;
	set_heart_beat(0);
	if( objectp(link_ob = query_temp("link_ob")) )
		destruct(link_ob);
	add_netdead_enemy();
	remove_all_enemy();
	set_temp("netdead", 1);
	if( userp(this_object()) )
	{
		call_out("user_dump", NET_DEAD_TIMEOUT, DUMP_NET_DEAD);
		if( !this_object()->query("env/invisibility") && !this_object()->is_yinshen() )
			tell_room(environment(), query("name") + "断线了。\n", this_object());
	    	CHANNEL_D->do_channel(this_object(), "sys", "断线了。");
	}
	else 	QUIT_CMD->main(this_object(),"",1);
}

// reconnect: called by the LOGIN_D when a netdead player reconnects.
void reconnect()
{
	set_heart_beat(1);
	set_temp("netdead",0);
	remove_netdead_enemy();
	remove_call_out("user_dump");
	remove_call_out("do_net_dead");
	tell_object(this_object(), "重新连线完毕。\n");
}

void gift_lose()
{
	int i,lvl;
	int gin,effgin,maxgin;
	string *gifts;
	mapping old,prop = ([
		"str" : "膂力",	"cor" : "胆识",
		"int" : "悟性",	"spi" : "灵性",
		"cps" : "定力",	"per" : "魅力",
		"con" : "根骨",	"kar" : "福缘",
	]);
	if( !Last_level_up ) Last_level_up = ([ ]);
	lvl = this_object()->query_level();
	if( lvl<40 )
	{
		if( undefinedp(Last_level_up["a"]) )
			return;
		else
		{
			if( undefinedp(Last_level_up["a"][lvl]) )
				return;
			else	old = Last_level_up["a"][lvl];
		}
	}
	else if( lvl<80 )
	{
		if( undefinedp(Last_level_up["b"]) )
			return;
		else
		{
			if( undefinedp(Last_level_up["b"][lvl]) )
				return;
			else	old = Last_level_up["b"][lvl];
		}
	}
	else if( lvl<120 )
	{
		if( undefinedp(Last_level_up["c"]) )
			return;
		else
		{
			if( undefinedp(Last_level_up["c"][lvl]) )
				return;
			else	old = Last_level_up["c"][lvl];
		}
	}
	else if( lvl<160 )
	{
		if( undefinedp(Last_level_up["d"]) )
			return;
		else
		{
			if( undefinedp(Last_level_up["d"][lvl]) )
				return;
			else	old = Last_level_up["d"][lvl];
		}
	}
	else
	{
		if( undefinedp(Last_level_up["e"]) )
			return;
		else
		{
			if( undefinedp(Last_level_up["e"][lvl]) )
				return;
			else	old = Last_level_up["e"][lvl];
		}
	}
	if( !old || !mapp(old) )
		return;
	gifts = keys(old);
	if( !gifts || !arrayp(gifts) || sizeof(gifts)<1 )
		return;

	for(i=0;i<sizeof(gifts);i++)
	{
		if( old[gifts[i]]>0 )
		{
			this_object()->add(gifts[i],-old[gifts[i]]);
			if( !undefinedp(prop[gifts[i]]) )
				tell_object(this_object(),HIY"【系统】你的〖 "HIG+prop[gifts[i]]+HIY" 〗减少了 "HIR+(old[gifts[i]])+HIY" 点。\n"NOR);
		}
	}

	maxgin = this_object()->query("max_gin");
	effgin = this_object()->query("eff_gin");
	gin = this_object()->query("gin");
	gin = effgin-gin;
	effgin = maxgin-effgin;

	this_object()->add("max_gin",-10);
	this_object()->set("eff_gin",this_object()->query("max_gin")-effgin);
	this_object()->set("gin",this_object()->query("eff_gin")-gin);
	tell_object(this_object(),HIY"【系统】你的〖 "HIG"活力"HIY" 〗减少了 "HIR+10+HIY" 点。\n"NOR);
}

varargs int reward_gift(int v)
{
	int *rewards,i,k,lvl,newf=0;
	int gin,effgin,maxgin;
	string fam,*gifts;
	mapping m_gift,prop;
	object me = this_object();
	if( !living(me) || !interactive(me) || !environment(me) )
		return 0;
	if( !v || v<=0 )
		v = 1;
	gifts = ({"str","cor","int","spi","cps","per","con","kar",});
	prop = ([
		"str" : "膂力",	"cor" : "胆识",
		"int" : "悟性",	"spi" : "灵性",
		"cps" : "定力",	"per" : "魅力",
		"con" : "根骨",	"kar" : "福缘",
	]);
	if( !Last_level_up ) Last_level_up = ([ ]);
	lvl = me->query_level()+1;
	if( lvl<40 )
	{
		if( undefinedp(Last_level_up["a"]) )
		{
			newf = 1;
			Last_level_up["a"] = ([ lvl : ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]),]);
		}
		else
		{
			if( undefinedp(Last_level_up["a"][lvl]) )
			{
				newf = 1;
				Last_level_up["a"][lvl] = ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]);
			}
			else	m_gift = Last_level_up["a"][lvl];
		}
	}
	else if( lvl<80 )
	{
		if( undefinedp(Last_level_up["b"]) )
		{
			newf = 1;
			Last_level_up["b"] = ([ lvl : ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]),]);
		}
		else
		{
			if( undefinedp(Last_level_up["b"][lvl]) )
			{
				newf = 1;
				Last_level_up["b"][lvl] = ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]);
			}
			else	m_gift = Last_level_up["b"][lvl];
		}
	}
	else if( lvl<120 )
	{
		if( undefinedp(Last_level_up["c"]) )
		{
			newf = 1;
			Last_level_up["c"] = ([ lvl : ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]),]);
		}
		else
		{
			if( undefinedp(Last_level_up["c"][lvl]) )
			{
				newf = 1;
				Last_level_up["c"][lvl] = ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]);
			}
			else	m_gift = Last_level_up["c"][lvl];
		}
	}
	else if( lvl<160 )
	{
		if( undefinedp(Last_level_up["d"]) )
		{
			newf = 1;
			Last_level_up["d"] = ([ lvl : ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]),]);
		}
		else
		{
			if( undefinedp(Last_level_up["d"][lvl]) )
			{
				newf = 1;
				Last_level_up["d"][lvl] = ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]);
			}
			else	m_gift = Last_level_up["d"][lvl];
		}
	}
	else
	{
		if( undefinedp(Last_level_up["e"]) )
		{
			newf = 1;
			Last_level_up["e"] = ([ lvl : ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]),]);
		}
		else
		{
			if( undefinedp(Last_level_up["e"][lvl]) )
			{
				newf = 1;
				Last_level_up["e"][lvl] = ([ "str" : 0,"cor" : 0,"int" : 0,"spi" : 0,"cps" : 0, "per" : 0, "con" : 0, "kar" : 0,]);
			}
			else	m_gift = Last_level_up["e"][lvl];
		}
	}
	if( newf!=1 )
	{
		gifts = keys(m_gift);
		if( gifts && arrayp(gifts) && sizeof(gifts)>0 )
		{
			for(i=0;i<sizeof(gifts);i++)
			{
				if( m_gift[gifts[i]]>0 )
				{
					me->add(gifts[i],m_gift[gifts[i]]);
					if( !undefinedp(prop[gifts[i]]) )
						tell_object(this_object(),HIY"【系统】你的〖 "HIG+prop[gifts[i]]+HIY" 〗增加了 "HIR+(m_gift[gifts[i]])+HIY" 点。\n"NOR);
				}
			}
			maxgin = this_object()->query("max_gin");
			effgin = this_object()->query("eff_gin");
			gin = this_object()->query("gin");
			gin = effgin-gin;
			effgin = maxgin-effgin;
			me->add("max_gin",10);
			me->set("eff_gin",me->query("max_gin"));
			me->set("gin",me->query("eff_gin")-gin);
			tell_object(this_object(),HIY"【系统】你的〖 "HIG"活力"HIY" 〗增加了 "HIR+10+HIY" 点。\n"NOR);
			return 1;
		}
	}

	m_gift= ([
		"将军府"	: ({1,1,1,1,1,0,2,0,}),
		"月宫"		: ({1,1,1,2,1,0,1,0,}),
		"南海普陀山"	: ({1,1,1,2,2,0,1,0,}),
		"阎罗地府"	: ({1,1,1,1,2,0,1,0,}),
		"方寸山三星洞"  : ({2,1,1,1,1,0,2,0,}),
		"大雪山"	: ({1,2,1,1,2,0,1,0,}),
		"五庄观"	: ({1,1,2,2,1,0,1,0,}),
		"龙宫"		: ({2,2,1,1,1,0,1,0,}),
		"火云洞"	: ({2,1,2,1,1,0,1,0,}),
		"陷空山无底洞"	: ({2,2,1,1,1,0,1,0,}),
		"蜀山派"	: ({1,2,1,1,1,0,2,0,}),
		"盘丝洞"	: ({1,1,2,1,1,0,1,0,}),
		"百花谷"	: ({1,1,1,1,2,0,1,0,}),
		"散仙派"	: ({1,1,1,2,2,0,1,0,}),
		"百姓"		: ({1,1,1,1,1,0,1,0,}),
	]);
	if( !fam=me->query("family/family_name") )
		rewards = m_gift["百姓"];
	else if( undefinedp(m_gift[fam]) )
		rewards = m_gift["百姓"];
	else	rewards = m_gift[fam];

	for(i=0;i<sizeof(gifts);i++)
	{
		if( rewards[i]*v>0 )
		{
			k = random(rewards[i]*v+1);
			if( k>0 )
			{
				me->add(gifts[i],k);
				if( lvl<40 )
					Last_level_up["a"][lvl][gifts[i]]+=k;
				else if( lvl<80 )
					Last_level_up["b"][lvl][gifts[i]]+=k;
				else if( lvl<120 )
					Last_level_up["c"][lvl][gifts[i]]+=k;
				else if( lvl<160 )
					Last_level_up["d"][lvl][gifts[i]]+=k;
				else	Last_level_up["e"][lvl][gifts[i]]+=k;
				tell_object(this_object(),HIY"【系统】你的〖 "HIG+prop[gifts[i]]+HIY" 〗增加了 "HIR+(k)+HIY" 点。\n"NOR);
			}
		}
	}

	maxgin = this_object()->query("max_gin");
	effgin = this_object()->query("eff_gin");
	gin = this_object()->query("gin");
	gin = effgin-gin;
	effgin = maxgin-effgin;
	me->add("max_gin",10);
	me->set("eff_gin",me->query("max_gin"));
	me->set("gin",me->query("eff_gin")-gin);
	tell_object(this_object(),HIY"【系统】你的〖 "HIG"活力"HIY" 〗增加了 "HIR+10+HIY" 点。\n"NOR);
	if( !fam=me->query("family/family_name") )
		return 1;
	if( fam=="月宫" || fam=="百花谷" || fam=="盘丝洞" )
	{
		if( me->query_level()%3==0 )
		{
			me->add("per",1);
			if( lvl<40 )
				Last_level_up["a"][lvl]["per"]+=1;
			else if( lvl<80 )
				Last_level_up["b"][lvl]["per"]+=1;
			else if( lvl<120 )
				Last_level_up["c"][lvl]["per"]+=1;
			else if( lvl<160 )
				Last_level_up["d"][lvl]["per"]+=1;
			else	Last_level_up["e"][lvl]["per"]+=1;
			tell_object(this_object(),HIY"【系统】你的〖 "HIG+"魅力"+HIY" 〗增加了 "HIR+"1"+HIY" 点。\n"NOR);
		}
	}
	else if( fam=="将军府" || fam=="散仙派" )
	{
		if( me->query_level()%4==0 )
		{
			me->add("kar",1);
			if( lvl<40 )
				Last_level_up["a"][lvl]["kar"]+=1;
			else if( lvl<80 )
				Last_level_up["b"][lvl]["kar"]+=1;
			else if( lvl<120 )
				Last_level_up["c"][lvl]["kar"]+=1;
			else if( lvl<160 )
				Last_level_up["d"][lvl]["kar"]+=1;
			else	Last_level_up["e"][lvl]["kar"]+=1;
			tell_object(this_object(),HIY"【系统】你的〖 "HIG+"福缘"+HIY" 〗增加了 "HIR+"1"+HIY" 点。\n"NOR);
		}
	}
	else
	{
		if( me->query_level()%6==0 && random(5)==3 )
		{
			me->add("kar",1);
			if( lvl<40 )
				Last_level_up["a"][lvl]["kar"]+=1;
			else if( lvl<80 )
				Last_level_up["b"][lvl]["kar"]+=1;
			else if( lvl<120 )
				Last_level_up["c"][lvl]["kar"]+=1;
			else if( lvl<160 )
				Last_level_up["d"][lvl]["kar"]+=1;
			else	Last_level_up["e"][lvl]["kar"]+=1;
			tell_object(this_object(),HIY"【系统】你的〖 "HIG+"福缘"+HIY" 〗增加了 "HIR+"1"+HIY" 点。\n"NOR);
		}
	}
	return 1;
}

// override add function
//
// ── 背景（2026-12-22 记录，勿删）────────────────────────────────────────────
//
// 1) 玩家身上有三种"会一路涨下去"的数值：武学经验 combat_exp、潜能 potential、
//    道行 daoxing。本函数原本对三者套用同一条"溢出保护"：
//        if( (n<0 || old>=2100000000) && (int)data>0 )
//            → 提示「你的 XX 数据濒临溢出边缘，将不再增加。」并 return 0
//    2100000000 这个数字来自 2015 年的 32 位 MudOS 时代（上游原版阈值是
//    2109000000），目的是防止 32 位 int 加法回绕成负数（2^31-1 = 2147483647）。
//    当前驱动是 FluffOS v2019.20220507（见 docker/Dockerfile），LPC int 恒为
//    64 位（-9.22e18 ~ 9.22e18），21 亿早已不是"溢出边缘"，只是一道人为上限。
//    道行单位换算（chinesed.c chinese_daoxing）：1000 单位 = 1 年，4 单位 = 1 天
//        → 2,100,000,000 单位 = 二百一十万年道行（正常玩法根本到不了）
//    现在只保留真正的 int64 加法溢出保护：n<0 说明加法已经回绕。
//
// 2) 道行原本还有第二道封顶：case "daoxing" 里按等级钳制
//        max = query_max_daoxing() * 10000
//    这道钳制历史上被逐级放宽（×100 → ×1000 → ×10000），最后连潜能、道行的
//    等级封顶一起取消——与潜能一致：任务奖励自由进账，不再按等级封顶。
//    ⚠ query_max_daoxing() 本身不要动：任务妖/NPC 的道行强度仍按它生成
//      （chard.c / beast.c / monster.c / questd.c），改了妖会跟着一起变强。
//
// 3) 取消封顶后的连带影响（心里有数即可，改数值前先看这里）：
//    - questd.c information()：任务妖 daoxing = 玩家 daoxing × 2/3；
//    - combatd.c skill_power()：法术有效等级 += daoxing/5000（防御 /8000）；
//      玩家与任务妖的法术强度会同步无上限膨胀，战斗平衡需要另外调。
//
// 4) 排查奖励丢失的提示：questd.c job_reward_player() 是"先 tell_object 播报
//    奖励、再 add() 入账"，所以 21 亿封顶期间出现过"你得到了 X 道行"却没入账
//    的现象。别只信播报文本，先看 add() 里的 return 0 分支。
// ───────────────────────────────────────────────────────────────────────────
mixed add(string prop, mixed data)
{
	int max,lvl,n,old;
	mapping check = ([
		"combat_exp" 	: "武学经验",
		"potential"	: "潜能",
		"daoxing"	: "道行",
	]);

	if( data && member_array(prop,keys(check))!=-1 )
	{
		old = (int)query(prop,1);
		n = old+(int)data;
		// 2026-12-22：取消 21 亿封顶。
		// 原判据 (n<0 || old>=2100000000) 是 2015 年 32 位 MudOS 时代的遗留
		// （原版阈值 2109000000，逼近 2^31-1=2147483647），用来防 int 回绕成负数。
		// 当前驱动 FluffOS v2019.20220507 的 LPC int 恒为 64 位
		// （±9.22e18），21 亿早已不是"溢出边缘"，只是人为上限：
		// 道行按每 1000 单位 = 1 年换算，2,100,000,000 = 二百一十万年道行。
		// 现在只保留真正的 int64 加法溢出保护（n<0 说明加法已回绕）。
		// 详见本函数上方的「背景」注释块。
		if( n<0 && (int)data>0 )
		{
			tell_object(this_object(),HIR"【系统】你的 "HIY+check[prop]+HIR" 数据濒临溢出边缘，将不再增加。\n"NOR);
			return 0;
		}
		switch(prop)
		{
			// 2026-12-19：潜能进账钳制彻底删除。
			// 原因：潜能上限被等级限制（level*5000*100），玩家觉得涨不动；
			// 先后放宽 ×10（→*1000）、再 ×10（→*10000）仍嫌不够，
			// 最终按玩家要求整个取消钳制——学技能消耗多少就有多少，
			// 潜能随任务奖励自由增长，不再按等级封顶。
			// hp.c 面板也同步不再显示上限值。int64 加法溢出保护保留。
			case "combat_exp" :
				if( (int)data>0 )
				{
					// 只有实际存在突破任务的等级（10/20/30/40 → 9/19/29/39）才锁经验；
					// 49 及以上没有对应的突破任务，经验满直接升级，否则永远卡死
					lvl = this_object()->query_level();
					if( (lvl==9||lvl==19||lvl==29||lvl==39) && n>=this_object()->query_max_exp() )
					{
						// 2026-12-20：原来是整笔拒绝(return 0)，任何一笔超过剩余容量的
						// 经验都被全额吞掉——任务一次几十万武学经验永远进不了账，
						// 瓶颈条只剩战斗经验一点点磨，任务奖励形同虚设。
						// 改为钳到上限存盘，经验条能正常充满等待突破。
						max = this_object()->query_max_exp();
						if( old < max )
						{
							this_object()->set("combat_exp", max);
							this_object()->save();
						}
                                                 if( time()>this_object()->query("channel/last_warr")+600 )
                                                {
                                                        tell_object(this_object(),HIY"【系统】你的武学修为已到瓶颈，赶紧去完成"HIY+"〖"HIR+chinese_number(this_object()->query_level()+1)+"级突破任务"HIY"〗吧。\n"NOR);
                                                        this_object()->set("channel/last_warr",time());
                                                }
						return max;
					}
					lvl = this_object()->query_level();
					max = this_object()->query_max_exp();
					old = (int)this_object()->query(prop,1);
					old+= (int)data;
					if( old>=max )
					{
						if( this_object()->level_up() )
						{
							tell_object(this_object(),HIG"【系统】你的等级提升了"HIR"1"HIG"级。\n"NOR);
							CHAR_D->setup_char( this_object() );
							UPDATE_D->check_user(this_object(),1);
							this_object()->powerup(0,1);
							this_object()->set_temp("login_data/time", time());
							this_object()->set_temp("login_data/exp", 0);
							this_object()->save(1);
							return n;
						}
						else	tell_object(this_object(),HIR"【系统】等级升级失败。\n"NOR);
					}
				}
				break;
			// 2026-12-22：道行按等级钳制 (query_max_daoxing()*10000) 也一并删除，
			// 与潜能一致：任务奖励自由进账，不再按等级封顶。
			// 保留 query_max_daoxing() 原样——任务妖/NPC 强度仍按它生成
			// （chard.c/beast.c/monster.c），动它妖会跟着变强。
		}
	}
	return ::add(prop, data);
}

mixed doing_job(string type)
{
	mapping now_j;
	if( !xy_job || !mapp(xy_job) || !type )
		return 0;
	if( undefinedp(xy_job[type]) )
		return 0;
	now_j = xy_job[type];
	if( undefinedp(now_j["doing"]) )
		return 0;
	if( now_j["doing"]==0 )
		return 0;
	if( undefinedp(now_j["msg"]) )
		return 1;
	return now_j["msg"];
}

int set_job_level(string type,int level)
{
	string *types = ({
		"李靖任务","解密任务","门派任务","袁天罡任务","如来任务","送信任务","寻宝任务","分配任务","押镖任务","守城任务","杀手任务",
	});

	if( !type || member_array(type,types)==-1 )
		return 0;
	if( !xy_job_level || !mapp(xy_job_level) )
		xy_job_level = ([]);
	if( level<0 )
		level = 0;
	xy_job_level[type] = level;
	return level;
}

mixed get_job(string type,mixed jobs)
{
	mapping now_j;
	string target_id,target_name,msg;
	object target;
	int succ, fail;
	string *types = ({
		"李靖任务","解密任务","门派任务","袁天罡任务","如来任务","送信任务","寻宝任务","分配任务","押镖任务","守城任务","杀手任务",
	});

	if( !type || member_array(type,types)==-1 )
		return "任务获取错误，不可识别的job_type";
	if( !jobs )
		return "任务获取错误，不可识别的job参数";
	if( !xy_job || !mapp(xy_job) )
		xy_job = ([]);
	if( !undefinedp(xy_job[type]) )
	{
		if( doing_job(type) )
			return "你已接了这个任务，请完成或者去任务发布者处取消此任务。\n*注：取消任务将会消耗你 1点活力。\n";
	}
	if( this_object()->query("gin")<1 )
		return "你的活力不够了。";
	if( arrayp(jobs) )
	{
		if( sizeof(jobs)<3 )
			return "任务获取错误，数量不足的job_array";
		target_id = jobs[1];
		target_name = jobs[0];
		msg = jobs[2];
		if( sizeof(jobs)>3 )
			target = jobs[3];
		else	target = 0;
	}
	else if( mapp(jobs) )
	{
		if( undefinedp(jobs["target_name"]) )
			return "任务获取错误，不可识别的对象name";
		if( undefinedp(jobs["target_id"]) )
			return "任务获取错误，不可识别的对象id";
		if( undefinedp(jobs["msg"]) )
			return "任务获取错误，不可识别的job_msg";
		target_id = jobs["target_id"];
		target_name = jobs["target_name"];
		msg = jobs["msg"];
		if( undefinedp(jobs["target"]) )
			target = 0;
		else	target = jobs["target"];
	}
	else	return "任务获取错误，不可识别的job_jobs";

	succ = fail = 0;
	if( undefinedp(xy_job[type]) )
		now_j = ([]);
	else
	{
		now_j = xy_job[type];
		if( !now_j || !mapp(now_j) )
			now_j = ([]);
	}
	if( !undefinedp(now_j["succ"]) )
		succ+= now_j["succ"];
	if( !undefinedp(now_j["fail"]) )
		fail+= now_j["fail"];

	now_j["doing"] = 1;
	now_j["target_id"] = target_id;
	now_j["target_name"] = target_name;
	now_j["target"] = target;
	now_j["msg"] = msg;
	now_j["succ"] = succ;
	now_j["fail"] = fail;
	xy_job[type] = now_j;
	return msg;
}

mixed cancel_job(string type)
{
	object guai;
	int fail;
	mapping now_j;
	string *types = ({
		"李靖任务","解密任务","门派任务","袁天罡任务","如来任务","送信任务","寻宝任务","分配任务","押镖任务","守城任务","杀手任务",
	});

	if( !type || member_array(type,types)==-1 )
		return "任务获取错误，不可识别的job_type";
	if( undefinedp(xy_job[type]) )
		return "你有做这个任务吗？";
	if( !doing_job(type) )
		return "你有做这个任务吗？";
	if( !this_object()->query_temp("job_cancel_warr") )
	{
		this_object()->set_temp("job_cancel_warr",1);
		return "取消任务将消耗1点活力，如果你确定要取消，那就重新提交一次。";
	}
	if( this_object()->query("gin")<1 )
		return "你的活力不够。";
	this_object()->add("gin",-1);
	now_j = xy_job[type];
	if( !undefinedp(now_j["fail"]) )
		fail = now_j["fail"]+1;
	else	fail = 1;
	now_j["doing"] = 0;
	now_j["target_id"] = 0;
	now_j["target_name"] = 0;
	if( !undefinedp(now_j["target"]) )
	{
		guai = now_j["target"];
		if( guai )
		{
			if( environment(guai) )
			{
				guai->remove_all_killer();
				all_inventory(environment(guai))->remove_killer(guai);
				message("vision",guai->name()+"急急忙忙的离开了。\n",environment(guai));
			}
			else if( !interactive(guai) ) destruct(guai);
		}
	}
	now_j["target"] = 0;
	now_j["msg"] = 0;
	now_j["fail"] = fail;
	now_j["exp"] = 0;
	now_j["daoxing"] = 0;
	now_j["pot"] = 0;
	now_j["gold"] = 0;
	xy_job[type] = now_j;
	set_job_level(type,0);
	return "你真是没用，便再给你一次机会吧！";
}

int query_job_level(string type)
{
	string *types = ({
		"李靖任务","解密任务","门派任务","袁天罡任务","如来任务","送信任务","寻宝任务","分配任务","押镖任务","守城任务","杀手任务",
	});
	if( !type || member_array(type,types)==-1 )
		return 0;
	if( !xy_job_level || !mapp(xy_job_level) )
		return 0;
	if( undefinedp(xy_job_level[type]) )
		return 0;
	return xy_job_level[type];
}

mixed finish_job(string type,int *prop)
{
	int succ, exp, pot, dx, gold;
	mapping now_j;
	string *types = ({
		"李靖任务","解密任务","门派任务","袁天罡任务","如来任务","送信任务","寻宝任务","分配任务","押镖任务","守城任务","杀手任务",
	});
	if( !type || member_array(type,types)==-1 )
		return "完成任务进程错误，不可识别的job_type";
	if( !prop || !arrayp(prop) || sizeof(prop)<1 )
		return "完成任务进程错误，不可识别的奖励阵列";
	if( undefinedp(xy_job[type]) )
		return "完成任务进程错误：无任务标志";
	if( !doing_job(type) )
		return "完成任务进程错误：非进行状态";
	now_j = xy_job[type];
	if( !undefinedp(now_j["succ"]) )
		succ = now_j["succ"]+1;
	else	succ = 1;
	exp = pot = dx = gold = 0;
	if( sizeof(prop)==4 )
	{
		exp = prop[0];
		dx = prop[1];
		pot = prop[2];
		gold = prop[3];
	}
	if( sizeof(prop)==3 )
	{
		exp = prop[0];
		dx = prop[1];
		pot = prop[2];
	}
	if( sizeof(prop)==2 )
	{
		exp = prop[0];
		dx = prop[1];
	}
	else	exp = prop[0];
	// 2026-12-18：四类任务奖励 ×100，jobs 面板“上次奖励”与实发数值保持一致
	if( type=="李靖任务" || type=="袁天罡任务" || type=="如来任务" || type=="送信任务" )
	{
		exp = exp*100;
		dx = dx*100;
		pot = pot*100;
		if( gold>0 ) gold = gold*100;
	}
	now_j["doing"] = 0;
	now_j["target_id"] = 0;
	now_j["target_name"] = 0;
	now_j["target"] = 0;
	now_j["msg"] = 0;
	now_j["succ"] = succ;
	now_j["exp"] = exp;
	now_j["daoxing"] = dx;
	now_j["pot"] = pot;
	now_j["gold"] = gold;
	xy_job[type] = now_j;
	this_object()->save();
	return "你完成了一个"+type;
}

mapping query_xy_job()
{
	return xy_job;
}
