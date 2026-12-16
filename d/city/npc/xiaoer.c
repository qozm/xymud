
inherit F_VENDOR_SALE;
int random_go(object me, string* dirs);

// #include <norumor.c>
void create()
{
       reload("xiaoer");
       set_name("店小二", ({"xiao er","xiaoer","xiao","waiter","er"}));
       set("shop_id",({"waiter","xiaoer","xiao","er"}));
       set("shop_title","店小二");
       set("gender", "男性");
        set("combat_exp", 1000);
        set_level(3);
       set("age", 26);
       set("per", 14);
       set("attitude", "friendly");
       set("shen_type", 1);
       set_skill("unarmed", 10);
       set("max_price",20);
        set("vendor_goods", ([
                "jiudai": "/d/moon/obj/jiudai",
                "gourou": "/d/ourhome/obj/gourou",
                "jinpai" : "/d/obj/misc/tiaozhanpai",
                //"tu": "/d/city/obj/tu",
		"lengxiangwan": "/d/obj/drug/lengxiangwan",
        	"xmap": "/d/obj/misc/xueshan-map",
                "pmap": "/d/penglai/npc/obj/ditu",
                "pillow": "/d/obj/misc/pillow",
                "jitui": "/d/ourhome/obj/jitui",
                "ball": "/d/obj/misc/crystalball",
                "huasheng": "/d/ourhome/obj/huasheng",
                //"zhinan": "/d/obj/misc/xiaqi-zhinan",
       		"dan": "/d/qujing/tianzhu/obj/dan",
                "qianlidan": "/d/obj/drug/qianlidan",
                "jingyandan": "/d/obj/drug/jingyandan",
                // 回血丹：20 文一颗，气血/精神/内力/法力一口回满并治好内伤，可装布袋
                "huixuedan": "/d/city/obj/huixuedan",
                // 储物袋：能装 100 件杂物且不占负重，解决随身格子不够用
                "chuwudai": "/d/city/obj/chuwudai",
                //"zhengsu":"/d/qujing/chechi/obj/zhengsu",
                "huicheng":"/d/city/obj/huicheng",
                // 49/59/69/79/89 级瓶颈用的升级仙丹，直接卖免得只能等妖魔大会掉
                "guyuan dan":"/d/maze/ymdh/obj/lvl-50",
                "poyuan dan":"/d/maze/ymdh/obj/lvl-60",
                "poxin dan":"/d/maze/ymdh/obj/lvl-70",
                "jiejin dan":"/d/maze/ymdh/obj/lvl-80",
                "jieying dan":"/d/maze/ymdh/obj/lvl-90",
                //"tianshi fu":"/d/city/obj/tianshifu",
                //"xigua":"/d/ensign/xigua",
        ]) );

        if( clonep() ) CHANNEL_D->register_relay_channel("rumor");
       setup();
	carry_object(0,"cloth",random(2))->wear();
       
}

void init()
{
        ::init();
        add_action("do_vendor_list", "list");
}

int accept_money(object who, int v)
{
   if (v >= 300) 
   {
     tell_object(who, "小二一哈腰，说道：多谢您老，客官请上楼歇息。\n");
     who->set_temp("rent_paid",1);
     return 1;
   }
   return 0;
}
