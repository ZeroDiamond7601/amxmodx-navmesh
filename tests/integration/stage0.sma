// Isolated test server only. No client commands or gameplay overrides.
#include <amxmodx>
#include <navmesh>

#define BURST 32
new g_ids[BURST], g_received;
new g_request, g_broadcasts, g_completions;

public plugin_init()
{
    register_plugin("Stage 0 observer", "1", "NavMesh Core");
    register_srvcmd("nav_stage0_status", "report");
    register_srvcmd("nav_stage0_run", "trial");
    register_srvcmd("nav_stage0_retire", "retire");
    register_srvcmd("nav_stage0_resume", "resume_listener");
    register_srvcmd("nav_stage0_poll", "poll");
    register_logevent("round_start", 2, "1=Round_Start");
    register_logevent("round_end", 2, "1=Round_End");
    register_event("HLTV", "round_reset", "a", "1=0", "2=0");
}

public round_start() { server_print("[stage0] native round start"); }
public round_end() { server_print("[stage0] native round end"); }
public round_reset() { server_print("[stage0] native round reset"); }

public poll() { nav_process_async(); }

public report()
{
    new text[1024];
    nav_map_status(text, charsmax(text));
    server_print("[stage0] events=%d completions=%d pair=%d", g_broadcasts, g_completions, nav_pair_status());
    for (new i = 0; i < strlen(text); i += 140)
        server_print("[stage0] %.140s", text[i]);
}

public trial()
{
    new map[64];
    get_mapname(map, charsmax(map));
    if (!nav_load_pair(map)) {
        report();
        return;
    }
    report();
    new generation = nav_map_generation();
    new events = g_broadcasts;
    if (nav_load("maps/nonexistent-stage0.nav") || nav_map_generation() != generation || events != g_broadcasts)
        set_fail_state("Rejected load changed the world");
    report();
    new Float:start[3], Float:goal[3];
    nav_get_area_center(0, start);
    goal = start;
    goal[0] += 1.0;
    g_request = nav_build_path_async(start, goal);
    nav_process_async();
    nav_process_async();
    server_print("[stage0] queued=%d", g_request);
}

public nav_on_map_loaded(bsp_loaded, nav_loaded, area_count)
{
    g_broadcasts++;
    server_print("[stage0] broadcast=%d flags=%d/%d areas=%d", g_broadcasts, bsp_loaded, nav_loaded, area_count);
}

stock submit(count)
{
    new Float:start[3], Float:goal[3];
    nav_get_area_center(0, start);
    goal = start;
    goal[0] += 1.0;
    for (new i = 0; i < count; ++i) {
        g_ids[i] = nav_build_path_async(start, goal);
        if (g_ids[i] <= 0)
            set_fail_state("Burst submission failed");
    }
}

public retire()
{
    // No frame boundary between enqueue and replacement.
    submit(BURST);
    new map[64], generation = nav_map_generation();
    get_mapname(map, charsmax(map));
    if (!nav_load_pair(map) || generation == nav_map_generation())
        set_fail_state("Replacement failed");
    arrayset(g_ids, 0, BURST);
    submit(1);
    if (!pause("ac", "stage0_listener.amxx"))
        set_fail_state("Listener pause failed");
}

public resume_listener()
{
    if (g_received != 1 || !unpause("ac", "stage0_listener.amxx"))
        set_fail_state("Listener resume failed");
    submit(BURST);
}

public nav_on_path_computed(task_id, path_id, Float:length, success)
{
    if (!g_request || g_request != task_id) {
        for (new i = 0; i < BURST; ++i) {
            if (task_id <= 0 || g_ids[i] != task_id) continue;
            g_ids[i] = 0;
            if (!success || length != 1.0 || nav_path_get_segment_count(path_id) != 2)
                set_fail_state("Invalid burst result");
            nav_path_destroy(path_id);
            if (++g_received == BURST + 1)
                server_print("[stage0] burst delivered=%d", g_received);
            return;
        }
        set_fail_state("Stale or repeated task");
        return;
    }
    g_completions++;
    nav_process_async();
    new segments = nav_path_get_segment_count(path_id);
    server_print("[stage0] result=%d success=%d length=%.3f segments=%d", g_completions, success, length, segments);
    if (!success || length <= 0.0 || segments < 1 || g_completions != 1)
        set_fail_state("Invalid or repeated callback");
    if (nav_path_clear_all() || nav_unload() || nav_load() || !nav_request_reload())
        set_fail_state("Invalid reentry policy");
    nav_path_destroy(path_id);
}
