// vaultd.c
// 钱庄保险箱：玩家把物品寄存在铁算盘那里，每件每天 2 文，从钱庄存款里扣。
// 存款不够扣时每小时提醒一次；连续三天没补钱，物品按规矩处置（log/vault 留底）。
// 取出后这一件就不再计费。

#include <ansi.h>

inherit F_SAVE;

#define VAULT_FILE      DATA_DIR "vault"
#define FEE_PER_ITEM    2                       // 每件每天保管费（文）
#define DAY_SECONDS     86400
#define HEART_SECONDS   3600                    // 每小时结算一次
#define GRACE_SECONDS   (3 * DAY_SECONDS)       // 欠费宽限期：三天
#define NOTICE_SECONDS  HEART_SECONDS           // 在线提醒间隔：一小时
#define MAIL_SECONDS    DAY_SECONDS             // 离线信件间隔：一天（免得刷爆信箱）
#define VAULT_BANK      "相记钱庄"

mapping vaults;         // id -> ([ "items": ({...}), "unpaid_since": int, "last_notice": int, "last_mail": int ])

string query_save_file()
{
        return VAULT_FILE;
}

void create()
{
        seteuid(getuid());
        if( !mapp(vaults) )
                vaults = ([]);
        restore();
        if( !mapp(vaults) )
                vaults = ([]);
        set_heart_beat(HEART_SECONDS);
}

void remove()
{
        save();
}

void mud_shutdown()
{
        save();
}

// 存档失败（物品 dbase 里有存不下的东西）时至少留个日志，别把整个保险箱写坏
int safe_save()
{
        mixed err;

        err = catch(save());
        if( stringp(err) )
        {
                log_file("vault", sprintf("%s 保险箱数据保存失败：%s\n", ctime(time()), err));
                return 0;
        }
        return 1;
}

// ── 小工具 ──────────────────────────────────────────────────────
string fee_str(int amount)
{
        return MONEY_D->money_str(amount, 1);
}

string item_label(mapping rec)
{
        string *ids;

        ids = rec["ids"];
        if( arrayp(ids) && sizeof(ids) )
                return rec["name"] + "(" + capitalize(ids[0]) + ")";
        return rec["name"];
}

mapping *items_of(string id)
{
        mapping vault;

        if( !stringp(id) || !mapp(vaults) )
                return 0;
        vault = vaults[id];
        if( !mapp(vault) || !arrayp(vault["items"]) )
                return 0;
        return vault["items"];
}

mapping ensure_vault(string id)
{
        mapping vault;

        vault = vaults[id];
        if( !mapp(vault) )
                vault = ([
                        "items"         : ({}),
                        "unpaid_since"  : 0,
                        "last_notice"   : 0,
                        "last_mail"     : 0,
                ]);
        if( !arrayp(vault["items"]) )
                vault["items"] = ({});
        vaults[id] = vault;
        return vault;
}

// ── 离线玩家：读存档、扣存款、再存回去 ──────────────────────────
object load_body(string id)
{
        object ob, body;

        if( find_player(id) )
                return 0;
        ob = FINGER_D->acquire_login_ob(id);
        if( !ob )
                return 0;
        if( interactive(ob) )
                // 玩家刚上线，这一轮就别动他的存档了
                return 0;
        body = LOGIN_D->make_body(ob);
        destruct(ob);
        if( !body )
                return 0;
        if( !body->restore() )
        {
                destruct(body);
                return 0;
        }
        return body;
}

// 离线通知：写一封信到玩家信箱（登录时会提示有信）
void send_letter(string id, string title, string text)
{
        object ob, mbx, ppl;
        mapping mail;

        mail = ([
                "from"  : VAULT_BANK + "·铁算盘",
                "title" : title,
                "to"    : id,
                "time"  : time(),
                "status": "N",
                "text"  : text,
        ]);
        ob = FINGER_D->acquire_login_ob(id);
        if( ob && !interactive(ob) )
        {
                ob->add("new_mail", 1);
                ob->save();
                destruct(ob);
        }
        ppl = find_player(id);
        if( ppl && objectp(ppl->query_temp("mbox_ob")) )
        {
                mbx = ppl->query_temp("mbox_ob");
                mbx->receive_mail(mail);
                return;
        }
        mbx = new(MAILBOX_OB);
        mbx->set_owner(id);
        mbx->receive_mail(mail);
        destruct(mbx);
        if( ppl )
                tell_object(ppl, "千里眼跟您说：有您的信！\n");
}

// ── 结算 ────────────────────────────────────────────────────────
int fee_due(mapping *items, int now)
{
        int i, days, total;

        total = 0;
        for( i = 0; i < sizeof(items); i++ )
        {
                days = (now - (int)items[i]["settled"]) / DAY_SECONDS;
                if( days > 0 )
                        total += days * FEE_PER_ITEM;
        }
        return total;
}

// 清掉物品已经满一天的保管费（置位 settled）
void mark_settled(mapping *items, int now)
{
        int i, days;

        for( i = 0; i < sizeof(items); i++ )
        {
                days = (now - (int)items[i]["settled"]) / DAY_SECONDS;
                if( days > 0 )
                        items[i]["settled"] = (int)items[i]["settled"] + days * DAY_SECONDS;
        }
}

void dispose_items(string id, mapping vault, object body, int offline)
{
        mapping *items;
        string text;
        int i, now;

        items = vault["items"];
        now = time();
        text = "";
        for( i = 0; i < sizeof(items); i++ )
                text += sprintf("  %s 数量 %d，存入 %s，最后结算 %s\n",
                        item_label(items[i]), (int)items[i]["num"],
                        ctime((int)items[i]["stored_at"]),
                        ctime((int)items[i]["settled"]));

        log_file("vault", sprintf("%s %s 欠费超过三天，处置 %d 件物品：\n%s",
                ctime(now), id, sizeof(items), text));
        send_letter(id, "钱庄保险箱：物品已处置",
                "客官：\n\n"
                "您在我庄保险箱寄存的物品，因存款不足以支付保管费，\n"
                "且三日之内没有补存，已按规矩处置。清单如下：\n\n" +
                text +
                "\n如有疑问，请与巫师联系。\n\n" + VAULT_BANK + "·铁算盘\n");

        map_delete(vaults, id);
        if( !offline && body )
                tell_object(body, HIR "铁算盘在你耳边悄声说道：您的存款三天未补，保险箱里的东西已经按规矩处置掉了。" NOR "\n");
}

void settle_player(string id, int allow_mail)
{
        mapping vault;
        mapping *items;
        object body;
        int now, total, offline, left;

        vault = vaults[id];
        if( !mapp(vault) )
        {
                map_delete(vaults, id);
                return;
        }
        items = vault["items"];
        if( !arrayp(items) || !sizeof(items) )
        {
                map_delete(vaults, id);
                return;
        }

        now = time();
        total = fee_due(items, now);
        body = find_player(id);
        offline = 0;

        if( total > 0 && !body )
        {
                body = load_body(id);
                if( body )
                        offline = 1;
        }

        if( total > 0 )
        {
                if( body && body->check_balance(total) )
                {
                        body->balance_add(-total);
                        mark_settled(items, now);
                        if( vault["unpaid_since"] )
                        {
                                vault["unpaid_since"] = 0;
                                vault["last_notice"] = 0;
                                if( !offline )
                                        tell_object(body, CYN "铁算盘在你耳边悄声说道：您补上了存款，保险箱的欠费已经结清。" NOR "\n");
                        }
                        else if( !offline )
                                tell_object(body, CYN "铁算盘在你耳边悄声说道：保险箱保管费 " +
                                        fee_str(total) + "已从您的存款里扣除，您现存" +
                                        body->query_balance() + "。" NOR "\n");
                        // 扣款立刻落盘（和钱庄存取款一样），免得重启后又多收一次
                        body->save(1);
                }
                else if( !vault["unpaid_since"] )
                        vault["unpaid_since"] = now;
        }

        if( (int)vault["unpaid_since"] )
        {
                if( now - (int)vault["unpaid_since"] >= GRACE_SECONDS )
                {
                        dispose_items(id, vault, body, offline);
                        if( offline && body )
                                destruct(body);
                        return;
                }
                if( allow_mail && now - (int)vault["last_notice"] >= NOTICE_SECONDS )
                {
                        vault["last_notice"] = now;
                        left = GRACE_SECONDS - (now - (int)vault["unpaid_since"]);
                        if( body && !offline )
                                tell_object(body, HIR "铁算盘在你耳边悄声说道：您钱庄存款不足，保险箱保管费还欠 " +
                                        fee_str(fee_due(items, now)) + "，请尽快存钱(deposit)；" +
                                        chinese_number((left + DAY_SECONDS - 1) / DAY_SECONDS) +
                                        "天不补，东西就保不住了。" NOR "\n");
                        else if( now - (int)vault["last_mail"] >= MAIL_SECONDS )
                        {
                                vault["last_mail"] = now;
                                send_letter(id, "钱庄保险箱：存款不足",
                                        "客官：\n\n"
                                        "您在我庄保险箱寄存了 " + chinese_number(sizeof(items)) + " 件物品，\n"
                                        "每件每天保管费 2 文，目前您的存款不足支付，已经欠费。\n"
                                        "还有 " + chinese_number((left + DAY_SECONDS - 1) / DAY_SECONDS) +
                                        " 天不补存，物品就要按规矩处置了。\n"
                                        "请到钱庄存钱(deposit)，之后会自动补扣。\n\n" +
                                        VAULT_BANK + "·铁算盘\n");
                        }
                }
        }

        if( offline && body )
                destruct(body);
}

void heart_beat()
{
        string *ids;
        int i;

        seteuid(getuid());
        if( !mapp(vaults) )
                return;
        ids = keys(vaults);
        for( i = 0; i < sizeof(ids); i++ )
                settle_player(ids[i], 1);
        safe_save();
}

// ── 给 NPC 用的接口 ─────────────────────────────────────────────
// 存：把身上的东西存进保险箱
int deposit_item(object me, string arg)
{
        object ob;
        mapping vault, rec;
        mapping *items, *kept;
        string id, label;
        int now, amount, k;

        if( !objectp(me) || !arg || !(ob = present(arg, me)) )
                return notify_fail("铁算盘说道：你要存什么？(cun <物品>)\n");
        if( ob->is_character() )
                return notify_fail("铁算盘说道：活物我可不敢收。\n");
        if( ob->query("money_id") )
                return notify_fail("铁算盘说道：现钱直接存柜上就行了(deposit)。\n");
        if( ob->query("equipped") )
                return notify_fail("铁算盘说道：" + ob->query("name") + "还穿在身上呢，先脱下来(remove)。\n");
        if( ob->query("no_drop") || ob->query("no_give") )
                return notify_fail("铁算盘说道：这东西我可收不得。\n");
        if( sizeof(all_inventory(ob)) )
                return notify_fail("铁算盘说道：里头还装着东西呢，先倒空。\n");
        if( me->is_busy() )
                return notify_fail("你现在正忙着呢。\n");

        id = me->query("id");
        vault = ensure_vault(id);
        items = vault["items"];

        // 可堆叠物品（药、符）记数量，普通物品按 1 件算
        amount = 1;
        if( function_exists("query_amount", ob) )
                amount = (int)ob->query_amount();
        if( amount < 1 )
                amount = 1;

        now = time();
        rec = ([
                "file"          : base_name(ob),
                "name"          : ob->query("name"),
                "ids"           : ob->query_my_id(),
                "dbase"         : ob->query_entire_dbase(),
                "num"           : amount,
                "stored_at"     : now,
                "settled"       : now,
        ]);
        label = item_label(rec);
        items += ({ rec });
        vault["items"] = items;
        if( !safe_save() )
        {
                // 账本写不进去就别把玩家的东西吃掉：回滚刚加的那条
                kept = ({});
                for( k = 0; k < sizeof(items) - 1; k++ )
                        kept += ({ items[k] });
                if( sizeof(kept) )
                        vault["items"] = kept;
                else
                        map_delete(vaults, id);
                return notify_fail("铁算盘说道：账本一时写不进去，您的东西先收好，过会儿再来。\n");
        }

        destruct(ob);
        me->start_busy(1);
        message_vision("$N把" + rec["name"] + "存进了钱庄保险箱。\n", me);
        tell_object(me, CYN "铁算盘说道：好嘞，" + label + "收在第 " +
                chinese_number(sizeof(items)) + " 号。每件每天 2 文，从您的存款里扣；" +
                "取出来(qv <编号>)就不再计费了。" NOR "\n");
        return 1;
}

// 取：按编号取回
int withdraw_item(object me, string arg)
{
        object ob;
        mapping vault, rec, dbase;
        mapping *items, *rest;
        string id, *ids, *fields;
        int num, i, v, n;

        if( !objectp(me) || !arg || sscanf(arg, "%d", num) != 1 )
                return notify_fail("铁算盘说道：要取第几号？(qv <编号>，先 baoxian 看账本)\n");
        id = me->query("id");
        items = items_of(id);
        if( !items || !sizeof(items) )
                return notify_fail("铁算盘说道：您在本庄没有寄存物品。\n");
        if( num < 1 || num > sizeof(items) )
                return notify_fail("铁算盘说道：没有这个编号。\n");
        if( me->is_busy() )
                return notify_fail("你现在正忙着呢。\n");

        // 取之前先把已经满一天的保管费结掉，取走后这一件不再计费
        settle_player(id, 0);

        items = items_of(id);
        if( !items || num > sizeof(items) )
                return notify_fail("铁算盘说道：没有这个编号。\n");
        rec = items[num - 1];
        dbase = rec["dbase"];
        ids = rec["ids"];
        v = (int)rec["num"];

        ob = new(rec["file"]);
        if( !ob )
                return notify_fail("铁算盘说道：糟糕，东西找不着了。\n");
        if( function_exists("init_weapon", ob) )
                ob->init_weapon(1);
        ob->set_name(rec["name"], ids);
        ob->setup();
        if( mapp(dbase) )
        {
                fields = keys(dbase);
                for( i = 0; i < sizeof(fields); i++ )
                {
                        if( fields[i] == "actions" )
                                continue;
                        ob->set(fields[i], dbase[fields[i]]);
                }
        }
        if( v > 1 && function_exists("set_amount", ob) )
                ob->set_amount(v);
        if( !ob->move(me) )
        {
                destruct(ob);
                return notify_fail("铁算盘说道：客官身上拿不下了。\n");
        }

        rest = ({});
        for( i = 0; i < sizeof(items); i++ )
                if( i != num - 1 )
                        rest += ({ items[i] });
        n = sizeof(rest);
        if( n )
                vaults[id]["items"] = rest;
        else
                map_delete(vaults, id);
        safe_save();

        me->start_busy(1);
        message_vision("$N从钱庄保险箱里取出了" + rec["name"] + "。\n", me);
        tell_object(me, CYN "铁算盘说道：您拿好，" + item_label(rec) +
                "从今天起不再收保管费了。" NOR "\n");
        return 1;
}

// 查账本
int list_items(object me)
{
        mapping vault;
        mapping *items;
        string out, unpaid, id;
        int i, days;

        if( !objectp(me) )
                return 0;
        id = me->query("id");
        items = items_of(me->query("id"));
        if( !items || !sizeof(items) )
        {
                tell_object(me, CYN "铁算盘翻开账本看了看：您在本庄没有寄存物品。" NOR "\n");
                return 1;
        }
        out = HIC "铁算盘翻开账本：\n" NOR;
        for( i = 0; i < sizeof(items); i++ )
        {
                days = (time() - (int)items[i]["stored_at"]) / DAY_SECONDS;
                out += sprintf("  %2d. %-28s 数量 %-3d 已存 %-3d 天  保管费 %s\n",
                        i + 1, item_label(items[i]), (int)items[i]["num"], days,
                        fee_str(days * FEE_PER_ITEM));
        }
        out += sprintf("共 %d 件，每天扣 %s（每件 2 文），从您的钱庄存款里自动扣除。\n",
                sizeof(items), fee_str(sizeof(items) * FEE_PER_ITEM));
        vault = vaults[id];
        if( mapp(vault) && (int)vault["unpaid_since"] )
        {
                unpaid = sprintf(HIR "注意：存款不足，已经欠费 %d 小时，请尽快存钱(deposit)；欠费满三天物品将被处置。\n" NOR,
                        (time() - (int)vault["unpaid_since"]) / HEART_SECONDS);
                out += unpaid;
        }
        out += "存入：cun <物品>　　取出：qv <编号>\n";
        tell_object(me, out);
        return 1;
}
