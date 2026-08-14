# Stage 7 local development slice

**DEVELOPMENT ONLY — SYNTHETIC DATA — NOT STAGE 7 PROOF**

This directory contains a local, standard-library-only pre-evaluation slice. It has
no model/API/network dependency and is not authorized for private records, held-out
material, evaluated execution or production effects.

Participating paths are source admission, append-only bitemporal records,
deterministic ambiguity candidates plus recorded confirmation, recorded-edge impact,
independent evaluation, controlled-claim `HOLD`, targeted evidence cards, and
canonical audit import/export/replay.

Run the synthetic checks with:

```text
python -B -m unittest discover -s experiments\stage7\development -p test_*.py
```
