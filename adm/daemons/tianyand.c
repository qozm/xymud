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
            return ex;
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
    return ent[1];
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
int query_cache_size() { return sizeof(cache); }
int query_fill_queue() { return sizeof(fill_queue); }
