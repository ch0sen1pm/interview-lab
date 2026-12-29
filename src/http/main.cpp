#include <httplib.h>
#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "interview/adapters/fixed_question_generator.hpp"
#include "interview/adapters/rule_evaluator.hpp"
#include "interview/adapters/rule_summary_generator.hpp"
#include "interview/adapters/txt_resume_parser.hpp"
#include "interview/orchestrator.hpp"
#include "interview/session.hpp"


namespace {

using nlohmann::json;


struct SessionRuntime {
    std::unique_ptr<interview::InterviewSession> session;
    std::unique_ptr<interview::QuestionGenerator> generator;
    std::unique_ptr<interview::AnswerEvaluator> evaluator;
    std::unique_ptr<interview::SummaryGenerator> summary;
    std::unique_ptr<interview::InterviewOrChestrator> orchestrator;
    std::mutex mtx;
};


std::unordered_map<std::string, std::unique_ptr<SessionRuntime>> g_sessions;
std::mutex g_sessions_mtx;
int g_next_id = 1;

json action_to_json(const interview::Action& action) {
    return json {
        {"type", action.type == interview::ActionType::kAskQuestion ? "ask_question" : "finish"},
        {"text", action.text},
    };
}

void send_json(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json; charset=utf-8");
}

std::unique_ptr<SessionRuntime> make_runtime(const std::string& resume_text,
                                             const std::string& role,
                                             std::size_t questions) {
    auto rt = std::make_unique<SessionRuntime>();

    interview::TxtResumeParser parser;
    rt->session = std::make_unique<interview::InterviewSession>(
        parser.parse_text(resume_text), role);
    
    rt->generator = std::make_unique<interview::FixedQuestionGenerator>();
    rt->evaluator = std::make_unique<interview::RuleEvaluator>();
    rt->summary = std::make_unique<interview::RuleSummaryGenerator>();

    rt->orchestrator = std::make_unique<interview::InterviewOrChestrator>(
        *rt->session, *rt->generator, *rt->evaluator, *rt->summary, questions);
    
    return rt;
}


} // namespace



int main() {
    httplib::Server server;

    server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("ok", "text/plain");
    });

    server.Post("/api/sessions", [](const httplib::Request& req, httplib::Response& res) {
        try {
            const auto body = json::parse(req.body);

            const std::string resume_text = body.at("resume_text").get<std::string>();
            const std::string role = body.value("role", std::string("C++ 后端"));
            const std::size_t questions =
                static_cast<std::size_t>(body.value("questions", 3));

            auto rt = make_runtime(resume_text, role, questions);

            const interview::Action action = rt->orchestrator->start();

            std::string id;
            {
                std::lock_guard<std::mutex> lock(g_sessions_mtx);
                id = "s" + std::to_string(g_next_id ++);
                g_sessions.emplace(id, std::move(rt));
            }
            send_json(res, 200, json{{"session_id", id}, {"action", action_to_json(action)}});
        } catch (const std::exception& e) {
            send_json(res, 400, json{{"error", e.what()}});
        }
    });

    std::printf("interview_http listening on http://127.0.0.1:8080\n");
    server.listen("127.0.0.1", 8080);

    return 0;
}