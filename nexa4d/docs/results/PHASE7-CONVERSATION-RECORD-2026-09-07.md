# What a person can say to a thing, and what happens, 2026-09-07

This is the record for the conversational layer as it now stands, after the self-test described at the end. It is a
product record: every line is something a person typed and what came back.

## What works, with the words that work

| What the person says | What happens |
|---|---|
| `make it taller`, `bigger`, `smaller`, `a bit wider`, `twice as tall` | the governing measurement changes and everything that follows from it is named: "The height of stool: 45 cm to 54 cm. This also changes: seat height off the floor to 52.5 cm, leg 1 length to 51.5 cm, …" |
| `make the seat wider`, `make the legs thicker`, `make leg 2 longer` | the right measurement of the right part, chosen from the shape it actually has: a disc's thickness is its height, a rod's thickness is its radius |
| `lower it to 65 cm`, `set the height to 60 cm`, `make it 50 cm tall`, `raise it by 5 cm` | an exact size, in the units the person used |
| `remove the foot ring`, `rename the seat to top` | the part goes, or is called something else, and what went with it is said |
| `hide the foot ring`, `show only the legs`, `show everything` | what is shown changes and the thing itself does not: "That changes what is shown, not the thing itself; nothing to save." |
| `make it metal`, `make the seat oak` | what it is made of, on the part and everything inside it, and the surface behaves like that material |
| `paint the seat black`, `colour it red` | how it looks, without changing what it is made of; a painted surface behaves like paint |
| `make the seat square`, `make the seat round` | the shape, at the same size, refused when a rule depends on a measurement the new shape does not have |
| `what is it made of?`, `how tall is it?`, `how many legs are there?`, `what parts are there?`, `how big is the seat?` | answered from what is there, in ordinary units, changing nothing |
| `undo that`, `take that back`, `put it back` | handed to whoever holds the history: the application's own, or one step back on the file from the command line |

## What is refused, and how

| What the person says | What comes back |
|---|---|
| `make it 5 m tall` | "I did not do that: a stool this height would not be a stool." — the limit's own words |
| `make the cushion wider` | "nothing here is called cushion" — never a guess at the nearest part |
| `add a backrest` | "I do not know the word \"add\" as something to do." Adding a part is not built |
| `four legs please` | not understood: changing a count means re-planning the thing, which is not built |
| `make it wobble` | "I do not know \"wobble\" as something to change." Behaviour cannot be asked for |
| `paint it fuchsia` | "I do not know the colour \"fuchsia\"" — the word is named |
| `make leg 1 square` | "I cannot make leg 1 square: its height is worked out from the rest of the thing, and a square does not have one" |
| `frobnicate the seat` | the verb is named as not understood |

## How this was tested

`tests/unit/conversation_tests.cpp`: 41 checks and 8 detection controls, run against a stool built through the real
pipeline from an ordinary sentence — never a prepared structured request. The controls are the refusals above: each
must go red when the refusal stops working, and all 8 did.

The last eleven checks and four controls exist because of a self-test carried out in the manner of an ordinary
person: four sessions of sentences typed as they came, none of them from any test file
(`builds/tmp/selftest/self-test-report.json`, and `builds/tmp/self_test.py` which runs it). That session found
eight failures. Five were fixed and each fix has its own named check: questions were not understood at all, a bare
comparative was not understood, material and colour changes were refused, a shape change went to the wrong place,
and a word the system could not place was quietly folded into the name of a part. Three were not fixed and are
refused honestly: adding a part, changing a count, and asking for behaviour.

The first run of the new checks failed nine of them (`docs/results/PHASE7-FAILED-RUN-20260907-conversation-additions-from-the-self-test.json`),
which is what a frozen test written before the code is for.

## A wording change worth naming

Measurements are now spoken as a person says them — `51.5 cm`, `3.96 cm`, `1.2 m` — rather than as bare metres
(`0.515012`). Angles and counts keep their own form. No assertion had to be relaxed for this: the checks that quote
numbers quote the spoken form and still hold.
