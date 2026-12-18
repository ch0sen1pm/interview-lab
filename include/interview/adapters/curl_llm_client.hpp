#pragma once

#include "interview/ports/llm_client.hpp"

namespace interview {

class CurlLlmClient final : public LlmClient {
public:
    explicit CurlLlmClient(LlmConfig config);

    std::string complete(const std::string& system_prompt,
                         const std::string& user_prompt) override;

private:
    LlmConfig config_;
};


} // namespace interview

