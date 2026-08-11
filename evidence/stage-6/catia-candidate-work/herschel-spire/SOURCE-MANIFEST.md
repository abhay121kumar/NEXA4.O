# Herschel/SPIRE CATIA candidate source manifest

**Status:** verified five-layer CATIA-world candidate; not yet selected as the Stage 6 product domain  
**Retrieved/reviewed:** 10 August 2026  
**Storage:** `D:\personal project\NEXA-4`

## Primary source

| Local file | Source | SHA-256 | Use |
|---|---|---|---|
| `HERSCHEL-CRYO-HARNESS-HP-2-ASED-TN-0113-ISSUE-2.1.pdf` | [ESA archive](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/003055_DOC_ESA_IIDA_Applicable_Reference_Documents/IIDA_Applicable_Ref_Docs/RD53%20-%20HP-2-ASED-TN-00113_2_1%20-%20Herschel%20Cryo-Harness%20Requirements%2C%20Documents%2C%20and%20Verification%20approach.pdf) | `4D89F80D8D01C5842CB61596A6A7BC1B76FE46C4A27C6B43CB627C7A95A13744` | Principal cross-layer technical note: requirements, CATIA-derived harness data, controlled NCR changes, agreement references, and executed verification. |

## Change, authority, released configuration, and test follow-up

The focused evidence and full hashes are recorded in [`ncr-hunt/SOURCE-MANIFEST.md`](ncr-hunt/SOURCE-MANIFEST.md). The decisive additions are:

- signed V9 nonconformance register containing NCRs `0896` and `0941`;
- signed 11 May and 15 July 2005 readiness/decision records;
- signed EICD `HP-2-ASED-IC-0016` issue 2.1, whose change log explicitly implements NCR `0941`;
- released CATIA-derived PFM harness drawings with drawing change lists; and
- the issue-2.0 verification package containing CATIA-derived lengths, as-built lengths, manufacturer measurements, and ASED/IDAS measurements.

## Supporting governance sources

| Local file | Source | SHA-256 | Use |
|---|---|---|---|
| `SPIRE-ECR-REPORT-ISS3-SIGNED.pdf` | [ESA archive](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/001080_PRJ_RAL-ECR%20Status%20Report/SPIRE-RAL-PRJ-001080%20iss%203%20ECR%20Report_signed.pdf) | `281025CFB68FDB75F5C50E43019E0821E8925F1A5DD92EAC521D5508BE0A6979` | Demonstrates the programme's genuine approve/reject engineering-change register. It is contextual governance evidence, not the disposition record for NCR `0941`. |
| `SPIRE-IQR-PROCEEDINGS-DRAFT.pdf` | [ESA archive](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002020_COM_ESA_IQR/IQR%20Proceedings_DRAFT.pdf) | `FCD188CFFA5C792BF2A5DA40F64F9BC7B88CB2E9DB8908D81D857790BDAC0742` | Defines an Instrument Qualification Review package. This copy is a draft and is not approval evidence. |

## Custody and inference limits

- Hashes establish identity of retained bytes, not truth of every statement in the source.
- The public chain contains released drawings and CATIA-derived calculations, but no native `.CATPart` or `.CATProduct` file.
- The exact NCR `0941 -> released EICD` link is verified. The following verification is at harness/subsystem level; no retained test line explicitly declares closure of NCR `0941`.
- NCR `0896` is traceable through open/readiness/non-blocking review states, but its original disposition and the intervening drawing issue D were not found.
- “Not found in the public archive search” is not proof that a record is non-public or never existed.
