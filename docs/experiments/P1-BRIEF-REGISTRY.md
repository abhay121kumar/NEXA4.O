# P1 — Real-Brief Registry (E1/E2 breadth sample)

> **Corrective status, 6 August 2026:** the frozen run-1 registry is retained as
> history, but its claim to contain 20 verified issuing briefs failed independent
> review. It is now a candidate registry. See
> [`P1-PROVENANCE-AUDIT.md`](P1-PROVENANCE-AUDIT.md) and
> [`runs/E1-RUN-2.md`](runs/E1-RUN-2.md).
> The corrected current fixture is
> [`P1-V2-VERIFIED-REGISTRY.md`](P1-V2-VERIFIED-REGISTRY.md); this file is historical
> input only.

**Status:** FROZEN for E1/E2 run 1 · 6 August 2026 · 20 real briefs: 9 physical-facilities family + 11 software/governance family. All accessed 6 August 2026.

**Depth labels (honesty about sourcing):**
- **pinned** — key content fetched today and quoted below.
- **verified** — existence, party, date, and key requirements confirmed today via cited coverage including official pages.
- **canonical** — lives in a canonical public registry (peps.python.org, rust-lang/rfcs, datatracker.ietf.org, w3.org, github canonical repos); cited with access date; key content from the public record, to be spot-pinned if E1 raises any doubt.

**What a brief must be:** a real, dated document in which a party expresses desired outcomes and constraints. Restatements and synthetic prompts are excluded. The two Stage 2 anchors do not count toward the 20.

**Depth boundary for E1 run 1 (declared):** representation uses each brief's *principal* expressed outcomes/constraints/responsibilities (4–6 assertions per brief), not exhaustive full-text encoding. Verdicts are therefore scenario-bounded: "representable at principal-assertion depth," not "fully encoded."

## Physical-facilities family

| ID | Brief | Party · date | Key representable content | Depth |
|---|---|---|---|---|
| B-P01 | Helsinki Central Library open competition, "The Heart of the Metropolis" | City of Helsinki · launched Jan 2012 | outcome: vibrant, versatile central library; constraints: 10,000 m² room programme, est. €69.9M, energy target ≈120 kWh/m²/yr; two-stage process; jury decides | verified |
| B-P02 | Guggenheim Helsinki Design Competition conditions | Solomon R. Guggenheim Foundation with City of Helsinki · launched 4 Jun 2014 | outcome: art museum presenting 20th/21st-c. + Nordic art; constraints: South Harbor waterfront site, anonymous entries, Stage 1 due 10 Sep 2014; jury of 11 | verified |
| B-P03 | U.S. DOE Solar Decathlon 2017 Rules | U.S. Dept. of Energy · 2016–2017 | outcome: efficient innovative solar-powered house; constraints: 10 scored contests, competition building code, measured performance contests | verified |
| B-P04 | NASA 3D-Printed Habitat Challenge, Phase 3 rules | NASA Centennial Challenges · reg. 7 Nov 2017 – 15 Feb 2018 | outcome: sub-scale printed habitat; constraints: indigenous materials ± recyclables, $2M purse, 5 levels, Level 1 BIM habitat 1,000 ft² supporting 4 astronauts for 1 year incl. life support | verified |
| B-P05 | Rebuild by Design (Hurricane Sandy) competition brief | HUD / Sandy Rebuilding Task Force · June 2013, apps due 19 Jul 2013 | outcome: implementable regional resilience solutions; constraints: multi-stage, multidisciplinary teams, regional analysis → local projects; community engagement duty | verified |
| B-P06 | Sydney Opera House "Conditions and Programme" (Brown Book) | NSW Government · 15 Feb 1956 | outcome: national opera house on Bennelong Point; constraints: two halls (≈2,800 and ≈1,100 seats, plus 400/300 minor halls), anonymous single-stage, no budget cap, no timeframe stated | verified |
| B-P07 | Flinders Street Station Design Competition brief | Victorian Government (Major Projects Victoria) · launched Nov 2011; stages 2012–13 | outcome: restore and rejuvenate station + precinct; constraints: heritage, transport function, urban/precinct integration; $1M prize pool; Government-Architect-chaired jury | verified |
| B-P08 | C40 Reinventing Cities call for projects | C40 Cities · launched Dec 2017 | outcome: carbon-neutral, resilient regeneration of underused urban sites; constraints: zero-carbon aspiration with reliable emissions assessment, two phases (EOI then proposal), multidisciplinary teams, community benefit criteria | verified |
| B-P09 | Chicago Tribune Tower competition program | Chicago Tribune · 1922 | outcome: "the most beautiful office building in the world" + working newspaper HQ; constraints: Michigan Ave corner site, offices/printing/lobbies, $100,000 prize money; 10 invited firms paid to enter | verified |

## Software / governance family

| ID | Brief | Party · date | Key representable content | Depth |
|---|---|---|---|---|
| B-S01 | IETF QUIC WG charter (charter-ietf-quic-04) | IETF · approved; page updated 2020-03-09 | outcomes: maintain/evolve QUIC, deployability, extensions, multiplexing adaptation; constraints (quoted): adoption "strongly motivated by existing or ongoing production deployments … at scale"; "Defining new congestion control schemes is explicitly out of scope"; TLS default security | **pinned** |
| B-S02 | TC39 Temporal proposal | TC39 champions · Stage 4 | outcome: modern date/time API ("Date has been a long-standing pain point in ECMAScript"); constraints: immutable objects, 24-hour clock, leap seconds excluded, calendar/timezone-aware | **pinned** |
| B-S03 | Kubernetes KEP-127: user namespaces | K8s SIG-Node · alpha 1.25 → GA 1.36 | outcome: node↔pod and pod↔pod isolation via UID/GID mapping; in-pod-only capabilities; non-goals: unprivileged kubelet/runtime; incremental scope | **pinned** |
| B-S04 | PEP 572 — Assignment expressions | C. Angelico, T. Peters, G. van Rossum · created 28 Feb 2018, accepted 2018 | outcome: named sub-expressions (`:=`); constraints: readability, defined scoping, no new scope; documented controversy preceding governance change | canonical |
| B-S05 | PEP 8016 — The steering council model | N. J. Smith, D. Stufft · 2018, selected by community vote Dec 2018 | outcome: post-BDFL governance; constraints: 5-member council, election rules, bounded powers, amendment process | canonical |
| B-S06 | Rust RFC 2094 — Non-lexical lifetimes | Rust lang team · 2017 | outcome: borrow-check on liveness, not lexical scope; constraints: backwards compatibility, MIR-based implementation | canonical |
| B-S07 | NumPy NEP 29 — deprecation policy | NumPy community · 2019 | outcome: predictable support windows (42/24-month rule) for Python/NumPy versions across the ecosystem | canonical |
| B-S08 | W3C WebAssembly WG charter | W3C · 2017 | outcome: standardize Wasm core + JS/Web APIs; constraints: compact, sandboxed, portable execution | canonical |
| B-S09 | IETF httpbis charter for HTTP/2 | IETF · rechartered 2012 (→ RFC 7540, 2015) | outcome: improved transport of HTTP; constraints: preserve HTTP semantics, deployability on the existing Internet, based on real proposals (SPDY starting point) | canonical |
| B-S10 | Go type-parameters (generics) proposal | I. L. Taylor, R. Griesemer · design Aug 2020, accepted Feb 2021 | outcome: parametric polymorphism for Go; constraints: backwards compatibility, clarity/simplicity, minimal language change | canonical |
| B-S11 | IETF TLS WG charter (TLS 1.3 era) | IETF · mid-2010s | outcome: modern, safer TLS; constraints: remove obsolete crypto, reduce handshake latency, engagement with formal analysis | canonical |

## Sources (accessed 6 Aug 2026)

Physical: [Helsinki competition](https://h-l.fi/projects/helsinki-central-library-competition/) · [detail.de brief coverage](https://www.detail.de/de_en/helsinki-central-library-architectural-competition-16487) · [Guggenheim Helsinki official](http://designguggenheimhelsinki.org/) · [designboom launch](https://www.designboom.com/architecture/guggenheim-helsinki-design-competition-04-30-2014/) · [Solar Decathlon 2017 rules](https://www.solardecathlon.gov/2017/competition-rules.html) · [NASA Phase 3](https://www.nasa.gov/centers-and-facilities/marshall/nasa-opens-2-million-third-phase-of-3d-printed-habitat-competition/) · [Rebuild by Design — Federal Register](https://www.federalregister.gov/documents/2013/07/29/2013-18163/rebuild-by-design-competition-and-registration) · [RBD official](https://rebuildbydesign.org/hurricane-sandy-design-competition/) · [Sydney Brown Book](https://www.guiding-architects.net/brown-book-competition-guidelines-sydney-opera-house/) · [UIA record](https://www.uia-architectes.org/en/competition/sydney-opera-house-1956/) · [Flinders coverage](https://architectureau.com/articles/flinders-street-station-designs-revealed/) · [e-architect record](https://www.e-architect.com/melbourne/flinders-street-station-competition) · [C40 Reinventing Cities](https://www.c40reinventingcities.org/) · [C40 launch](https://www.c40.org/news/reinventing-cities-2/) · [Tribune Tower — Art Institute](https://www.artic.edu/artworks/189754/chicago-tribune-tower-competition-entry-plan) · [chicagology record](https://chicagology.com/newspapers/chicagotribune/contest/)

Software: [QUIC charter](https://datatracker.ietf.org/wg/quic/about/) · [Temporal proposal](https://github.com/tc39/proposal-temporal) · [KEP-127](https://github.com/kubernetes/enhancements/tree/master/keps/sig-node/127-user-namespaces) · [PEP 572](https://peps.python.org/pep-0572/) · [PEP 8016](https://peps.python.org/pep-8016/) · [Rust RFC 2094](https://rust-lang.github.io/rfcs/2094-nll.html) · [NEP 29](https://numpy.org/neps/nep-0029-deprecation_policy.html) · [WASM WG charter](https://www.w3.org/2017/08/wasm-charter) · [httpbis](https://datatracker.ietf.org/wg/httpbis/about/) · [Go proposal](https://go.googlesource.com/proposal/+/refs/heads/master/design/43651-type-parameters.md) · [TLS WG](https://datatracker.ietf.org/wg/tls/about/)
