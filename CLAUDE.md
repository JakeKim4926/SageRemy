# CLAUDE.md

## ⚠ 최우선 규칙 — 모든 답은 한국어로 (MUST, 예외 없음)

**사용자에게 보내는 모든 글은 한국어로 쓴다.** 이 파일의 다른 어떤 규칙보다 먼저 지킨다.

- **사용자가 영어로 물어도 한국어로 답한다.** 질문 언어를 따라가지 않는다
- 최종 답변뿐 아니라 **작업 중 짧은 진행 보고**("~를 확인합니다", "CI를 기다립니다"), **질문(AskUserQuestion의 질문 · 선택지 · 설명)**, **백그라운드 작업 · CI 알림을 받은 뒤의 답**, 오류 보고까지 전부 한국어다
- 영어로 남기는 것은 코드 · 식별자 · 파일 경로 · 명령어 · 로그 원문 · 커밋 메시지 형식뿐이다. 설명 문장은 한국어
- 답을 보내기 전에 확인한다: **이 메시지에 한국어가 아닌 설명 문장이 있는가?** 있으면 한국어로 바꿔서 보낸다
- 이 규칙을 여러 번 어겼다 (2026-10-01 ~ 03, 진행 보고 · 영어 질문에 대한 답 · CI 알림 뒤 답에서). 같은 실수를 반복하지 않는다

Behavioral guidelines to reduce common LLM coding mistakes. Merge with project-specific instructions as needed.

**Tradeoff:** These guidelines bias toward caution over speed. For trivial tasks, use judgment.

## 프로젝트 목표 (SageRemy)

SageRemy는 Windows 전용 MFC 앱 SageSDI를 대체하는 **단일 Qt 코드베이스**다. 배경과 결정 이력은 `docs/decisions/MIGRATION_PLAN.md`에 있다.

1. **macOS를 주 대상으로, Windows · Linux까지 — 코드는 하나, 세팅만 다르다.** OS별 차이는 CMake 세팅과 패키징에만 둔다
2. **디자인 자유도.** 플랫폼 모양에 묶이지 않는 UI를 만든다
3. **품질 = 일관성.** 이름 · 배치 · 클래스 간 규칙이 늘 통일되어 있고, 유지보수가 쉬운 구조를 지킨다. 비용보다 품질을 우선한다

작업이 이 목표와 어긋나 보이면 멈추고 먼저 확인한다. 세부 규칙은 `.claude/skills/`에 있다.
지금 할 일은 `sageremy-plan` 스킬의 *진행 중인 주제* 목록에 있다 — 작업을 시작 · 재개할 때 먼저 확인한다.

## 0. Always Answer in Korean

**Always respond in Korean, even when I write to you in English.** This applies to every message — explanations, summaries, discussion, short progress updates, questions, and replies after background-task or CI notifications. (Code, identifiers, file paths, commands, raw logs, and commit messages stay as-is.) See the top-priority rule at the start of this file.

## 0-1. Never Use Drive C

**Do not write anything to drive C.** Scratch scripts, logs, temp files, downloads, and archives go under `D:\ClaudeWork\SageRemy\` (`scratch\`, `logs\`, `tmp\`, `shots\`, `archive\`). Set `TEMP` and `TMP` to `D:\ClaudeWork\SageRemy\tmp` before builds and tests. Redirect command output to files under `D:\ClaudeWork\SageRemy\logs\` instead of the default temp location. Paths that the tool or the app fix on C (Claude Code's own session data, the app's `AppDataLocation`) are the only exceptions.


## 1. Think Before Coding

**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.
- Do not write, modify, execute, or create code unless I explicitly approve the coding step first.

**No guessing (CRITICAL).**
- Never fill an unknown value with a plausible number. Frame thickness, padding, row height, offsets — read them from the code, measure them at runtime, or ask.
- If you cannot verify a value, say so and build the way to verify it (a measurement call, a logged value) before changing code.
- When I give you a screenshot, a log, or a file, the answer is in there or in the code. Re-read it. Do not answer from memory of how things usually work.
- Never report a guess as a measurement. If you assumed, say "assumed" in the same sentence.

## 2. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

## 3. Surgical Changes

**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

## 4. Goal-Driven Execution

**Define success criteria. Loop until verified.**

Transform tasks into verifiable goals:
- "Add validation" → "Write tests for invalid inputs, then make them pass"
- "Fix the bug" → "Write a test that reproduces it, then make it pass"
- "Refactor X" → "Ensure tests pass before and after"

For multi-step tasks, state a brief plan:
```
1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

---

**These guidelines are working if:** fewer unnecessary changes in diffs, fewer rewrites due to overcomplication, and clarifying questions come before implementation rather than after mistakes.
