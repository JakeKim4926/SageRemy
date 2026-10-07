---
name: sageremy-deliver
description: >
  SageRemy 작업 요청 하나를 브랜치 생성 → 구현 → 테스트 → 리뷰 → develop squash merge · push까지 에이전트 루프로 끝까지 진행하는 skill.
  메인 세션이 지휘하고 sageremy-implementer · sageremy-tester · sageremy-reviewer 에이전트를 순서대로 부른다. 사용자 관문은 계획 승인 하나뿐이다.
  트리거 조건: "/sageremy-deliver", "루프로 진행", "에이전트로 진행", "끝까지 진행해", "develop까지 반영해" 등이 언급되면 이 skill을 트리거한다.
  CRITICAL: 계획을 사용자가 승인하기 전에는 브랜치를 만들거나 코드를 쓰지 않는다.
---

# 작업 루프 (sageremy-deliver)

메인 세션이 지휘한다. 단계는 **순서대로 하나씩** 진행한다 (병렬 · worktree 없음). 규칙 자체는 각 스킬에 있고, 이 파일은 순서와 반복 조건만 정한다.

```text
[0] 접수 · 계획 ─▶ ◆ 사용자 승인 ─▶ 브랜치마다 반복 { [1] 브랜치 → [2] 구현 ⇄ [3] 테스트 → [4] 리뷰 → [5] 반영 } ─▶ [6] 보고
```

## [0] 접수 · 계획 (메인 세션)

1. `sageremy-plan`의 *진행 중인 주제*와 요청을 대조한다. 주제에 속하면 그 주제 파일 하나만 읽는다
2. `git-workflow`의 *브랜치 단위 원칙*대로 요청을 브랜치 단위로 나눈다
3. 코드를 읽어 바뀔 파일 · 클래스를 확인한다. 배치가 새로 필요하면 `coding-design`으로 정한다
4. 아래 형식으로 계획을 보여 주고 **승인을 받는다 (유일한 관문)**. 승인 범위는 이 계획에 적힌 브랜치 전부다
   ```text
   브랜치 n: <타입>/<작업명>
     목적: ...
     범위: <바꿀 파일 · 클래스>  /  범위 밖: ...
     테스트: <추가 · 수정할 테스트>
     참조 스킬: ...
   결정 필요: <모르는 값 · 선택지> (없으면 "없음")
   ```
5. *결정 필요*가 있으면 승인과 함께 답을 받는다. 답이 없는 값은 계획에 넣지 않는다

## [1] 브랜치 생성

```bash
git checkout develop
git pull origin develop
git checkout -b <타입>/<작업명>
```

작업 트리가 깨끗하지 않으면 멈추고 사용자에게 알린다.

## [2] 구현 → [3] 테스트 → [4] 리뷰

| 단계 | 호출 | 입력 |
|---|---|---|
| [2] | Agent `sageremy-implementer` | 브랜치명, 승인된 계획 중 이 브랜치분, (있으면) 지적 사항 원문 |
| [3] | Agent `sageremy-tester` | 브랜치명 |
| [4] | Agent `sageremy-reviewer` | 브랜치명, 이 브랜치의 계획, (2회차부터) 이전 지적 목록 |

에이전트는 매번 새로 부른다. 리뷰는 구현과 다른 컨텍스트여야 한다.

### 분기와 상한

| 결과 | 다음 | 상한 |
|---|---|---|
| 구현 `막힘` | 루프를 멈추고 막힌 이유를 사용자에게 묻는다. 답을 받으면 [2]부터 다시 | — |
| 테스트 `실패` | 실패 요약을 지적 사항으로 [2] | 한 리뷰 회차 안에서 연속 3회 |
| 리뷰 `반려` | Blocker · Major · Minor 지적 전부를 [2] → [3] → [4] | 반려 3회 |
| 리뷰 `통과`, Minor 있음 | Minor를 [2]로 보내 고친 뒤 [3] → [4]. 상한에 닿았으면 남은 Minor는 `debt-log-guard`로 기록하고 [5] | 반려 상한과 같이 센다 |
| 리뷰 `통과`, Minor 없음 | [5] | — |

상한을 넘으면 **멈추고** 보고한다: 회차별 결과, 남은 지적, 로그 경로. 상한을 넘겨 계속하지 않는다.

## [5] 반영 (메인 세션)

`git-workflow/references/pr-and-release.md`의 *develop 반영 절차*를 따르되, **작업 브랜치 push와 CI 확인(2 · 3 · 5단계)은 하지 않는다** (사용자 결정 2026-10-07).

1. 남긴 위험이 있으면 `debt-log-guard`로 `docs/DEBT_LOG.md`에 기록한다
2. 주제에 속한 작업이면 `sageremy-plan` 절차 2 · 3대로 주제 파일과 목록을 갱신한다
3. `docs/decisions/PR_LOG.md`에 기록한다 — *규칙 점검* 칸에 마지막 리뷰 개수와 리뷰 회차 수, PR 링크 칸은 "없음"
4. 1 ~ 3을 작업 브랜치에 `docs:` 커밋으로 남긴다
5. squash merge 후 push한다. 메시지는 *squash merge 메시지 형식*을 따르되 PR이 없으므로 `(#번호)`를 뺀다
   ```bash
   git checkout develop
   git pull origin develop
   git merge --squash <브랜치명>
   git commit
   git push origin develop
   git branch -D <브랜치명>
   ```
   squash merge한 브랜치는 `-d`가 거부하므로 `-D`로 지운다. 원격에 올리지 않았으니 원격 삭제는 없다
6. `git pull`이나 merge에서 충돌이 나면 멈추고 사용자에게 알린다

다음 브랜치가 있으면 [1]로 간다.

## [6] 최종 보고

브랜치마다: develop 커밋 해시 · 제목, 테스트 결과, 리뷰 회차와 최종 개수, DEBT_LOG에 남긴 항목. 상한이나 막힘으로 멈췄으면 그 지점과 이유.
