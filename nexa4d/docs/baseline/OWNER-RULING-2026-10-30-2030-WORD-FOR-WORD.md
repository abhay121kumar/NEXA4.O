# The owner's ruling of 2026-10-30, about 20:30, word for word

The owner's requirement, answers 1-17 and checkpoints A-J, copied from the owner's message in the working session of
2026-10-30 (the session transcript, read by `third_party/ai_agent_debugging/scratch/active-design/owner-answers-of.py`),
so data and records can cite them by number instead of by memory. Nothing below is reworded; the quote marks are the
owner's. Where NEXA's data cites "the owner's ruling of 2026-10-30, answer N", it is this text.

> **Review your current code against my actual requirement before doing more coding. Do not treat your report, green tests, cached replays or screenshots as proof unless the exact current code and artifacts support the claim.**
>
> My requirement is an ongoing house-design conversation:
>
> - The house shown in the UI is the active design.
> - My first brief produces a **draft proposal** with the requested rooms, site constraints and cost estimate. NEXA must not construct or replace the active house until I approve that proposal and its budget.
> - Each later “add,” “remove” or “change” instruction creates a proposal based on the same approved house. It shows the visual change, added/removed/changed items, incremental estimated cost and revised total.
> - Nothing is built before approval. Rejecting, changing, stale approval or failed construction leaves the approved house unchanged.
> - Start a different house only when I clearly ask for a new one.
> - When I add a floor, room, ceiling or equipment, NEXA recalculates the affected design and cost; it does not silently rebuild a different house.
>
> **Your current work does not yet prove this.** Your record says initial construction happened before approval, the example did not understand “1 kitchen,” “separate toilet” or “store beside kitchen,” and the price omitted major cost categories. Fix those gaps before saying this requirement works.
>
> ### Answers to your open questions
>
> 1. **Cost method:** Use two honest stages. At concept stage, a local plinth-area schedule may give a clearly labelled rough range. For a budget approval, use a bill of quantities from the proposed design and applicable local rates, including explicit exclusions and uncertainty. Do not say a room or roof change costs nothing just because a plinth-area rate does not change.
> 2. **Rates and place:** Do not assume Odisha, Delhi or another city for my house. Add a simple location field or ask for the city once. Until it is known, build a draft if possible but mark local price and code checks unresolved. Find and record official sources yourself; do not ask me to download PDFs. Never call a partial estimate “within budget.”
> 3. **Rules:** Use current rules applicable to the property’s actual jurisdiction. Model Building Bye-Laws are reference material, not automatically the legal rules for the site. Do not apply Vastu unless I request it; treat it as my preference, not a building-code constraint.
> 4. **Learning:** Do not make LLM training a dependency for this feature. Keep the local model as a language-understanding/proposal aid. Learn user preferences only from explicit corrections or approvals, preserve provenance, and test that preference model separately. Do not claim that NEXA’s LLM trained itself.
> 5. **Over budget:** First offer feasible alternatives that preserve my explicit requirements and show their tradeoffs. Never silently remove a requested room or lower a quality choice. If every option exceeds budget, say so plainly. An explicit “approve over budget” may override the cap only with a clear warning; it must never be described as within budget.
> 6. **“Separate toilet”:** Interpret as a toilet room separate from the other rooms. Do not assume whether bathing is included unless the prompt or selected option says so; expose that as a simple choice if it changes the design or cost.
> 7. **“Store beside kitchen”:** Interpret “beside” as near/adjacent by default. Require a shared wall only when I say “shares a wall,” “attached” or equivalent. Show the resulting relationship and verify it in the built layout.
> 8. **Room placement by floor:** Do not impose your current fixed purpose ranking as universal. Respect rooms I place; otherwise choose a feasible arrangement using explicit goals such as circulation, access, daylight where supported, plumbing proximity, privacy and cost. State the reason for assumptions.
> 9. **Room sizes:** My stated sizes take priority unless they violate an applicable hard constraint. Then use current local minimums and clearly labelled usability recommendations. If jurisdiction or evidence is missing, mark the size as an assumption rather than inventing a universal rule.
> 10. **Road and facing:** Road access and building orientation are related but distinct facts. Do not assume “east-facing” means the road is east. If my road side and requested facing conflict, show the feasible options and ask one short question.
> 11. **Other spaces:** Include a stair when multiple floors need access. Add parking, balcony and similar spaces only if I request them or a verified applicable rule requires them; state which.
> 12. **Vocabulary and relations:** Support typed relations such as inside, attached, adjacent, above and accessible through using shared data and constraints. A finite vocabulary file is useful, but moving fixed phrase lists out of C++ is not by itself generic reasoning. Unknown or ambiguous language must be surfaced honestly.
> 13. **Budget-driven design:** Generate a few understandable alternatives under the budget while preserving hard requirements. Do not “fit” the budget by silently shrinking or deleting requested spaces. If pricing is incomplete, the UI must say cost approval is pending or preliminary.
> 14. **Training and model:** Keep the current local model path for now. Focus on deterministic, inspectable state, constraints and pricing. A network is not proof of good house design; evaluate any learned component on independent plans and corrections.
> 15. **UI:** Keep it simple: active house/version, proposed visual change, “change cost,” “new estimated total,” budget status and a short list of exclusions. Put detailed rate and quantity evidence behind “Explain.”
> 16. **Acceptance:** Test the exact example prompt, not a nearby substitute. Verify all requested rooms and relations in the world; verify plot bounds; verify budget accounting; verify initial proposal is not built before approval; then approve and confirm the same design becomes active. Test add/remove room, add floor, revise proposal, reject, stale approval and failed build. Confirm the old world hash is unchanged whenever a proposal is not approved.
> 17. **Commit:** Do not commit this uncommitted work on my behalf. Finish and report the evidence first.
>
> ### Implementation sequence
>
> **Checkpoint A — dependency and baseline audit:** Map the app and CLI paths from prompt → understanding → proposal → cost → approval → validator/gate → world mutation → UI reply. Identify all callers, data sources, tests, cached answers and current uncommitted edits. Preserve the baseline and protected journeys.
>
> **Checkpoint B — state model:** Separate `ActiveDesign` from `DraftProposal`. A proposal contains its base design version/hash, requested operations, assumptions, proposed plan, cost estimate and validation result. No draft mutates the active design.
>
> **Checkpoint C — initial approval boundary:** Route first-house creation through the same proposal and approval mechanism as later changes. Prove the world remains empty or remains the previous approved world until approval.
>
> **Checkpoint D — brief facts and room programme:** Parse the exact example into typed facts with original words and provenance: occupants, budget, plot dimensions/units, rooms/counts, toilet separation, store adjacency, road and facing. Add tests that fail if any requested fact is lost or silently changed.
>
> **Checkpoint E — location-aware evidence:** Resolve local jurisdiction before claiming compliance or using local rates. Search official sources, record issuer/title/date/page/URL/hash/applicability and exact relevant passages. Verify extracted numbers against the source page. Missing, outdated or inapplicable sources remain unresolved.
>
> **Checkpoint F — estimate correctness:** Keep rough area estimates labelled preliminary. For approval-ready cost, derive quantity takeoffs from the proposed plan and map them to dated local rate items and material/quality assumptions. Separate base work, services, equipment, tax, fees and contingency. Do not apply a tax rate from another jurisdiction as universal. Make incomplete estimates block a claim that the budget is satisfied.
>
> **Checkpoint G — generic constraint and layout solver:** Replace fixed room-order decisions with a shared constraint model. Hard requirements cannot be silently sacrificed. Generate and compare alternatives against fit, accessibility, circulation, adjacency, applicable rules, cost and user preferences; explain the selected tradeoffs.
>
> **Checkpoint H — atomic approval and construction:** Approval must match the proposal’s exact base version/hash and proposal ID. Re-run validation before applying. Apply via the existing change-by-diff path; roll back fully on failure. Rejected/stale proposals do not change the house.
>
> **Checkpoint I — app proof:** Run the exact first prompt and change journey with the live model; clearly separate live runs from cached replay. Inspect screenshots at the actual captured resolutions. Confirm UI, proposal, cost, geometry, world hash and log all agree.
>
> **Checkpoint J — regression and closeout:** Run focused tests, full native/dependency chain, Studio build/tests and protected journeys. Report failures and limitations accurately. Do not claim complete while exact room relations, site fit, approval flow or price completeness remain unverified.
>
> **Do not spend another cycle asking me to choose implementation details that you can safely resolve this way. Do not claim a deadline without evidence. Continue through the checkpoints and report concrete code paths, test results and app artifacts.**
