// Loaded after stage0.amxx in the isolated listener trial only.
#include <amxmodx>
#include <navmesh>

new g_count;

public plugin_init()
{
    register_plugin("Stage 0 listener", "1", "NavMesh Core");
    register_srvcmd("nav_stage0_count", "report_listener");
}

public report_listener()
{
    server_print("[listener] count=%d", g_count);
}

public nav_on_path_computed(task_id, path_id, Float:length, success)
{
    // The earlier listener requested destruction during this same broadcast.
    if (task_id <= 0 || !success || length != 1.0 || nav_path_get_segment_count(path_id) != 2)
        set_fail_state("Path expired during broadcast");
    ++g_count;
}
