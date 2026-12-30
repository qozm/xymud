
inherit NPC;
int accept_object(object who, object ob);
void create()
{
       set_name("庙祝", ({"miao zhu", "keeper"}));
	set("long", "二郎庙里的庙祝。\n");
       set("gender", "男性");
       set("age", 46);
       set("attitude", "peaceful");
       set("shen_type", 1);
        set("combat_exp", 5000);
        set_skill("unarmed", 35);
        set_skill("dodge", 30);
        set_skill("parry", 15);
set("inquiry", ([
"供奉": "时下需要一头猪。\n",
"here": "二郎庙是也，如诚心供奉，二郎真君定会保佑你。\n",
]) );

        setup();
       add_money("silver", 3+random(5));
        carry_object("/d/ourhome/obj/choupao")->wear();
}
void init()
{       
        object ob=this_player();

        ::init();
        add_action("do_accept_give", "give");

                        remove_call_out("greeting");
                        call_out("greeting", 1, ob);
}

// 老母猪是跟着玩家走进二郎庙的 NPC，不在玩家背包里；全局 give.c 只查
// present(item, me)，直接 give old pig to miao zhu 会提示「你身上没有这样东西」。
// 在庙祝这里优先截获这条 give，把房间里的老母猪收下供奉。
int do_accept_give(string arg)
{
        object who = this_player();
        object pig;
        string item, target;

        if( !who || !arg || sscanf(arg, "%s to %s", item, target) != 2 )
                return 0;
        if( target != "miao zhu" && target != "keeper" && target != "zhu" )
                return 0;
        if( item != "old pig" && item != "pig" )
                return 0;
        pig = present("old pig", environment());
        if( !pig )
                return 0;
        if( !accept_object(who, pig) )
                return 0;
        message_vision("$N把老母猪牵到$n面前供奉。\n", who, this_object());
        return 1;
}
void greeting(object ob)
{
        if( !ob || environment(ob) != environment() ) return;

        switch( random(1) ) {
                case 0:
                message_vision("$N说道：只要诚心供奉，二郎真君定会保佑你。\n",
this_object());
                break;
        }
}

int accept_object(object who,object ob)
{
        if (ob->query("id")=="old pig") {
                say("庙祝笑道：多谢"  + RANK_D->query_respect(who) +
"，二郎真君定会保佑你。\n");
	who->set_temp("erlangpass", 1);
        call_out("destroy", 1, ob);
        return 1;
        }
        else return 0;
}
void destroy(object ob)
{
        destruct(ob);
        return;
}

