# NEXA: the first prompt is never interrupted, and the construction knowledge comes first

The owner's requirements of 2026-11-16, saved word for word (two, and the correction that followed the first audit, at
the end). Only the owner's own words are ever added to this file; its status is kept in
`docs/baseline/KNOWLEDGE-FOUNDATION-AUDIT-2026-11-16.md`. They stand beside the checkpoint
`docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md` (its stages 1a to 1d, 2 and 3) and the ruling of
2026-10-22 (`docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md`).

## Requirement 1 (about 12:00): the customer experience of the first prompt

I want to clarify one fundamental requirement about NEXA's behaviour because I think we are approaching point 1 from the wrong perspective.

My requirement is not simply that NEXA should avoid asking questions when there is only one possible answer.

**I do not want NEXA to interrupt or disturb the user/client with unnecessary clarification questions during the initial prompt.**

Let me explain the expected experience.

Suppose a new customer opens NEXA and enters:

"I want a 3 BHK duplex house facing east on a roadside 30 by 40 feet plot for 5 people, budget 46 lakh."

At this stage, I don't want NEXA to ask:
- Where should the window go?
- Where should the door go?
- Where should the staircase go?
- What should support the first floor?
- Where should the walls go?
- Or any other questions about missing construction details.

The customer is not necessarily an architect or civil engineer. They should not have to understand building construction or provide every technical detail to get their first house design.

### 1. What I actually expect from NEXA

NEXA already has a resource folder containing information related to house construction and building construction.

I want NEXA to use that available knowledge as its foundation for making design decisions.

The expected process is:

1. Understand the user's initial requirements and identify all explicitly stated constraints.
2. Explore and retrieve relevant knowledge from the existing resource folder.
3. Use that knowledge, architectural principles, construction practices and engineering rules to determine the appropriate building components and their relationships.
4. Where the user has not specified something, make reasonable, evidence-based assumptions.
5. Resolve missing components, placements and relationships internally.
6. Validate the proposed building against the user's constraints and the available construction knowledge.
7. Generate the first complete 4D house proposal.
8. Explain the design, assumptions, limitations and decisions to the custome same format which currently we are using.

**During this entire initial process, NEXA must not ask the customer clarification questions.**

It should use its own available knowledge and reasoning to produce the best possible first proposal.

### 2. What happens when the customer dislikes the result?

This is where I want a different interaction.

After NEXA presents the first 4D result, the customer can inspect the house and provide feedback.

For example:
- I don't like the staircase location.
- The living room is too small.
- I want a bigger kitchen.
- I don't like the front elevation.
- I want more windows.
- The bedroom arrangement is not suitable for my family.

Now NEXA should understand the feedback and, when necessary, ask targeted questions to understand the customer's actual preference.

In other words:

**First interaction: NEXA understands, assumes, designs, validates and presents.**

**Later interactions: NEXA listens to feedback, asks relevant questions when needed, proposes improvements and modifies the design.**

I want the customer to experience the house first, rather than being forced to answer a technical questionnaire before seeing anything.

### 5. Important rules for the expected behaviour

I want these principles to be treated as product requirements:

**A. Never interrupt the initial prompt with clarification questions.**

**B. Preserve explicit user constraints.** NEXA must not silently change the requested number of bedrooms, plot dimensions, orientation, budget or other stated requirements.

**C. Use available construction knowledge.** NEXA should not depend blindly on whatever answer the model generates.

**D. Make evidence-based assumptions.** Missing information should be resolved using the best available knowledge, design constraints and construction principles.

**E. Validate before presenting.** NEXA should not present an incomplete or internally inconsistent building as a completed proposal.

**F. Be honest about uncertainty.** Conceptual assumptions must not be represented as engineer-verified or construction-ready decisions.

**G. Ask questions during later feedback when necessary.** Once the customer has seen the 4D result, NEXA can ask targeted questions to understand dissatisfaction and improve the design.

**H. Allow the customer to change assumptions.** NEXA must explain its decisions and allow customers to request changes.

**My ultimate objective is simple: A customer should be able to describe the house they want in ordinary language, and NEXA should use its construction knowledge and intelligence to produce the best possible first 4D design without making the customer do the architect's job.**

(Sections 3, 4 and 6 of that message asked for an investigation of the resource folder and the architecture before any
code change; the agent's answer is in the chat of 2026-11-16 and its findings are carried into the audit file.)

## Requirement 2 (about 12:10): the knowledge foundation first

I want to correct the implementation priority based on your investigation.

After reviewing your report, I believe our first and most important priority should be the construction knowledge resource itself.

I don't want us to start implementing the decision-making architecture while the underlying construction knowledge is still missing.

My reasoning is straightforward:

If NEXA does not have the necessary construction knowledge, it cannot retrieve that knowledge.

If it cannot retrieve relevant knowledge, it cannot make evidence-based design decisions.

And if it has no reliable evidence, its assumptions will ultimately depend on the model's general knowledge or hard-coded conventions.

That is not the system I want to build.

### Priority 1: Complete the construction knowledge resource

Before implementing S2, S3 or changing the existing building-generation architecture, I want you to perform a complete knowledge-gap audit.

Start with the existing 356 resource files and the knowledge already extracted into `backend/assets/knowledge`.

Identify exactly:

1. What construction knowledge we currently have.
2. What knowledge is missing.
3. What knowledge exists but is not properly extracted or structured.
4. What knowledge exists but NEXA cannot currently retrieve or use.
5. What information is incomplete, outdated, unreliable or contradictory.
6. What additional authoritative resources we need to gather.

### Knowledge areas to investigate

Please investigate the complete knowledge requirements for residential house design and construction, including:

- Architectural design and residential space planning.
- Indian residential building construction.
- Building components and their relationships.
- Room dimensions, placement and adjacency.
- Plot planning, orientation and setbacks.
- Foundation and structural systems.
- Columns, beams, slabs and load paths.
- Walls, doors, windows, roofs and staircases.
- Natural lighting and ventilation.
- Materials and construction methods.
- Climate-responsive design.
- Building regulations and applicable standards.
- Construction quantity estimation and costing.
- Family requirements, circulation and practical usability.

This is not a request to collect random PDFs or thousands of documents.

I want relevant, reliable, authoritative resources that actually support building-design decisions.

For every resource, identify its source, subject, applicability, reliability and limitations.

For Indian construction, prioritize applicable Indian standards, government publications, authoritative technical publications and reliable construction references. Do not treat a general internet article as an engineering authority.

### Priority 2: Organize the collected knowledge

Once the missing resources are identified and gathered, determine how they should be converted into structured knowledge that NEXA can actually use.

For example:

- What is a building component?
- What is its purpose?
- What other components does it depend on?
- What components can it connect to?
- What dimensional constraints apply?
- What construction principles apply?
- What evidence supports those rules?
- Under which conditions is the information applicable?
- What requires professional verification?

I want the knowledge to be machine-usable, not merely a folder of documents that the model can read as text.

### Priority 3: Verify knowledge availability and coverage

Before moving forward, demonstrate that the collected and structured knowledge actually covers the important decisions involved in designing a residential building.

Use the 30 × 40 feet, east-facing, 3 BHK duplex example.

Show which resources support decisions about:

- Room arrangement.
- Bedroom dimensions.
- Staircase placement.
- Wall and opening relationships.
- Structural system.
- Ventilation and natural lighting.
- Materials.
- Preliminary construction cost.

Where evidence is missing, explicitly identify the gap.

Do not pretend that every decision is supported just because a document exists.

### Priority 4: Only after the knowledge foundation is established

Once we have sufficient relevant knowledge, we can move to:

1. Knowledge retrieval for individual design decisions.
2. Evidence-based decision-making and assumption management.
3. Integration with the existing builder and planner.
4. Constraint validation.
5. First-prompt generation without clarification questions.
6. Later customer feedback and design refinement.

### Important instructions

- Do not change the existing building-generation code yet.
- Do not implement the proposed S2 decision-making mechanism yet.
- Do not collect resources just to increase the document count.
- Do not treat model-generated information as verified construction knowledge.
- Do not invent missing engineering rules.
- Keep the existing NEXA functionality unchanged while performing this research and resource preparation.

### Deliverables I expect

Before implementation, give me:

1. An inventory of existing knowledge.
2. A complete knowledge-gap report.
3. A prioritized list of missing resources.
4. The actual collected resources with source references.
5. A structured knowledge organization plan.
6. A knowledge coverage matrix showing which design decisions have sufficient evidence and which do not.
7. A clear definition of when the knowledge foundation is considered ready for integration.

**My priority is to build NEXA's construction knowledge foundation first. Only after NEXA has access to sufficient, reliable and usable construction knowledge should we build the decision-making mechanism that depends on it.**

I want NEXA to make decisions based on evidence, not simply produce convincing-looking answers.

Please complete this resource phase first and report its findings before proposing implementation changes.

## Requirement 3 (about 12:25): the correction after the first audit - generic, not one example

One important correction before proceeding with resource collection.

I noticed that the current audit and its coverage matrix are heavily centred around the 30 × 40 duplex example.

Please don't make this the scope of NEXA's knowledge foundation.

**The 30 × 40 duplex is only one test case. It is not the product requirement.**

My requirement is to build a generic, reusable construction and architectural knowledge foundation that can support different residential building requirements, plot configurations, building types, family needs, orientations, locations and budgets.

For example, NEXA should not only know how to design a 30 × 40 duplex. It should have the underlying knowledge to handle different plot sizes and shapes, single-storey houses, multi-storey houses, different room configurations, different structural systems and different environmental conditions.

Please adjust the work as follows:

1. **Audit the knowledge foundation generically.** Identify all the knowledge domains NEXA needs to understand residential architecture and construction, not just the decisions needed for one example.
2. **Identify reusable knowledge.** Separate universal or broadly applicable construction principles from location-specific regulations, climate-specific guidance, building-type-specific requirements and project-specific constraints.
3. **Gather resources across those domains.** Prioritise authoritative Indian sources, relevant standards, government publications and reliable technical references. Don't limit the collection to resources that help with the 30 × 40 example.
4. **Design the organisation around reusable knowledge.** NEXA should be able to retrieve the appropriate knowledge according to the customer's actual requirements, rather than depend on one fixed collection of assumptions.
5. **Create a generic coverage matrix.** Use multiple representative briefs to test whether the knowledge foundation supports different situations. The 30 × 40 duplex can remain one of those tests.
6. **Define readiness based on domain coverage and evidence quality**, not merely whether five versions of a particular house can be generated.

One more important distinction: I am not asking you to collect every construction document available on the internet. I want a carefully scoped, high-quality knowledge foundation that covers the necessary domains and clearly identifies what is known, what is applicable, and what remains unsupported.

Please revise the audit and proposed readiness criteria around this generic requirement before proceeding with collection.

**The goal is not to teach NEXA how to generate one particular house. The goal is to give NEXA the knowledge foundation required to understand and design different kinds of houses based on different customer requirements.**

No code implementation yet. Our priority remains the knowledge foundation.

## Requirement 4 (about 12:40): a strict Rs 0 budget, and a wider search

One more important requirement regarding resource collection.

I want NEXA's knowledge foundation to be developed with a strict **₹0 budget**.

I do not want to purchase the National Building Code, paid books, coaching materials, subscriptions, or any other paid resource. Please do not ask me to approve purchases. Our approach must be based on resources that are legally available at no cost.

I also think we are currently looking too narrowly at government publications. There is a substantial amount of educational and technical knowledge available from universities, IITs, NITs, architecture colleges, research institutions, professors, students and professional communities.

Please expand the resource discovery strategy to include:

1. **Educational institutions:** IIT, NIT and university course materials, architecture and civil engineering lecture notes, assignments, dissertations, research papers and student projects.
2. **Open educational resources:** Free textbooks, openly licensed architecture and construction books, NPTEL, SWAYAM and publicly available university teaching materials.
3. **Government and research sources:** Free government manuals, technical publications, research reports, building guidance and standards that are legally available without payment.
4. **Professional communities:** Reddit, Quora, LinkedIn and public discussions involving architects, civil engineers, professors, contractors and construction professionals.
5. **Video resources:** YouTube lectures, university teaching, construction demonstrations, practical site explanations and material testing.
6. **Practical experience:** Real construction problems, mistakes, solutions, design trade-offs and lessons shared by people working in the industry.

However, please distinguish between:

- Free and legally reusable resources.
- Free-to-read resources with restrictions on redistribution or commercial use.
- Copyrighted material that is available online .

you can download  pirated books, coaching PDFs or copyrighted material without permission my permission there is issue if there is any account creation required tell me i will create and give you access to download. but try first open free available , if anything missing we will do later for the missing files.

For community discussions and videos, capture the claims, experiences and problems as research leads. Do not treat likes, shares, comments or an individual's opinion as verified construction knowledge. Important technical claims must be independently checked against reliable sources.

For every resource, record its source, author or issuer, publication date, licence or usage conditions, subject, technical reliability, applicability and limitations.

**The objective is not to find the cheapest version of expensive books. It is to build our own reliable, structured and reusable construction knowledge foundation using legally accessible free resources.**

Before collection begins, please revise the resource strategy and confirm that every proposed source can be accessed at ₹0. Do not make any purchase or introduce a paid dependency.

(The agent's reading of the sentence on pirated books, said to the owner the same hour: it is taken with the rest of
this message - "legally available at no cost", "legally accessible free resources" - to mean that pirated books,
coaching PDFs and copyrighted material put online without permission are NOT downloaded.)

## Requirement 5 (about 12:50): three clarifications

Good. The revised direction is much closer to what I want.

I have three additional clarifications before you continue.

**1. Don't limit the knowledge foundation to physical house construction.**

I want both architectural design knowledge and construction knowledge.

For example:

- Architectural design and space planning.
- Room dimensions, placement, adjacency and circulation.
- Human requirements, family needs, accessibility and usability.
- Plot planning and building orientation.
- Natural lighting, ventilation and climate-responsive design.
- Building components and their relationships.
- Structural systems, foundations, load paths and stability.
- Walls, columns, beams, slabs, roofs, doors, windows and staircases.
- Materials, construction methods and building services.
- Quantity estimation and cost calculation.

The objective is to give NEXA the knowledge to understand how a building should be designed and how its components are constructed.

**2. Record resource licensing information during collection.**

We don't need a complete legal review now, but every collected resource must have its source, author, URL, publication date and known licence or usage restrictions recorded from the beginning.

I don't want us to spend time extracting resources and later discover that we cannot legally use them.

**3. Keep location-specific knowledge in the roadmap.**

We can postpone selecting states, collecting climate-zone data and gathering state-specific regulations. However, don't remove these knowledge domains from the overall scope.

For now, proceed with generic architectural design and building construction knowledge using legally accessible resources at ₹0.

One more thing: before downloading new material, inspect and extract the resources we already have but haven't used, including Pahal, Delhi and Odisha documents. Avoid duplicate work.

Please keep the work non-invasive. No building-generation code changes, no S2/S3 implementation and no changes to existing functionality.

I want to establish a strong, generic knowledge foundation first.

(Between requirements 4 and 5 the owner also wrote, about 12:45, in the chat: "i don't think we required state wise data
for climate because this is not important here construction of the building house details is important. and also i
don't think BIS portal account needed, we don't required here license or anything in the starting ... first our top
most priority is product development requirement gathering means construction of building and house generic not
hardcode with few example only".)

## Requirement 6 (about 12:55): a model's reading of a passage is not verified knowledge

Good progress. Extracting Pahal, Delhi and Odisha was the right decision before collecting more resources.

I have one important requirement before the new passages are converted into NEXA's knowledge statements.

Please don't treat the language model's interpretation of a passage as automatically verified knowledge.

For the 10-minute test, I want to see the complete journey of a few real passages:

1. Original passage exactly as extracted.
2. Source document and original page number.
3. Statement generated from that passage.
4. Type of knowledge: principle, requirement, recommendation, measurement, method or other.
5. Where and under what conditions it applies.
6. Whether the statement is directly supported by the source or inferred by the model.
7. Any limitations or missing information.
8. Whether the statement becomes available through NEXA's actual runtime retrieval mechanism.

Please also check whether the extraction preserves the original meaning, measurements, units and conditions.

A model must not turn a general recommendation into a mandatory construction rule or invent additional requirements that the source never stated.

One more distinction: extracting passages, generating statements and making those statements usable by NEXA are three separate stages. Please report their results separately.

Do not modify the building-generation code or introduce new decision-making logic. For now, I only want to evaluate the quality of the knowledge extraction and its readiness for later use.

After the test, show me the actual output and measured processing time before deciding whether to run the full collection.

## Requirement 7 (about 13:15): after the test - six requirements for the reading tool, and the work approved now

The test result confirms that the current reading tool is not reliable enough for bulk knowledge extraction.

I agree with your recommendation: do not run the full reading using the current tool.

However, I want to add two requirements to the four corrections you proposed.

**1. Preserve the authority and nature of the original statement.**

The system must distinguish between:
- Mandatory requirements.
- Recommendations.
- Permissions.
- Prohibitions.
- Measurements.
- Design principles.
- Examples.
- Observations and personal opinions.

A recommendation must never become a mandatory requirement. A permission must never become a restriction. An author's personal preference must never become a construction requirement.

**2. Unsupported conclusions must remain unsupported.**

If the passage does not establish a particular fact, the model must not invent or complete that fact using its general knowledge.

The system must be able to reject a passage or mark its meaning as uncertain rather than produce an unreliable statement.

I want all six requirements addressed:

1. Select relevant passages using source, applicability and subject, not word similarity alone.
2. Record the type and authority of the knowledge.
3. Preserve complete conditions, exceptions, units and context.
4. Validate semantic meaning against the original passage.
5. Preserve whether the source states a requirement, recommendation, permission or opinion.
6. Reject unsupported interpretations instead of inventing conclusions.

**For now, I approve the following non-invasive work:**

- Judge the 19 picture descriptions against their original pictures.
- Extract and catalogue existing documents.
- Search for additional legally accessible free architectural and construction resources.
- Record source and licence information.
- Build a generic map of the 16 knowledge domains.
- Build a generic list of building components using actual technical sources.

You may also investigate the reading tool and prepare a correction proposal, but do not implement the correction or run bulk model extraction yet.

Before any correction is implemented, show me a small test plan containing difficult examples like today's four failures. The corrected tool must pass those tests before we consider processing the larger collection.

Do not change building-generation code, existing design decisions, or runtime behaviour.

Our priority remains the quality of the knowledge foundation, not the quantity of extracted statements.

## Requirement 8 (the evening of 2026-11-16): the ruling on the reading-tool proposal and the test plan

I have reviewed the reading-tool correction proposal and test plan.

My decision:

**A–E are approved in principle, the 16 tests are approved with additions, and scanned-page and web-page extraction are approved with conditions.**

Please incorporate these clarifications:

1. Separate the nature of a statement from the authority of its source. A recommendation, requirement, permission and opinion are different from whether the source is a law, standard, government publication, research paper or educational material.

2. Preserve complete context when copying evidence. Include relevant surrounding sentences, table headings, conditions, exceptions, footnotes and diagram references. A sentence existing in the source does not automatically prove the generated interpretation.

3. Strengthen semantic verification. Check evidence support, preservation of meaning and accidental strengthening or reversal. Verify numbers, units, bounds and source references wherever deterministic checks are possible. A second model call alone is not sufficient proof of correctness.

4. Do not discard all foreign sources. Prioritise Indian applicability for Indian regulations and construction practices, but retain general scientific and engineering principles from reliable international sources where relevant and appropriately classified.

5. Add adversarial test cases for table-column confusion, contextual dependencies, multiple exceptions, conflicting sources, outdated guidance and OCR measurement errors.

6. Verify T2's original wording before fixing its expected result. For T7 and T12, verify the legal or technical authority of the original source instead of assuming it.

For scanned PDFs, preserve the original page image, page number and OCR confidence. Measurements, tables and technical symbols with low OCR confidence must remain uncertain until checked.

For web pages, record the source and rights. Free access does not automatically permit copying or commercial reuse. Do not incorporate copyrighted content beyond what its usage conditions allow.

**Testing rule:** No incorrect statement may enter the accepted pile. Also report correct statements that were missed, because a tool that rejects everything is not a successful knowledge-extraction tool.

You may implement the extraction capability for scanned PDFs and web pages, without changing building-generation code or runtime behaviour.

You may also prepare and implement the reading-tool correction in isolation after incorporating these requirements, but do not run bulk extraction.

First run the 16 tests, followed by the unread independent test set. Show me the actual source passages, generated statements, classifications, verification results and failures.

Only after both test sets pass should we discuss bulk reading.

The priority remains reliable, generic, traceable knowledge. Not the number of statements generated.

## Requirement 9 (about 14:45): three separate problems; prove the generic mechanism, not house examples

I have reviewed your report. I appreciate that you have reported the mistakes openly. However, I am concerned that we are again proving individual parts of the system using a narrow set of house-related examples instead of proving the generic mechanism.

I want you to understand three separate problems:

**1. Generic knowledge-reading mechanism**

The reading tool must be able to read and classify knowledge from different construction and architectural domains without hardcoding individual building parts, document names, or test-case assumptions.

The 24 tests are not sufficient to establish this. The independent test set must cover different knowledge types, source structures, technical domains, conditions, exceptions, tables, diagrams, conflicting sources and OCR cases.

Also, reconsider the rule that every content word must exist in the source. We need accurate meaning preservation, not just word copying. Preserve the exact source passage and allow a separately normalized statement only when every meaningful claim is supported by traceable evidence.

Do not begin bulk extraction until the independent tests pass.

**2. Generic knowledge representation**

This is a separate problem from reading documents.

I want to know how NEXA will represent general architectural and construction knowledge so that it can work with different building types, plot conditions, building sizes, structural systems, materials, room requirements and customer constraints.

Do not create a knowledge foundation that is effectively a collection of hardcoded rules for a 30×40 house, duplex, windows, parapets or any other test case.

The knowledge representation must be reusable. Applicability conditions, dependencies, exceptions, source authority and uncertainty must be preserved.

**3. Generic design and decision-making mechanism**

Your code audit has confirmed that the current design mechanism still relies on nine fixed house-oriented checks.

It does not enumerate alternatives, distinguish reasonable assumptions from decisions requiring customer approval, or explain how it chooses between different valid solutions.

I do not want another collection of fixed checks that works only for the current house test.

I want you to explain how a generic mechanism would:
- Understand a customer's actual building requirements.
- Identify the relevant design decisions dynamically.
- Retrieve applicable architectural and construction knowledge.
- Identify constraints, dependencies and conflicts.
- Generate and compare valid alternatives.
- Make reasonable provisional assumptions where information is missing.
- Identify decisions that genuinely require customer approval.
- Validate the resulting proposal.

Do not implement this yet. First explain the architecture and demonstrate its applicability across materially different building scenarios.

**Copyright decision:** Don't worry about it we are not pusblishing anything and dont think again and again abbout licens this type of thing. we are not doing anything wrong and mother fucekr i dont need to reapte again this .

**Important restrictions:**
- Do not change building-generation code or runtime behaviour.
- Do not start bulk knowledge extraction.
- Do not hardcode test cases into the generic mechanism.
- Do not claim genericity just because the code does not contain specific building-part names.
- Keep the work within our ₹0 budget.

I want the next report to clearly separate what is already implemented, what has actually been tested, what remains unproven, and the proposed generic architecture.

Our objective is not to make one house example pass. Our objective is to build a reusable foundation that can support many different building requirements.

## Requirement 10 (afternoon): review of the architecture proposal - direction approved, revise before any implementation

I have reviewed the complete NEXA generic knowledge and design architecture proposal.

I approve the overall direction and the separation of the three problems. This is a significant improvement over the earlier approach.

However, I am not approving implementation of problems 2 and 3 yet.

Before implementation, please revise the architecture document to address these points:

**1. Dynamic discovery of building components and decisions**

Explain exactly how the system discovers the components, spaces, relationships and decisions relevant to a building type.

Do not introduce fixed lists or building-type-specific code branches disguised as generic logic. Building composition and its applicability conditions must be represented as reusable knowledge data.

**2. Generic alternative generation**

Explain the actual algorithm for generating, reducing, evaluating and comparing alternatives.

Address combinatorial growth, dependencies, infeasible combinations, trade-offs and the selection of materially different alternatives.

Do not simply say that feasible values will be combined. Show how this will work computationally.

**3. Generic constraint evaluator**

Specify the operations the evaluator must support, including:
- Comparisons and ranges.
- Derived values and expressions.
- Conditional applicability.
- Units and conversions.
- Table lookups.
- Dependencies between constraints.
- Geometry-dependent calculations.
- Conflicting requirements.

Explain which operations are generic capabilities and which are knowledge data.

**4. Knowledge representation**

Clarify the distinction between concept relationships such as 'is a kind of', 'is part of', 'depends on' and 'connects to'.

Explain how options represent prerequisites, incompatibilities and trade-offs.

Ensure worked examples never become universal rules merely because they appear in the knowledge library.

**5. Missing information and uncertainty**

Define how the system distinguishes:
- Missing knowledge.
- Provisional assumptions.
- Decisions requiring customer approval.
- Decisions requiring professional verification.
- Conditions that prevent a design from being presented as validated.

**6. Independent reading tests**

Keep test set 1 as a development set.

Before the independent test, freeze the tool and its checksum. Establish the minimum recall threshold before running it. Report precision and recall separately, including results for each coverage category.

**7. Seven scenario demonstrations**

Keep the seven scenarios, but distinguish source-backed facts, calculated results, illustrative assumptions and unknowns.

Do not present a scenario's hypothetical conflict or technical conclusion as proven unless the supporting calculation or evidence is shown.

**Restrictions remain unchanged:**

- Do not modify building-generation code.
- Do not change runtime behaviour.
- Do not implement problems 2 and 3 yet.
- Do not introduce test-case-specific hardcoding.
- Keep the work within our ₹0 budget.

I am approving the architectural direction, not claiming that the mechanisms are already working.

After revising the document, show me the precise generic algorithms, data structures and examples. I want to review the design before implementation begins.

## Requirement 11 (about 15:05): let the development test finish untouched; what its results must answer

Please let the current test finish without modifying the code, configuration, or test cases. Once complete, share the full results, including accepted claims, rejected claims, uncertain claims, false acceptances, false rejections, and execution time. We will review the evidence before deciding the next steps.

Does our current reading-tool architecture have the correct fundamental approach to converting source documents into reliable, evidence-backed knowledge?

Remember, this is the 24-case development test, not a final examination of NEXA's intelligence.

Let's break down exactly what we want to learn.

1. The six questions we want the test results to answer

Q1. Is the tool extracting the correct meaning from the source? For example, suppose the source says: "A building component must have a minimum thickness of 150 mm." The tool should not produce: "Maximum thickness is 150 mm." / "Recommended thickness is 150 mm." / "Thickness should be approximately 150 mm." These statements have different meanings. What we want to know: Can the tool preserve the actual meaning, including conditions, exceptions, numbers, units and whether something is mandatory or recommended? Why: If the meaning changes during reading, every subsequent stage receives incorrect knowledge.

Q2. Can we trace every extracted statement back to its evidence? Suppose the tool produces: "The minimum wall thickness is 150 mm." We want to see: Which document supplied this information? Which page? Which exact passage? Which words support the 150 mm value? Was the statement directly extracted or normalized through paraphrasing? Why: NEXA must be able to explain where its knowledge came from. We cannot build accountable decisions on statements whose origins are unknown.

Q3. Can the tool distinguish different types of knowledge? (Minimum thickness shall be 150 mm - Requirement; Do not use this material in this condition - Prohibition; Natural lighting is recommended - Recommendation; A wall is a vertical building element - Definition; A traditional house uses this arrangement - Example.) We want to know whether the tool preserves these distinctions. Why: A recommendation must not accidentally become a mandatory rule. An example must not become a universal building-design rule.

Q4. What happens when the tool cannot understand something? We want to inspect its uncertain and rejected claims. For example: Does it reject a statement when evidence is insufficient? Does it mark an ambiguous statement as uncertain? Does it invent a missing condition? Does it incorrectly reject a valid paraphrase? Does it confuse OCR errors with actual source content? Why: We don't need the tool to understand everything today. We need it to behave honestly when it doesn't understand something.

Q5. Where is the tool succeeding and failing? We should inspect results by category, not just one overall accuracy number. (Requirements - Can it preserve mandatory language? Recommendations - Can it preserve advisory meaning? Definitions - Can it identify concepts correctly? Tables - Can it preserve values and their associated labels? Exceptions - Can it preserve conditional rules? Scanned documents - Can it handle OCR-derived text? Paraphrases - Can it preserve meaning without copying exact wording?) Why: This tells us which part of the architecture needs improvement. If prose works but tables fail, we shouldn't redesign the entire reading system. We should investigate the table-processing mechanism.

Q6. Is the processing time practical? We want to inspect: Total execution time. Time per case. Model processing time. Time spent in deterministic validation. Whether failures require excessive retries. Why: A technically correct approach that takes an unreasonable amount of time to process documents may not be practical for our available hardware.

2. Which metrics should we look at? Precision (of the statements accepted, how many are actually correct?); Recall (of the correct statements available in the test, how many did we successfully extract?); False acceptance (how many incorrect statements entered the accepted knowledge?); False rejection (how many correct statements were rejected?). Example: 100 correct claims; 40 correct accepted, 5 incorrect accepted, 60 missed: Precision = 40/45 = 88.9 %; Recall = 40/100 = 40 %. The tool is missing many correct claims, but it is also accepting some incorrect claims. We need to understand both problems rather than blindly maximizing one metric. For the current development stage, false acceptance deserves particular attention because incorrect knowledge can propagate into the representation and design stages. However, we shouldn't conclude that the entire architecture is wrong just because recall is low.

3. What results would lead us to which decisions?
- Meaning is preserved, but many claims are missed: investigate extraction coverage; don't automatically redesign the architecture.
- Claims are accepted without sufficient evidence: improve evidence validation before expanding the corpus.
- Requirements become recommendations or vice versa: correct knowledge-nature classification.
- Tables fail but prose works: develop a dedicated table interpretation mechanism.
- Valid paraphrases are rejected: improve the concept-mapping and semantic validation approach.
- Uncertain claims are handled honestly: preserve this behaviour and improve coverage incrementally.
- Processing takes too long: investigate performance bottlenecks separately.

Notice the distinction: we are looking for the right correction to the actual failure, not demanding perfection from the entire system.

## Requirement 12 (evening): a targeted correction proposal before any change

I have reviewed the 24-case development test. The results are useful, and I do not want to discard the current reading architecture.

Before changing anything, please prepare a targeted correction proposal covering these areas:

1. **Evidence attachment:** Explain how we will ensure that conditions and exceptions belong to the exact claim or clause, rather than merely checking whether the words exist somewhere in the source.

2. **Semantic preservation:** Explain how we will detect meaning changes such as narrowing "apertures" to "windows". A lexical word check must not override an unresolved semantic doubt from the second reading.

3. **Knowledge classification:** Propose a generic mechanism for distinguishing requirements, recommendations, permissions, prohibitions, definitions, examples and usual practices, taking document-specific conventions into account.

4. **Tables:** Propose a generic table-reading mechanism that preserves row, column, header, unit and footnote relationships, while feeding the same common claim and evidence representation.

5. **Extraction coverage and performance:** Explain how we can improve missed claims and reduce model calls without weakening evidence validation.

For each proposal, explain:
- The exact failure it addresses, with reference to the test case.
- The proposed mechanism and data representation.
- Why the solution is logically correct.
- What existing architecture can be retained.
- What should be implemented now versus later.
- How we can test the correction.

Do not modify code, configuration, test cases or runtime behaviour yet. I want to review the proposed corrections first.

## Requirement 13 (evening): the corrections approved in stages, with architectural decisions

I have reviewed the targeted correction proposal. The overall reading architecture is retained, and I approve proceeding with the reading-tool corrections in stages.

Please incorporate the following architectural decisions into the implementation:

1. **Document structure:** Build the shared structure tree with document-level logical relationships and page-level evidence locations. Preserve original text spans. Sentence segments must not automatically become independent claims.

2. **Evidence attachment:** Implement structural scope, qualifier roles and explicit qualifier-to-claim relationships. A qualifier can apply to another qualifier. Cue words alone must not establish semantic attachment. Ambiguous relationships remain uncertain.

3. **Semantic preservation:** Separate faithful source claims from derived consequences. For the initial implementation, accept identical terms and recorded, sourced equivalents. Broader/narrower substitutions must not replace the original source meaning. Future logical derivations must have their own inference trace. Generate knowledge text only from validated claim fields.

4. **Knowledge classification:** Separate provision type, discourse role and legal status. Do not classify an entire requirement as an example just because it contains "such as". Do not use a universal force-word precedence hierarchy. Use document-specific drafting conventions and keep unresolved legal interpretations explicit.

5. **Tables:** Preserve the raw table and create a traceable normalized representation. Do not silently merge cells, correct suspected printing errors or join tables across pages. Apply structural checks appropriate to each table and hold ambiguous values uncertain.

6. **Coverage and performance:** Use pointers to source units, not copied text. Validate every pointer and quantity. Do not claim that pointers make interpretation errors impossible. Keep unclassified units visible, maintain an auditable second reading, and measure filtered-out content for missed claims.

Implementation and test order:
- Structure tree and model-free tests.
- Knowledge classification and model-free tests.
- Evidence attachment and model-free tests.
- Table extraction and cell-level ground truth.
- Pointer-based extraction, verification and performance logging.
- Semantic preservation and doubt-resolution tests.
- Repeat the development test and manually inspect every accepted claim.
- Only then freeze the tool and conduct the independent test.

For each stage, report the changes, tests, failures and evidence before moving to the next stage.

Do not modify NEXA building-generation code, runtime behaviour, or Problems 2 and 3. The scope here is exclusively the reading tool.
