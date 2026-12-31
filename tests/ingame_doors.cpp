// Scenario 53: through the door (issue #263). Whoever is seen going through a door is at its other side when the player follows, or
// as far on their way from there as the time allows: people on their day's round, out of a house, into one and from one into another,
// in a walled town; with a save loaded in between; people a quest sends; those who fight the player or run from him.
#include "ingame_harness.h"
#include <cstdlib>
#include <map>

namespace {
constexpr u32 CITY = 0x1A26F;
struct Gone { u32 ref = 0, world = 0, cell = 0; IgV3 at{}, out{}; f32 heading = 0.f; int frames = 0; f32 hour = 0.f; bool sent = false; }; // who, to where, from which spot, where its door lets one out
bool place_of(u32 ref, u32 *w, u32 *c, IgV3 *p) { // for the game: a quest's word before the schedule's
    f32 pos[3], rot[3];
    OskActorState s;
    if (osk_quest_ref_moved(ig_qs(), ref, pos, rot, w, c)) { *p = {pos[0], pos[1], pos[2]}; return true; }
    if (!osk_actors_get(ref, &s)) return false;
    *w = s.world, *c = s.cell, *p = {s.pos[0], s.pos[1], s.pos[2]};
    return true;
}
// The door here nearest to `at` that leads there.
bool door_to(u32 world, u32 cell, IgV3 at, Gone *g) {
    const OskWorldCell *cells[64];
    const u32 n = osk_world_ready_cells(cells, 64);
    f32 best = 700.f;
    for (u32 i = 0; i < n; i++)
        for (u32 k = 0; k < cells[i]->door_count; k++) {
            const OskDoorLink &l = cells[i]->doors[k];
            IgV3 p;
            if ((l.flags & OSK_DOORLINK_DEST_INTERIOR ? l.dest_cell_form_id != cell : !world || l.dest_world_form_id != world) || !ig_ref(l.ref_form_id, &p)) continue;
            const f32 d = ig_dist(p, at);
            if (d >= best) continue;
            best = d, g->out = {l.dest_pos[0], l.dest_pos[1], l.dest_pos[2]}, g->heading = l.dest_rot[2];
        }
    return best < 700.f;
}
// Somebody (who: only this one) goes through a door here within so many frames.
Gone somebody_leaves(int frames, u32 who = 0) {
    std::map<u32, IgV3> was;
    const u32 here = ig_frame()->location_form;
    const bool in = ig_frame()->interior;
    for (int f = 0; f < frames; f++) {
        ig_idle(1);
        std::map<u32, IgV3> now;
        for (const OskActorState &a : ig_actors()) if (a.loaded && !a.dead && (!who || a.ref_id == who)) now[a.ref_id] = {a.pos[0], a.pos[1], a.pos[2]};
        for (const auto &p : was) {
            if (now.count(p.first)) continue;
            Gone g;
            IgV3 at;
            if (!place_of(p.first, &g.world, &g.cell, &at) || (in ? g.cell == here : !g.cell && g.world == here) || !door_to(g.world, g.cell, p.second, &g)) continue;
            g.ref = p.first, g.at = p.second, g.frames = f, g.hour = ig_frame()->hour, g.sent = osk_quest_ai_current_package(ig_qs(), p.first) != 0;
            return g;
        }
        was = now;
    }
    return {};
}
// The player goes after them, `late` frames later: how far from the door they are there (-1: not there), and are they on their feet.
f32 after(const Gone &g, int late, IgV3 *at = nullptr) {
    ig_idle(late);
    if (!ig_travel(g.world, g.cell, g.out, g.heading, true)) return -1.f;
    OskActorState s;
    if (!osk_actors_get_loaded(g.ref, &s)) return -1.f;
    if (at) *at = {s.pos[0], s.pos[1], s.pos[2]};
    return ig_dist({s.pos[0], s.pos[1], s.pos[2]}, g.out);
}
void hour(f32 h) { char t[48]; std::snprintf(t, sizeof t, "set gamehour to %.2f", (double)h), ig_console(t), ig_idle(5); }

void probe(const char *what, u32 world, u32 cell, IgV3 at, f32 h, int frames) {
    hour(h);
    if (!ig_travel(world, cell, at, 0.f)) { std::printf("PROBE %s: no arrival\n", what); return; }
    ig_idle(60);
    for (int n = 0; n < 4; n++) {
        const Gone g = somebody_leaves(frames);
        if (!g.ref) { std::printf("PROBE %s %.1f: nobody leaves (any more)\n", what, (double)h); return; }
        IgV3 p{};
        const f32 d = after(g, 20, &p);
        u32 w = 0, c = 0;
        IgV3 q{};
        place_of(g.ref, &w, &c, &q);
        std::printf("PROBE %s %.2f: %08x after %d frames to %08x/%08x: %.0f from the door; now %08x/%08x, %.0f from it\n", what, (double)ig_frame()->hour, (unsigned)g.ref, g.frames, (unsigned)g.world, (unsigned)g.cell, (double)d, (unsigned)w, (unsigned)c, (double)ig_dist(q, g.out));
        ig_travel(world, cell, at, 0.f), ig_idle(30);
    }
}

f32 since(f32 h) { return std::fmod(ig_frame()->hour - h + 24.f, 24.f) * 180.f; } // seconds of the game's clock (20 to 1)
bool back(const std::vector<u8> &img) {
    const u32 done = ig_frame()->transitions_done;
    return osk_app_load_state(img.data(), (u32)img.size()) == OSK_OK && ig_settle(done);
}
struct Case { const char *what; u32 world, cell; IgV3 at; f32 hour; u32 to_world, to_cell; int late; bool saved; };
// The first who leaves that place through a door after that hour is followed, and is there: no farther than they can have walked.
void follow(const Case &k) {
    ig_travel(IG_TAMRIEL, 0, {4000.f, -20000.f, -5000.f}, 0.f); // (nobody about while the clock is set)
    hour(k.hour);
    ig_idle(30);
    if (!ig_travel(k.world, k.cell, k.at, 0.f)) { IG_CHECK(false, "%s: the place", k.what); return; }
    Gone g = somebody_leaves(1800);
    for (int n = 0; n < 6 && g.ref && !(k.to_cell ? g.cell == k.to_cell : k.to_world ? g.world == k.to_world : true); n++) g = somebody_leaves(1800);
    if (!g.ref) { IG_CHECK(false, "%s: somebody goes through a door", k.what); return; }
    if (k.saved) IG_CHECK(back(ig_save()), "%s: saved and loaded", k.what);
    const f32 d = after(g, k.late), s = (f32)k.late / 30.f + (k.saved ? 3.7f : 2.f), clock = since(g.hour); // (played: the door's fade, a second there)
    u32 w = 0, c = 0;
    IgV3 q{};
    place_of(g.ref, &w, &c, &q);
    IG_CHECK(d >= 0.f && d < 200.f + (g.sent ? 380.f : 150.f) * s, "%s: %08x (%s) is behind the door, %.0f from it after %.1f s (%08x/%08x, %.2f h)", k.what, (unsigned)g.ref, g.sent ? "a quest's package" : "the day's round", (double)d, (double)s, (unsigned)w, (unsigned)c, (double)ig_frame()->hour);
    IG_CHECK(clock < s + 1.f, "%s: the clock stood still while the game loaded (%.1f s went by)", k.what, (double)clock);
}
}

void ig_doors(const std::string &data) {
    if (!ig_boot(data, IG_TAMRIEL, {19700.f, -44700.f, 0.f}, 0.f, 13.f)) { IG_CHECK(false, "the game starts"); return; }
    ig_until(900, ig_arrived), ig_idle(30), ig_hurry(true), ig_read_boxes(true);
    ig_console("tgm");
    if (const char *e = std::getenv("OSK_DOOR_PROBE")) {
        const f32 h = (f32)std::atof(e);
        probe("street", CITY, 0, {20800, -8064, -3560}, h, 1800);
        probe("wind district", CITY, 0, {22300, -5200, -3000}, h, 1800);
        if (std::getenv("OSK_DOOR_STREETS")) return;
        struct In { u32 cell; IgV3 at; };
        std::vector<In> in;
        for (const IgV3 &p : {IgV3{20800, -8064, -3560}, IgV3{22300, -5200, -3000}, IgV3{24500, -9500, -3400}}) {
            ig_travel(CITY, 0, p, 0.f);
            const OskWorldCell *cells[64];
            const u32 n = osk_world_ready_cells(cells, 64);
            for (u32 i = 0; i < n; i++)
                for (u32 k = 0; k < cells[i]->door_count; k++) {
                    const OskDoorLink &l = cells[i]->doors[k];
                    bool had = !(l.flags & OSK_DOORLINK_DEST_INTERIOR);
                    for (const In &x : in) had = had || x.cell == l.dest_cell_form_id;
                    if (!had) in.push_back({l.dest_cell_form_id, {l.dest_pos[0], l.dest_pos[1], l.dest_pos[2]}});
                }
        }
        for (const In &x : in) { char t[24]; std::snprintf(t, sizeof t, "cell %x", (unsigned)x.cell); probe(t, 0, x.cell, x.at, h, 1200); }
        return;
    }
    static const Case k[] = {
        {"from the street into a house", CITY, 0, {20800, -8064, -3560}, 20.05f, 0, 0, 5, false},
        {"... some seconds later", CITY, 0, {20800, -8064, -3560}, 20.05f, 0, 0, 90, false},
        {"... with a save loaded in between", CITY, 0, {20800, -8064, -3560}, 20.05f, 0, 0, 5, true},
        {"out of the city's gate", CITY, 0, {20800, -8064, -3560}, 8.05f, IG_TAMRIEL, 0, 5, false},
        {"out of an inn", 0, 0x1605E, {-125, -1102, 68}, 19.9f, CITY, 0, 5, false},
        {"... with a save loaded in between", 0, 0x1605E, {-125, -1102, 68}, 19.9f, CITY, 0, 5, true},
        {"from one hall into the next", 0, 0x165A3, {-448, -128, -320}, 19.9f, 0, 0x80C6A, 5, false},
        {"... with a save loaded in between", 0, 0x165A3, {-448, -128, -320}, 19.9f, 0, 0x80C6A, 5, true},
    };
    const char *only = std::getenv("OSK_DOOR_CASE"); // (one of them, while working on it)
    for (u32 i = 0; i < OSK_ARRAY_COUNT(k); i++) if (!only || (u32)std::atoi(only) == i) follow(k[i]);
    ig_budget("through the door");
}
