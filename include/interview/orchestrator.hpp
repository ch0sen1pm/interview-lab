#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>

#include "interview/models.hpp"
#include "interview/ports/answer_evaluator.hpp"
#include "interview/ports/question_generator.hpp"
#include "interview/ports/summary_generator.hpp"
#include "interview/session.hpp"

namespace interview {

enum class ActionType {
    kAskQuestion,
    kFinish,
};

struct Action {
    ActionType type = ActionType::kAskQuestion;
    std::string text;
};

class InterviewOrChestrator {
public:
    InterviewOrChestrator(InterviewSession& session, QuestionGenerator& generator,
                          AnswerEvaluator& evaluator, SummaryGenerator& summary,
                          std::size_t max_question = 3);
    
    Action start();

    Action submit_answer(const std::string& text,
                         std::chrono::seconds duration = std::chrono::seconds{0});

    const InterviewReport& report() const;

private:
    Action ask_next();
    
    InterviewSession& session_;
    QuestionGenerator& generator_;
    AnswerEvaluator& evaluator_;
    SummaryGenerator& summary_;
    std::size_t max_questions_;
    std::optional<InterviewReport> report_;
};


} // namespace interview