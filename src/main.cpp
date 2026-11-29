#include <cstdio>
#include <chrono>

#include "interview/models.hpp"
#include "interview/ports/answer_evaluator.hpp"
#include "interview/ports/question_generator.hpp"

int main() {
    interview::Answer a;

    a.question_id = "q1";
    a.text = "hello";
    a.duration = std::chrono::seconds{42};

    std::printf("%s: %s (%lld s)\n", a.question_id.c_str(), a.text.c_str(),
                  static_cast<long long>(a.duration.count()));

    interview::Question q;
    q.id = "q1";
    q.text = "std::move 做了什么";
    q.topic = "C++";

    interview::Evaluation e;
    e.score = 80;
    e.feedback = "方向对，细节不够";

    std::printf("[%s] %s -> %d\n", q.topic.c_str(), q.text.c_str(), e.score);

    interview::QAPair pair{q, a, e};
    
    interview::InterviewReport report;
    report.candidate = "Xjuner";
    report.role = "C++ 后端";
    report.items.push_back(pair);
    report.overall_score = 80;
    report.summary = "整体不错";

    std::printf("%s / %s：%d 题，总分 %d\n", report.candidate.c_str(),
                report.role.c_str(), static_cast<int>(report.items.size()),
                report.overall_score);

    class StubEvaluator final : public interview::AnswerEvaluator {
    public:
        interview::Evaluation evaluate(const interview::Question&,
                                       const interview::Answer&) override {
            interview::Evaluation result;
            result.score = 88;
            result.feedback = "stub 实现";
            return result;
        }
    };

    StubEvaluator evaluator;
    const auto evaluated = evaluator.evaluate(q, a);

    std::printf("评分 %d: %s\n", evaluated.score, evaluated.feedback.c_str());

    class StubQuestionGenerator final : public interview::QuestionGenerator {
    public:
        interview::Question generate(const interview::Resume&) override {
            interview::Question result;
            result.id = "q2";
            result.text = "请介绍下 std::move 的用途";
            result.topic = "C++";
            return result;
        }
    };

    interview::Resume resume;
    resume.name = "Xjuner";
    resume.skills = "C++";

    StubQuestionGenerator generator;
    const auto generated = generator.generate(resume);
    std::printf("题目： %s\n", generated.text.c_str());

    return 0;
}