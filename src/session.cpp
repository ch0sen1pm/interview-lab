#include "interview/session.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace interview {

InterviewSession::InterviewSession(Resume resume, std::string role)
    : resume_(std::move(resume)), role_(std::move(role)) {}


const Question* InterviewSession::pending_question() const noexcept {
    return pending_ ? &*pending_ : nullptr;
}

void InterviewSession::require_stage(Stage expected, const char* action) const {
    if (stage_ != expected) {
        throw std::logic_error(std::string(action) + " 需处于 " + to_string(expected) + 
                               "，当前是 " + to_string(stage_) + ")");
    }
}

void InterviewSession::begin_questions() {
    require_stage(Stage::kIntro, "begin_questions");
    stage_ = Stage::kQuestioning;
}

void InterviewSession::ask(Question question) {
    require_stage(Stage::kQuestioning, "ask");

    if (pending_) {
        throw std::logic_error("上一题（" + pending_->id + "）还没作答，不能继续发题");
    }

    if (question.id.empty()) {
        throw std::invalid_argument("题目 id 不能为空");
    }

    pending_ = std::move(question);
}

std::size_t InterviewSession::submit(Answer answer) {
    if (!pending_) {
        throw std::logic_error("没有待回答的问题，submit不知道该答哪一题");
    }
    if (answer.question_id != pending_->id) {
        throw std::logic_error("回答的 question_id（" + answer.question_id + "）与待答题（" +
                               pending_->id + "）不一致");
    }

    items_.push_back(QAPair{*pending_, std::move(answer), Evaluation{}});
    pending_.reset();

    return items_.size() - 1;
}

void InterviewSession::score(std::size_t index, Evaluation evaluation) {
    if (index >= items_.size()) {
        throw std::out_of_range("items 只有 " + std::to_string(items_.size()) + " 条，没有下标 " +
                                std::to_string(index));
    }
    items_[index].evaluation = std::move(evaluation);
}

void InterviewSession::finish_questions() {
    require_stage(Stage::kQuestioning, "finish_questions");

    if (pending_) {
        throw std::logic_error("题目 " + pending_->id + " 还没作答，不能结束提问");
    }
    stage_ = Stage::kSummary;
}

void InterviewSession::finish() {
    require_stage(Stage::kSummary, "finish");
    stage_ = Stage::kFinished;
}

InterviewReport InterviewSession::build_report() const {
    require_stage(Stage::kFinished, "build_report");

    InterviewReport report;
    report.candidate = resume_.name;
    report.role = role_;
    report.items = items_;

    if (!items_.empty()) {
        long long sum = 0;
        for (const auto& item : items_) {
            sum += item.evaluation.score;
        }
        report.overall_score = static_cast<int>(
            std::lround(static_cast<double>(sum) / static_cast<double>(items_.size())));
    }

    return report;
}

} // namespace interview