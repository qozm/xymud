// tianyand.c
// 天眼通测距（finddist）的出口缓存 daemon。
//
// 背景：finddist 的 BFS 原先在主流程里对沿途每个房间 load_object，
// 空房间会被 clean_up 回收，导致每次提问都可能现场编译成百上千个
// 房间文件——千里眼要好几秒才回话，还把整个驱动卡住。
//
// 方案：把「房间 → 出口表」缓存下来（跨重启存盘）。
// - 已加载的房间：用实时出口（最准，随机迷宫也不怕），顺带刷新缓存；
// - 未加载的房间：直接用缓存，不 load_object；
// - 既没加载也没缓存的房间：记入补缓存队列，由后台分批加载入库。
// 这样 finddist 永远秒回；冷区域第一次问报「太远了」，
// 后台补完缓存后紧接着的下一次提问就有步数了。

inherit F_SAVE;

#define CACHE_TTL       (86400 * 7)   // 缓存有效期：7 天
#define NEG_TTL         3600          // 负缓存（加载失败的房间）有效期：1 小时
#define FILL_BATCH      30            // 后台每拍加载的房间数
#define FILL_INTERVAL   0.5           // 后台加载间隔（秒）
#define FILL_QUEUE_MAX  4000          // 补缓存队列上限，防失控
#define SAVE_EVERY      300           // 存盘节流（秒）

// room_path -> ({ int 记录时间, mapping 出口表 })，出口表为 0 表示加载失败
mapping cache = ([]);

// ── 动作边（隐藏通路）────────────────────────────────────────────────────
// init() 里 add_action 的命令（潜水 dive、跳涧 jump、翻石壁 jump shi bi…）
// 不在 set("exits") 里，而 finddist 的 BFS 只认 exits，于是潭里、洞里的目标
// 永远算不出步数，只会回一句「太远了，算不出步数」——机器人因此只知道
// 「大致在碧波潭一带」，却不知道往哪走、还差几步。
// 这里把已知的动作边并进出口表：测距能穿过隐藏通路，机器人还能拿到
// 首步方向（先往 dive / 先往 jump）。
//
// 方向名用动作原词；具体命令由房间自己决定（jump / jump shi bi / dive /
// dive dong / jump bridge / open guancai），机器人按当前房间发完整命令，
// 并在 mudbot/map.py 的 SPECIAL_EDGES / ACTION_HINTS 里有对应的镜像表。
// 带门槛的边（盘丝岭跃涧要 40 级 + 黄钱、跳泾水桥要幽冥丹）BFS 照样会算
// 步数，机器人自己会在寻路阶段按等级/道具门槛拦下来并先去补条件。
// nosave：这是编译期静态表，不能参与 save/restore。
// FluffOS restore_object(file) 不带 flag 时会先把所有非 nosave 变量清零再读档，
// 旧存档里没有 special_edges，重载 daemon 后它会变成 0，merge_special 索引即报
// "*Value being indexed is zero"。
nosave mapping special_edges = ([
    // 碧波潭：古渡口 dive 潜到潭底小径（身上要有避水咒或龙宫门派）
    "/d/qujing/bibotan/gudu"       : ([ "dive" : "/d/qujing/bibotan/tandi3" ]),
    // 碧波潭后花园八卦阵：任意一卦房 jump 跳进芙蓉亭（暗房）
    "/d/qujing/bibotan/hua_qian"   : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_dui"    : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_gong"   : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_kan"    : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_ken"    : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_kun"    : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_li"     : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    "/d/qujing/bibotan/hua_zhen"   : ([ "jump" : "/d/qujing/bibotan/furong" ]),
    // 龙宫：东海之滨 dive 潜到海底（同样要避水咒）
    "/d/changan/eastseashore"     : ([ "dive" : "/d/sea/under1" ]),
    // 鹰涧深涧：lakeside3 dive（要避水咒）
    "/d/qujing/yingjian/lakeside3": ([ "dive" : "/d/qujing/yingjian/jiandi1" ]),
    // 盘丝岭涧口跃涧
    "/d/qujing/pansi/jiankou1"    : ([ "jump" : "/d/qujing/pansi/jiankou2" ]),
    "/d/qujing/pansi/jiankou2"    : ([ "jump" : "/d/qujing/pansi/jiankou1" ]),
    // 大雪山雪阶翻石壁（命令是 jump shi bi）
    "/d/xueshan/xuejie"           : ([ "jump" : "/d/xueshan/wuchang-s" ]),
    "/d/xueshan/xuejie-2"         : ([ "jump" : "/d/xueshan/shanpo" ]),
    "/d/xueshan/xuejie-3"         : ([ "jump" : "/d/xueshan/no4-enter" ]),
    // 无底洞：小庙前殿 knock 敲开木门进寝室（再 out 到彩楼直达洞内）；
    // 山顶 dive dong 跳进洞门（dong.c 的 do_dive 要参数 dong，方向名仍记
    // dive，机器人按房间发 dive dong）。没有 knock 这条边，洞内/山腹/洞门
    // 整片从张家村走不进去。
    "/d/qujing/wudidong/temple-qiandian": ([ "knock" : "/d/qujing/wudidong/bedroom" ]),
    "/d/qujing/wudidong/dong"           : ([ "dive" : "/d/qujing/wudidong/dong1" ]),
    // 阴曹地府：带幽冥丹（或阎罗地府弟子）在泾水桥 jump bridge 进阴阳界；
    // 鬼门关 north 由 do_pass 穿门进招魂司；超生贵道门 out 到黑暗之中，
    // open guancai 踢开棺材回长安荒坟堆。
    "/d/changan/bridge"                 : ([ "jump bridge" : "/d/death/gate" ]),
    "/d/death/new-out6"                 : ([ "north" : "/d/death/new-zhaopo" ]),
    "/d/death/guidaomen"                : ([ "out" : "/d/death/out" ]),
    "/d/death/out"                      : ([ "open guancai" : "/d/changan/fendui" ]),
]);

nosave string *fill_queue = ({});
nosave int filling = 0;
nosave int last_save = 0;

void create()
{
    seteuid(ROOT_UID);
    restore();
}

void remove()
{
    save();
}

string query_save_file() { return DATA_DIR + "tianyand"; }

// 剥掉克隆号后缀（"#123"），统一用 base path 做缓存键
string norm_path(string p)
{
    int idx;

    if (!p || p == "") return "";
    idx = strsrch(p, "#");
    if (idx > 0) p = p[0..idx-1];
    return p;
}

// 出口表规范化：只保留 dir -> 目标路径字符串
mapping norm_exits(mapping exits)
{
    string *dirs;
    mapping out;
    mixed dest;
    int i;

    if (!mapp(exits)) return 0;
    out = ([]);
    dirs = keys(exits);
    for (i = 0; i < sizeof(dirs); i++) {
        dest = exits[dirs[i]];
        if (stringp(dest)) out[dirs[i]] = dest;
        else if (objectp(dest)) out[dirs[i]] = file_name(dest);
    }
    return sizeof(out) ? out : 0;
}

void note_exits(string room_path, mapping exits)
{
    mapping ex;

    room_path = norm_path(room_path);
    ex = norm_exits(exits);
    if (room_path == "" || !ex) return;
    cache[room_path] = ({ time(), ex });
    if (time() - last_save > SAVE_EVERY) {
        last_save = time();
        save();
    }
}

// 把动作边并进出口表：返回新的 mapping，不动缓存
// （缓存只存服务端真实出口，动作边是「服务端静态表」的一部分，实时补即可）
mapping merge_special(string room_path, mapping exits)
{
    mapping sp;
    mapping out;
    string *dirs;
    int i;

    room_path = norm_path(room_path);
    if (!mapp(special_edges)) return exits;
    sp = special_edges[room_path];
    if (!mapp(sp)) return exits;
    out = ([]);
    if (mapp(exits))
    {
        dirs = keys(exits);
        for (i = 0; i < sizeof(dirs); i++) out[dirs[i]] = exits[dirs[i]];
    }
    dirs = keys(sp);
    for (i = 0; i < sizeof(dirs); i++) out[dirs[i]] = sp[dirs[i]];
    return out;
}

// BFS 查出口：已加载的房间返回实时出口（顺带刷新缓存），未加载的查缓存。
// 返回 0 表示既没加载也没缓存（或缓存过期），调用方自行记入补缓存队列。
mapping query_exits(string room_path)
{
    object room;
    mapping ex;
    mixed ent;

    room_path = norm_path(room_path);
    if (room_path == "") return 0;
    room = find_object(room_path);
    if (objectp(room)) {
        ex = norm_exits(room->query("exits"));
        if (ex) {
            cache[room_path] = ({ time(), ex });
            return merge_special(room_path, ex);
        }
        // 已加载但确实没有出口（死路房间）：记负缓存，
        // 免得每次 BFS 都把它当冷房间反复记入补缓存队列
        cache[room_path] = ({ time(), 0 });
        return 0;
    }
    ent = cache[room_path];
    if (!arrayp(ent) || sizeof(ent) != 2) return 0;
    if (!mapp(ent[1])) {
        // 负缓存：以前加载失败，短时间内别再折腾
        if (time() - ent[0] < NEG_TTL) return 0;
        map_delete(cache, room_path);
        return 0;
    }
    if (time() - ent[0] >= CACHE_TTL) return 0;
    return merge_special(room_path, ent[1]);
}

// 后台补缓存：把 BFS 撞到的冷房间排进队列，分批加载出口入库。
// 只排没有新鲜缓存的房间；加载失败的记负缓存，避免无限重试。
// 新一批排在队首：机器人/玩家会反复提问，最新一次 BFS 的前沿是离
// 目标最近的房间，优先补完它们才能让下一次提问算出步数——不排队首
// 会被早前远距离查询积压的几百个路由房间挡住，收敛要几十秒。
void request_fill(string *paths)
{
    string p;
    mixed ent;
    string *fresh;
    int i;

    if (!arrayp(paths)) return;
    fresh = ({});
    for (i = 0; i < sizeof(paths); i++) {
        p = norm_path(paths[i]);
        if (!p || p == "") continue;
        if (member_array(p, fill_queue) != -1) continue;
        if (member_array(p, fresh) != -1) continue;
        if (sizeof(fill_queue) >= FILL_QUEUE_MAX) break;
        ent = cache[p];
        if (arrayp(ent) && sizeof(ent) == 2) {
            // 已有缓存：新鲜的普通缓存跳过，负缓存过期后允许重试
            if (mapp(ent[1]) && time() - ent[0] < CACHE_TTL) continue;
            if (!mapp(ent[1]) && time() - ent[0] < NEG_TTL) continue;
        }
        fresh += ({ p });
    }
    if (sizeof(fresh))
        fill_queue = fresh + fill_queue;
    if (sizeof(fill_queue) && !filling) {
        filling = 1;
        remove_call_out("process_fill");
        call_out("process_fill", 0.2);
    }
}

void process_fill()
{
    string p;
    object room;
    mapping ex;
    mixed err;
    int i, n;

    remove_call_out("process_fill");
    filling = 0;
    n = sizeof(fill_queue) > FILL_BATCH ? FILL_BATCH : sizeof(fill_queue);
    for (i = 0; i < n; i++) {
        p = fill_queue[i];
        room = 0;
        err = catch(room = load_object(p));
        if (stringp(err) || !objectp(room)) {
            // 加载失败（虚拟房间/路径无效等）：记负缓存，TTL 内不再重试
            cache[p] = ({ time(), 0 });
            continue;
        }
        ex = 0;
        err = catch(ex = norm_exits(room->query("exits")));
        if (stringp(err)) ex = 0;
        if (ex) cache[p] = ({ time(), ex });
    }
    fill_queue = fill_queue[n..];
    if (sizeof(fill_queue)) {
        filling = 1;
        call_out("process_fill", FILL_INTERVAL);
    }
    if (time() - last_save > SAVE_EVERY) {
        last_save = time();
        save();
    }
}

// 运维查看用
mapping query_cache() { return cache; }
mapping query_special_edges() { return special_edges; }
int query_cache_size() { return sizeof(cache); }
int query_fill_queue() { return sizeof(fill_queue); }
