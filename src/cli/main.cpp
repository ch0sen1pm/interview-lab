#include <chrono>
#include <cstdio>
#include <exception>
#include <string>
#include <cstdlib>
#include <iostream>

#include "interview/adapters/fixed_question_generator.hpp"
#include "interview/adapters/json_report_writer.hpp"
#include "interview/adapters/rule_evaluator.hpp"
#include "interview/adapters/rule_summary_generator.hpp"
#include "interview/adapters/txt_resume_parser.hpp"
#include "interview/orchestrator.hpp"
#include "interview/session.hpp"
#include "interview/adapters/curl_llm_client.hpp"
#include "interview/adapters/llm_answer_evaluator.hpp"
#include "interview/adapters/llm_config_env.hpp"
#include "interview/adapters/llm_question_generator.hpp"
#include "interview/adapters/llm_summary_generator.hpp"

namespace {

struct Options {
    std::string resume_path;
    std::string out_path = "out/report.json";
    std::string role = "C++ 后端";
    std::size_t max_questions = 3;
    bool use_llm = false;
};

void print_usage() {
    std::printf("用法：interview_lab --resume <简历.txt> [--out <报告.json>] [--role <岗位>] "
            "[--questions <题数>] [--llm]\n");
}

Options parse_args(int argc, char** argv) {
    Options options;

    for (int i = 1; i < argc; i ++) {
        const std::string arg = argv[i];
        const bool has_value = (i + 1 < argc);

        if (arg == "--resume" && has_value) {
            options.resume_path = argv[++ i];
        } else if (arg == "--out" && has_value) {
            options.out_path = argv[++ i];
        } else if (arg == "--role" && has_value) {
            options.role = argv[++ i];
        } else if (arg == "--questions" && has_value) {
            options.max_questions = static_cast<std::size_t>(std::stoul(argv[++ i]));
        } else if (arg == "--help" || arg == "-h") {
            print_usage();
            std::exit(0);
        } else if (arg == "--llm") {
            options.use_llm = true;
        } else {
            throw std::invalid_argument("无法识别的参数：" + arg);
        }
    }

    if (options.resume_path.empty()) {
        throw std::invalid_argument("必须指定 --resume <简历路径>");
    }
    return options;
}

int run_interview(const Options& options, interview::InterviewSession& session,
                  interview::QuestionGenerator& generator,
                  interview::AnswerEvaluator& evaluator,
                  interview::SummaryGenerator& summary) {
    interview::JsonReportWriter writer;
    interview::InterviewOrChestrator orchestrator(session, generator, evaluator, summary,
                                                  options.max_questions);

    interview::Action action = orchestrator.start();
    while (action.type == interview::ActionType::kAskQuestion) {
        std::printf("问题：%s\n", action.text.c_str());
        std::printf("回答（回车提交，Ctrl+Z 结束）：");
        std::fflush(stdout);

        std::string answer;
        if (!std::getline(std::cin, answer) || answer.empty()) {
            std::printf("\n（没有回答，提前结束）\n");
            return 1;
        }

        const auto begin = std::chrono::steady_clock::now();

        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - begin);

        action = orchestrator.submit_answer(answer, elapsed);
    }

    std::printf("\n面试结束：%s\n", action.text.c_str());

    writer.write(orchestrator.report(), options.out_path);
    std::printf("报告已写入 %s\n", options.out_path.c_str());
    return 0;
}

int run(const Options& options) {
    interview::TxtResumeParser parser;

    const interview::Resume resume = parser.parse(options.resume_path);
    std::printf("候选人：%s，岗位：%s\n\n", resume.name.c_str(), options.role.c_str());

    interview::InterviewSession session(resume, options.role);

    if (options.use_llm) {
        const interview::LlmConfig config = interview::load_llm_config_from_env();
        interview::CurlLlmClient client(config);
        interview::LlmQuestionGenerator generator(client);
        interview::LlmAnswerEvaluator evaluator(client);
        interview::LlmSummaryGenerator summary(client);
        return run_interview(options, session, generator, evaluator, summary);
    }

    interview::FixedQuestionGenerator generator;
    interview::RuleEvaluator evaluator;
    interview::RuleSummaryGenerator summary;
    return run_interview(options, session, generator, evaluator, summary);
}

} // namespace 

int main(int argc, char** argv) {
    try {
        const Options options = parse_args(argc, argv);
        return run(options);
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "错误：%s\n", ex.what());
        return 1;
    }
}