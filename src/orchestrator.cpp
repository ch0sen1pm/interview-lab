#include "interview/orchestrator.hpp"

#include <stdexcept>
#include <utility>

namespace interview {

InterviewOrChestrator::InterviewOrChestrator(InterviewSession& session,
                                             QuestionGenerator& generator,
                                             AnswerEvaluator& evaluator,
                                             SummaryGenerator& summary,
                                             std::size_t max_questions)
    : session_(session),
      generator_(generator),
      evaluator_(evaluator),
      summary_(summary),
      max_questions_(max_questions) {}

Action InterviewOrChestrator::start() {
    session_.begin_questions();
    return ask_next();
}

Action InterviewOrChestrator::ask_next() {
    const Question question = generator_.generate(session_.resume());

    session_.ask(question);

    return Action{ActionType::kAskQuestion, question.text};
}

Action InterviewOrChestrator::submit_answer(const std::string& text,
                                            std::chrono::seconds duration) {
    const Question* pending = session_.pending_question();
    if (pending == nullptr) {
        throw std::logic_error("submit_answer 被调用时没有待回答的问题");
    }

    Answer answer;
    answer.question_id = pending->id;
    answer.text = text;
    answer.duration = duration;

    const std::size_t index = session_.submit(std::move(answer));

    session_.score(index, evaluator_.evaluate(session_.items()[index].question,
                                              session_.items()[index].answer));

    if (session_.items().size() < max_questions_) {
        return ask_next();
    }

    session_.finish_questions();
    const std::string summary_text = summary_.summarize(session_.items());
    session_.finish();

    InterviewReport report = session_.build_report();
    report.summary = summary_text;

    report_ = std::move(report);

    return Action{ActionType::kFinish, report_->summary};
}

const InterviewReport& InterviewOrChestrator::report() const {
    if (!report_) {
        throw std::logic_error("面试还没结束，没有报告可取");
    }

    return *report_;
}


} // namespace interview