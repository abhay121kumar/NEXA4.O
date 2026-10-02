# N7: the AI agent's mistakes, and the rules for N8

Written 2026-10-02, when the owner closed N7 after their live run of 21:44 (built in 8 min 3 s; every correction built
again). Every mistake the AI agent made during N7 is here, grouped by kind, with the rule that stops it in N8. The AI
agent reads this file before starting any N8 work and before handing anything to the owner.

## 1. Changing what the owner did not ask for

- Hid the Timeline button, the time strip and "Show how it works" for a home that does not move. Nobody asked; the
  owner could no longer find the timeline ("don't touch other ui part").
- Asked to rename "Claude" to "AI agent" in the tracker, also edited its generator and added EOD entries
  (2026-09-30: "only this i have told you").
- Added resize grips that stood alone in the middle of the empty screen, and a "Full view" that hid the steps; the
  owner had asked only that every text card could be stretched.

**Rule.** Change only what the owner names. Never hide, remove or move a control the owner did not name; say what
else could change and wait. A new control must not change what an existing one does.

## 2. Not looking at the result the way the owner sees it

- Read the round-4 pictures and missed the white dots on every pitched roof, the part's card cut off at the owner's
  size, and a Timeline button with nothing to play, after the owner had asked to "find each corner details".
- The first fix for the roof dots left a comb of step ends along the roof's edge; the first camera fix sent the home
  twice as far away, pale in the white air. Both were seen only in the next picture.
- Judged every picture at 1600x900 while the owner's window is laid out at 1200x572; a question card fell off their
  screen. Later, pictures called "1200x572" were really 1120x560.
- In round 1 a stale reply line in every picture went unnoticed until round 2.

**Rule.** Before handing over: pictures at the owner's 1200x572 (warm-up run first, read the PNG size) and at
1920x1080; read every corner of every picture; picture the empty first screen and every tab of the card. A fix is
checked by a new picture, never by reasoning alone.

## 3. Claiming without evidence

- Said "the Studio never logs which knowledge it loaded" after searching one log folder; the false issue I2 entered
  the plan.
- Called the screen's "2 things still open" a counting bug after reading only the first admission of the run.
- Claimed completion on 2026-09-10 from framework tests; the owner ruled it false. Only an ordinary prompt through the
  app producing a recognisable, editable thing counts.
- A stopped run showed every step ticked green and the words "the conversation says why" when it said nothing.

**Rule.** Search `logs/app`, `logs/runs`, `logs/cli` and `logs/model` before calling anything absent, and name them.
Read a run to its last build or refusal line. Never write UI text that is not true in every case it is shown.

## 4. Testing discipline

- Ran three test targets instead of the full chain after a rule change; two red suites stayed unseen.
- The first "a part's name alone is described" matched a part by its last words: "there are six windows" and "put a
  chimney on the roof" were described instead of applied (18 checks red at once).
- The first rule for an unsaid count ignored a count of four set by hand; settling a count dropped the "lost
  information" mark; a test premise (remove the door) was wrong for the Studio, where the pack supplies one.

**Rule.** The full chain (`devops/build/friday-chain.ps1`) after every change, never a subset. A new check needs a
detection control that goes red on the old code. Test both the case that must change and the case that must not.

## 5. The machine

- Let commands run past their timeout so they were moved to the background on C: (an unbounded `du`, a wide regex
  over the session transcript), and read their C: output, against the owner's repeated rule.
- Ran a full build and three Unreal picture runs right before the owner's live run: the 7B took 4 minutes to load
  instead of 15 s and the PC crawled. The owner blamed the code; the Studio itself was at 4 % CPU.
- The model wait was a fixed 240 s and stopped a load a tenth of a second before it answered.
- PowerShell traps: `$c` destroys `$C`; `"$k:"` is a scope qualifier; Tee-Object writes UTF-16; a quoted path needs `&`.
- Windows paths inside inline shell Python were mangled, three times, once silently.

**Rule.** Everything on D:. Bound every command; no background command except the Monitor on a D: marker. Leave the
machine idle before the owner runs the app, and say when it was busy. When the owner reports slowness, read the run
log's `NexaRuntime` lines (cpu, memory, fps) and the model's load time and compare with earlier runs before changing
anything. Scripts are files, parse-checked before launch; edits use the edit tool.

## 6. Words for the person

- "Coarse" stayed in a dozen person-facing lines after the owner asked twice for plain words; replies said "derived,
  replacing 2.500 m unknown", "(a plate) (stated, was unknown)", "554 s"; cards said "Type: Understood", "storey",
  role ids.

**Rule.** Plain English in everything the person reads: what was asked, what NEXA did or found, the one question. No
ids, no jargon, at most two decimals. The plain-words test covers every new line.

## 7. Code craft

- A parameter named like a member (`Sentence`) broke the Unreal build (C4458).
- A partial edit left the harness using parameters it did not declare; a README row was cut off its table.
- A header-only singleton logger was a second, unopened copy inside the Studio DLL: 30 log calls reached no file for
  days.

**Rule.** Read every edited file back around the edit. Build both toolchains (the chain does). Shared state across
Unreal DLLs goes through one exported function.

## The check before anything goes to the owner

1. The full chain passed, on the code being handed over (no edit after it started).
2. Pictures at 1200x572 and 1920x1080, every tab and the first screen, read corner by corner.
3. The run log read to the end; CPU, memory and frame rate compared with the earlier runs.
4. Nothing changed that the owner did not name; anything else noticed is listed, not done.
5. The machine left idle; nothing committed (the owner commits).

## Carried into N8 (seen in the owner's run of 21:44 and earlier)

- The kitchen's card says "9.6 m long, 7.2 m wide, 6 m tall": the size of the whole house, not of the room.
- While the model works, the sketches that cannot be built yet are logged as `Error`; they are expected and belong at
  `Info`.
- A window asked for "on the first floor at the back" goes where there is room; choosing floor and side is N8.
- "make the ground floor bigger" grows both floors; parts drawn as small markers do not follow a size said for them.
- The gable leaves a small open corner (about 0.3 m) at each lower end under the eaves.
- Isolation ("Only this") is dropped by a rebuild.
