// bula and mon@xyj
inherit __DIR__"yaoguai.c";

void set_skills(int j)
{
	create_family("蜀山派",3,"");
	set_level(j);
        set_skill("unarmed",j*10);
        set_skill("dodge",j*10);
        set_skill("parry",j*10);
        set_skill("force",j*10);
        set_skill("spells",j*10);
 	set_skill("sword",j*10);
        set_skill("mindsword",j*10);
        map_skill("sword","mindsword");
        map_skill("parry","mindsword");
        set("chat_msg_combat", ({
        	(: perform_action,"sword", "jianqi" :),
        	(: perform_action,"sword", "tanzhi" :),
        	(: perform_action,"sword", "taohua" :),
        }));
        set_skill("zuixian-wangyue",j*10);
        set_skill("tianshi-fufa",j*10);
        set_skill("chuanyun-zhang",j*10);
        set_skill("xianfeng-yunti",j*10);

        map_skill("force", "xianfeng-yunti");
        map_skill("spells", "tianshi-fufa");
        map_skill("dodge", "zuixian-wangyue");
        map_skill("unarmed", "chuanyun-zhang");
	carry_object(0,"armor",1)->wear();
	carry_object(0,"cloth",1)->wear();
	carry_object(0,"pifeng",1)->wear();
	carry_object(0,"kui",1)->wear();
	carry_object(0,"shoes",1)->wear();
	carry_object(0,"sword",1)->wield();
	set("class","xian");
}
