// The Idiot Expeditions story (Josefine): job texts, reviews, notice board, postcards.
#include "check.h"
#include "../src/career.h"
#include "../src/story.h"

#include <cstdio>
#include <filesystem>
#include <string>

TEST(level_story_directives) {
    Level l;
    CHECK(ParseLevel(l, "@quote Extra cheese. No yeti.\n@review1 Cold pizza.\n@review2 Fine.\n@review3 Best pizza!\n"
                        "@yeti off\nS.\n##"));
    CHECK(l.quote == "Extra cheese. No yeti.");
    CHECK(l.review[0] == "Cold pizza.");
    CHECK(l.review[1] == "Fine.");
    CHECK(l.review[2] == "Best pizza!");
    CHECK(l.yetiOff);
    Level d;
    CHECK(ParseLevel(d, "S.\n##"));
    CHECK(!d.yetiOff);  // yetis come by default
}

TEST(review_follows_the_stars) {
    CHECK(ReviewIndex(0) == 0);
    CHECK(ReviewIndex(1) == 0);   // 0-1 stars: grumpy
    CHECK(ReviewIndex(2) == 1);   // 2: so-so
    CHECK(ReviewIndex(3) == 2);   // 3: delighted
}

static const std::vector<std::string> ACT1 = { "level1.txt", "level2.txt", "level3.txt", "level4.txt" };

TEST(an_act_is_finished_when_every_job_in_it_reached_the_summit) {
    Career c;
    CHECK(ActsFinished(c, ACT1) == 0);
    RecordStars(c, "level1.txt", 1);
    RecordStars(c, "level2.txt", 3);
    RecordStars(c, "level3.txt", 1);
    CHECK(ActsFinished(c, ACT1) == 0);
    RecordStars(c, "level4.txt", 1);
    CHECK(ActsFinished(c, ACT1) == 1);
}

TEST(notice_board_note_changes_with_progress) {
    std::string fresh = StoryNote(0, 0), first = StoryNote(0, 1), act1 = StoryNote(1, 4);
    CHECK(!fresh.empty());
    CHECK(fresh != first);
    CHECK(first != act1);
    CHECK(act1.find("Summit Solutions") != std::string::npos);  // the rival shows up after act 1
}

TEST(postcard_once_per_finished_act) {
    Career c;
    CHECK(PostcardDue(c, 0) == 0);
    CHECK(PostcardDue(c, 1) == 1);
    c.postcardsSeen = 1;
    CHECK(PostcardDue(c, 1) == 0);    // seen: not again
    CHECK(!std::string(PostcardFor(1).text).empty());
}

TEST(postcards_seen_are_saved) {
    std::string path = (std::filesystem::temp_directory_path() / "mi_story_save.txt").string();
    Career c;
    c.postcardsSeen = 1;
    CHECK(SaveCareer(c, path.c_str()));
    Career back;
    CHECK(LoadCareer(back, path.c_str()));
    CHECK(back.postcardsSeen == 1);
    std::remove(path.c_str());
}

// Story texts must fit the panels (Josefine: no text outside its frame).
TEST(level_texts_fit_the_panels) {
    int checked = 0;
    for (const auto& e : std::filesystem::directory_iterator("levels")) {
        std::string name = e.path().filename().string();
        if (name.rfind("level", 0) != 0) continue;  // only jobs
        Level l;
        CHECK(LoadLevel(l, e.path().string().c_str()));
        auto fits = [&](const std::string& s, size_t max, const char* what) {
            if (s.size() <= max) return true;
            std::printf("  %s: %s is %zu characters (max %zu): '%s'\n", name.c_str(), what, s.size(), max, s.c_str());
            return false;
        };
        CHECK(fits(l.client, 22, "@client"));
        CHECK(fits(l.job, 60, "@job"));
        CHECK(fits(l.quote, 60, "@quote"));
        for (int i = 0; i < 3; i++) CHECK(fits(l.review[i], 44, "@review"));
        CHECK(!l.quote.empty() && !l.review[0].empty() && !l.review[1].empty() && !l.review[2].empty());
        checked++;
    }
    CHECK(checked >= 4);
}

// Job order: harder jobs need more stars and pay more.
TEST(jobs_get_harder_pay_more_and_need_more_stars) {
    Level prev;
    CHECK(LoadLevel(prev, "levels/level1.txt"));
    for (int n = 2; n <= 4; n++) {
        Level l;
        CHECK(LoadLevel(l, ("levels/level" + std::to_string(n) + ".txt").c_str()));
        CHECK(l.starsNeeded >= prev.starsNeeded);
        CHECK(l.pay >= prev.pay);
        prev = l;
    }
}
