#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "interview/orchestrator.hpp"
#include "interview/session.hpp"


namespace {

using interview::Action;
using interview::ActionType;
using interview::Answer;
using interview::AnswerEvaluator;
using interview::Evaluation;
using interview::InterviewOrChestrator;
using interview::InterviewSession;
using interview::QAPair;
using interview::Question;
using interview::QuestionGenerator;
using interview::Resume;
using interview::SummaryGenerator;


class StubGenerator final : public QuestionGenerator {
public:
    Question generate(const Resume&) override {
        ++count_;
        Question q;
        q.id = "q" + std::to_string(count_);
        q.text = "第 " + std::to_string(count_) + " 题";
        q.topic = "C++";
        return q;
    }

    int count() const { return count_; }
private:
    int count_ = 0;
};

class StubEvaluator final : public AnswerEvaluator {
public:
    Evaluation evaluate(const Question&, const Answer&) override {
        Evaluation e;
        e.score = 80;
        return e;
    }
};

class StubSummary final : public SummaryGenerator {
public:
    std::string summarize(const std::vector<QAPair>& items) override {
        return "共 " + std::to_string(items.size()) + " 题";
    }
};

TEST(OrchestratorTest, StopsAfterMaxQuestions) {
    Resume resume;
    resume.name = "张三";
    InterviewSession session(resume, "C++ 后端");
    StubGenerator generator;
    StubEvaluator evaluator;
    StubSummary summary;

    InterviewOrChestrator orchestrator(session, generator, evaluator, summary, 2);

    Action action = orchestrator.start();
    ASSERT_EQ(action.type, ActionType::kAskQuestion);

    int asked = 1;   // start() 已经发了第一题
    while (action.type == ActionType::kAskQuestion) {
        action = orchestrator.submit_answer("这是回答");
        if (action.type == ActionType::kAskQuestion) {
            ++asked;
        }
    }

    EXPECT_EQ(action.type, ActionType::kFinish);
    EXPECT_EQ(asked, 2);
    EXPECT_EQ(generator.count(), 2);
    EXPECT_EQ(session.stage(), interview::Stage::kFinished);
    EXPECT_EQ(action.text, "共 2 题");
}

TEST(OrchestratorTest, ReportOnlyAvailableAfterFinish) {
    Resume resume;
    resume.name = "张三";
    InterviewSession session(resume, "C++ 后端");
    StubGenerator generator;
    StubEvaluator evaluator;
    StubSummary summary;

    InterviewOrChestrator orchestrator(session, generator, evaluator, summary, 1);

    EXPECT_THROW(orchestrator.report(), std::logic_error);   // 还没开始

    Action action = orchestrator.start();
    ASSERT_EQ(action.type, ActionType::kAskQuestion);
    EXPECT_THROW(orchestrator.report(), std::logic_error);   // 进行中也不行

    action = orchestrator.submit_answer("回答");
    ASSERT_EQ(action.type, ActionType::kFinish);

    EXPECT_EQ(orchestrator.report().items.size(), 1U);
    EXPECT_EQ(orchestrator.report().overall_score, 80);
}


} // namespace