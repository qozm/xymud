#include "/d/qujing/obstacle_award.h"

inherit NPC;

void create()
{
       set_name("祭赛国国王", ({"jisai guowang", "guowang", "king"}));
       set("gender", "男性");
       set("age", 30);
        set("long", "祭赛国国王，看起来英明神武的样子。\n");
       set("attitude", "friendly");
       set("shen_type", 1);
       set("per", 25);
	set("str", 25);
      set_level(8);


        set_skill("unarmed", 75);
        set_skill("dodge", 75);
        set_skill("blade", 75);
        set_skill("parry", 75);
	set_skill("force", 75);
	setup();
	carry_object("/d/obj/cloth/longpao")->wear();
}

int accept_object(object who, object ob)
{
  if (!ob || ob->query("id") != "tooth")
    return 0;
  message_vision("$N接过$n，大喜道：佛宝失而复得，此乃天佑我祭赛国！\n", this_object(), ob);
  qujing_award(who, "jisaiguo", "祭赛国盗宝妖邪");
  destruct(ob);
  return 1;
}
