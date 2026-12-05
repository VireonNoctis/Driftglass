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


### 2026-11-29 — Day 1 schema hardening

- Found that the native JSON Schema preflight silently accepted non-object/non-boolean `items` and `additionalProperties` values inside an unused nested property schema. This allowed malformed schema documents to pass when the corresponding instance property was absent.
- Changed schema-shape validation to reject those unsupported value types before instance evaluation; added regressions for both malformed nested keywords and recorded the contract in the validation matrix.
- A Linux Swift compiler smoke test of the new macOS `ProcessTree.scoped` implementation passed for an 8,192-entry reverse-ordered chain. This is a focused algorithm smoke test, not the macOS package/XCTest suite.
- Current native C++/Swift GitHub Actions evidence remains unavailable for the PR head; no C++ build or full Swift package test is claimed.


## 2026-12-01 — Report validation parity and current-head verification

- The read-only viewer accepted a per-run coverage snapshot with an empty `event_sources` array, while the native report validator rejects it. The viewer now rejects the same malformed shape; a regression test covers the exact mismatch.
- Removed the unused capture-event constant (the actual bounded event-stream limit is enforced in `core.cpp`), made UTF-8 byte conversion explicit, and marked the Darwin-only cleanup parameter `maybe_unused`. This removed the current C++ compiler warnings without changing capture semantics.
- Added branch-scoped push triggers for the existing macOS observer PR branch and manual workflow-dispatch support to the CI/native workflows; repository health also watches the branch. This ensures GitHub API updates to this existing PR receive current-head validation.
- Commits: `207520829fb5a692c20ab300d143f75cadeed87d` (viewer/native validation parity), `26802d3cb51eb7bd0742876a7767c82f7313031a` (branch CI triggers and validation matrix), `78152ceaf9e640568c893957f00cca9faf8f43d4` (C++ warning cleanup).
- Verification on source head `78152ceaf9e640568c893957f00cca9faf8f43d4`:
  - [CI run 46612852965](https://github.com/VireonNoctis/Driftglass/actions/runs/46612852965) passed: 77 web tests, Svelte checks/build, Linux C++/Rust observer tests on Ubuntu 22.04 and 24.04, paired-capture integration and reproducible-release comparison.
  - [Native run 46612852938](https://github.com/VireonNoctis/Driftglass/actions/runs/46612852938) passed: 5 Swift observer tests, 3 macOS C++ tests, live macOS capture of 17 events, Linux C++ tests and observer capture.
  - [Repository health run 46612853001](https://github.com/VireonNoctis/Driftglass/actions/runs/46612853001) passed.
  - The current macOS and Linux C++ build logs contain no C++ source warnings from the previous head. GitHub Actions performed the verification; no local build was run in this environment.
- Platform capability remains bounded: Linux process/socket metadata sampling and experimental macOS libproc process sampling. This does not establish file, packet, DNS, persistence, Endpoint Security or comprehensive monitoring.

**Next:** continue the full report-integrity, redaction, repeat-analysis and SQLite audit; then complete the viewer's remaining import/error-state and accessibility review.


### 2026-12-01 — Native JSON resource-boundary hardening and base reconciliation

- Reconciled the existing macOS observer PR branch with the latest two commits on `main`, preserving the URI-authority/IPv6 redaction fix and restricted-procfs permission tests and documentation. This is a branch-level base reconciliation; PR #50 remains open and unmerged.
- Hardened the native JSON parser before schema validation: 128-container nesting and 500,000 lexical-token budgets, duplicate-key rejection, unsafe integer-form rejection outside the cross-runtime exact range, and iterative non-finite-number rejection. Aligned the browser import nesting budget with the native contract.
- Added native regression cases for the accepted nesting boundary, over-depth input, over-budget token streams, exact integer boundaries, negative unsafe integers and exponent overflow. Updated the validation matrix to state the shared native/browser limits.
- Verification status: current-head GitHub Actions is pending for this commit. No local C++/Rust/Swift/Svelte toolchain or PostgreSQL service is available in this repository session; do not treat source inspection as a passing build.
- Next: inspect the new current-head native, web, and repository-health workflow results, then continue the report-integrity, redaction, repeat-analysis and SQLite audit.


### 2026-12-01 — Native schema contract preflight

- Extended custom-schema validation beyond nested `items` and `additionalProperties` shape checks. Keyword types, supported type names, required-name uniqueness, finite numeric bounds, safe non-negative size bounds, date-time-only format support, local reference targets and JSON Pointer escapes are now checked before instance evaluation, including unused branches.
- Restricted custom `pattern` values to anchored expressions of at most 256 characters with one quantifier and no grouping, alternation or escapes. This keeps the supported subset aligned with the checked-in contracts and avoids unbounded backtracking constructs.
- Added native regressions for invalid keyword types, invalid `required`, malformed numeric bounds, unknown nested types, malformed/unsupported patterns, unresolved references, malformed pointer escapes and duplicate required names. Updated the architecture and validation matrix.
- Commits: `964d05c9d3da8fd5174401fbe863406dcaa91c61` (schema keyword preflight), `1cd4fcc7f485a6bad82a05107704dfbdda0bd2f1` (bounded patterns), `0dbb96a5032cbd928b8b8e196317dc1b5f054e37` (anchored pattern subset), `b105cd114555f80c5457ab76c3f8bb0c29210165` (unanchored-pattern regression).
- Verification: GitHub Actions for exact source head `b105cd114555f80c5457ab76c3f8bb0c29210165` queued as CI run [46622226871](https://github.com/VireonNoctis/Driftglass/actions/runs/46622226871), native run [46622226916](https://github.com/VireonNoctis/Driftglass/actions/runs/46622226916) and repository-health run [46622227149](https://github.com/VireonNoctis/Driftglass/actions/runs/46622227149). No local C++ build or test run is claimed.
- The collector boundary remains unchanged: Linux process/socket metadata polling and experimental macOS process-only sampling; no file, packet, DNS, persistence or comprehensive event monitoring is implied.

**Next:** inspect exact-head Actions results, then continue the report-integrity, repeat-analysis, SQLite and viewer accessibility audit.

## 2026-12-02 — Manifest durability and platform capability alignment

- Reverified PR #50 is open and unmerged on `test/macos-event-output-cleanup-2026-11-28`, targeting `main`, at source head `249c99673b1aacd5d820f20934654739b5dafbc9`.
- Hardened manifest publication: the temporary file remains private, its contents are synced before publication, the destination is linked without replacement, and the parent directory is synced after publication and after temporary-link cleanup. Descriptor ownership is scoped, and a failed `close` is not retried against a potentially reused descriptor.
- Corrected the platform matrix: the experimental Swift/libproc process sampler is explicitly invocable through the C++ capture coordinator. This remains process-only experimental sampling, not Endpoint Security or comprehensive macOS monitoring.
- Existing native capture-coordinator regression tests exercise successful and incomplete manifest publication. Current-head CI on the pre-change head passed: CI run [46622389493](https://github.com/VireonNoctis/Driftglass/actions/runs/46622389493), repository-health run [46622389519](https://github.com/VireonNoctis/Driftglass/actions/runs/46622389519), and native run [46622389873](https://github.com/VireonNoctis/Driftglass/actions/runs/46622389873). The new commit still requires its own Actions verification; no local native build is claimed.
- No collector scope, permission model, report format or output overwrite behavior was expanded.

**Next:** continue the report-integrity, redaction, repeat-analysis and SQLite audit; verify the new current-head CI and inspect the viewer's remaining import/error-state and accessibility contracts.


## Verification update — 2026-12-02

- Implementation commit: `5f50f1e3f1ef6c3e6188d69bc18b581079055270` (`fix(capture): sync published manifest directory`).
- Current-head CI run [46848135246](https://github.com/VireonNoctis/Driftglass/actions/runs/46848135246) completed successfully: reproducible-release, native Linux 22.04 and 24.04 builds/tests, and the Svelte web tests/check/build all passed.
- Repository-health run [46848135247](https://github.com/VireonNoctis/Driftglass/actions/runs/46848135247) completed successfully.
- Native C++/macOS run [46848135191](https://github.com/VireonNoctis/Driftglass/actions/runs/46848135191) has a successful `cpp-core` job (C++20 build, C++ core tests, Linux observer build and C++ coordinator capture); the `macos-observer` job remains queued. macOS Swift verification is therefore still pending.
- No local build or test run is claimed.

## Documentation consistency follow-up — 2026-12-02

- A repository-wide platform-claim spot check found a second stale statement in the README's older platform-strategy table: it still described macOS as a future research target and implied Linux file-activity sources.
- Replaced that planning table with the actual current capability matrix: experimental Linux process/socket metadata, experimental macOS process-only sampling through the explicit C++ coordinator, and unimplemented Windows/other collectors. Updated the platform validation note so macOS remains experimental without denying the tested coordinator integration.
- Source behavior and collector scope are unchanged. This documentation correction is separate from the manifest-durability implementation commit `5f50f1e3f1ef6c3e6188d69bc18b581079055270`.


## 2026-12-02 — Existing SQLite history permission hardening

- The SQLite store created new history files with owner-only permissions but left broader permissions intact on an existing database. Because stored reports remain unredacted and can contain sensitive paths, hosts and process metadata, this left an avoidable local disclosure gap when an existing file was reused.
- On POSIX, the store now opens the validated regular file without following symlinks, verifies its device/inode against the path inspected earlier, and applies owner read/write permissions before SQLite opens it. The descriptor remains scoped through SQLite open and the existing post-open identity check. Windows continues to use the file's ACL.
- Added a regression that deliberately broadens an existing history file to owner/group/other read, reopens it through the store, verifies group/other access is removed, and confirms the stored report remains readable.
- Updated the SQLite storage contract. No report format, schema, collector behavior or retention semantics changed.
- Verification: exact-head native run [46851633106](https://github.com/VireonNoctis/Driftglass/actions/runs/46851633106) passed the C++ core build/tests on Linux and macOS, Rust observer tests/build, Linux coordinator capture, Swift process-tree/event-output tests, macOS observer build and Swift/C++ coordinator capture. CI run [46851633162](https://github.com/VireonNoctis/Driftglass/actions/runs/46851633162) passed reproducible-release, Linux 22.04 and 24.04 native tests, and Svelte npm tests/check/build. Repository-health run [46851633202](https://github.com/VireonNoctis/Driftglass/actions/runs/46851633202) passed. The new history-permission regression is included in the C++ core tests. No local build is claimed.


## 2026-12-04 — SQLite final-component symlink hardening

- Follow-up review found a pathname race: the POSIX descriptor check rejects symlinks before SQLite opens the database, but SQLite performs its own later pathname open. The post-open inode check detects a replacement only after SQLite has attempted to open it.
- When the SQLite headers expose `SQLITE_OPEN_NOFOLLOW`, the store now passes that flag to `sqlite3_open_v2` as well. This makes SQLite reject a final-component symlink at its own open boundary, complementing the descriptor identity checks. Older SQLite headers retain the existing pre/post checks; this conditional compatibility path is not a claim that older libraries close the same race.
- Commit: `a6d54d34fd086ef9f5e065f91f790e7cc8e4791f`.
- Verification: implementation committed to the existing PR branch. Exact-head GitHub Actions was triggered by the push and must be inspected before this change is marked VERIFIED. No local C++ build is claimed.
- Next: inspect exact-head CI, and add/retain a focused regression for the SQLite symlink-open contract where the supported SQLite API permits deterministic verification.



## 2026-12-05 — macOS SQLite no-follow path compatibility

- Reverified PR #50 remained open on the existing branch before editing. The exact-head native workflow on the previous PR head compiled the C++ core and Swift observer, but the macOS C++ test suite failed in `sqlite_history` while opening the history database; the Linux C++ job passed. The failure followed the addition of SQLite's final-component `SQLITE_OPEN_NOFOLLOW` flag.
- The macOS temporary-directory namespace commonly includes a symlinked ancestor (`/var` resolving to `/private/var`). The history store now canonicalizes the already-existing parent directory before validating/opening the final database component. The final component remains protected by the descriptor checks and SQLite no-follow flag.
- Added a regression that opens history through a symlinked parent directory and confirms the database is created in the resolved directory.
- Commits: `330f70b33dd1d6eea3fda3486bb0f72e9ac1a48d` (parent canonicalization), `32785261af5714fdf52a3a91513321f27eaf88e2` (regression).
- Verification: the failing previous-head run was [47297021532](https://github.com/VireonNoctis/Driftglass/actions/runs/47297021532); its macOS Swift tests and observer build passed, C++ compile passed, but `driftglass-core-tests` failed at `sqlite_history`. The two new commits have been pushed to the existing PR branch; their exact-head Actions results must be inspected before this fix is marked VERIFIED. No local build is claimed.
- Next: inspect the new native macOS run; if it still fails, retrieve the new exact error and do not weaken the no-follow boundary. Then continue the full schema/report/viewer audit.
