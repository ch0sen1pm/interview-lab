#pragma once

#include <chrono>
#include <string>
#include <vector>

namespace interview {

enum class Stage {
    kIntro,
    kQuestioning,
    kSummary,
    kFinished,
};

struct Answer {
    std::string question_id;
    std::string text;
    std::chrono::seconds duration{0};
};

struct Question {
    std::string id;
    std::string text;
    std::string topic;
};

struct Evaluation {
    int score = 0;
    std::string feedback;
};

struct QAPair {
    Question question;
    Answer answer;
    Evaluation evaluation;
};

struct InterviewReport {
    std::string candidate;
    std::string role;
    std::vector<QAPair> items;
    int overall_score = 0;
    std::string summary;
};

struct Resume {
    std::string name;
    std::string education;
    std::string skills;
    std::string projects;
    std::string raw_text;
};

inline const char* to_string(Stage stage) noexcept {
    switch (stage) {
    case Stage::kIntro:
        return "kIntro";
    case Stage::kQuestioning:
        return "kQuestioning";
    case Stage::kSummary:
        return "kSummary";
    case Stage::kFinished:
        return "kFinished";
    }
    return "unknown";
}

} // namespace interview