#include "check.h"
#include "../src/career.h"

#include <cstdio>
#include <filesystem>

TEST(level_job_directives) {
    Level l;
    CHECK(ParseLevel(l, "@pay 150\n@par 90\n@stars 3\n@job Deliver a pizza\n@client Hungry hikers\nS.\n##"));
    CHECK(l.pay == 150);
    CHECK_NEAR(l.parTime, 90.0f);
    CHECK(l.starsNeeded == 3);
    CHECK(l.job == "Deliver a pizza");
    CHECK(l.client == "Hungry hikers");
}

TEST(level_job_defaults) {
    Level l;
    CHECK(ParseLevel(l, "S.\n##"));
    CHECK(l.pay == 100);
    CHECK(l.starsNeeded == 0);
}

static Payout PayFor(float time, int gems, int gemsTotal, int respawns, int helmet = 0) {
    JobResult r;
    r.time = time; r.gems = gems; r.gemsTotal = gemsTotal; r.respawns = respawns;
    r.pay = 200; r.parTime = 60.0f;
    return ComputePayout(r, helmet);
}

TEST(payout_adds_up) {
    Payout p = PayFor(50.0f, 2, 3, 1);  // gold time, 2 gems, one respawn
    CHECK(p.summit == 200);
    CHECK(p.gems == 50);
    CHECK(p.time == 100);
    CHECK(p.safety == 45);
    CHECK(p.total == 395);
    CHECK(p.stars == 2);                // summit + gold, not all gems
}

TEST(payout_time_medals_and_safety_floor) {
    CHECK(PayFor(80.0f, 0, 0, 0).time == 50);    // silver (<= 1.5 x par)
    CHECK(PayFor(95.0f, 0, 0, 0).time == 0);
    CHECK(PayFor(95.0f, 0, 0, 9).safety == 0);   // never negative
    CHECK(PayFor(95.0f, 0, 0, 0).stars == 2);    // summit + all of zero gems
    CHECK(PayFor(95.0f, 0, 2, 0).stars == 1);
}

TEST(payout_lucky_helmet) {
    Payout base = PayFor(95.0f, 0, 0, 0);
    Payout lucky = PayFor(95.0f, 0, 0, 0, 2);   // +20 %
    CHECK(lucky.total == base.total + base.total / 5);
}

TEST(buying_gear_costs_money_and_stops_at_max) {
    Career c;
    c.money = 10000;
    int price = GearPrice(c, GEAR_GLOVES);
    CHECK(price > 0);
    CHECK(BuyGear(c, GEAR_GLOVES));
    CHECK(c.money == 10000 - price);
    CHECK(c.gear[GEAR_GLOVES] == 1);
    CHECK(GearPrice(c, GEAR_GLOVES) > price);   // next level costs more
    CHECK(BuyGear(c, GEAR_GLOVES));
    CHECK(BuyGear(c, GEAR_GLOVES));
    CHECK(!BuyGear(c, GEAR_GLOVES));             // max level 3
    CHECK(c.gear[GEAR_GLOVES] == 3);
}

TEST(cannot_buy_without_money) {
    Career c;
    c.money = 10;
    CHECK(!BuyGear(c, GEAR_BOOTS));
    CHECK(c.money == 10);
    CHECK(c.gear[GEAR_BOOTS] == 0);
}

TEST(crew_starts_with_rudy_and_bo) {
    Career c;
    CHECK(c.hired[SKIN_RUDY] && c.hired[SKIN_BO]);
    CHECK(!c.hired[SKIN_BJORN]);
    c.money = HireCost(SKIN_BJORN);
    CHECK(Hire(c, SKIN_BJORN));
    CHECK(c.hired[SKIN_BJORN]);
    CHECK(c.money == 0);
    CHECK(!Hire(c, SKIN_ZIPPY));
}

TEST(stars_keep_the_best_and_unlock_jobs) {
    Career c;
    RecordStars(c, "level1.txt", 2);
    RecordStars(c, "level1.txt", 1);
    CHECK(c.stars["level1.txt"] == 2);
    CHECK(TotalStars(c) == 2);
    CHECK(JobUnlocked(c, 2));
    CHECK(!JobUnlocked(c, 3));
}

TEST(career_save_and_load) {
    std::string path = (std::filesystem::temp_directory_path() / "mi_save_test.txt").string();
    Career c;
    c.money = 1234;
    c.gear[GEAR_SPRING] = 2;
    c.hired[SKIN_ACE] = true;
    RecordStars(c, "level2.txt", 3);
    CHECK(SaveCareer(c, path.c_str()));
    Career d;
    CHECK(LoadCareer(d, path.c_str()));
    CHECK(d.money == 1234);
    CHECK(d.gear[GEAR_SPRING] == 2);
    CHECK(d.hired[SKIN_ACE]);
    CHECK(!d.hired[SKIN_GRUMBO]);
    CHECK(d.stars["level2.txt"] == 3);
    std::remove(path.c_str());
}

TEST(missing_save_starts_fresh) {
    Career c;
    CHECK(!LoadCareer(c, "/tmp/findes/ikke/save.txt"));
    CHECK(c.money == 0);
    CHECK(c.hired[SKIN_RUDY]);
}

TEST(gear_effects) {
    Career c;
    Gear none = GearFor(c);
    CHECK_NEAR(none.staminaDrain, 1.0f);
    CHECK_NEAR(none.jump, 1.0f);
    CHECK_NEAR(none.iceGrip, 0.0f);
    CHECK(none.startFarts == 0);
    c.gear[GEAR_GLOVES] = 3; c.gear[GEAR_BOOTS] = 3; c.gear[GEAR_SPRING] = 1; c.gear[GEAR_BACKPACK] = 2;
    Gear g = GearFor(c);
    CHECK_NEAR(g.staminaDrain, 0.5f);
    CHECK_NEAR(g.iceGrip, 1.0f);
    CHECK_NEAR(g.jump, 1.05f);
    CHECK(g.startFarts == 2);
}

TEST(replaying_a_job_pays_a_quarter_unless_you_get_a_new_star) {
    JobResult r;
    r.time = 95.0f; r.pay = 200; r.parTime = 60.0f;   // summit + all of 0 gems = 2 stars
    Payout first = ComputePayout(r, 0);
    r.previousStars = 2;                               // already had those 2 stars
    Payout replay = ComputePayout(r, 0);
    CHECK(replay.total == first.total / 4);
    CHECK(replay.replay);
    r.time = 50.0f;                                    // gold time: a new third star
    Payout better = ComputePayout(r, 0);
    CHECK(!better.replay);
    CHECK(better.total > first.total);
}
