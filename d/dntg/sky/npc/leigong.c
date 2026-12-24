//sgzl

inherit NPC;

string give_fu();

void create()
{
set_name("雷公",({"lei gong","lei shen","gong"}));
set("gender", "男性");
set("age", 45);
set("long", "    \n一个尖嘴猴腮的天神，在天宫中负责打雷。\n");
set_level(120);
set("attitude", "heroism");
set("class", "xian");
set("daoxing", 120000);

set("force_factor", 30);
set("mana_factor", 30);
set("per", 17);

set_skill("dodge", 1200);
set_skill("jindouyun", 1200);
set_skill("unarmed", 1200);
set_skill("puti-zhi", 1200);
set_skill("spells", 1200);
set_skill("parry", 1200);


map_skill("dodge", "jindouyun");
map_skill("unarmed", "puti-zhi");
set("inquiry", ([
  "打雷"   : (: give_fu :),
  "雷灵符" : (: give_fu :),
  "name"   : "我是雷神。",
  "here"   : "这里就是天宫。",
]));


setup();

carry_object("/d/obj/cloth/xianpao")->wear();
carry_object("/d/dntg/sky/obj/leilingfu");

}

string give_fu()
{
  object who = this_player();
  object fu;
  if (present("lei ling fu", who)) return "你已经有雷灵符了。\n";
  fu = new("/d/dntg/sky/obj/leilingfu");
  if (fu && fu->move(who)) return "雷公交给你一张雷灵符。\n";
  if (fu) destruct(fu);
  return "你身上拿不下了。\n";
}

