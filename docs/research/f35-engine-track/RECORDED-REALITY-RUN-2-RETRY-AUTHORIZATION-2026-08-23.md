# Recorded-reality Run 2 — owner retry authorization

**Date:** 23 August 2026  
**Owner words, verbatim:** "review this and do what he is saying and tell what happned."

The producer's stop report recommended exactly one action and the owner directed that
it be done. The authorized action is therefore, in the producer's own proposed terms:

> One retry of the exact R2-S01 URL using a standard browser User-Agent. No alternate
> URL or source. If it fails or differs, stop again. If it passes, continue with
> R2-S02 and R2-S03 under the frozen controls.

## Bounds

- The three approved URLs are exactly those in the approved proposal
  (SHA-256 `93CF7B46A6DD306850234CE5891E516CD45548FD11BA785EFA507A90B5C5D64B`).
- The only change from the failed attempt is the HTTP client presentation: a declared
  standard browser User-Agent string, recorded in the custody manifest.
- Direct download to the D-drive custody directory; no tool cache, no C-drive path.
- Fail-closed: any failure, redirect to different content, or content-anchor mismatch
  stops that source and is reported; no substitution.
- This authorizes acquisition and custody-manifest creation only — not the corpus
  freeze approval, the assessment run, or Stage 10.
