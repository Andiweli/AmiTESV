// Scenario 35: gates that a lever works, across saved games (Saarthal, issue #184):
//   - saved at any moment of their way up or down, they are found where they were going, and the lever still turns them round
//   - a saved game that holds the trap of Saarthal the wrong way round is put right, the trap itself stays shut
#include "ingame_harness.h"

namespace {
constexpr u32 SAARTHAL = 0x15220, LEVER = 0xBC8B8, AMULET = 0x79B2E, QUEST = 0x1F252;
constexpr u32 BARS[] = {0xB9759, 0xB9755, 0x1032DC}; // two ways in, and one of those that only fill the gaps
int up() { // how many of them stand in the way; -1: what is seen is not what the quests say
    int n = 0;
    for (u32 ref : BARS) {
        int open, solid;
        f32 t;
        if (!osk_app_test_gate(ref, &open, &t, &solid)) return -2;
        if (t != (open ? 1.f : 0.f) || (ig_var(ref, "isOpen") != 0) != (open != 0)) return -1;
        n += !open;
    }
    return n;
}
bool back(const std::vector<u8> &img, int frames) {
    const u32 done = ig_frame()->transitions_done;
    if (osk_app_load_state(img.data(), (u32)img.size()) != OSK_OK || !ig_settle(done)) return false;
    ig_idle(frames);
    return true;
}
} // namespace

void ig_gates(const std::string &data) {
    if (!ig_boot(data, IG_TAMRIEL, {-84700.f, 8000.f, -4000.f}, 0.f, 12.f)) { IG_CHECK(false, "Rorikstead"); return; }
    ig_console("tgm");
    for (int stage : {10, 20, 30}) ig_console(("setstage MG02 " + std::to_string(stage)).c_str());
    IG_CHECK(ig_travel(0, SAARTHAL, {-384.f, 4000.f, -250.f}, 3.f), "to Saarthal");
    ig_idle(300);
    IG_CHECK(up() == 0, "the bars are down as the player comes (%d)", up());
    const std::vector<u8> before = ig_save();
    for (int way = 0; way < 2; way++) // up by the amulet, down again by the spell on the wall
        for (int at : {2, 10, 30, 60}) {
            IG_CHECK(back(before, 240), "loads");
            osk_quest_activate(ig_qs(), AMULET, 0x14);
            if (way) ig_idle(300), IG_CHECK(up() == 3, "the trap is shut (%d)", up()), osk_quest_activate(ig_qs(), LEVER, 0x14);
            ig_idle(at);
            const std::vector<u8> moving = ig_save();
            IG_CHECK(back(moving, 330), "loads");
            IG_CHECK(up() == (way ? 0 : 3), "saved %d frames into their way %s: %d are up", at, way ? "down" : "up", up());
            osk_quest_activate(ig_qs(), LEVER, 0x14);
            ig_idle(300);
            IG_CHECK(up() == (way ? 3 : 0), "and the lever turns them round (%d)", up());
        }
    IG_CHECK(back(before, 240), "loads");
    osk_quest_activate(ig_qs(), LEVER, 0x14);
    ig_idle(130); // (left alone longer, they are put right here already)
    IG_CHECK(up() == 3, "up without the amulet (%d)", up());
    const std::vector<u8> wrong = ig_save();
    IG_CHECK(back(wrong, 900), "loads");
    IG_CHECK(up() == 0, "a saved game with the bars up before the trap: they come down (%d)", up());
    osk_quest_activate(ig_qs(), AMULET, 0x14);
    ig_idle(1500);
    IG_CHECK(osk_quest_stage_done(ig_qs(), QUEST, 40) && up() == 3, "the trap itself stays shut (%d)", up());
    ig_budget("gates");
    ig_shutdown();
}
