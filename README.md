# AIM 2627 C++ OOP Coursework 02

仓库拣货机器人任务分配系统。全部任务规格见 [Problem.pdf](Problem.pdf)。完整运行与排错步骤见
[docs/README.md](docs/README.md)，设计及调试证据见 [docs/DESIGN.md](docs/DESIGN.md)；本页保留启动入口与 AI 使用记录。

```bash
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/debug_task
```

## 修改范围

- 可以修改：`include/`、`src/`、`README.md`、`docs/`。
- 不要修改：`tests/`、`tools/`、`.github/`、`CMakeLists.txt`、`Problem.pdf`。
- `src/debug/main.cpp` 是 Q4 的独立调试任务；不要通过绕开缺陷的输出方式得分。

## ROS 2 演示

ROS 2 部分在 `ros2_ws/` 中独立构建，复用 `include/` 和 `src/` 的核心实现。课程使用 ROS 2 Jazzy，演示不依赖硬件。命令见题面 Q2。

## 文档交付

在 `docs/README.md` 和 `docs/DESIGN.md` 中完成 Q5。初始文件只是提示骨架，正式要求以题面为准。

## Agent 会话归档

允许并鼓励合理使用 AI 辅助开发，但必须保留可核对的过程记录。参照 Python CW 与 C++ Assessment 01，本作业使用 Agent Session Commit（AgentLedger）v0.1.5。

在个人学生仓库根目录配置，不要在教师完整目录或其他项目中安装：

```bash
python -m venv .venv-agent-session-commit
source .venv-agent-session-commit/bin/activate
python -m pip install --index-url https://pypi.org/simple 'agent-session-commit[pre-commit]==0.1.5'
agent-session-commit install --pre-commit
agent-session-commit status
```

每次正常 `git commit` 后，post-commit hook 会把新增 AI 会话打包到 `.agent-sessions/bundles/` 并 amend 到同一提交。`.agent-sessions/bundles/` 必须提交；`.agent-sessions/source/` 与 `.venv-agent-session-commit/` 已忽略。没有使用 AI 时，在 README 末尾明确声明并提供开发记录。

提交前检查：

```bash
git rev-parse HEAD
git show --stat HEAD -- .agent-sessions/
```

## AI 使用与开发过程

本作业使用了 Codex 辅助阅读题面、检查模板接口、实现初始版本并进行代码审阅。实现取舍由作者确认：保留了 Q4
“遇到第一个空闲但库存不足的站点立即拒绝”的原有控制流，未采用会继续扫描后续站点的改写方案。验证依据为
`public_tests`、`debug_task`、结构检查，以及 `docs/DESIGN.md` 中记录的状态转换和边界场景。ROS 2 的
Ubuntu 24.04 / Jazzy 实际构建与运行尚待验证，未将本地核心测试当作 ROS 实测结果。

本工作区最初未配置 Agent Session Commit，但相关 Codex 原始会话仍保存在本机。现已在关联个人学生仓库的
当前工作区配置 Agent Session Commit v0.1.5，选择 Codex，来源为 `/Users/sa/.codex/sessions`。工具按会话
首条元数据中的工作目录匹配本项目，并在提交时将尚未归档的已有记录完整打包至 `.agent-sessions/bundles/`；
之后新增的对话在后续提交中增量归档。具体覆盖文件、字节范围和校验值以各归档包内的 `manifest.json` 为准。

本机配置和虚拟环境不会自动迁移到台式机。换机器或移动项目目录后，应在新位置重新安装钩子并核对实际会话来源，
同时保留已经提交的归档包。可用上文的 `git show` 命令及
`git ls-tree -r --name-only HEAD -- .agent-sessions/bundles/` 核对归档确实进入提交。
