// tomcat

inherit __DIR__"fei.c";


void set_skills()
{
        object me=this_object();
        object weapon;

        int j;
        j= 200+random(150);
        create_family("蜀山派", 3, "弟子"); 
        me->set_skill("unarmed", j);
        me->set_skill("dodge", j);
        me->set_skill("parry", j);
        me->set_skill("force", j);
        me->set_skill("spells", j);
        me->set_skill("sword",j); 
        
        me->set_skill("yujianshu", j+random(15));
	me->set_skill("mindsword", j+random(15));        
        me->set_skill("spells",j+random(15));
        me->set_skill("zuixian-wangyue",j+random(15));
        me->set_skill("tianshi-fufa", j+random(15));
        me->set_skill("unarmed", j+random(15));        
        me->set_skill("chuanyun-zhang", j+random(15));
        me->set_skill("xianfeng-yunti", j+random(15)); 

        me->map_skill("force", "xianfeng-yunti");
        me->map_skill("sword", "mindsword");        
        me->map_skill("parry", "mindsword");
        me->map_skill("spells", "tianshi-fufa");
        me->map_skill("dodge", "zuixian-wangyue");
        me->map_skill("unarmed", "chuanyun-zhang");

	set("chat_chance_combat", 80);
        set("chat_msg_combat", ({
        (: perform_action,"sword", "fenguang" :),
        (: cast_spell, "jianshen" :),
        }) );        
        weapon=new("/d/obj/weapon/sword/qingfeng");
        weapon->move(me);
     
        command("wield all");
}
