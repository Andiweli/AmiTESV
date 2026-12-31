// Scenario 41: placed things can be taken: looked at, prompted, in the pack after a press.
#include "ingame_harness.h"

namespace {
struct Thing { u32 cell, ref; const char *name; };
constexpr Thing THINGS[] = {
    {0xB6BE6, 0x109821, "Clairvoyance in Embershard Mine"},
};
void take(const Thing &t) {
    IgV3 at;
    if (!ig_ref(t.ref, &at)) { IG_CHECK(false, "%s is there", t.name); return; }
    const bool near = ig_approach(t.ref);
    IG_CHECK(near, "%s is offered from somewhere around it (last: %08X \"%s\")", t.name, (unsigned)ig_offered(), ig_prompt().c_str());
    if (!near) return;
    const std::string says = ig_prompt();
    const u32 base = osk_app_item_info()->target_base;
    const s32 had = osk_inv_count(osk_inv_player(), base);
    ig_press(OSK_BTN_CROSS, 40);
    IG_CHECK(osk_inv_count(osk_inv_player(), base) > had && osk_witems_is_taken(t.ref), "%s is taken (\"%s\")", t.name, says.c_str());
}
}

void ig_pickup(const std::string &data) {
    if (!ig_boot(data, IG_TAMRIEL, {19700.f, -44700.f, 0.f}, 0.f, 13.f)) { IG_CHECK(false, "the game starts"); return; }
    ig_until(900, ig_arrived), ig_idle(30), ig_read_boxes(true), ig_hurry(true);
    ig_console("tgm");
    const char *only = std::getenv("IG_ONLY");
    for (const Thing &t : THINGS) {
        if (only && !std::strstr(t.name, only)) continue;
        IG_CHECK(ig_travel(0, t.cell, {724.f, 1711.f, 8300.f}, 0.f), "to %s", t.name);
        ig_idle(60);
        take(t);
    }
    ig_shutdown();
}
