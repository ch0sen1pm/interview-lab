#include <gtest/gtest.h>

#include "interview/adapters/rule_evaluator.hpp"

namespace {

using interview::Answer;
using interview::Question;
using interview::RuleEvaluator;

TEST(RuleEvaluatorTest, CountsChineseCharactersNotBytes) {
    RuleEvaluator evaluator;
    Question q;
    Answer a;
    a.text = "移动更快一些吧";

    const auto e = evaluator.evaluate(q, a);

    EXPECT_EQ(e.score, 55);
}

TEST(RuleEvaluatorTest, KeywordsScoreIsCapped) {
    RuleEvaluator evaluator;
    Question q;
    Answer a;
    a.text = "move RAII 拷贝 移动 析构 生命周期 线程 锁 复杂度 内存";

    const auto e = evaluator.evaluate(q, a);

    EXPECT_EQ(e.score, 85);
}

TEST(RuleEvaluatorTest, EmptyAnswerGetBaseScore) {
    RuleEvaluator evaluator;
    Question q;
    Answer a;

    EXPECT_EQ(evaluator.evaluate(q, a).score, 50);
}

} // namespace 