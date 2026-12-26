/* Test builds: the player and the people near Riverwood into the log, to compare runs on different machines. */
#include "actor/actor.h"
#include "core/log.h"
static void osk_watch(unsigned frame) {
    static OskActorState a[256];
    if (frame % 150) return;
    u32 n = osk_actors_list(a, 256), near = 0;
    for (u32 i = 1; i < n; i++) /* by ref */
        for (u32 k = i; k && a[k].ref_id < a[k - 1].ref_id; k--) { OskActorState t = a[k]; a[k] = a[k - 1], a[k - 1] = t; }
    for (u32 i = 0; i < n; i++)
        if (a[i].loaded) near++, OSK_LOGI("watch %u: %08x %.0f %.0f %.0f h %.2f moving %d rests %d talk %d vis %d", frame, (unsigned)a[i].ref_id, (double)a[i].pos[0], (double)a[i].pos[1], (double)a[i].pos[2], (double)a[i].heading, a[i].moving, a[i].rests, a[i].talking, a[i].visible);
    OSK_LOGI("watch %u: %u listed, %u loaded", frame, (unsigned)n, (unsigned)near);
}
