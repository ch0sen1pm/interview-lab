# interview-lab

基于 **C++17** 的 AI 模拟面试系统：读取简历 → 生成技术问题 → 收集回答并评分 → 生成总结 → 导出 JSON 报告。

支持两种运行模式：

- **离线模式**：固定题库 + 规则评分 + 规则总结，不需要网络和 API key
- **LLM 模式**：调用 OpenAI 兼容接口（默认 DeepSeek）出题、评分、总结

核心流程不依赖任何第三方库，通过端口（纯虚接口）与适配器隔离；两种模式共用同一套流程代码。

## 架构

```
                 ┌─────────────────────────────────────┐
                 │        src/cli/main.cpp             │
                 │   参数解析 · 组装 · 交互 · 写报告     │
                 └─────────────────┬───────────────────┘
                                   │ 链接 interview_adapters
                 ┌─────────────────▼───────────────────┐
                 │         interview_adapters          │
                 │  TxtResumeParser   JsonReportWriter  │
                 │  FixedQuestionGenerator  RuleEvaluator │
                 │  RuleSummaryGenerator                 │
                 │  CurlLlmClient → LlmQuestionGenerator │
                 │                → LlmAnswerEvaluator   │
                 │                → LlmSummaryGenerator  │
                 └─────────────────┬───────────────────┘
                                   │ PUBLIC 链接 interview_core
                 ┌─────────────────▼───────────────────┐
                 │         interview_core              │
                 │  models · ports · InterviewSession   │
                 │  InterviewOrchestrator              │
                 │  只依赖 C++ 标准库                   │
                 └─────────────────────────────────────┘
```

核心层只依赖标准库：`interview_core` 的 `CMakeLists.txt` 里没有任何第三方库链接，核心层一旦出现第三方 include 会直接编译失败。

### 端口与实现

| 端口 | 职责 | 离线实现 | LLM 实现 |
|---|---|---|---|
| `ResumeParser` | 简历文本 → `Resume` | `TxtResumeParser`（txt，支持全角/半角冒号） | —（PDF 规划中） |
| `QuestionGenerator` | 生成面试题 | `FixedQuestionGenerator` | `LlmQuestionGenerator` |
| `AnswerEvaluator` | 回答评分 | `RuleEvaluator` | `LlmAnswerEvaluator` |
| `SummaryGenerator` | 生成总结 | `RuleSummaryGenerator` | `LlmSummaryGenerator` |
| `ReportWriter` | 导出报告 | `JsonReportWriter` | — |
| `LlmClient` | 发一次对话请求 | — | `CurlLlmClient` |

`InterviewSession` 管状态（阶段、待答题、问答记录），非法转移抛 `logic_error`；
`InterviewOrchestrator` 管流程（出题 → 评分 → 停止/收尾），调用方只看 `Action{kAskQuestion, kFinish}`。

## 构建

依赖 vcpkg，清单见 `vcpkg.json`（`curl`、`nlohmann-json`、`gtest`）。

```powershell
$env:VCPKG_ROOT = "D:/vcpkg"

cmake --preset vs2026
cmake --build --preset debug
```

> 改过 `CMakeLists.txt` 后直接 `cmake --build --preset debug` 也会自动重新配置；删掉 `build/` 或第一次拉仓库时必须先 `cmake --preset vs2026`。

## 运行

### 离线模式

```powershell
chcp 65001
.\build\vs2026\Debug\interview_lab.exe --resume data/resume.txt --out out/report.json --questions 3
```

逐题输入回答，回车提交，`Ctrl+Z` 结束。

### LLM 模式

先设置 key（只对当前终端有效，不要写进代码或提交到仓库）：

```powershell
$env:INTERVIEW_LLM_API_KEY = "sk-..."
.\build\vs2026\Debug\interview_lab.exe --resume data/resume.txt --out out/report.json --questions 2 --llm
```

可配置的环境变量：

| 变量 | 必填 | 默认值 |
|---|---|---|
| `INTERVIEW_LLM_API_KEY` | ✅ | — |
| `INTERVIEW_LLM_BASE_URL` | | `https://api.deepseek.com` |
| `INTERVIEW_LLM_MODEL` | | `deepseek-chat` |

### 命令行参数

| 参数 | 说明 | 默认 |
|---|---|---|
| `--resume <path>` | 简历文本文件（UTF-8） | 必填 |
| `--out <path>` | JSON 报告输出路径 | `out/report.json` |
| `--role <text>` | 应聘岗位 | `C++ 后端` |
| `--questions <n>` | 题目数量 | `3` |
| `--llm` | 使用大模型出题/评分/总结 | 关 |
| `--help` / `-h` | 显示用法 | |

## 测试

```powershell
ctest --test-dir build/vs2026 -C Debug --output-on-failure
```

当前 14 个测试，全部离线、毫秒级：

| 套件 | 覆盖 |
|---|---|
| `SessionTest` | 初始状态、非法提交/发题被拒、完整流程出报告 |
| `OrchestratorTest` | 问满题目数停止、`report()` 只在结束后可取 |
| `RuleEvaluatorTest` | 中文按字符计长、关键词封顶、空答案基础分 |
| `Llm*Test` | 用假 `LlmClient` 测出题 JSON 解析、代码块剥离、分数 clamp、非法 JSON 抛异常、空记录不请求 |

## 设计要点

- **端口 + 适配器**：核心业务只认识纯虚接口；离线/LLM 实现可互换，`main` 是唯一的组装点。
- **依赖方向**：`core` ← `adapters` ← `cli`；第三方库（curl / nlohmann）只 `PRIVATE` 链接在 `interview_adapters`，`interview_lab` 的编译参数里没有第三方 include。
- **错误策略**：核心层不返回错误码，全部抛异常（`logic_error` 表示调用顺序错误，`out_of_range` 表示越界，`runtime_error` 表示 IO / 模型失败）；CLI 统一 catch，输出到 stderr 并返回非 0。
- **LLM 结果校验**：提示词要求只输出 JSON，解析前截取 `{...}` 并剥掉 markdown 代码块；字段用 `at()` 读取，分数用 `std::clamp` 夹到 `0-100`；解析失败时把原始回复片段带进异常。
- **可测试性**：核心测试只链 `interview_core`；LLM 适配器测试用 `FakeLlmClient`，不联网、不需要 key。
- **UTF-8 处理**：长度与文本相关逻辑按字符数而非字节数（`utf8_length`）；Windows 控制台用 `chcp 65001` 显示中文。

## 目录结构

```text
interview-lab/
├── CMakeLists.txt
├── CMakePresets.json
├── vcpkg.json
├── data/                     # 本地测试简历（已加入 .gitignore）
├── include/interview/
│   ├── models.hpp
│   ├── session.hpp
│   ├── orchestrator.hpp
│   ├── ports/                # 端口（纯虚接口）
│   └── adapters/             # 具体实现
├── src/
│   ├── session.cpp
│   ├── orchestrator.cpp
│   ├── adapters/
│   └── cli/main.cpp
└── tests/
```

## 路线图

- [x] 工程骨架：vcpkg + CMake
- [x] 构建预设（CMakePresets.json）
- [x] 核心模型与端口定义
- [x] `InterviewSession` 状态机
- [x] `InterviewOrchestrator` 流程编排
- [x] 离线实现（固定题库 + 规则评分）
- [x] JSON 报告导出
- [x] CLI 入口
- [x] 接入大模型（OpenAI 兼容接口）
- [x] 单元测试（gtest）
- [ ] HTTP 服务
- [ ] PDF 简历解析
- [ ] 语音链路（ASR / TTS）
- [ ] Qt 界面

## 已知限制

- 回答输入是终端交互，没有历史会话恢复。
- LLM 模式目前是同步请求、无重试；超时默认 60 秒。
- 追问（follow-up）尚未实现：`Evaluation` 没有"是否追问"字段，`InterviewOrchestrator` 目前只做主线流程。
- `data/` 下的示例简历不随仓库分发（含个人信息，已在 `.gitignore`）。
