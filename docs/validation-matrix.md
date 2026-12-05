# Driftglass Validation Matrix

Validation must establish what the tool captures, what it misses, and whether each finding follows from the recorded evidence.

## Test matrix

| Layer | Required cases | Pass condition |
|---|---|---|
| Schema | Invalid UTF-8 bytes, missing fields, unknown version, invalid enum, duplicate JSON object keys, nesting beyond 128 containers, more than 500,000 lexical JSON tokens, non-finite parsed numbers, unsafe integer-form JSON tokens including very long digit strings, over-limit event stream/line/count, malformed nested schemas, invalid keyword value types, unknown type/format values, invalid patterns (including unanchored patterns and nested repetition), unresolved local references and malformed JSON Pointer escapes | Native and browser import boundaries reject malformed or ambiguous values before schema-driven rendering; C++ and browser use the same 128-container and 500,000-token budgets, reject duplicate object keys and unsafe integer-form tokens, and refuse non-finite parsed numbers; native schema keyword shapes, bounds, supported formats, patterns and local references are validated before instance evaluation, including unused branches |
| Observer | Missing permissions, inaccessible process stat, unreadable process fd directory, unreadable network table, short-lived process, inaccessible PID, polling error | Permission/read failures are counted by source and produce partial coverage; gaps and errors are visible |
| macOS process tree | Reverse-ordered 8,192-process descendant chain and unrelated processes | Target descendants are selected deterministically through bounded iterative traversal |
| Capture contract and output safety | Missing/duplicate/misordered boundaries, capture-start PID mismatch or omission, missing/non-completed finish status, existing manifest path, destination created during writing, manifest serialization/fsync failure, invalid observer event prevalidation | Capture metadata matches the requested PID and successful completion contract; manifest publication is atomic and refuses to overwrite existing targets; failed manifest serialization leaves no partial final manifest; invalid observer events are rejected before temporary-file creation; later write failures clean up the private temporary file and never publish an output path |
| Normalization | Equivalent platform events, unknown fields, repeated events | Stable output without invented values |
| Comparison | Added, removed, modified, reordered and duplicate events; volatile local TCP source ports; ambiguous events | Correct finding type and evidence link; equivalent synthetic runs have no findings for covered noise |
| Reporting | Malformed records, hostile HTML-like text, missing event IDs, delimiter-bearing run/event IDs, incomplete/failed run status, mislinked capture uncertainty, inconsistent coverage/behaviour counts, empty per-run event-source declarations (native/browser parity), stale repeat-analysis ID, Unicode canonicalization, evidence shared by multiple findings | Safe rendering, consistent counts, native repeat-analysis content-ID verification, visible report-v1 validation boundary, collision-safe timeline/UI identity, and preservation of every unique finding reference on deduplicated timeline events |
| Browser process tree | Long linked chain, reused PID identities with earlier/later start ticks, group exceeding the display-row limit, and depths beyond the visual indentation limit | Nearest valid parent is selected deterministically; full derived counts and actual depth labels remain correct; rendered rows and indentation are bounded and disclosed without recursive call-stack growth |
| Storage | Insert, reopen, delete, corrupt DB, interrupted write, existing database above the file-size cap, page-limit exhaustion during save | Documented local lifecycle; existing oversized files are rejected and failed growth rolls back without exceeding the configured database-file cap |
| Privacy | Redacted paths and identifiers | Export matches configured policy and records redaction |
| Integration | Fixed fixtures, rule versions, and two bounded captures of known loopback TCP and UDP sockets | Reproducible output; expected listener observation is present in both captures and equivalent pair yields no findings |
| Platform | Each claimed OS/build | Support claims match recorded tests |

## Synthetic fixtures

Maintain fixtures for no meaningful change; new connection metadata; a file operation change; process start/exit ordering; a denied observer; environment mismatch; invalid JSONL between valid records; an unknown future event type; HTML-like hostile strings; and an export that must redact sensitive fields.

Fixtures should contain no real personal data. Test event stream/line/count limits, and include equivalent network observations with changed local ephemeral ports and a paired case where the remote destination really changes. Changes to comparison rules must explain any changed expected result. Synthetic fixture results are not a production false-positive-rate estimate.

## Acceptance gates

1. A known material change appears, while documented non-change cases do not produce unexplained findings.
2. Every finding references valid source event IDs or states that evidence is incomplete.
3. Invalid inputs and collection failures are not converted into empty successful reports.
4. Fixed fixtures and rule versions produce deterministic results.
5. No remote transmission occurs by default.
6. Integration tests use disposable environments for unknown applications.
7. Published support matches the actual platform matrix.

## Metrics

Track event-loss rate under controlled workloads, malformed-record rate, false-positive and false-negative counts on labelled fixtures, repeated-run variance, processing time, peak memory, and the percentage of findings with complete evidence links. Always publish the workload and environment with the metric.

## Manual record template

Record date; OS and kernel/build; observer version; target-fixture hash; setup; privileges; expected and actual observations; missing capabilities; manifest path; and reviewer notes.

A passing synthetic fixture is not proof of production reliability. The controlled live loopback pair is one known event path, not a general loss-rate measurement. Keep laboratory results, real-environment results, and assumptions distinct.
