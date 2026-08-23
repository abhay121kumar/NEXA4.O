# Stage 8 append-only event contract v0.1

## Ordering

Events are recorded in receipt order. `sequence` starts at 1 and increases by exactly
1. Event identifiers are unique within the session. Existing events are never edited,
removed, reordered or renumbered.

## Time

`recorded_utc` is an offset-aware UTC timestamp captured when the recorder accepts the
event. Missing or unavailable times remain explicitly missing at session validation;
the recorder never invents a past time. Sequence, not wall-clock precision, is the
authoritative event order.

## Hash chain

For the first event, `previous_event_sha256` is `null`. For every later event it equals
the uppercase SHA-256 of the immediately preceding complete event.

To calculate `event_sha256`:

1. form the event object with every required field except `event_sha256`;
2. serialize it as UTF-8 JSON with keys sorted lexicographically, no insignificant
   whitespace, separators `,` and `:`, and no trailing newline;
3. calculate SHA-256 over those exact bytes; and
4. encode the digest as 64 uppercase hexadecimal characters.

After calculation, add `event_sha256` to the stored event. The hash input never
contains its own digest.

## Required event flow

The minimum completed session records, in order:

1. `EXPRESSION_RECEIVED`;
2. `INTERPRETATION_OFFERED`;
3. `HUMAN_JUDGMENT_RECORDED`;
4. `REFINEMENT_RECORDED` only when the human materially corrects or clarifies purpose;
5. `PURPOSE_STATE_RECORDED`; and
6. `SESSION_CLOSED`.

An accepted interpretation does not require a refinement event. An interrupted
session retains its recorded prefix and is not presented as complete.

