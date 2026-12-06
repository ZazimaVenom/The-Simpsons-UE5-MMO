#include "DreamSim.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

namespace
{
using namespace Dream;
void Require(bool ok, const char* message)
{
    if (!ok) { std::fprintf(stderr, "FAILED: %s\n", message); std::abort(); }
}
void CheckState(const Runner& r)
{
    if (!Valid(r))
    {
        std::fprintf(stderr, "Bad runner %d, level %d, stage %d, aux %d, age %f, flags %d, hp %d\n",
                     r.id, r.level, r.stage, r.aux, double(r.age), r.flags, r.hp);
        std::abort();
    }
    Require(CameraX(r) >= 0 && CameraX(r) <= float(Width(r.level) - 256), "camera bounds");
    Require(std::isfinite(FeetY(r)), "foot coordinate");
}
void CheckScene(const Runner& r)
{
    int count = 0;
    Visit(r, [&](int kind, float x, float y, float w, float h)
    {
        Require(kind >= KPage && kind <= KGoal, "unknown drawable");
        Require(std::isfinite(x) && std::isfinite(y) && w > 0 && h > 0, "invalid drawable");
        Require(x + w * .5f >= CameraX(r) - 5 && x - w * .5f <= CameraX(r) + 261, "off-camera geometry");
        ++count;
    });
    Require(count < 100, "geometry budget");
}
std::map<std::string, double> Values(Runner r)
{
    std::map<std::string, double> data;
    Fields(r, [&](const char* key, const auto& v)
    {
        Require(data.emplace(key, double(v)).second, "duplicate persistence key");
    });
    return data;
}
Runner RoundTrip(Runner r)
{
    const auto encoded = Values(r);
    Runner restored;
    Fields(restored, [&](const char* key, auto& v)
    {
        v = static_cast<std::remove_reference_t<decltype(v)>>(encoded.at(key));
    });
    Require(Values(restored) == encoded, "numeric save round trip");
    return restored;
}
void TestProfiles()
{
    Runner r;
    Require(CanEnter(r, 0) && !CanEnter(r, -1) && !CanEnter(r, 1) && !CanEnter(r, 9), "entry mask");
    Require(!CanEnter(r, std::numeric_limits<int>::max()), "invalid selection rejected");
    Enter(r, 500); Require(r.level == 0, "invalid trusted entry falls back to hub");
    Step(r, {std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}, .05f);
    Require(r.x == 32 && r.y == 164, "non-finite axes");
    const auto before = Values(r);
    Step(r, {}, -1.f); Step(r, {}, std::numeric_limits<float>::quiet_NaN());
    Require(Values(r) == before, "bad delta rejected");
    Runner bad = r; bad.x = std::numeric_limits<float>::quiet_NaN(); Require(!Valid(bad), "bad save coordinates");
    bad = r; bad.stage = 600; Require(!Valid(bad), "bad save stage");
    bad = r; bad.doorLeft = 31; Require(!Valid(bad), "bad save door");
    bad = r; bad.flags = -1; Require(!Valid(bad), "bad save bitmask");
    Runner a, b;
    b.rp = 7; Rank(a, b, 20);
    Require(a.wins == 1 && b.losses == 1 && a.rp == 1020 && b.rp == 0, "rank or floor");
    Rank(a, a, 20);
    Require(a.wins == 1 && a.losses == 0, "self-match rejected");
    a.rp = 1000000000; Rank(a, b, 20); Require(a.rp == 1000000000, "rating ceiling");
}
void TestDoors()
{
    for (int mask = 0; mask < 256; ++mask)
    {
        Runner r; r.id = mask + 1; r.pages = mask;
        Enter(r, 0); r.x = 988; Step(r, {0, 0, true, false}, .05f);
        Require(r.doorLeft && r.doorRight, "door pair missing");
        CheckState(r); CheckScene(r);
        for (int level : {r.doorLeft, r.doorRight})
        {
            if (mask != 255) Require((mask & (1 << (level - 1))) == 0, "completed page offered while others remain");
            if (level == 3 || level == 6 || level == 8)
                Require((mask & (1 << (level - 2))) != 0, "second act offered too early");
        }
        const int pick = (mask & 1) ? r.doorRight : r.doorLeft;
        for (int i = 0; i < 24 && !r.level; ++i) Step(r, {(mask & 1) ? 1.f : -1.f, 0}, .05f);
        Require(r.level == pick && CanEnter(r, pick) && r.pages == mask, "door travel failed");
    }
}
void TestReplayAndContinuation()
{
    for (int rate : {10, 20, 30, 60})
    {
        Runner r; r.id = 619; r.bot = true; Enter(r, 0);
        const float dt = 1.f / float(rate);
        for (int i = 0; !r.level && i < 35 * rate; ++i) Step(r, Bot(r), dt);
        Require(r.level == 1 && CanEnter(r, 1), "hub to first act");
        for (int level = 1; level < LevelCount; ++level)
        {
            Enter(r, level);
            for (int i = 0; !r.outcome && i < 70 * rate; ++i)
            {
                if (i % 30 == 0) CheckScene(r);
                if (i == 25)
                {
                    Runner resumed = RoundTrip(r);
                    Runner original = r;
                    for (int n = 0; n < 30; ++n)
                    { Step(resumed, Bot(resumed), dt); Step(original, Bot(original), dt); }
                    Require(Values(resumed) == Values(original), "restored run diverged");
                }
                Step(r, Bot(r), dt);
                CheckState(r);
            }
            Require(r.outcome == 1 && r.progress == 1000 && CanEnter(r, level), "uncompleted dream");
            Require(CountPages(r.pages) == level, "award page exactly once");
            if (level == 2 || level == 5 || level == 7) Require(CanEnter(r, level + 1), "next act unlock");
            const auto final = Values(r); Step(r, Bot(r), dt);
            Require(final == Values(r), "terminal state not stable");
        }
        Require(r.pages == 255 && r.unlocks == 511 && Grade(r)[0] == 'A', "full completion");
        const int oldBest = r.best;
        Enter(r, 1);
        for (int i = 0; i < 60 * rate && !r.outcome; ++i) Step(r, Bot(r), dt);
        Require(r.pages == 255 && r.best >= oldBest, "replay regression");
    }
    Runner idle; Enter(idle, 5);
    for (int i = 0; i < 3100 && !idle.outcome; ++i) Step(idle, {}, .1f);
    Require(idle.outcome == -1 && !idle.pages, "timeout");
    Enter(idle, 5); idle.x = 108; idle.y = 140; idle.stage = 4;
    Step(idle, {1.f, 0}, .05f);
    Require(idle.outcome == -1, "unraised bridge should drop player");
}
void TestRaces()
{
    Runner a,b; a.id = 1; b.id = 2;
    RaceStart(a, 0); RaceStart(b, 0);
    DuoStep(a, {1,0,false,true}, b, {1,0,false,false}, .05f);
    Require(b.slow > 0 && !a.slow && a.x > b.x, "race interference");
    RaceStart(a, 0); RaceStart(b, 0);
    DuoStep(a, {1,0,false,true}, b, {1,0,true,false}, .05f);
    Require(!b.slow, "jump did not evade pulse");
    for (int level = 0; level < LevelCount; ++level)
    {
        for (int id = 1; id <= 24; ++id)
        {
            a.id = id; b.id = id + 1000;
            RaceStart(a, level); RaceStart(b, level);
            for (int t = 0; t < 20 * 60 && !a.outcome && !b.outcome; ++t)
            {
                Runner copyA = a, copyB = b;
                const auto ai = Bot(a), bi = Bot(b);
                DuoStep(a, ai, b, bi, .05f);
                DuoStep(copyB, bi, copyA, ai, .05f);
                if (!(t % 50)) Require(Values(a) == Values(copyA) && Values(b) == Values(copyB), "duel seat bias");
                CheckState(a); CheckState(b);
            }
            Require(a.outcome || b.outcome, "duel stall");
            Require(a.pages == 0 && b.pages == 0 && a.unlocks == 1 && b.unlocks == 1 &&
                    !a.best && !b.best && !a.wins && !b.wins, "race modified campaign or rating");
        }
    }
}
void TestAssist()
{
    Runner a, b; a.id = 1; b.id = 2; b.bot = true;
    Enter(a, 0); Enter(b, 0);
    Step(a, {0,0,false,true}, .05f);
    Require(!Assist(a, b), "single-sided assist");
    Step(b, {0,0,false,true}, .05f);
    b.x += 50;
    Require(!Assist(a, b), "assist too far");
    b.x = a.x;
    Require(Assist(a, b) && a.invuln == .4f && b.invuln == .4f, "co-op shield");
    CheckState(a); CheckState(b);
    Enter(a, 0); Enter(b, 0);
    Step(a, {0,0,false,true}, .05f); Step(b, {0,0,false,true}, .05f);
    Require(!Assist(a,b), "assist cooldown bypass through level restart");
    for (int t = 0; t < 210; ++t)
    {
        Step(a, {0,0,false,true}, .05f); Step(b, {0,0,false,true}, .05f);
    }
    Require(Assist(a,b), "assist timer expiry");
    RaceStart(a, 0); RaceStart(b, 0);
    Step(a, {0,0,false,true}, .05f); Step(b, {0,0,false,true}, .05f);
    Require(!Assist(a,b), "ranked co-op boost");
}
void TestZoneScheduling()
{
    // Mirror the server's non-ranked scheduler without engine or transport code.
    constexpr int Population = 1000, Limit = (Population + 8) / 9 + 1;
    constexpr int Ticks = 30 * 600;
    constexpr float Dt = 1.f / 30.f;
    struct Seat { Runner run; float rest = 0; int visited = 0; int finishes = 0; };
    std::vector<Seat> seats(Population);
    std::array<int, LevelCount> low{}, high{}, counts{};
    low.fill(Population);
    for (int id = 1; id <= Population; ++id)
    {
        auto& r = seats[std::size_t(id - 1)].run;
        r.id = id; r.bot = true; r.unlocks = 511;
        Enter(r, (id - 1) % LevelCount);
        for (int k = 0; k < (id * 137) % 175 && !r.outcome; ++k) Step(r, Bot(r), Dt);
        ++counts[std::size_t(r.level)];
    }
    for (int tick = 0; tick < Ticks; ++tick)
    {
        for (Seat& seat : seats)
        {
            Runner& r = seat.run;
            if (seat.rest > 0.f) { seat.rest = Decay(seat.rest, Dt); continue; }
            if (r.outcome)
            {
                const int to = NextBotLevel(r);
                if (counts[std::size_t(to)] >= Limit) continue;
                --counts[std::size_t(r.level)]; ++counts[std::size_t(to)];
                Enter(r, to);
                seat.rest = .25f + float((r.id * 13) % 32) * .04f;
                continue;
            }
            if (r.level == 0 && r.doorLeft && counts[1] >= Limit) continue;
            const int was = r.level;
            Step(r, Bot(r), Dt);
            if (was != r.level)
            { --counts[std::size_t(was)]; ++counts[std::size_t(r.level)]; }
            if (was != r.level || r.outcome > 0)
            { seat.visited |= 1 << was; ++seat.finishes; }
            if (r.outcome) seat.rest = 2.f;
            if (tick % 60 == 0) CheckState(r);
        }
        int total = 0;
        for (std::size_t i = 0; i < counts.size(); ++i)
        {
            const int n = counts[i]; total += n;
            Require(n <= Limit && n >= Population - 8 * Limit, "zone bounds");
            if (n > high[i]) high[i] = n;
            if (n < low[i]) low[i] = n;
        }
        Require(total == Population, "population drift");
    }
    int all = 0, minRuns = 100000, maxRuns = 0;
    for (const auto& s : seats)
    {
        if (s.visited == 511 && s.run.pages == 255) ++all;
        if (s.finishes < minRuns) minRuns = s.finishes;
        if (s.finishes > maxRuns) maxRuns = s.finishes;
    }
    std::printf("Zone scheduling over 600 seconds at 30 Hz. %d / %d finished every level, %d..%d finishes per bot.\n",
                all, Population, minRuns, maxRuns);
    for (std::size_t i = 0; i < low.size(); ++i)
        std::printf("%24s   %d..%d bots\n", Name(int(i)), low[i], high[i]);
    std::fflush(stdout);
    Require(all == Population, "waiting bots starved by zone scheduler");
}

void TestPopulation()
{
    constexpr int Population = 1000;
    constexpr int Ticks = 20 * 360;
    std::vector<Runner> runners(Population);
    std::array<int, LevelCount> initial{}, clears{};
    for (int i = 0; i < Population; ++i)
    {
        Runner& r = runners[std::size_t(i)];
        r.id = i + 1; r.bot = true; Enter(r, i % LevelCount);
        ++initial[std::size_t(r.level)];
    }
    for (const int n : initial) Require(n == 111 || n == 112, "unbalanced initial distribution");
    const auto start = std::chrono::steady_clock::now();
    for (int tick = 0; tick < Ticks; ++tick)
    {
        for (Runner& r : runners)
        {
            const int level = r.level;
            Step(r, Bot(r), .05f);
            if (r.level != level || r.outcome > 0) ++clears[std::size_t(level)];
            if (r.outcome) Enter(r, NextBotLevel(r));
            if ((tick % 23) == 0) CheckState(r);
        }
    }
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    for (const Runner& r : runners) Require(r.pages == 255 && r.unlocks == 511, "bot did not finish all levels");
    std::printf("%d runners, %d updates at simulated 20 Hz, %.3f s CPU-test wall time.\n",
                Population, Population * Ticks, elapsed);
    for (int i = 0; i < LevelCount; ++i)
    {
        std::printf("%24s   %d starts   %d completions\n", Name(i), initial[std::size_t(i)], clears[std::size_t(i)]);
        Require(clears[std::size_t(i)] >= Population, "a level had fewer than 1000 clears");
    }
}
}
int main()
{
    TestProfiles();
    TestDoors();
    TestReplayAndContinuation();
    TestRaces();
    TestAssist();
    TestPopulation();
    TestZoneScheduling();
    std::puts("PASS - standalone gameplay model. The scheduler is mirrored. UE, rendering, transport and disk I/O were not run.");
}
