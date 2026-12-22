// by snowcat oct 15 1997


inherit F_VENDOR_SALE;

int give_dao();

void create()
{
  set_name("钱寡妇", ({"qian guafu", "qian", "guafu", "fu"}));
  set("shop_id", ({"guafu", "fu"}));
  set("gender", "女性");
  set("combat_exp", 5000);
  set("age", 30);
  set("per", 21);
  set("attitude", "friendly");
  set("shen_type", 1);
  set_skill("unarmed", 30);
  set("vendor_goods", ([
    "kuang" : "/d/obj/misc/kuang",
    "shaozhou" : "/d/obj/misc/shaoba",
    "bag" : "/d/obj/misc/bag",
   "hantie" : "/d/obj/yelian/hantie",
  ]));
  set("inquiry", ([
    "剃刀": (: give_dao :),
    "dao": (: give_dao :),
  ]));
  setup();
  carry_object("/d/qujing/qinfa/obj/dao");
  carry_object("/d/obj/cloth/skirt")->wear();
}

int give_dao()
{
  object me = this_object();
  object who = this_player();
  object dao;

  if (present("ti dao", who))
  {
    command("say 你身上不是已经有一把剃刀了吗？");
    return 1;
  }
  dao = new("/d/qujing/qinfa/obj/dao");
  if (dao->move(who))
    message_vision("$N递给$n一把剃刀。\n", me, who);
  else
    destruct(dao);
  return 1;
}
