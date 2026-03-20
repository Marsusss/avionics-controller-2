---
name: pre-commit
description: Run all pre-commit checks (clang-format, clang-tidy, tests) on the entire codebase, iteratively fix failures, and deliver a report with substantive fixes and workflow recommendations.
user-invocable: true
---

# Pre-Commit: Validate, Fix, and Report

Run all pre-commit checks on the entire codebase, iteratively fix failures,
and deliver an actionable report.

## Procedure

### 1. Preparation

- Run `git add -A` to stage all current changes.
- Record the current `git diff --cached --stat` so you can compare later.

### 2. Run checks in order

Run each stage separately so you know exactly which stage fails:

**Stage A — Format** (`clang-format`):
Run `clang-format --dry-run --Werror` on all `*.cpp`, `*.h`, `*.c`, `*.hpp` files.
If files need formatting, apply `clang-format -i` and re-stage them.
This is mechanical — do not include formatting-only changes in the final report
unless they reveal a pattern worth noting (e.g., "50 files were misformatted —
consider adding an editor integration or CI format gate").

**Stage B — Static analysis** (`clang-tidy`):
Run `./check_tidy.sh` from the project root. This script handles cmake setup,
runs clang-tidy on all `main/**/*.cpp` files, and filters output to only
project-relevant warnings (excluding mock/system header noise).
Do NOT run `clang-tidy` directly — raw output includes ~27k spurious warnings
from system headers that are not actionable.
For each warning: read the flagged code, understand the root cause, and fix it.
Re-stage fixed files.

**Stage C — Tests** (`cd test && ./build_and_run.sh`):
Run the full test suite. On failure, read the output carefully, identify the
failing test(s) and root cause, fix the code, re-stage, and re-run.

### 3. Iterate until clean — with limits

After fixing issues from any stage, re-run **all three stages** from the top.
A fix in one stage can introduce failures in another.

**Hard cap: 5 full iterations.** If checks still fail after 5 rounds:
- Stop.
- Report exactly what is still failing and why.
- Flag whether the remaining failures need a human decision (design trade-off,
  ambiguous test semantics, conflicting linter rules, etc.).
- Do NOT keep trying.

### 4. Escalation rules

Not every failure should be auto-fixed. **Stop and ask the user** if:
- A test failure is ambiguous (multiple plausible fixes, unclear intent).
- A tidy warning suggests a design-level change (e.g., restructuring a class).
- Fixing one check consistently breaks another (conflicting rules).
- The fix would change observable behavior or public API.

When escalating, show the specific error, the options you see, and why you
are not confident picking one.

### 5. Deliver the report

Once all checks pass (or you hit the iteration cap), produce a structured report.
**Do NOT list formatting changes** — only substantive fixes.

```
## Pre-Commit Report

### Fixes Applied
For each non-trivial fix:
- **File:line** — One-line description of what was wrong and what you changed.
- Show the before/after diff snippet (keep it short, just the relevant lines).
- Note if a fix changed behavior vs. was purely cosmetic.

### Still Failing (if any)
- What still fails and why you stopped.
- What the user should look at.

### Workflow Recommendations
Reflect on the process you just went through. Consider:
- Were any checks redundant or conflicting with each other?
- Did the clang-tidy configuration catch real issues or mostly noise?
  Should rules be added/removed/adjusted?
- Were there patterns in the failures that suggest a missing lint rule,
  a missing test, or a project convention that isn't enforced?
- Is the test build slow? Could cmake caching or partial rebuilds help?
- Did any tool versions or configuration cause friction?
- Would a new pre-commit check catch something that currently slips through?
- Any other concrete improvement to the dev workflow.

Only include recommendations you actually have evidence for from this run.
Do not pad with generic advice.
```

### 6. Leave changes staged, do not commit

Stage all fixed files with `git add`. Do NOT commit — the user will review
the diff and commit when satisfied.

## Key Principles

- **Fix forward, not around**: address root causes, not symptoms.
- **Minimal changes**: fix only what the checks flag. Do not refactor, improve,
  or "clean up" surrounding code.
- **Transparency**: every change you make must appear in the report with
  rationale. No silent fixes.
- **Know your limits**: escalate rather than guess.
