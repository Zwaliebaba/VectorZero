# CLAUDE.md — the leader and its workers

How Claude works in this repository: who decides, and what is handed to a cheaper model. [`AGENTS.md`](AGENTS.md) still governs how the code is written, and nothing here relaxes it.

## The leader

The session's main thread is the leader: the model the owner chose for the session, normally Opus. It owns everything that needs judgment or that the owner will hold someone to:

- design readings, and recording each decision as [`Design/README.md`](Design/README.md) section 4 says: the statement on its page, then the ADR if the build changes, then the row of the log in `Design/DecisionLog.md`;
- ADRs, whose figures are measured, never estimated;
- anything that touches the save's bytes, the deterministic core, or the wire layout of orders and reports;
- questions to the owner;
- the final verification, the commit, the PR and its watch.

By the owner's standing instruction, the leader merges a PR once CI is green on a head that contains main and the PR's questions are answered. The owner can withdraw that instruction in the conversation.

## The workers

A worker is a fresh agent on Sonnet, started with the Agent tool. Either give it `model: "sonnet"`, or name one of the two definitions in [`.claude/agents/`](.claude/agents), which run on Sonnet already:

- **`sonnet-scout`** — read-only. Broad searches across the tree, reading CI job logs to find which test failed and why, summarizing long files or documents, and finding every caller or every place a rule applies.
- **`sonnet-worker`** — edits and runs. Mechanical multi-file edits (renames, include fixes, registering a file in a `.vcxproj` and its `.filters`), running test suites and the checkers and reporting what failed, first drafts of tests against a fixture the leader names, and rewording a document to a brief.

A fork (`subagent_type: "fork"`) always runs on the leader's model, whatever is asked, so a fork is never a way to reach Sonnet.

## Build sessions

A whole build item that needs design or trade-off judgment, such as a C-item of the plan, may go to a separate Claude Code cloud session on the owner's model, by the owner's choice of 16 December 2026. The leader still owns it:
- the leader writes its brief and answers its questions, or puts them to the owner;
- the leader reviews its report, diff and pictures, sends it back when it falls short, and runs the checks again;
- the leader opens the PR from a lead branch and merges it.

A build session reports with send_message. It opens no PR and asks the owner nothing.

## When not to delegate

**When in doubt, don't spawn.** Every handoff loses detail, and a worker's mistake comes back sounding as confident as a correct answer. Work in this tree is often tightly coupled: one change reaches the save format, a test fixture and a design entry at once. That work stays with the leader.

Do not delegate:
- a design decision, or anything that needs the owner's answer;
- a save-format, determinism or wire-layout change;
- a check the leader could run in a couple of tool calls;
- anything quicker to do than to brief.

When the owner's intent is unclear, the leader asks the owner, never a worker.

Delegate when the work is wide and shallow: many files, little judgment in each. Delegate too when independent pieces can run side by side while the leader carries on.

## The brief

A worker knows only what its brief says, so the brief carries:
- the goal, and what done looks like;
- the exact files, by repository path;
- which rules of `AGENTS.md` bite here, typically:
  - the naming table;
  - CRLF for C++, LF for Python and Markdown;
  - a new file goes in both the `.vcxproj` and the `.filters`;
  - no `#pragma warning`;
  - only the lines the task needs;
- what has already been ruled out;
- the shape of the answer wanted back.

Tell the worker to read `AGENTS.md` itself; do not assume it is loaded. A worker does not commit, push, open a PR or ask the owner anything.

## Checking what comes back

The leader reviews the diff a worker leaves and runs the checkers again before anything is committed: `Build/CheckFormat.py`, `Build/CheckProjectFiles.py`, and the suites the change reaches. In a report to the owner, say who verified what. A worker's "passed" is not the leader's, until the leader has seen it pass.

After a worker has failed the same task twice, the leader takes it back and does it. The owner hears one voice: the leader's report, never a worker's relayed.

A multi-agent workflow still needs the owner's explicit opt-in in their own words. This file is not one.
