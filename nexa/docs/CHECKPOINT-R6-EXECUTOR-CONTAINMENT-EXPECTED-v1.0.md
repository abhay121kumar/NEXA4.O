# CHECKPOINT R6 — EXECUTOR AND OS CONTAINMENT — EXPECTED BEHAVIOUR

**Frozen 2026-09-05 before the R6 safety change.** Candidate-write validation
is not an OS sandbox. The existing Python adapter can read the machine, use the
network, and writes its own response file. It therefore cannot be available in
the product merely because `python --version` succeeds.

Until a real deny-by-default process sandbox is independently demonstrated,
the external process adapter must fail closed. An explicitly named automation-
only escape hatch may preserve adversarial boundary tests, but the normal
application must not enable it.

Pass condition for full R6 remains open: restricted read/write roots, network
off by default, no inherited credentials, timeout/kill, junction and symlink
attacks, and a drive-write receipt. This change supplies the required HOLD; it
does not claim the missing OS sandbox exists.

