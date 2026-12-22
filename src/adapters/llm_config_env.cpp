#pragma once

#include "interview/adapters/llm_config_env.hpp"

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace interview {

namespace {

std::string env_or(const char* name, const char* fallback) {
    const char* value = std::getenv(name);

    if (value == nullptr || *value == '\0') {
        return fallback;
    }

    return value;
}

} // namespace

LlmConfig load_llm_config_from_env() {
    LlmConfig config;

    config.api_key = env_or("INTERVIEW_LLM_API_KEY", "");
    if (config.api_key.empty()) {
        throw std::runtime_error("缺少环境变量 INTERVIEW_LLM_API_KEY");
    }

    config.base_url = env_or("INTERVIEW_LLM_BASE_URL", "https://api.deepseek.com");
    config.model = env_or("INTERVIEW_LLM_MODEL", "deepseek-chat");

    return config;
}

} // namespace interview