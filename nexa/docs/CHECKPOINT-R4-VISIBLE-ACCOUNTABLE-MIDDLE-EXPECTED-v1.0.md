# CHECKPOINT R4 — VISIBLE ACCOUNTABLE MIDDLE — EXPECTED BEHAVIOUR

**Frozen 2026-09-05 before implementation.** The conversation must not hide
NEXA's accountable path inside prose or logs.

The surface shall continuously show compact, word-labelled state for:

`PURPOSE → REALITY → GAP → ROUTES → AUTHORITY → ACTION → VERIFY → RECONCILE`

Each item reports waiting, held, pending or recorded from the append-only
state. Colour is secondary; the words carry the meaning. The strip is not a
progress bar: later records do not retroactively make earlier uncertainty
certain.

Pass condition: the state is derived from records, changes when records are
added, exposes HOLD/rejection, and is visible without opening a debug log.
Owner usability review remains open.

## Implementation finding

The present record set has no reconciliation record. `Concluded` exists only
as transient loop state and acceptance writes a proposal-state file. The R4
surface therefore says `proposal written; reconciliation record missing`
instead of pretending the final relationship is in the ledger. R4 remains
partial until the record contract is amended and replay covers reconciliation.
