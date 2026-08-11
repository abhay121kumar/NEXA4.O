# Stage 6 desk-research source manifest

**Retrieved:** 9 August 2026 · all files fetched over HTTPS from public URLs, no login, no account
**Status:** CANDIDATE EVIDENCE — retained for Stage 6 desk research; nothing here is an approved Stage 6 decision
**Custody rule:** files are retained unmodified; the hash below is the identity; a mismatch invalidates any conclusion built on the file

## The claim these fragments support

The full engineering record — *why the shape, what constraint drove it, what broke, and how the tool chain holds it* — exists publicly, but **fragmented across separate documents that till now m finding did not able to figureout no single tool unifies**. Each file below is one fragment of that record.

| Fragment of the record | File | SHA-256 | Bytes | Source URL |
|---|---|---|---|---|
| How CATIA captures design intent, rules, checks (the "why" inside the model) | `catia-v5-knowledge-advisor-official-doc.pdf` | `9C0608DE25C8A885E23CBB9A957E2E04AD886081B0EE9CF1155F47F779F8EB81` | 7,547,479 | https://catiadesign.org/_doc/docv5r14/Knowledge%20Advisor.pdf |
| How CATIA structures assemblies and constraints between parts | `catia-v5-assembly-design-official-doc.pdf` | `18FDCBA71820BA89E8E7DA5CD28D6CEFB43BABA399DC2E0EDE29B4CADE208384` | 7,910,059 | https://catiadesign.org/_doc/docv5r14/Assembly%20Design.pdf |
| How CATIA holds product structure (the PLM-facing side) | `catia-v5-product-structure-official-doc.pdf` | `A11CCBF695A6ABF3936A9EA1DBFB0AEC38B14BD34C7F2C390A12E17B264EA590` | 7,539,900 | https://catiadesign.org/_doc/docv5r14/Product%20Structure.pdf |
| How a PLM system runs ECR→ECO→ECN change control (the "what changed and who approved") | `plm-engineering-change-process-user-guide.pdf` | `D0FBF0EE570BD261EF6B89729B96B69CFB89054E3EE613B0D921C88C06B91944` | 789,841 | https://plm.newicon.fi/auric/documentation/enduserhelp/html-en/engineering_change_process_html.pdf |
| How NASA writes requirements, trade studies, verification — the full "why + constraint" method | `nasa-systems-engineering-handbook-sp2016-6105r2.pdf` | `8EEB4887A4DC57A23049DA7DD2ED556833CF98E214B240468D987873164FF688` | 3,773,440 | https://www.nasa.gov/wp-content/uploads/2018/09/nasa_systems_engineering_handbook_0.pdf |
| How NASA does MBSE — the record-above-the-tool practice (NASA-HDBK-1009) | `nasa-hdbk-1009-systems-modeling-mbse.pdf` | `DF5720495485E5D97EAE2F8FA7861428BC803FA4599E33F36955FDC1CB41CCD7` | 2,700,716 | https://standards.nasa.gov/sites/default/files/standards/NASA/Baseline/0/2022-10-14-NASA-HDBK-1009.pdf |
| The SysML language itself — the industry's formal intent/constraint vocabulary (OMG, free) | `omg-sysml-1.6-specification.pdf` | `B42CCA045093046877768FB8915793E77A2640346BE04FEC067F81BBC9D3868F` | 16,600,092 | https://www.omg.org/spec/SysML/1.6/PDF |
| A complete worked MBSE example on a real satellite (Radio Aurora Explorer) | `omg-mbse-applied-radio-aurora-explorer-ieee2013.pdf` | `CCFA59AF18F2BA6CE87679A56A94DF9FAF070D4A5250E802A4FC7C16F20A1C12` | 1,067,707 | https://www.omg.org/sysml/MBSE_Applied_to_RAX-IEEE_2013.pdf |

All eight files verified as genuine PDFs by header signature (`%PDF-1.4` … `%PDF-1.7`) after download.

## Added 10 August 2026 — bracket-challenge record and SimJEB (no login was needed)

| Fragment | File | SHA-256 (16) | Notes |
|---|---|---|---|
| Challenge constraints — load cases, material Ti-6Al-4V, interfaces, 131 ksi yield, 0.050 in min wall | `ge-bracket-challenge-description-2026-08-10.html` | `97AE5FAF85370FA7` | fetched directly from grabcad.com, publicly readable, 628 entries total |
| Official rules — phases, judging, IP assignment on prize acceptance | `ge-bracket-challenge-official-rules-2026-08-10.html` | `B0EE675717DEFCC0` | fetched from blog.grabcad.com, public |
| SimJEB README — authors (MIT), per-bracket provenance (original file name, designer, submission URL), units | `../simjeb/README.txt` | `E1AF51FE15A0BF66` | Dataverse doi:10.7910/DVN/XFUWJG, downloaded anonymously |
| SimJEB per-bracket metadata table | `../simjeb/all_bracket_metadata.tab` | `687A77D3E3657F38` | same source |
| SimJEB sample — one complete bracket (#148): STEP + FEM + VTK + OBJ + field CSV | `../simjeb/SimJEB_sample_files.zip` | `CE91D436CC29F6C1` | 31 MB; full dataset ~28 GB remains on Dataverse, all unrestricted |

**Licence, recorded honestly:** the Dataverse metadata declares **CC0 1.0**, but the dataset's own README declares **ODC-BY** with the CAD files "licensed for non-commercial use by GrabCAD". The stricter statement governs our use: research/proof use is fine; commercial redistribution of the CAD is not. Both statements retained verbatim.

**Corrections to earlier notes in this manifest:**
1. The challenge has **628 entries**, not ~700 (press figures counted designs; the entries tab counts submissions).
2. Challenge entries were **required to be STEP or IGES** ("Entrants can use any CAD software... but the Entry must be submitted as a STEP or IGES file") — so the entries are NOT native CATIA. Native CATIA files live in the GrabCAD *library*, not the challenge. This is actually the stronger fact for NEXA: the challenge itself was tool-agnostic by design — intent and constraints in, neutral geometry out.
3. The original bracket specification file (`grabcad.com/competitions/specs/110/original.stp`) is **404 dead** and has **no Wayback snapshot** — a live example of the fragmented record losing a piece. Whether SimJEB redistributes the original envelope is still to verify from the paper/metadata.

## Fragments located but NOT downloadable without a user account

Listed for Nandha to retrieve with his own account if wanted; per project rule,  with permission of user account was created by the agent.

| Fragment | Where | Why it matters |
|---|---|---|
| Native CATIA files (.CATPart/.CATProduct), thousands incl. aircraft/engines | GrabCAD library, filter software=CATIA — https://grabcad.com/library?softwares=catia | proves native CATIA geometry is openly circulated |
| GE bracket challenge: all ~700 entries in the entrants' own CAD (many CATIA) | https://grabcad.com/challenges/ge-jet-engine-bracket-challenge/entries | the intent→outcome corpus, incl. native CATIA entries |
| SimJEB: cleaned meshes + FEA of those entries | https://simjeb.github.io/ → Harvard Dataverse | independent evaluation layer; licence to verify before freeze |
| Supplier parts in native CATIA V5 (real industrial components) | TraceParts / 3DContentCentral | manufacturer-published native CATIA |

## Already retained elsewhere in this project (the "what broke" fragment)

- FAA airworthiness directives with the 20,000-cycle/113-day rules and credit clauses: `evidence/stage-4/engine-probe/` (hash-pinned)
- NTSB press material on the CFM56-7B fan-blade event: `evidence/stage-4/engine-probe/`
- Free public failure record with competing causes: ITER stress-corrosion cracking and vacuum-vessel non-conformities (web, listed in Stage 6 desk research)

## Boundary

These documents prove the *record exists publicly in fragments*.


#NEXA's proof of one direction opportunity
The industry already agrees the record must live above the tool — but nobody sells that as a product. They sell it as a workaround.


Today: your intent lives in one tool, your geometry in another, your approvals in a third, your history in a fourth — and any of them can be shut down by a vendor (EAGLE, June 2026).

NEXA: one record holds intent, evidence, authority, history. Tools plug in below it. Nothing you know dies when a tool dies.

Why this is a real opening and not a dream
Demand is proven: LOTAR's existence = the biggest engineering companies already pay for "record above tool." NEXA doesn't have to convince anyone the problem is real — Airbus and Boeing already wrote it down.
The gap is real: LOTAR = archive (dead). PLM = one vendor's silo. MBSE = models only, no geometry/evidence unification. Nobody offers the living, tool-independent, full record.
The wedge is cheap: we don't fight CATIA. CATIA stays — as a replaceable capability under the record. We fight the glue work humans do between tools.
That's the proof of opportunity: be the living version of what LOTAR proves they already want.



Finding	What it proves	NEXA's opening
LOTAR — Airbus, Boeing, Lockheed fund a standards body to convert CAD out of tools into neutral files	Big aerospace pays money, today, to escape tool formats	They only get frozen archives (dead snapshots for 50 years). NEXA offers a living record — same neutrality, but you can still work in it
EAGLE died June 2026 — tool gone, every user forced to migrate	Your work's future depends on a vendor's business decision	In NEXA, the record is the asset and tools are replaceable underneath — a tool dying is a plug swap, not a migration crisis
Fragmentation (our 8 PDFs) — intent in SysML, constraints in NASA docs, geometry in CATIA, changes in ENOVIA, failures in FAA reports	Every layer exists, no product unifies them — engineers are the human glue	NEXA is the unification. That is the product