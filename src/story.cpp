#include "story.h"

int ReviewIndex(int stars) {
    if (stars >= 3) return 2;
    if (stars == 2) return 1;
    return 0;
}

int ActsFinished(const Career& c, const std::vector<std::string>& jobFiles) {
    int acts = 0;
    for (size_t start = 0; start + JOBS_PER_ACT <= jobFiles.size(); start += JOBS_PER_ACT) {
        for (size_t i = start; i < start + JOBS_PER_ACT; i++) {
            auto it = c.stars.find(jobFiles[i]);
            if (it == c.stars.end() || it->second < 1) return acts;
        }
        acts++;
    }
    return acts;
}

// Short: the notice board is a small paper note (about 22 characters a line).
const char* StoryNote(int actsFinished, int summits) {
    if (actsFinished >= 2)
        return "A LETTER from Mount Impossible: they're opening up. First company with a sign on the top gets "
               "the contract. Summit Solutions is already packing.";
    if (actsFinished >= 1)
        return "NOW HIRING at Summit Solutions. Pay: real money. Helicopter included. (Don't you dare.)";
    if (summits >= 1)
        return "Our first review! \"They tried.\" (It's from Bo's mum.)";
    return "Welcome to Idiot Expeditions! Clients pay. Mountains don't care. Pick a job.";
}

Postcard PostcardFor(int act) {
    switch (act) {
        case 1: return { "Greetings from the top!",
                         "You planted the flag. Then Summit Solutions landed a helicopter next to it and took the photo." };
        case 2: return { "A letter!",
                         "Mount Impossible is opening. The first company to put a sign on the top gets the contract. "
                         "Summit Solutions is already on its way." };
        default: return { "Greetings!", "Another mountain. Another bad idea. Well done." };
    }
}

int PostcardDue(const Career& c, int actsFinished) {
    return actsFinished > c.postcardsSeen ? c.postcardsSeen + 1 : 0;
}

Cargo CargoKind(const std::string& name) {
    if (name == "pizza") return Cargo::Pizza;
    if (name == "selfie") return Cargo::Selfie;
    if (name == "flag") return Cargo::Flag;
    if (name == "cocoa") return Cargo::Cocoa;
    if (name == "lamp") return Cargo::Lamp;
    if (name == "camera") return Cargo::Camera;
    if (name == "cake") return Cargo::Cake;
    if (name == "tooth") return Cargo::Tooth;
    return Cargo::None;
}

static const IntroPageText INTRO[] = {
    { "Idiot Expeditions",
      "Rudy and Bo spent all their money on a company. It delivers things to the top of mountains. "
      "Nobody asked why." },
    { "Safety first",
      "The only safety gear they could afford was one chain. So now they are chained together. Forever. Probably." },
    { "How it works",
      "Clients pay you to deliver their stuff to the summit. Get there, get paid, buy better gear. Try not to fall." },
};

int IntroPageCount() { return (int)(sizeof(INTRO) / sizeof(INTRO[0])); }
IntroPageText IntroPage(int i) { return INTRO[i < 0 ? 0 : (i >= IntroPageCount() ? IntroPageCount() - 1 : i)]; }

std::vector<DiaryEntry> Diary(const Career& c, int actsFinished, int summits) {
    std::vector<DiaryEntry> out;
    out.push_back({ "How it started", "Rudy and Bo spent all their money on a company that delivers things to the top "
                                      "of mountains. One chain. Two idiots. Zero refunds." });
    if (summits >= 1) out.push_back({ "Our first review", StoryNote(0, 1) });
    if (actsFinished >= 1) out.push_back({ "The rival", StoryNote(1, summits) });
    for (int act = 1; act <= c.postcardsSeen; act++) {
        Postcard p = PostcardFor(act);
        out.push_back({ act == 1 ? "Postcard: the top" : (act == 2 ? "The big letter" : "Postcard"), p.text });
    }
    return out;
}
