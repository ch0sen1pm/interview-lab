#pragma once

#include <string>

namespace interview {

struct LlmConfig {
    std::string base_url;
    std::string api_key;
    std::string model;
    int timeout_seconds = 60;
};

class LlmClient {
public:
    virtual ~LlmClient() = default;

    virtual std::string complete(const std::string& system_prompt,
                                 const std::string& user_prompt) = 0;
};


} // namespace interview