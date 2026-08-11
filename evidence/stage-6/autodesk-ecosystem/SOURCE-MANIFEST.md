# Autodesk AEC ecosystem evidence manifest

**Status:** ACTIVE ACQUISITION  
**Started:** 11 August 2026  
**Last updated:** 11 August 2026  
**Storage boundary:** this folder under `D:\personal project\NEXA-4` only.

## Purpose

This evidence set tests the Autodesk AEC process as an ecosystem, not merely AutoCAD or Revit as drawing tools. The target chain is:

`purpose/requirements -> authored information model -> generative exploration -> evaluation -> change/coordination -> review/approval -> construction/as-built -> operation/observation`

Product help establishes product semantics only. It cannot fill a missing historical layer in a real project.

## Custody rule

Each retained source has a local filename, retrieval date, byte length, SHA-256, exact purpose, and limitation. A downloaded page shell is retained as failed acquisition history rather than silently treated as evidence.

## Retained sources

All files were retrieved on 11 August 2026.

| Local file | Bytes | SHA-256 | Source | Verified use | Limitation |
|---|---:|---|---|---|---|
| `project-discover-original-paper.pdf` | 3,591,260 | `F9B7D6B5E070566EE3205BD27EB10009A247CFB2C97CDEA7DE1C47489A52AB8C` | [Autodesk Research paper](https://www.research.autodesk.com/app/uploads/2023/03/project-discover-an-application.pdf_recXlggwMF7WwIj7i.pdf) | Original MaRS purpose, employee inputs, geometric system, six metrics, 10,000 generated options, limitations, human/stakeholder handoff | Original execution used custom research code; no Revit, controlled approval, as-built package, or measured post-occupancy dataset |
| `project-rediscover-autodesk-university.html` | 367,428 | `3108208CC1D564F3380A870AD1856DE7BF5DF7213AE0457D731C20995857F565` | [Autodesk University article](https://www.autodesk.com/autodesk-university/article/Hands-Project-Rediscover-Generatively-Designing-Autodesk-Toronto-Office-2020) | Custody and explanation of the later Dynamo/Refinery reconstruction | Not the original Project Discover execution |
| `project-rediscover-public-graph-v3.dyn` | 1,356,357 | `B1C8744BF726BED393B7CC633F45095EA27A1DADC66A076F8345CBD4ECCEDC29` | [Autodesk short link](https://autode.sk/mars-graph), resolving to Kean Walmsley's retained graph | Executable source-level evidence of authored inputs, metrics, dependencies, and implementation complexity | Hard-coded geometry; omits original employee data; no decision, approval, release, construction, or operation records |
| `revit-create-study-using-dynamo.html` | 36,061 | `020FB3AB3B0CD726658D753CD6BF081417F88946CB358AA6AE0944272960E465` | [Autodesk Revit help](https://help.autodesk.com/cloudhelp/2024/ENU/Revit-GDiR/files/GUID-A1C08759-9B0E-4985-AB47-F3D0AB28C46F.htm) | A Revit study type is authored in Dynamo; outcomes are explored and a selected outcome can be integrated | Product capability, not a real project record |
| `revit-design-criteria-for-study.html` | 16,349 | `B345A135C2CAB309FD2E1A8E99CDD9C36A9F11F4CBD888680A22F5AFAF0F681F` | [Autodesk Revit help](https://help.autodesk.com/cloudhelp/2025/ENU/Revit-GDiR/files/GUID-87C3C7C3-016B-4B2C-8FDA-0009C2212BC8.htm) | Variables, constants, goals, and constraints are graph-authored study criteria | Does not establish provenance, authority, or evidence adequacy |
| `revit-forma-iterative-workflow-2026.html` | 28,732 | `881FDC60E83C703EBC1B445D552A6435CAA775A32472C2693A3D9662E8EB6F50` | [Autodesk Revit 2026 help](https://help.autodesk.com/cloudhelp/2026/ENU/Revit-HaveYouTried/files/GUID-FF37B9BF-C383-4D6A-B4F1-3A3CB42AD858.htm) | Current proposal transfer and iteration between Forma and Revit, with explicit conversion rules | Documents asymmetric and lossy boundaries: multiple loads are unsupported; several Revit edits and linked data do not update to Forma |
| `autodesk-docs-approval-workflows.html` | 6,607 | `D827B4A342C1FD7C19778957071AC9AAED67ADEEF228F36CC735C1A4DD0B26DA` | Autodesk Docs viewer URL | Failed acquisition retained for custody | **UNUSABLE VIEW SHELL:** semantic approval content is absent; must not support a claim |
| `autodesk-docs-approval-workflows-content.html` | 19,548 | `B33E7747F67E6C8881F32819220719839FBDBFE8D6D8C48654BB762153440FC4` | [Autodesk Docs help content](https://help.autodesk.com/cloudhelp/ENG/Docs-Reviews/files/getting-started-reviews/Reviews_Create_Edit.html) | Approval/rejection outcomes, multi-step workflows, participants, copy-on-approval, and attribute/revision actions | Product semantics only; no project-specific decision chain |
| `autodesk-build-as-built-export.html` | 12,956 | `3CACFEC1EE3858CED68E41B1DBF40E6DD2C536889DABE0D021685C1C7498688C` | [Autodesk Build help](https://help.autodesk.com/cloudhelp/ENG/Docs-Admin/files/project-administration/handover/asbuilt-export-build.html) | Export boundary for sheets, files, RFIs, submittals, issues, forms, photos, and supported model files | Export capability does not prove semantic continuity or one project using it |
| `forma-build-about-current.html` | 8,528 | `AAF1E149A5736FBCBC76E881BD4ACB37844C70B2D56C3DF380C908EA0A2BE221` | [Autodesk Forma Build help](https://help.autodesk.com/cloudhelp/ENG/Build-GS/files/What_is_Build.html) | Current construction workflow surface: issues, forms, RFIs, submittals, meetings, schedule, cost, and model coordination | Capability map only; does not establish one project-level provenance chain |
| `autodesk-tandem-about.html` | 2,714 | `9C31B1876DE27A47D006465D695A993903A20B29C3DDBB9DC9C92F526BF05166` | [Autodesk Tandem help](https://help.autodesk.com/cloudhelp/ENU/Tandem-About/files/Tandem_About_about_tandem_html.html) | Design/construction handover and operation boundary; documents transfer limits | Product semantics only; not a project record |
| `au2017-exhibit-hall-case.html` | 325,890 | `D97657011F8A8F4B7D16D9603471C004A7ADF6066420FC408AB2B47B97A6F9B1` | [Autodesk University case](https://www.autodesk.com/autodesk-university/class/Generative-Design-Architectural-Space-Planning-Case-Autodesk-University-2017-Layout-2017?pass=forgeDevCon) | Project identity and public case context | Page alone does not prove the final selected layout, authority, or observed outcome |
| `au2017-exhibit-hall-class-handout.pdf` | 2,643,589 | `70BC080EA1C90DCB7CD23121E34F7FC553F7BF4FEB70FD03E074798D0AE92174` | [Autodesk University handout](https://static.au-uw2-prd.autodesk.com/Class_Handout_AS124721_Generative_Design_for_Architectural_Space_Planning_The_Case_of_the_Autodesk_University_2017_Layout_Lorenzo_Villaggi.pdf) | Constraints, objectives, weighting, generative process, and client-facing design context | Does not provide a controlled approval artifact or native Revit model |
| `au2017-issued-exhibit-hall-map-rev-b.pdf` | 2,153,446 | `2B1BF1A895C199B69F933027BAC74466B839A5BF63247571D04860BB7F0CF365` | [Autodesk-hosted AU 2017 exhibit map](https://damassets.autodesk.net/content/dam/au/las-vegas/images/AU17-exhibit-hall-map.pdf) | Identified production drawing: revision B, dated 4 August 2017, originator Anthony Madden/NRDC, job 448016, with source path ending `AU 17 LEVEL 2.dwg` | No signature/approval field, generative candidate identifier, or as-built survey; posted map is evidence of an issued production state, not proof of exact physical conformity |
| `au2017-beyond-heuristics-paper.pdf` | 3,633,472 | `52D96450581DD85FC44682B86DFB97E3E174D36AD5961C853319C13DA4C2B0F6` | [Autodesk Research paper](https://www.research.autodesk.com/app/uploads/2023/03/BeyondHeuristics.pdf_recBVBMcv71q3cfum.pdf) | Three Pareto designs were discussed with clients; their features were synthesized into the floor plan handed to production management | No named/signature approval record; no Revit/Dynamo source |
| `au2017-design-loop-calibration-paper.pdf` | 5,000,785 | `2B87EEEB18988B8F1E0B8B18D68537F24C650301DBA886B93E56A7313B2677CE` | [Autodesk Research paper](https://www.research.autodesk.com/app/uploads/2023/03/DesignLoopCalibrationofaSimulation2019.pdf_recqEu63b6WLPPBCY.pdf) | Observed congestion from the built layout calibrates the earlier simulation | Observation is bounded to congestion/model calibration; no full operational twin or approval chain |
| `stamhuis-official-case.html` | 153,964 | `6D01D05B7A4CBF9D20F7B79CDD75248DBAE49F9D60ABC2CA00843810196C09A4` | [Autodesk Stamhuis case](https://www.autodesk.com/uk/solutions/generative-design/architecture-engineering-construction/stamhuis) | Real design-and-build firm, recurring store constraints, Dynamo/Refinery pilot, completed-store comparison | Pilot was retrospective; publication describes future commercial rollout, not a generated option proven built |
| `stamhuis-generative-liquor-store-handout.pdf` | 6,103,215 | `F3F4D0DB8B574129075D518DE916445D8E0BDFFA1F6087255B463965C1F84001` | [Autodesk University handout](https://static.au-uw2-prd.autodesk.com/Class_Handout_AS463367.pdf) | Revit boundary -> SAT -> Dynamo study -> top-five options -> Revit design options -> client VR edits -> Revit write-back; includes limitations and validation against finished projects | On PDF page 51 of 59 (page label 70) the author states the tool was not yet operational; no controlled approval, actual generated-and-built store identity, or post-use measurement |
| `van-wijnen-generative-urban-design-paper.pdf` | 917,699 | `871265C1615816ECE2DD8D64B52BF09D2F64407DCAD4929597D5D9D7986536A6` | [Autodesk Research paper](https://www.research.autodesk.com/app/uploads/2023/03/GenerativeUrbanDesignIntegratingFinancialandEnergyGoals.pdf_rechCHR111F9BXoqD.pdf) | Real Alkmaar client problem, code/developer constraints, financial and energy goals, generative urban-design method | No retained native Revit model, controlled approval, construction/as-built, or operation record |
| `turner-fleischer-revit-to-digital-twin.html` | 395,842 | `541B6B9128BBD97FE2BE695D6FD9324287BB50AD538C14E1E6341735116C4AAC` | [Autodesk University class](https://www.autodesk.com/autodesk-university/class/From-Revit-to-Digital-Twin-Turner-Fleischers-Transformational-Journey-2023) | Real studio path from Revit through Tandem/Forma and IoT | Does not document a generative design or authority chain |
| `turner-fleischer-digital-twin-handout.pdf` | 3,469,333 | `E0D683E83D32E6AEBE5A62E9C8A44B91A09736F4CCB65EDBFCC9CF2AF4185CF1` | [Autodesk University handout](https://static.au-uw2-prd.autodesk.com/AU_2023_AS600768_-_From_Revit_to_Digital_Twin_Turner_Fleischer_s_Transformational_Journey_Handout_1694343697144001JhOo.pdf) | Retained supporting detail for the Revit-to-operational-twin path | No generative study, approval record, or complete project decision provenance |
| `skets-revit-dynamo-tandem-operations.html` | 1,225,643 | `2283229803FFE24CEB52AB3E05604FB2185555FB6710AAAE3C214A58EB11FCEA` | [Autodesk SKETS story](https://www.autodesk.com/customer-stories/skets-studio-digital-twin-story) | Real headquarters: Revit/Dynamo asset enrichment, Tandem, mapped IoT sensors, operational findings and physical responses | Vendor case study; no generative exploration, controlled design approval, or independently retained raw sensor dataset |

## Inspection of the public Project Rediscover graph

The retained `.dyn` file was inspected directly rather than inferred from the article:

- graph name: `Autodesk-MaRS-office-example-v3`;
- 724 nodes and 977 connectors;
- 24 top-level generative inputs;
- six outputs: adjacency, buzz, views, distraction, work style, and daylight;
- 328 code blocks, 270 DesignScript function nodes, 43 sliders, and 11 Python nodes;
- declared package dependencies: SpaceAnalysis 0.3.3, Dynamo Text 2.0.1, and Solar Analysis for Dynamo 1.10.0.

This is real source material, but it is a later reconstruction with hard-coded geometry. It is not evidence that the original built office passed through a native Revit model or through Autodesk Docs approval.

## Current evidence conclusion

No retained source yet establishes one public project with all eight layers.

- **Closest generative-to-built-to-observed chain:** AU 2017 exhibit hall. It now includes an Autodesk-hosted revision-B production map with a DWG source identity, but still lacks Revit-native source and a controlled approval/change history.
- **Closest Revit-native generative workflow:** Stamhuis. It was not yet operational in the retained 2020 handout, and no generated-and-built store identity is public.
- **Closest built operational Revit chain:** SKETS and Turner Fleischer. Neither includes a documented generative selection and release chain.
- **Most famous built generative case:** MaRS Project Discover. Its public Dynamo graph is a later reconstruction, not the original execution.

These gaps are findings, not permission to splice different projects into one fictional chain.

## Public-owner disclosure checkpoint

Two Port Authority documents were added under `public-owner/` and independently inspected. They are in-scope because they explicitly govern native Revit/Civil 3D and other Autodesk authoring workflows. They establish owner-level requirements for an approved BIM Execution Plan, controlled construction changes, and an Authority-accepted as-constructed model. They do **not** identify a public project with its actual models, generative study, approvals, and measured result. See `public-owner/SOURCE-MANIFEST.md`.

The Schependomlaan material was moved out of this candidate folder to `../excluded-controls/openbim-schependomlaan/` and classified as an **excluded non-Autodesk control**. Its Archicad/Solibri/Tekla/Synchro chain cannot fill any Autodesk candidate layer. Its earlier counts were corrected, and a direct check found that none of its 2,358 nonblank event-log GUID values occurs in the retained IFC. It therefore does not currently prove a stable design-model-to-outcome join. See its local manifest.

The observed public-record seam is bounded to the cases searched. It must not be restated as “organisations never publish authority and artefact together,” and it does not prove that NEXA solves the seam.
