#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "interview/models.hpp"

namespace interview {

class InterviewSession {
public:
    InterviewSession(Resume resume, std::string role);

    Stage stage() const noexcept { return stage_; }
    const Resume& resume() const noexcept { return resume_; }
    const std::string& role() const noexcept { return role_; }

    const Question* pending_question() const noexcept;

    const std::vector<QAPair>& items() const noexcept { return items_; }

    void begin_questions();

    void ask(Question question);

    std::size_t submit(Answer answer);

    void score(std::size_t index, Evaluation evaluation);

    void finish_questions();

    void finish();

    InterviewReport build_report() const;

private:
    void require_stage(Stage expected, const char* action) const;

    Resume resume_;
    std::string role_;
    Stage stage_ = Stage::kIntro;
    std::vector<QAPair> items_;
    std::optional<Question> pending_;
};


} // namespace interview