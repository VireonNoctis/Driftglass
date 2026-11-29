# Engineering execution journal

This file records verified engineering work on the existing Driftglass pull request. It is not a feature roadmap or a claim of release readiness.

## 2026-11-29 — Day 1

- Re-read the central engineering instructions and the repository's `AGENTS.md`. The current tracked tree contains no nested `AGENTS.md`.
- Verified PR [#50](https://github.com/VireonNoctis/Driftglass/pull/50) is open on `test/macos-event-output-cleanup-2026-11-28`, targeting `main`.
- Reviewed the macOS observer output path and its existing regression. The previous Actions run failed on the parent commit because Foundation raised an Objective-C exception for an unsupported `Date` value and left the temporary file behind. The current PR already prevalidates event dictionaries before opening the temporary file.
- Replaced repeated full-list scans in `ProcessTree.scoped` with a parent-to-children index and iterative queue traversal. Added an 8,192-process reverse-order regression case. Commit: `89fc5af13640d44352827fd03ff842781ca5fbfb`.
- Updated the validation matrix to record the macOS process-tree contract.
- Verification status: the existing failure is documented at [Actions run 46161296999](https://github.com/VireonNoctis/Driftglass/actions/runs/46161296999), on older commit `033b6cf95032d3cc4b82aa78a4b09dc1e2e7de2f`. No Actions run is currently visible for the new head, and no local macOS test run was available. The new Swift regression is therefore **implemented, not verified**.
- Next: obtain current-head CI evidence, then continue the capture/schema/report/security audit without claiming unsupported collector coverage.
