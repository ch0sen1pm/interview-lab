#pragma once

#include "interview/ports/llm_client.hpp"

namespace interview {

LlmConfig load_llm_config_from_env();

} // namespace interview