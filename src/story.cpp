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
        default: return { "Greetings!", "Another mountain. Another bad idea. Well done." };
    }
}

int PostcardDue(const Career& c, int actsFinished) {
    return actsFinished > c.postcardsSeen ? c.postcardsSeen + 1 : 0;
}
