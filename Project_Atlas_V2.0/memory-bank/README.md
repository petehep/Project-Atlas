# Project Atlas V2.0 — Memory Bank

This folder is the **Cline Memory Bank** for Project Atlas V2.0. It captures
durable project knowledge so a fresh AI session can reconstruct full context
quickly, without re-reading the whole codebase or the V1.0 project.

## Read order (new session)

1. `projectbrief.md`   — what V2.0 is, at the highest level.
2. `productContext.md` — why it exists, who it's for, working style.
3. `activeContext.md`  — current state, recent changes, next steps.
4. `systemPatterns.md` — architecture, patterns, key decisions.
5. `techContext.md`    — stack, constraints, dependencies, gotchas.
6. `progress.md`       — version history, what works, known gaps.

## Rules

- **V2.0 is a separate system from Project Atlas (V1.0).** V1.0 lives in the
  parent `project_atlas/` tree; V2.0 lives in `Project_Atlas_V2.0/`. Never edit
  V1.0 files in place — copy/adapt into V2.0.
- **Read the actual files before changing anything.** This memory bank is a
  summary, not the source of truth.
- Update this memory bank whenever a meaningful change completes.
