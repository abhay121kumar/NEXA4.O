# Stage 7 C8 consent, privacy and safety protocol v0.1

**Status:** COMPLETE DRAFT — OWNER HUMAN-RUN AUTHORIZATION NOT GRANTED  
**Date:** 12 August 2026

This protocol governs prospective recruitment and public/private participant work. It
does not authorize contact, data collection, private-record access, or measured trials.

## 1. Consent and withdrawal

Before collection, each candidate receives a plain-language description of purpose,
procedures, the two workflow conditions, expected duration, recorded data, foreseeable
risks, confidentiality limits, compensation, voluntary participation, withdrawal,
contacts, and intended reporting. Consent is an affirmative signed/dated record; mere
attendance is not consent.

Participants may decline any question, pause, or withdraw without penalty. Data
already needed for integrity may be retained only in de-identified aggregate form if
the consent form says so; otherwise identifiable/raw withdrawn data is deleted under
the deletion procedure. Withdrawal never permits replacement based on observed result.

## 2. Data minimization and identities

Public-study records use `P01-P09` plus reserve IDs. The identity crosswalk is stored
separately under the data/privacy custodian, never in public artifacts or evaluator
inputs. Collect only eligibility evidence, consent, scheduling, event logs, answers,
evidence references, deviations, withdrawals, and incident data required by the BRD.

No audio/video/screen recording is permitted by default. Enabling any recording needs
a pre-seal amendment and separate opt-in consent. Direct quotations require separate
permission and are redacted before publication.

## 3. Access and retention

| Data class | Access | Retention rule |
|---|---|---|
| identity crosswalk/contact/schedule | data/privacy custodian only | delete 30 days after final owner decision or withdrawal resolution |
| signed consent/permission records | data/privacy custodian and owner where required | retain through final decision plus 12 months, then delete unless law/contract requires otherwise |
| pseudonymized public task events/answers | evaluation custodian; reviewer only where assigned | retain as Stage 7 evidence with the sealed package |
| unredacted private source/output/cache | named private-data custodian and authorized participant only | delete at the earlier approved contractual date or 30 days after private-trial verification |
| redacted private audit result | evaluation custodian | retain separately; never pool into public semantic score |

Deletion is logged by path class, responsible person, UTC time, method, and
post-deletion verification. Legal/contractual holds override deletion only when the
reason and authority are recorded.

## 4. Private-record admission

No private/current record enters any environment until all are true:

1. participant permission and, where required, written data-owner/employer permission;
2. purpose and allowed fields are explicit;
3. custodian inspection/redaction removes unnecessary people, customer, supplier,
   commercial, security, export-control, personal, credential and unrelated project data;
4. a manifest records admitted bytes without publishing filenames/content;
5. every processing component is locally pinned and explicitly private-data eligible;
6. network is disabled or technically blocked and no external model/service is used;
7. storage, output, cache, temp and log paths are restricted and covered by deletion;
8. the participant confirms the redacted record still supports a meaningful task.

A permission path or verbal assurance is not admission authorization. Current D3
state marks all components private-record ineligible.

## 5. Sandbox and no-effect guarantee

The study sandbox is read-only with respect to originals and disconnected from live
equipment, CATIA/EDMS/PLM production systems, employer repositories, email/messaging,
supplier portals, release/signature services and regulatory workflows. It cannot send
messages, issue/approve/close/release records, or write back to any real system.

Every displayed action with authority/release meaning is simulated and labelled so.
The facilitator cannot convert a NEXA recommendation into a real engineering action.

## 6. Incident stop and escalation

Stop the affected session immediately on accidental proprietary/personal disclosure,
unexpected network transmission, credential appearance, malware/suspicious file,
unsafe operational instruction, live-system connection, consent ambiguity, broken
access control, or participant distress.

The facilitator records the incident without copying unnecessary sensitive content,
isolates the affected sandbox, informs the data/privacy custodian and owner, and does
not resume until the scope, notification/deletion obligations, participant wishes and
package validity are decided. A material incident may invalidate the sealed version;
results are never silently excluded to protect the metric.

## 7. Facilitator boundary

The facilitator reads the frozen instructions, applies only scripted clarifications,
operates timers/session controls, records deviations, and enforces stops. They do not
explain the engineering evidence, suggest searches, interpret success, repair answers,
choose replacement tasks, reveal prior outcomes, or alter the environment after seeing
performance.

## 8. Reporting and debrief

Public reporting uses aggregate/pseudonymous results, recruitment flow, exclusions,
withdrawals, order effects, deviations and bounded claims. Private results are
separate and redacted. The debrief explains the research purpose, experimental nature,
baseline boundary, absence of real authority, privacy contact, withdrawal options, and
when results will be retained/deleted.

## 9. Remaining authorization checklist

C8 cannot pass until the owner approves the final consent/invitation/screening forms,
channels, scheduling, compensation, facilitator, privacy custodian, restricted paths,
private-record process, and sandbox verification; nine eligible participants are
enrolled; and three credible private-record permission paths exist. Measured work also
requires C9 PASS and an explicit immediate pre-run owner authorization.
