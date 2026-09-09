# The one honest vertical proof, and what it does not prove

Written 2026-09-07. This document answers the required next development named in
`PROGRAMME-STATUS-CORRECTION-2026-09-07.md`:

> one honest vertical proof: ordinary prompt → real interpretation → recognizable physical structure and shape →
> editable semantic parts → meaningful time behaviour → ordinary-language modification → runnable application,
> for one unseen object first, then expand.

Nothing below is a plan. Every line names the file, the run and the picture that shows it, and every claim that is
not proven is written as not proven.

---

## 1. The proof, link by link

| Link in the chain | What was done | Where the evidence is |
|---|---|---|
| ordinary prompt | `Make me a simple three-legged wooden stool about 45 cm high.` typed into the running application's one text box, and into `nexa create` | `builds/ue/logs/spoken-stool2-*.log` line `NexaSaid:`; `builds/ue/packaged-run/capture-report.json` |
| real interpretation | a deterministic grammar reads the sentence into an intent document: thing, purpose, size, material, part counts, and words it did not understand. No object knowledge, no external model | `libs/intent/include/nexa/intent/interpreter.hpp`; `docs/results/PHASE4-*`; 33 checks in `builds/windows-x64/release/results/unit-interpreter.json` |
| recognizable physical structure and shape | a parametric stool template turns those numbers into six parts with dependency rules; the picture shows a stool a person would call a stool | `builds/ue/packaged-run/tEnd.png`, `builds/ue/spoken-stool-2/tEnd.png`; geometry checked numerically: feet on the floor to 0.0000 m, leg tops flush with the seat underside to 0.0000 m, foot ring through the leg centres to 0.0000 m (`builds/tmp/check_geometry.py` over `builds/worlds/stool-check.json`) |
| editable semantic parts | the six parts are named entities (stool, seat, leg 1, leg 2, leg 3, foot ring) with their own components, addressable by those names | `nexa inspect builds/worlds/stool.json`; `unit-templates.json` (28 checks) |
| meaningful time behaviour | the making of the thing is a timeline: parts laid out → legs fitted → seat fitted → finished, 6 s, keyframed; the application plays it and photographs both ends | `capture-report.json` `"timeline_duration_s": 6.0`; `t0.png` (laid out) versus `tEnd.png` (finished) |
| ordinary-language modification | sentences typed at the running thing change it, and the consequences are named: `make it taller`, `make the seat wider`, `lower it to 65 cm`, `make the seat square`, `paint the seat black`, `make it metal`, `what is it made of?`, `how tall is it?`, `undo that` | `unit-conversation.json` (41 checks, 8 controls red); `builds/tmp/selftest/self-test-report.json`; `NexaThen:` lines in the run logs |
| runnable application | a packaged, unsigned Windows application with an installer, an uninstaller and a release manifest; it makes the thing from a sentence with no editor present, and survives being killed | `builds/windows-x64/distribution/NexaStudio-0.13.0/`; the newest `docs/results/PHASE11-PACKAGE-*.json`; `docs/results/PHASE11-CRASH-RECOVERY-*.json` (verdict PASS) |
| looks like what it is made of | the plugin ships its own surface material with colour, roughness, metallic and specular, so wood is matte and steel is not, and a seat painted black photographs black; the lighting rig and exposure were chosen by measurement | `docs/results/PHASE3-SURFACE-AND-LIGHT-2026-09-07.md`, `builds/ue/rig-sweep.json`, `builds/ue/spoken-stool-2/tEnd.png` |

## 2. The unseen object

The stool was the object the vertical proof was built on, so it is not unseen. The honest test of unseen input is
`tests/prompts/ACCEPTANCE-PROMPTS-v1.json`: nine sentences written after the pipeline was frozen, none of which
appears in any unit test, whose expected outcomes are held back from the pipeline and used only to score the run
afterwards.

Result (`docs/results/PHASE9-ACCEPTANCE-UNSEEN-SENTENCES-20260907-report.json`):

- six sentences for things it can make: all six made the right thing and all six answered the follow-up change
  correctly, including undo and redo being exact;
- three sentences for things it cannot make: all three refused with the thing named
  ("nothing here knows how to make a chair yet", "… a dining table yet");
- nothing wrong.

The first run of that test failed three of six (`docs/results/PHASE9-FAILED-RUN-20260907-acceptance-unseen-sentences-report.json`):
"Could you build me …" was read as a request to make a person, "a seat 35 cm across" was read as thirty-five seats,
and "with a square seat" did not reach the seat. Those were three real defects in interpretation; each was fixed and
each now has its own named check (`I4_32`, `I4_33`, `T5_26`, `T5_27`, `T5_28`).

## 3. What this does not prove

- **One kind of thing.** There is exactly one object template: a stool. Every other noun is refused honestly by
  name. "Any physical thing" is not proven and is not close: the breadth of the vision is untouched.
- **No behaviour authoring.** The only time behaviour is the assembly sequence the template writes. A person cannot
  say "make it wobble" or "make the door open" and get behaviour; that sentence is refused.
- **Parts cannot be added or counted differently after the fact.** "add a backrest" and "four legs please" are
  refused. Changing a count means re-planning the thing, which is not written.
- **No external language model.** Understanding is a deterministic grammar. It reads the sentences in the acceptance
  set and the self-test, and it will not read sentences whose shape it has never been taught. `adapters/models` is
  still empty (see DR-002).
- **Not signed.** The package is unsigned; Windows will warn about an unknown publisher. Signing needs a certificate.
- **One machine, one configuration.** Windows 11, Unreal 5.8.2, one GPU. Nothing was measured anywhere else.
- **Wood still reads pale** on the face turned towards the key light, and a metal surface has no environment to
  reflect, so `make it metal` renders very dark. Both are recorded in the surface-and-light record.

## 4. The measured cost of running it

From the packaged run's own report (`builds/ue/packaged-run/capture-report.json`) and the last studio run:

- frame time while the thing is being made and refined: p95 30.2 ms, max 33.0 ms at 1280×720 with 5 006 parts in
  the world (the capture deliberately generates 5 000 extra parts to load the frame);
- the six-part stool itself: p95 under 17 ms, and the first coarse shape appears in the same frame the sentence is
  typed;
- making the thing from the sentence, headless: 33 ms (`nexa create`);
- a spoken change: 30–240 ms including reading and writing the file;
- the whole native test suite, 20 executables including performance and acceptance: 43 s.
