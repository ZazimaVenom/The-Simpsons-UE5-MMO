#pragma once

// Pure C++20 authoritative game logic. Positions use SNES-style screen units.
// x increases to the right, y increases down. An actor's position is its feet.
// A client can reproduce geometry with Visit. Only the host calls Step or DuoStep.
#include <cmath>
#include <initializer_list>
#include <cstdint>

namespace Dream
{
inline constexpr int LevelCount = 9;
enum Kind : int
{
    KPage, KMailbox, KTelevision, KBus, KBlueZ, KDoor, KAirship, KBoss,
    KHazard, KFruit, KBuilding, KRotor, KWindow, KDebris, KVirus, KJoe,
    KShield, KFloorTile, KLava, KEgg, KImp, KMouse, KCat, KVacuum, KTool,
    KOven, KProjectile, KHit, KSwitchPad, KRadar, KGoal
};

struct Input
{
    float x = 0, y = 0;
    bool jump = false, action = false;
};

struct Runner
{
    // Persistent profile. The 8 page bits correspond to levels 1..8.
    int id = 0, level = 0, rp = 1000, wins = 0, losses = 0, unlocks = 1, pages = 0, best = 0;
    int score = 0, hp = 6, progress = 0, stage = 0, aux = 0, flags = 0, facing = 1;
    float x = 32, y = 164, age = 0, jumpTime = 0, cooldown = 0, invuln = 0;
    int outcome = 0, doorLeft = 0, doorRight = 0;
    bool race = false, bot = false;
    // Authoritative movement, obstacle and versus timers. No device or user identifiers.
    float moveLock = 0, special = 0, slow = 0, pulse = 0, height = 0, wait = 0;
    int attempts = 0;
};

// Visit by stable key instead of copying compiler-dependent object bytes into saves.
template<class F> inline void Fields(Runner& r, F field)
{
#define DREAM_SIM_FIELD(k) field(#k, r.k)
    DREAM_SIM_FIELD(id); DREAM_SIM_FIELD(level); DREAM_SIM_FIELD(rp);
    DREAM_SIM_FIELD(wins); DREAM_SIM_FIELD(losses); DREAM_SIM_FIELD(unlocks);
    DREAM_SIM_FIELD(pages); DREAM_SIM_FIELD(best); DREAM_SIM_FIELD(score);
    DREAM_SIM_FIELD(hp); DREAM_SIM_FIELD(progress); DREAM_SIM_FIELD(stage);
    DREAM_SIM_FIELD(aux); DREAM_SIM_FIELD(flags); DREAM_SIM_FIELD(facing);
    DREAM_SIM_FIELD(x); DREAM_SIM_FIELD(y); DREAM_SIM_FIELD(age);
    DREAM_SIM_FIELD(jumpTime); DREAM_SIM_FIELD(cooldown); DREAM_SIM_FIELD(invuln);
    DREAM_SIM_FIELD(outcome); DREAM_SIM_FIELD(doorLeft); DREAM_SIM_FIELD(doorRight);
    DREAM_SIM_FIELD(race); DREAM_SIM_FIELD(bot); DREAM_SIM_FIELD(moveLock);
    DREAM_SIM_FIELD(special); DREAM_SIM_FIELD(slow); DREAM_SIM_FIELD(pulse);
    DREAM_SIM_FIELD(height); DREAM_SIM_FIELD(wait); DREAM_SIM_FIELD(attempts);
#undef DREAM_SIM_FIELD
}

inline int ClampI(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }
inline float ClampF(float n, float lo, float hi) { return n < lo ? lo : n > hi ? hi : n; }
inline float AbsF(float n) { return n < 0 ? -n : n; }
inline float Decay(float t, float d) { return t > d ? t - d : 0.f; }
inline float SignTo(float from, float to, float tolerance = 2.f)
{
    return from < to - tolerance ? 1.f : from > to + tolerance ? -1.f : 0.f;
}
inline int CountPages(int mask)
{
    int n = 0;
    for (int i = 0; i < 8; ++i) n += (mask >> i) & 1;
    return n;
}
inline const char* Grade(const Runner& r)
{
    const int n = CountPages(r.pages);
    if (n == 8) return r.best >= 8450 ? "A+" : r.best >= 7000 ? "A" : "A-";
    constexpr const char* Marks[] = {"F", "D-", "D", "D+", "C", "C+", "B", "B+"};
    return Marks[n];
}
inline const char* Name(int level)
{
    constexpr const char* Names[] = {
        "Windy World", "Bartman", "Bartzilla - City", "Bartzilla - Tower",
        "Bart's Bloodstream", "Temple of Maggie I", "Temple of Maggie II",
        "Itchy & Scratchy I", "Itchy & Scratchy II"
    };
    return level >= 0 && level < LevelCount ? Names[level] : "Unknown";
}
inline const char* Hint(int level)
{
    constexpr const char* Hints[] = {
        "Jump onto the page. Dodge traffic or spit seeds.",
        "Fly right. Line up your shots against five bosses.",
        "Aim up or down. Clear the skyline to reach the radar.",
        "Climb up, dodge debris and shock Homer Kong.",
        "Pump viruses. Catch 6 Joes and touch the page.",
        "Hop across stones. Whip imps and collect eggs.",
        "Find each switch to raise the bridge. Avoid lava.",
        "Grab tools, clear four rooms and reach the page.",
        "Clear four rooms and put out the stove."
    };
    return level >= 0 && level < LevelCount ? Hints[level] : "";
}
inline const char* Objective(const Runner& r)
{
    if (r.outcome < 0) return "Wake up and try another dream.";
    if (r.outcome > 0) return r.race ? "Finish line reached!" : "Homework page recovered!";
    if (r.doorLeft) return "Choose a door with left or right.";
    switch (r.level)
    {
        case 0:
            if (r.x >= 932.f) return "Jump on the page near the middle of the road.";
            break;
        case 1:
        {
            constexpr const char* BossHints[] = {
                "Sherri & Terri   Fly right and fire in line.",
                "Barney   Dodge the clouds and keep firing.",
                "Smithers   Line up a shot on the airship.",
                "Smithers returns   Avoid the incoming shots.",
                "Mr. Burns   Match his altitude and fire.",
                "Fly right to collect the homework page."
            };
            return BossHints[ClampI(r.stage, 0, 5)];
        }
        case 2:
            if (r.stage >= 9) return "Advance to the radar car.";
            break;
        case 3:
            if (r.stage >= 710) return "Climb to the centre and shock Homer Kong.";
            break;
        case 4:
            if (r.aux >= 6) return "The shield is down. Swim to the page.";
            break;
        case 5: case 6:
            if (r.stage >= (r.level == 5 ? 50 : 42)) return "Reach the page on the third row.";
            return "Step on each switch. Eggs save you from a fall.";
        case 7: case 8:
            if (r.stage >= 4) return "Go right and pick up the page.";
            if (!(r.flags & (1 << ClampI(r.stage, 0, 3)))) return "Grab the tool near the left of the room.";
            if (r.level == 8 && r.stage == 3 && r.aux >= 12) return "Stand back and put out the stove.";
            return "Face the intruders and use your tool.";
        default: break;
    }
    return Hint(r.level);
}
inline int Width(int level)
{
    constexpr int Widths[] = {1024, 1536, 1280, 256, 256, 1248, 1056, 1024, 1024};
    return level >= 0 && level < LevelCount ? Widths[level] : 256;
}
// Validate a decoded snapshot before using any index, clock, shift or counter.
inline bool Valid(const Runner& r)
{
    if (r.level < 0 || r.level >= LevelCount || r.id < 0 || r.hp < 0 || r.hp > 28 ||
        r.rp < 0 || r.rp > 1000000000 || r.wins < 0 || r.wins > 1000000000 ||
        r.losses < 0 || r.losses > 1000000000 || r.best < 0 || r.best > 1000000000 ||
        r.score < 0 || r.score > 1000000 || r.unlocks < 1 || r.unlocks > 511 || !(r.unlocks & 1) ||
        r.pages < 0 || r.pages > 255 || r.outcome < -1 || r.outcome > 1 ||
        r.progress < 0 || r.progress > 1000 || r.attempts < 0 || r.attempts > 999999 ||
        r.flags < 0 || r.flags >= (1 << 23) || (r.facing != -1 && r.facing != 1)) return false;
    if (r.doorLeft < 0 || r.doorLeft > 8 || r.doorRight < 0 || r.doorRight > 8 ||
        (r.doorLeft == 0) != (r.doorRight == 0) || (r.doorLeft && (r.race || r.level))) return false;
    constexpr int StageMax[] = {0,5,9,800,0,51,43,4,4};
    constexpr int AuxMax[] = {32,10,3,7,6,3,3,11,20};
    if (r.stage < 0 || r.stage > StageMax[r.level] || r.aux < 0 || r.aux > AuxMax[r.level]) return false;
    if (!(r.x >= 0.f && r.x <= float(Width(r.level)) && r.y >= 0.f && r.y <= 224.f &&
          r.age >= 0.f && r.age <= 300.2f && r.wait >= -301.f && r.wait <= 1.f &&
          r.height >= 0.f && r.height <= 800.f)) return false;
    for (float t : {r.jumpTime, r.cooldown, r.invuln, r.moveLock, r.special, r.slow})
        if (!(t >= 0.f && t <= 3.f)) return false;
    return r.pulse >= 0.f && r.pulse <= 10.f;
}
inline float CameraX(const Runner& r) { return ClampF(r.x - 88.f, 0.f, float(Width(r.level) - 256)); }
inline float SceneryCameraX(const Runner& r)
{
    if (r.level < 7) return CameraX(r);
    // Each room has exactly 256 world units. During the final page pickup,
    // free movement can take Bart left of the last room. Keep him in view.
    if (r.stage >= 4 && r.x < 788.f) return ClampF(r.x - 20.f,0.f,768.f);
    return 256.f * float(ClampI(r.stage,0,3));
}
inline float FeetY(const Runner& r)
{
    const float f = ClampF(r.jumpTime / .56f, 0.f, 1.f);
    return r.y - f * (1.f - f) * ((r.level == 5 || r.level == 6) ? 48.f : 116.f);
}
inline bool CanEnter(const Runner& r, int level)
{
    return level == 0 || (level > 0 && level < LevelCount && (r.unlocks & (1 << level)) != 0);
}
inline int NextBotLevel(const Runner& r) { return (ClampI(r.level, 0, 8) + 1) % LevelCount; }
inline void Enter(Runner& r, int level)
{
    r.level = level >= 0 && level < LevelCount ? level : 0;
    r.unlocks = (r.unlocks & 511) | 1;
    r.pages &= 255;
    if (r.race) r.pulse = 0;
    r.race = false;
    r.score = r.progress = r.stage = r.aux = r.flags = r.outcome = r.doorLeft = r.doorRight = 0;
    r.age = r.jumpTime = r.cooldown = r.invuln = r.moveLock = r.special = r.slow = 0;
    r.height = r.wait = 0;
    r.facing = 1;
    r.x = 32; r.y = 164; r.hp = 6;
    switch (r.level)
    {
        case 0: r.aux = 12; break; // Watermelon seeds
        case 1: r.y = 109; r.aux = 5; r.hp = 8; break;
        case 2: r.y = 122; r.aux = 3; r.hp = 15; break;
        case 3: r.x = 128; r.y = 178; r.aux = 7; r.hp = 8; break;
        case 4: r.y = 114; r.hp = 1; break;
        case 5: case 6: r.x = 12; r.y = 140; r.hp = 1; break;
        case 7: case 8: r.y = 156; r.aux = 0; r.hp = 8; break;
        default: break;
    }
}
inline void RaceStart(Runner& r, int level)
{
    Enter(r, level);
    r.race = true;
    r.pulse = 0;
}
inline void Rank(Runner& winner, Runner& loser, int stakes)
{
    if (&winner == &loser) return;
    const int delta = ClampI(stakes, 1, 100000);
    // Keep counters and ratings bounded for years of unattended bot activity.
    winner.rp = ClampI(winner.rp, 0, 1000000000 - delta) + delta;
    loser.rp = ClampI(loser.rp, 0, 1000000000) - delta;
    if (loser.rp < 0) loser.rp = 0;
    winner.wins = ClampI(winner.wins, 0, 999999999) + 1;
    loser.losses = ClampI(loser.losses, 0, 999999999) + 1;
}

namespace Detail
{
inline int FinishBonus(const Runner& r)
{
    return 1000 + r.hp * 100 + int(ClampF(900.f - r.age * 10.f, 0.f, 900.f));
}
inline void Win(Runner& r)
{
    if (r.outcome) return;
    r.outcome = 1;
    r.progress = 1000;
    r.score += FinishBonus(r);
    if (r.race) return;
    if (r.level > 0)
    {
        r.pages |= 1 << (r.level - 1);
        r.unlocks |= 1 << r.level;
        if (r.level == 2 || r.level == 5 || r.level == 7) r.unlocks |= 1 << (r.level + 1);
    }
    if (r.score > r.best) r.best = r.score;
}
inline void Hurt(Runner& r, bool force = false)
{
    if (r.outcome || (!force && (r.invuln > 0.f || r.jumpTime > .06f))) return;
    r.invuln = 1.15f;
    if (--r.hp <= 0) { r.hp = 0; r.outcome = -1; }
}
inline void Distance(Runner& r, float from, float to)
{
    r.progress = int(ClampF((r.x - from) / (to - from), 0.f, .999f) * 1000.f);
}
inline void Move(Runner& r, Input in, float dt, float speed, float ymin, float ymax)
{
    const float mag2 = in.x * in.x + in.y * in.y;
    const float d = dt * speed * (r.slow > 0 ? .48f : 1.f) / (mag2 > 1.f ? std::sqrt(mag2) : 1.f);
    r.x = ClampF(r.x + d * in.x, 10.f, float(Width(r.level) - 10));
    r.y = ClampF(r.y + d * in.y, ymin, ymax);
    if (AbsF(in.x) > .05f) r.facing = in.x < 0 ? -1 : 1;
}
inline float StreetY(int i) { return 133.f + float((i * 5) % 3) * 23.f; }
inline float StreetX(int i, float age) { return 116.f + float(i) * 92.f + 25.f * std::sin(age * 2.f + float(i)); }
inline int StreetKind(int i) { return i % 4 == 2 ? KBus : i % 4 == 1 ? KTelevision : KMailbox; }
inline void Doors(Runner& r)
{
    if (r.race) { Win(r); return; }
    if (r.doorLeft || r.outcome) return;
    // The landing completes Windy World's reel. Freeze the same finish bonus
    // as the eight page stages here, before the player chooses a doorway.
    r.score+=FinishBonus(r);
    if (r.score>r.best) r.best=r.score;
    // The second act of a world is available after its first page was earned.
    int choices[5]{};
    int count = 0;
    for (const int first : {1, 2, 4, 5, 7})
    {
        int level = first;
        if (level == 2 || level == 5 || level == 7)
            if (r.pages & (1 << (level - 1))) ++level;
        if (!(r.pages & (1 << (level - 1)))) choices[count++] = level;
    }
    if (count == 0) { for (int i = 0; i < 5; ++i) choices[i] = 1 + (i * 7) % 8; count = 5; }
    const unsigned int roll = (unsigned(r.id) * 31u + unsigned(r.attempts) * 17u + unsigned(r.pages)) % unsigned(count);
    r.doorLeft = r.bot ? 1 : choices[roll];
    r.doorRight = choices[(roll + 1) % unsigned(count)];
    r.wait = r.bot ? .28f : .8f;
    r.jumpTime = 0.f;
    r.attempts = (ClampI(r.attempts, 0, 999999) + 1) % 1000000;
}
inline void Street(Runner& r, Input in, float dt, bool fire)
{
    if (r.doorLeft)
    {
        if (r.wait > 0.f || (AbsF(in.x) < .5f && r.wait > -12.f)) return;
        const int level = in.x > .5f ? r.doorRight : r.doorLeft;
        r.unlocks |= 1 << level;
        Enter(r, level);
        return;
    }
    Move(r, in, dt, 85.f, 116.f, 195.f);
    Distance(r, 32.f, 988.f);
    for (int i = 0; i < 9; ++i)
    {
        if (r.flags & (1 << i)) continue;
        const float dx = StreetX(i, r.age) - r.x;
        if (AbsF(StreetY(i) - r.y) > 14.f) continue;
        if (fire && r.aux > 0 && dx * float(r.facing) >= 0 && AbsF(dx) < 78.f && StreetKind(i) != KBus)
        { --r.aux; r.flags |= 1 << i; r.score += 100; fire = false; }
        else if (AbsF(dx) < (StreetKind(i) == KBus ? 20.f : 12.f))
        {
            if (r.jumpTime > .12f)
            {
                r.flags |= 1 << i; r.score += 80;
                if (StreetKind(i) == KMailbox) r.aux += 3;
            }
            else Hurt(r);
        }
    }
    for (int i = 0; i < 3; ++i)
    {
        if (!(r.flags & (1 << (i + 10))) && AbsF(r.x - (225.f + 304.f * float(i))) < 15.f &&
            AbsF(FeetY(r) - 133.f) < 15.f && in.action)
        {
            r.flags |= 1 << (i + 10); r.hp = ClampI(r.hp + 1, 1, 28); r.score += 200;
        }
    }
    if (!r.outcome && AbsF(r.x - 988.f) < 22.f && AbsF(r.y - 164.f) < 21.f && r.jumpTime > 0.f)
        Doors(r);
}
inline float BossX(int stage) { return 256.f + float(stage) * 288.f; }
inline float BossY(const Runner& r) { return 106.f + std::sin(r.age * 1.45f + float(r.stage)) * 41.f; }
inline float BulletX(const Runner& r) { return BossX(r.stage) - std::fmod(r.age * 109.f, 230.f); }
inline float BulletY(const Runner& r) { return 101.f + 48.f * std::sin(r.age * 1.45f - 1.3f + float(r.stage)); }
inline void Fly(Runner& r, Input in, float dt, bool fire)
{
    Move(r, in, dt, 103.f, 48.f, 196.f);
    if (r.stage < 5)
    {
        const float bossX = BossX(r.stage);
        if (r.x > bossX - 36.f) r.x = bossX - 36.f;
        if (r.x > bossX - 224.f && AbsF(BulletX(r) - r.x) < 10.f && AbsF(BulletY(r) - r.y + 10.f) < 13.f)
            Hurt(r);
        if (fire && bossX - r.x < 135.f && AbsF(BossY(r) - r.y + 10.f) < 24.f)
        {
            r.score += 10;
            if (--r.aux <= 0)
            {
                r.score += (r.stage + 1) * 200;
                r.aux = 5 + ++r.stage;
            }
        }
    }
    for (int i = 0; i < 5; ++i)
    {
        const float dx = r.x - BossX(i) + 127.f;
        if (AbsF(dx) > 12.f) continue;
        if (AbsF(r.y - 167.f) < 15.f && !(r.flags & (1 << i)))
        { r.flags |= 1 << i; r.hp = ClampI(r.hp + 1, 1, 8); r.score += 100; }
        if (AbsF(r.y - 86.f) < 23.f) Hurt(r);
    }
    Distance(r, 32, 1504);
    if (r.stage == 5 && r.x >= 1490 && AbsF(r.y - 106) < 24) Win(r);
}
inline float CityX(int stage) { return 170.f + 128.f * float(stage); }
inline float CityY(int stage) { return 70.f + float((stage * 2 + 1) % 3) * 46.f; }
inline void City(Runner& r, Input in, float dt, bool fire)
{
    const float dx = in.x < -.5f ? 0.f : 1.f;
    r.x += dt * 64.f * dx * (r.slow > 0 ? .48f : 1.f);
    r.y = ClampF(r.y + dt * 119.f * in.y, 66.f, 176.f);
    if (r.stage < 9)
    {
        const float gx = CityX(r.stage);
        if (r.x > gx - 25.f) r.x = gx - 25.f;
        if (gx - r.x < 100 && AbsF(CityY(r.stage) - r.y + 8.f) < 25.f && fire)
        {
            r.score += 50;
            if (--r.aux <= 0) { r.aux = 3; ++r.stage; r.score += 250; }
        }
        else if (gx - r.x < 26.f) Hurt(r);
    }
    Distance(r, 32, 1248);
    if (r.stage == 9 && r.x >= 1248) Win(r);
}
inline float TowerSpan(int stage) { return float(102 - ClampI(stage / 170, 0, 4) * 19); }
inline float DropX(int i, int stage)
{
    return 128.f + (i == 0 ? -1.f : i == 2 ? 1.f : 0.f) * TowerSpan(stage) * .68f;
}
inline float DropY(int i, float age) { return 25.f + std::fmod(age * 91.f + float(i) * 61.f, 184.f); }
inline float MothX(float age) { return 128.f + 110.f * std::sin(age * 1.38f); }
inline void Tower(Runner& r, Input in, float dt, bool fire)
{
    r.height = ClampF(r.height - in.y * 56.f * dt * (r.slow > 0 ? .48f : 1.f), 0.f, 800.f);
    r.stage = int(r.height);
    const float span = TowerSpan(r.stage);
    r.x = ClampF(r.x + in.x * 86.f * dt, 128.f - span, 128.f + span);
    r.y = 178.f - ClampF(r.height - 694.f, 0.f, 106.f);
    for (int i = 0; i < 3; ++i)
    {
        if (AbsF(r.x - DropX(i, r.stage)) < 10.f && AbsF(r.y - 10.f - DropY(i, r.age)) < 12.f)
        {
            if (r.cooldown < .1f) Hurt(r);
            else r.score += int(dt * 60.f);
        }
    }
    if (AbsF(MothX(r.age) - r.x) < 18.f && AbsF(r.y - 121.f) < 18.f) Hurt(r);
    if (fire && r.stage >= 790 && AbsF(r.x - 128.f) < 24.f)
    {
        --r.aux; r.score += 200;
        if (r.aux <= 0) Win(r);
    }
    if (!r.outcome) r.progress = r.stage + 28 * (7 - r.aux);
}
inline float JoeX(int n) { return 48.f + float((n * 79 + 57) % 170); }
inline float JoeY(int n, float t) { return 99.f + 39.f * std::sin(t * 1.45f + 2.f * float(n)); }
inline float GermX(int i, float t) { return 128.f + 89.f * std::sin(t * .89f + float(i) * 2.36f); }
inline float GermY(int i, float t) { return 45.f + std::fmod(144.f + 44.f * float(i) - std::fmod(39.f * t, 144.f), 144.f); }
inline void Swim(Runner& r, Input in, float dt, bool fire)
{
    Move(r, in, dt, 78.f, 42.f, 195.f);
    for (int i = 0; i < 3; ++i)
    {
        if (r.flags & (1 << i)) continue;
        const float dx = AbsF(GermX(i, r.age) - r.x);
        const float dy = AbsF(GermY(i, r.age) - r.y + 10.f);
        if (dx < 45.f && dy < 45.f && fire)
        {
            r.flags += 1 << (4 + i * 2);
            if (((r.flags >> (4 + i * 2)) & 3) == 2)
            { r.flags |= 1 << i; r.score += 250; }
        }
        if (dx < 10.f && dy < 12.f && !(r.flags & (1 << i))) Hurt(r);
    }
    if (r.outcome) return;
    if (r.aux < 6 && AbsF(r.x - JoeX(r.aux)) < 15 && AbsF(r.y - JoeY(r.aux, r.age) - 10.f) < 20)
    {
        ++r.aux; r.score += 300;
        // A second wave surfaces once Joe's field is half depleted.
        if (r.aux == 3) { r.flags = 0; r.invuln = .9f; }
    }
    r.progress = 150 * r.aux;
    if (r.aux == 6 && AbsF(r.x - 226.f) < 17.f && AbsF(r.y - 113.f) < 21.f) Win(r);
}
inline int Columns(int level) { return Width(level) / 24; }
inline int RowOf(const Runner& r) { return ClampI(int((r.y - 70.f) / 28.f), 0, 3); }
inline float RowY(int row) { return 84.f + float(row) * 28.f; }
inline float ColX(int col) { return 12.f + float(col) * 24.f; }
inline bool SwitchColumn(int col) { return col % 8 == 4; }
inline bool BridgeColumn(int col) { return col % 8 == 5; }
inline int SafeRow(int level, int col)
{
    constexpr int PathA[] = {2, 0, 2, 1, 3, 2, 0};
    constexpr int PathB[] = {1, 3, 0, 2, 1, 0, 3};
    const int slot = ClampI(col / 8, 0, 6);
    return level == 5 ? PathA[slot] : PathB[slot];
}
inline bool Solid(const Runner& r, int col, int row)
{
    if (col < 0 || col >= Columns(r.level) || row < 0 || row > 3) return false;
    if (col == 0 || col == Columns(r.level) - 1) return true;
    if (col < r.stage - 2) return false;
    if (BridgeColumn(col)) return (r.flags & (1 << (col / 8))) && row == SafeRow(r.level, col);
    if (col % 8 == 0 || col % 8 == 1 || SwitchColumn(col) || col % 8 == 7) return true;
    return row == SafeRow(r.level, col) || (row * 3 + col + r.level) % 4 == 0;
}
inline int ImpRow(int col, float age) { return (int(age * 1.55f) + col / 8) % 4; }
inline void Temple(Runner& r, Input in, float dt, bool fire)
{
    const int col = ClampI(int(r.x / 24.f), 0, Columns(r.level) - 1);
    const int row = RowOf(r);
    const int impCol = col - (col % 8) + 6;
    const int impBit = 1 << (16 + col / 8);
    if (impCol < Columns(r.level) && !(r.flags & impBit))
    {
        if (AbsF(float(impCol - col)) <= 1 && ImpRow(impCol, r.age) == row)
        {
            if (fire || r.cooldown > .1f) { r.flags |= impBit; r.score += 200; }
            else if (col == impCol && r.invuln <= 0.f)
            {
                if (r.aux > 0) { --r.aux; r.invuln = 1.4f; }
                else Hurt(r, true);
            }
        }
    }
    if (r.outcome || r.moveLock > 0) return;
    int nx = col, ny = row;
    if (AbsF(in.y) > .5f && AbsF(in.y) >= AbsF(in.x)) ny += in.y > 0 ? 1 : -1;
    else if (AbsF(in.x) > .5f) nx += in.x > 0 ? 1 : -1;
    else return;
    if (nx < 0 || ny < 0 || nx >= Columns(r.level) || ny > 3) return;
    r.moveLock = (r.slow > 0 ? .42f : .23f) - dt * .15f;
    if (!Solid(r, nx, ny))
    {
        if (r.aux > 0) { --r.aux; r.invuln = .95f; }
        else Hurt(r, true);
        return;
    }
    r.x = ColX(nx); r.y = RowY(ny);
    if (nx != col) r.facing = nx > col ? 1 : -1;
    r.jumpTime = .26f;
    if (nx > r.stage) r.stage = nx;
    if (ny == SafeRow(r.level, nx))
    {
        if (SwitchColumn(nx)) r.flags |= 1 << (nx / 8);
        const int eggBit = 1 << (8 + nx / 8);
        if (nx % 8 == 2 && !(r.flags & eggBit))
        { r.flags |= eggBit; r.aux = ClampI(r.aux + 1, 0, 3); r.score += 100; }
    }
    r.progress = (r.stage * 990) / (Columns(r.level) - 1);
    if (nx == Columns(r.level) - 1 && ny == 2) Win(r);
}
inline int EnemyCount(int level, int room)
{
    constexpr int RoundA[] = {8, 12, 12, 8};
    constexpr int RoundB[] = {12, 8, 8, 12};
    return level == 7 ? RoundA[ClampI(room, 0, 3)] : RoundB[ClampI(room, 0, 3)];
}
inline int ToonKind(const Runner& r)
{
    if (r.stage == 3 && r.level == 8 && r.aux >= 12) return KOven;
    if ((r.stage == 1 || r.stage == 2 || r.level == 8) && r.aux % 3 == 0) return KVacuum;
    return (r.aux + r.stage) % 2 ? KCat : KMouse;
}
inline float ToonX(const Runner& r)
{
    const float base = float(256 * r.stage);
    if (ToonKind(r) == KOven) return base + 218.f;
    return base + 150.f + 49.f * std::sin(r.age * 1.8f + float(r.aux) * 1.86f);
}
inline float ToonY(const Runner& r)
{
    if (ToonKind(r) == KOven) return 152.f;
    return 149.f + 27.f * std::sin(r.age * 1.9f + float(r.aux) * 2.2f);
}
inline void House(Runner& r, Input in, float dt, bool fire)
{
    Move(r, in, dt, 90.f, 106.f, 193.f);
    if (r.stage >= 4)
    {
        if (r.x >= 981.f && AbsF(r.y - 154.f) < 23.f) Win(r);
        return;
    }
    const float base = float(256 * r.stage);
    r.x = ClampF(r.x, base + 10.f, base + 232.f);
    if (AbsF(r.x - base - 58.f) < 16 && AbsF(r.y - 156) < 20 && !(r.flags & (1 << r.stage)))
    { r.flags |= 1 << r.stage; r.score += 150; }
    const bool tool = (r.flags & (1 << r.stage)) != 0;
    const float dx = ToonX(r) - r.x, dy = ToonY(r) - r.y;
    const float reach = tool ? 100.f : 32.f;
    if (fire && dx * float(r.facing) >= -8.f && AbsF(dx) < reach && AbsF(dy) < 26.f)
    {
        r.score += ToonKind(r) == KOven ? 50 : 100;
        ++r.aux;
        const int count = EnemyCount(r.level, r.stage) + ((r.stage == 3 && r.level == 8) ? 9 : 0);
        if (r.aux == count)
        {
            ++r.stage; r.aux = 0;
            if (r.stage < 4) { r.x = float(r.stage * 256 + 20); r.y = 156; }
            r.hp = ClampI(r.hp + 1, 1, 8);
            r.score += 300;
        }
    }
    else if (AbsF(dx) <= 16.f && AbsF(dy) < 20.f) Hurt(r);
    if (r.stage < 4 && AbsF(r.x - base - 125.f - std::sin(r.age * 2.1f) * 85.f) < 10.f && r.y > 173.f) Hurt(r);
    r.progress = 235 * r.stage + (r.stage < 4 ? r.aux * 230 /
        (EnemyCount(r.level, r.stage) + ((r.stage == 3 && r.level == 8) ? 9 : 0)) : 0);
}
} // namespace Detail

inline void Step(Runner& r, Input in, float dt)
{
    if (r.outcome || !(dt > 0.f) || !std::isfinite(dt)) return;
    if (dt > .1f) dt = .1f;
    in.x = std::isfinite(in.x) ? ClampF(in.x, -1.f, 1.f) : 0.f;
    in.y = std::isfinite(in.y) ? ClampF(in.y, -1.f, 1.f) : 0.f;
    r.age += dt;
    r.jumpTime = Decay(r.jumpTime, dt); r.cooldown = Decay(r.cooldown, dt);
    r.moveLock = Decay(r.moveLock, dt); r.invuln = Decay(r.invuln, dt);
    r.special = Decay(r.special, dt); r.slow = Decay(r.slow, dt); r.pulse = Decay(r.pulse, dt);
    r.wait -= dt;
    if (r.age >= 300.f) { r.outcome = -1; return; }
    if (in.jump && r.jumpTime <= 0 && r.special <= 0 && (r.level == 0 || r.level >= 7 || r.race))
    { r.jumpTime = .56f; r.special = .82f; }
    const bool fire = in.action && r.cooldown <= 0;
    if (fire) r.cooldown = r.level == 4 ? .14f : .23f;
    switch (r.level)
    {
        case 0: Detail::Street(r, in, dt, fire); break;
        case 1: Detail::Fly(r, in, dt, fire); break;
        case 2: Detail::City(r, in, dt, fire); break;
        case 3: Detail::Tower(r, in, dt, fire); break;
        case 4: Detail::Swim(r, in, dt, fire); break;
        case 5: case 6: Detail::Temple(r, in, dt, fire); break;
        case 7: case 8: Detail::House(r, in, dt, fire); break;
        default: r.outcome = -1; break;
    }
}

// In adventure mode nearby runners can protect each other by acting together.
// The cooldown follows both players across level changes, including restarts.
inline bool Assist(Runner& a, Runner& b)
{
    if (&a == &b || a.id == b.id || a.level != b.level || a.race || b.race ||
        a.outcome || b.outcome || a.doorLeft || b.doorLeft || a.cooldown <= 0 || b.cooldown <= 0 ||
        a.invuln > 0 || b.invuln > 0 || a.pulse > 0 || b.pulse > 0 ||
        AbsF(a.x - b.x) > 42.f || AbsF(a.y - b.y) > 28.f ||
        AbsF(float(a.progress - b.progress)) > 100.f) return false;
    a.invuln = b.invuln = .4f;
    a.pulse = b.pulse = 10.f;
    return true;
}

// A timed action near the opponent disrupts movement. A jump evades it.
// Resolve both intents before advancing either runner, to avoid seat bias.
inline void DuoStep(Runner& a, Input ai, Runner& b, Input bi, float dt)
{
    if (&a == &b || !a.race || !b.race || a.level != b.level || a.outcome || b.outcome ||
        !(dt > 0.f) || !std::isfinite(dt)) return;
    if (AbsF(a.x - b.x) < 73.f && AbsF(a.y - b.y) < 43.f && AbsF(float(a.progress - b.progress)) < 180.f)
    {
        const bool evadeA = a.jumpTime > .05f || (ai.jump && a.special <= 0);
        const bool evadeB = b.jumpTime > .05f || (bi.jump && b.special <= 0);
        if (ai.action && a.pulse <= 0) { a.pulse = 2.8f; if (!evadeB) b.slow = .84f; }
        if (bi.action && b.pulse <= 0) { b.pulse = 2.8f; if (!evadeA) a.slow = .84f; }
    }
    Step(a, ai, dt); Step(b, bi, dt);
}

// Autonomous decisions produce only the same four public inputs as a player.
// Skill changes reaction windows and speed, never collision or reward rules.
inline Input Bot(const Runner& r)
{
    Input in{};
    if (r.outcome) return in;
    const unsigned int seed = (unsigned(r.id) * 747796405u + 2891336453u) ^ (unsigned(r.attempts) * 173u);
    const float pace = .75f + .025f * float((seed >> 9) % 11u);
    const float shift = float(seed % 51u) * .09f;
    if (r.race && r.age < float((seed >> 8) % 19u) / 30.f)
    {
        // A small deterministic reaction delay makes identical opening moves less common.
        if (r.level == 2) in.x = -1.f;
        return in;
    }
    in.action = true;
    switch (r.level)
    {
        case 0:
            in.x = r.doorLeft ? -1.f : SignTo(r.x, 988) * pace;
            in.y = SignTo(r.y, 164);
            in.jump = r.x > 942 || std::fmod(r.age + shift, 1.32f) < .25f;
            break;
        case 1:
            in.x = pace;
            in.y = SignTo(r.y, r.stage < 5 ? Detail::BossY(r) + 10.f : 106.f, 4.f);
            break;
        case 2:
            in.x = 1.f;
            in.y = SignTo(r.y, Detail::CityY(r.stage) + 8.f, 4.f);
            break;
        case 3:
            in.y = -pace;
            in.x = SignTo(r.x, 128.f + (r.stage >= 747 ? 0.f : .34f * Detail::TowerSpan(r.stage)), 2.f);
            break;
        case 4:
            in.x = SignTo(r.x, r.aux < 6 ? Detail::JoeX(r.aux) : 226.f, 5.f) * pace;
            in.y = SignTo(r.y, r.aux < 6 ? Detail::JoeY(r.aux, r.age) + 10.f : 113.f, 5.f);
            break;
        case 5: case 6:
        {
            const int col = int(r.x / 24.f);
            const int row = Detail::RowOf(r);
            const int target = col >= Detail::Columns(r.level) - 1 ? 2 : Detail::SafeRow(r.level, col);
            if (row != target && Detail::Solid(r, col, row + (row > target ? -1 : 1)))
                in.y = row < target ? 1.f : -1.f;
            else in.x = 1.f;
            break;
        }
        case 7: case 8:
        {
            const float left = 256.f * float(r.stage);
            if (r.stage >= 4)
            { in.x = pace; in.y = SignTo(r.y, 154.f, 4.f); }
            else if (!(r.flags & (1 << r.stage)))
            { in.x = SignTo(r.x, left + 58.f) * pace; in.y = SignTo(r.y, 156.f, 4.f); }
            else
            {
                const float gap = Detail::ToonX(r) - r.x;
                in.x = gap < 8.f ? -pace : gap > 80.f ? pace : .06f;
                in.y = SignTo(r.y, Detail::ToonY(r), 5.f);
                in.jump = std::fmod(r.age + shift, 1.17f) < .19f;
            }
            break;
        }
        default: break;
    }
    if (r.race && std::fmod(r.age + shift, 2.7f) < .28f) in.jump = true;
    return in;
}

// Positions emitted are unscaled world pixel centres. The first and last
// horizontal overdraw margins include off-screen entities about to enter view.
template<class F> inline void Visit(const Runner& r, F emit, float viewLeft = -1.f)
{
    using namespace Detail;
    const float left = viewLeft >= 0.f ? viewLeft : CameraX(r);
    auto draw = [&](int kind, float x, float y, float w, float h)
    {
        if (x + w * .5f >= left - 5.f && x - w * .5f <= left + 261.f &&
            y + h * .5f >= 0.f && y - h * .5f <= 224.f) emit(kind, x, y, w, h);
    };
    switch (r.level)
    {
        case 0:
            for (int i = 0; i < 9; ++i)
            {
                if (r.flags & (1 << i)) continue;
                const bool bus = StreetKind(i) == KBus;
                draw(StreetKind(i), StreetX(i, r.age), StreetY(i) - 10.f, bus ? 42.f : 19.f, bus ? 26.f : 19.f);
            }
            for (int i = 0; i < 3; ++i)
                if (!(r.flags & (1 << (10 + i)))) draw(KBlueZ, 225.f + float(i) * 304.f, 123.f, 14.f, 14.f);
            if (r.doorLeft)
            {
                draw(KDoor, left + 72.f, 110.f, 47.f, 80.f);
                draw(KDoor, left + 184.f, 110.f, 47.f, 80.f);
            }
            else draw(KPage, 988.f, 156.f, 20.f, 15.f);
            break;
        case 1:
            for (int i = 0; i < 5; ++i)
            {
                draw(KHazard, BossX(i) - 127.f, 76.f, 30.f, 22.f);
                if (!(r.flags & (1 << i))) draw(KFruit, BossX(i) - 127.f, 157.f, 13.f, 13.f);
            }
            if (r.stage < 5)
            {
                draw(r.stage == 2 || r.stage == 3 ? KAirship : KBoss, BossX(r.stage), BossY(r), 43.f, 32.f);
                draw(KHazard, BulletX(r), BulletY(r), 10.f, 9.f);
            }
            else draw(KPage, 1504.f, 96.f, 20.f, 16.f);
            break;
        case 2:
            for (int i = r.stage; i < 9 && i <= r.stage + 2; ++i)
            {
                draw(KBuilding, CityX(i), 176.f, 47.f, 42.f);
                draw(i % 3 == 0 ? KRotor : KHazard, CityX(i), CityY(i), 32.f, 25.f);
            }
            draw(KRadar, 1248.f, 157.f, 36.f, 26.f);
            break;
        case 3:
        {
            const int count = ClampI(int(TowerSpan(r.stage) / 24.f), 1, 4);
            for (int k = -count; k <= count; ++k)
                for (int j = 0; j < 6; ++j)
                    draw(KWindow, 128.f + float(k) * 24.f, 18.f + float(j) * 36.f +
                         float((r.stage < 694 ? r.stage : 694) % 36), 18.f, 25.f);
            for (int i = 0; i < 3; ++i) draw(KDebris, DropX(i, r.stage), DropY(i, r.age), 13.f, 14.f);
            draw(KRotor, MothX(r.age), 111.f, 38.f, 21.f);
            if (r.stage >= 660) draw(KBoss, 128.f, 36.f, 46.f, 42.f);
            break;
        }
        case 4:
            if (r.aux < 6)
            {
                draw(KShield, 226.f, 103.f, 38.f, 38.f);
                draw(KJoe, JoeX(r.aux), JoeY(r.aux, r.age), 18.f, 20.f);
            }
            draw(KPage, 226.f, 103.f, 18.f, 14.f);
            for (int i = 0; i < 3; ++i)
            {
                if (r.flags & (1 << i)) continue;
                const float size = 16.f + float((r.flags >> (4 + i * 2)) & 3) * 7.f;
                draw(KVirus, GermX(i, r.age), GermY(i, r.age), size, size);
            }
            break;
        case 5: case 6:
            for (int col = ClampI(int(left / 24.f) - 1, 0, 51);
                 col < Columns(r.level) && ColX(col) < left + 274.f; ++col)
            {
                const int safe = SafeRow(r.level, col);
                for (int row = 0; row < 4; ++row)
                {
                    int kind = Solid(r, col, row) ? KFloorTile : KLava;
                    if (kind == KFloorTile && SwitchColumn(col) && row == safe && !(r.flags & (1 << (col / 8))))
                        kind = KSwitchPad;
                    draw(kind, ColX(col), RowY(row) + 2.f, 23.f, 26.f);
                }
                if (col % 8 == 2 && !(r.flags & (1 << (8 + col / 8))))
                    draw(KEgg, ColX(col), RowY(safe) - 8.f, 11.f, 15.f);
                if (col % 8 == 6 && !(r.flags & (1 << (16 + col / 8))))
                    draw(KImp, ColX(col), RowY(ImpRow(col, r.age)) - 8.f, 18.f, 17.f);
            }
            draw(KPage, float(Width(r.level) - 12), RowY(2) - 10.f, 18.f, 15.f);
            break;
        case 7: case 8:
            if (r.stage < 4)
            {
                const float base = float(r.stage * 256);
                if (!(r.flags & (1 << r.stage))) draw(KTool, base + 58.f, 146.f, 18.f, 18.f);
                const bool oven = ToonKind(r) == KOven;
                draw(ToonKind(r), ToonX(r), ToonY(r) - 11.f, oven ? 39.f : 24.f, oven ? 40.f : 24.f);
                draw(KHazard, base + 125.f + std::sin(r.age * 2.1f) * 85.f, 180.f, 14.f, 11.f);
            }
            else draw(KPage, 992.f, 144.f, 19.f, 17.f);
            break;
        default: break;
    }
    if (r.cooldown > .08f && !r.doorLeft)
    {
        const float pos = ClampF(1.f - (r.cooldown - .08f) / .15f, 0.f, 1.f);
        if (r.level == 3 || r.level == 4 || r.level == 5 || r.level == 6)
            draw(KHit, r.x + (r.level >= 5 ? float(r.facing) * 17.f : 0.f), FeetY(r) - 13.f, 25.f, 25.f);
        else draw(KProjectile, r.x + float(r.facing) * (12.f + pos * (r.level == 1 ? 115.f : 71.f)),
                  FeetY(r) - 11.f, 10.f, 6.f);
    }
}
} // namespace Dream
