cmake_minimum_required(VERSION 3.20)

project(interview_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(INTERVIEW_BUILD_TESTS "Build unit tests" ON)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(interview_core STATIC 
            src/session.cpp
            src/orchestrator.cpp)
target_include_directories(interview_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)


add_library(interview_adapters STATIC
    src/adapters/txt_resume_parser.cpp
    src/adapters/json_report_writer.cpp
    src/adapters/fixed_question_generator.cpp
    src/adapters/rule_evaluator.cpp
    src/adapters/rule_summary_generator.cpp
    src/adapters/curl_llm_client.cpp
    src/adapters/llm_question_generator.cpp
    src/adapters/llm_answer_evaluator.cpp
    src/adapters/llm_summary_generator.cpp
    src/adapters/llm_config_env.cpp
)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(CURL REQUIRED)
find_package(httplib CONFIG REQUIRED)

target_link_libraries(interview_adapters 
    PUBLIC interview_core
    PRIVATE nlohmann_json::nlohmann_json CURL::libcurl                                     
)

add_executable(interview_lab src/cli/main.cpp)
target_link_libraries(interview_lab PRIVATE interview_adapters)

if(INTERVIEW_BUILD_TESTS)
    enable_testing()

    find_package(GTest CONFIG REQUIRED)

    add_executable(interview_tests
        tests/session_test.cpp
        tests/orchestrator_test.cpp
    )

    target_link_libraries(interview_tests PRIVATE interview_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(interview_tests)

    add_executable(interview_adapters_tests
        tests/rule_evaluator_test.cpp
        tests/llm_adapters_test.cpp
    )

    target_link_libraries(interview_adapters_tests PRIVATE interview_adapters GTest::gtest_main)
    gtest_discover_tests(interview_adapters_tests)
    
endif()

add_executable(interview_http src/http/main.cpp)
target_link_libraries(interview_http PRIVATE 
    httplib::httplib
    interview_adapters
    nlohmann_json::nlohmann_json
)
