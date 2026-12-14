#include <gtest/gtest.h>

#include "interview/session.hpp"

namespace {
using interview::Answer;
using interview::Evaluation;
using interview::InterviewSession;
using interview::Question;
using interview::Resume;
using interview::Stage;


Resume make_resume() {
    Resume r;
    r.name = "张三";
    r.skills = "C++";
    return r;
}

TEST(SessionTest, StartsInIntro) {
    InterviewSession session(make_resume(), "C++ 后端");

    EXPECT_EQ(session.stage(), Stage::kIntro);
    EXPECT_EQ(session.pending_question(), nullptr);
    EXPECT_TRUE(session.items().empty());
}

TEST(SessionTest, SubmitWithoutQuestionThrows) {
    InterviewSession session(make_resume(), "C++ 后端");
    session.begin_questions();

    Answer answer;
    answer.question_id = "q1";

    EXPECT_THROW(session.submit(answer), std::logic_error);
}

TEST(SessionTest, AskingTwiceWithoutAnswerThrows) {
    InterviewSession session(make_resume(), "C++ 后端");
    session.begin_questions();

    Question question;
    question.id = "q1";
    question.text = "std::move做了什么";
    session.ask(question);

    EXPECT_THROW(session.ask(question), std::logic_error);

    EXPECT_NE(session.pending_question(), nullptr);
}

TEST(SessionTest, FullFLowProducesReport) {
    InterviewSession session(make_resume(), "C++ 后端");
    session.begin_questions();

    Question question;
    question.id = "q1";
    question.text = "std::move 做了什么？";
    session.ask(question);

    Answer answer;
    answer.question_id = "q1";                   // 必须和题目 id 一致，否则 submit 会抛
    answer.text = "把左值转成右值引用";

    const auto index = session.submit(answer);
    Evaluation evaluation;
    evaluation.score = 80;
    session.score(index, evaluation);

    session.finish_questions();                  // 提问结束，进入 kSummary
    session.finish();                            // 总结结束，进入 kFinished

    const auto report = session.build_report();
    ASSERT_EQ(report.items.size(), 1U);

    EXPECT_EQ(report.candidate, "张三");
    EXPECT_EQ(report.overall_score, 80);
}

} // namespace