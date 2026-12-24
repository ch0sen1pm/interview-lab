#include "interview/adapters/curl_llm_client.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>

namespace interview {

namespace {
std::size_t write_callback(char* ptr, std::size_t size, std::size_t nmemb, void* userdata) {
    const std::size_t total = size * nmemb;
    static_cast<std::string*>(userdata)->append(ptr, total);
    return total;
}

void ensure_global_init() {
    static std::once_flag once;
    std::call_once(once, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
}

} // namespace

CurlLlmClient::CurlLlmClient(LlmConfig config) : config_(std::move(config)) {
    if (config_.base_url.empty()) {
        throw std::invalid_argument("LlmConfig.base_url 不能为空");
    }
    if (config_.api_key.empty()) {
        throw std::invalid_argument("LlmConfig.api_key 不能为空");
    }
    if (config_.model.empty()) {
        throw std::invalid_argument("LlmConfig.model 不能为空");
    }

    ensure_global_init();
}

std::string CurlLlmClient::complete(const std::string& system_prompt,
                                    const std::string& user_prompt) {
    const std::string url = config_.base_url + "/chat/completions";

    nlohmann::json body;
    body["model"] = config_.model;
    body["messages"] = nlohmann::json::array({
        {{"role", "system"}, {"content", system_prompt}},
        {{"role", "user"}, {"content", user_prompt}},
    });
    const std::string payload = body.dump();

    CURL* curl = curl_easy_init();
    if (curl == nullptr) {
        throw std::runtime_error("curl_easy_init 失败");
    }

    curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("Authorization: Bearer " + config_.api_key).c_str());

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE,static_cast<long>(payload.size())); 
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback); 
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);    
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<long>(config_.timeout_seconds));   
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L); 

    const CURLcode code = curl_easy_perform(curl);

    long http_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (code != CURLE_OK) {
        throw std::runtime_error(std::string("curl 请求失败：") + curl_easy_strerror(code));
    }

    if (http_status < 200 || http_status >= 300) {
        throw std::runtime_error("LLM 返回 HTTP " + std::to_string(http_status) + "：" +
                                response.substr(0, 200));
    }

    try {
        const auto json = nlohmann::json::parse(response);
        return json.at("choices").at(0).at("message").at("content").get<std::string>();
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("解析 LLM 响应失败：") + e.what());
    }

}

} // namespace interview