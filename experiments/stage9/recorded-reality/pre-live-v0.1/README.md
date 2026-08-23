# Stage 9 pre-live grading and detection apparatus

This project-local apparatus exists only to freeze the Point-5 grade decisions and
prove that four required faults turn named assertions red before any real Stage 4/5/7
artifact is graded. It also exercises the actual grader against integrity, unbound-token
and specification-as-implementation attacks, plus bounded and top-grade controls.

It does not read the real artifact scope, assign a real Point-5 grade or start Stage 9.

Run:

```powershell
python -B experiments\stage9\recorded-reality\pre-live-v0.1\stage9_preflight.py `
  --rules experiments\stage9\recorded-reality\pre-live-v0.1\P5-GRADE-RULES-v0.1.json `
  --fixture experiments\stage9\recorded-reality\pre-live-v0.1\fixtures\injected-faults-v0.1.json `
  --grader-fixture experiments\stage9\recorded-reality\pre-live-v0.1\fixtures\grader-injected-faults-v0.1.json `
  --artifact-root .

python -B -m unittest discover `
  -s experiments\stage9\recorded-reality\pre-live-v0.1 `
  -p test_stage9_preflight.py -q
```

Required pre-live result: four exact generic named red checks, all five grader cases
matching their frozen outcomes, and all unit tests passing. The process must exit
normally; a traceback, process failure or generic rejection is not a detected fault.

The grader recomputes file hashes and locators. Every capability needed for
`IMPLEMENTED_AND_REPLAY_VERIFIED` must have its own participating-code binding, named
test binding and retained PASS-assertion binding. Free-text capability tokens and
self-declared hash/replay flags are rejected.
