// The Idiot Expeditions story (Josefine). See docs/historie-og-jobs.md.
// Told in small pieces that never get in the way: the client's quote on the job card,
// their review on Payday, a note on the base camp notice board, and a postcard after
// each finished act (4 jobs).
#pragma once

#include "career.h"

#include <string>
#include <vector>

constexpr int JOBS_PER_ACT = 4;

// Which of a level's three reviews to show for this many stars (0-1, 2, 3).
int ReviewIndex(int stars);

// Acts finished: an act is done when every job in it has reached the summit.
// jobFiles: the job level files in job order ("level1.txt", ...).
int ActsFinished(const Career& c, const std::vector<std::string>& jobFiles);

// The note on the base camp notice board.
const char* StoryNote(int actsFinished, int summits);

// What a job has you carry to the top (@cargo in the level file).
enum class Cargo { None, Pizza, Selfie, Flag, Cocoa, Lamp, Camera, Cake, Tooth, Count };
Cargo CargoKind(const std::string& name);

// The intro before the first mission: who you are and what you do.
struct IntroPageText { const char* title; const char* text; };
int IntroPageCount();
IntroPageText IntroPage(int i);

// The company diary on Base camp: every bit of story you have seen so far.
struct DiaryEntry { const char* title; const char* text; };
std::vector<DiaryEntry> Diary(const Career& c, int actsFinished, int summits);

struct Postcard { const char* title; const char* text; };
Postcard PostcardFor(int act);
// The act whose postcard should be shown now (finished, not seen yet), or 0.
int PostcardDue(const Career& c, int actsFinished);
