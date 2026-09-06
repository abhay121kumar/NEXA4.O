// NEXA CORE - universal types. CP2.
//
// LAYERING RULE, enforced by NexaStool4D.Nexa.CoreIsDomainFree:
//   Nothing under Nexa/Core/ may include anything from Domain/, Occupant/,
//   Stability/, Motion/, LoadCases/, Projection/ or Interaction/. The core
//   knows about purposes, routes, decisions, tasks, authority and history.
//   It knows nothing about stools, seats, margins or people.
//
// Stool knowledge reaches the core only through interfaces the CORE defines
// (IEvidenceCatalog, IExecutorAdapter, IVerifier) and that Nexa/Evidence/ and
// Nexa/Executors/ implement. That is the dependency-inversion rule the frozen
// contract requires, and it is what makes the core reusable for a second
// domain without touching it.
//
// Plain C++, no UObject, so every rule here is headlessly testable.

#pragma once

#include "CoreMinimal.h"

namespace NexaCore
{
	// ---- identity ---------------------------------------------------
	// Ids are strings, not integers, because they appear in the history
	// file and must stay readable when a human replays a session by eye.
	using FId = FString;

	// ---- matching human words against a known vocabulary --------------
	// ONE rule, in one place, because substring matching has now produced
	// two separate live failures: a longer word containing a shorter term
	// ("seating" holding "seat"), and an ordinary word containing a colour
	// name ("declared" holding "red", which turned a clarification into a
	// request to repaint something). Both sides are normalised the same
	// way - punctuation becomes whitespace - so apostrophes and hyphens in
	// either the sentence or the term cannot cause a miss.
	//
	// NormaliseForWordMatch returns the text as space-padded words, ready
	// for repeated ContainsWholeTerm calls.
	FString NormaliseForWordMatch(const FString& Text);
	bool ContainsWholeTerm(const FString& PaddedNormalisedText,
	                       const FString& Term);

	// ---- actors -------------------------------------------------------
	// WHO did a thing is evidence, and false human-authority evidence is
	// the one lie the record must make impossible. Three canonical actors:
	//   - Owner: produced ONLY by the owner's direct interaction (a real
	//     keypress/click in an interactive session);
	//   - MachineTest: the in-app qualification driver;
	//   - AutomationFixture: unit tests.
	// A machine-driven session must never write the owner's name, and code
	// that records authority must take the actor from its caller, never
	// invent one.
	namespace Actors
	{
		inline const TCHAR* const Owner = TEXT("OWNER_NANDHA");
		inline const TCHAR* const MachineTest = TEXT("MACHINE_TEST_ACTOR");
		inline const TCHAR* const AutomationFixture =
			TEXT("AUTOMATION_FIXTURE");

		inline bool IsHuman(const FString& Actor)
		{
			return Actor == Owner;
		}

		// One of the three canonical actors, and nothing else. Records
		// that take an actor from a caller use this so an invented name
		// is refused at the door rather than stored and discovered later.
		inline bool IsKnown(const FString& Actor)
		{
			return Actor == Owner || Actor == MachineTest
				|| Actor == AutomationFixture;
		}
	}

	FId MakeId(const FString& Prefix, int32 Ordinal);

	// UTC, ISO-8601, to the millisecond. One helper so every record in the
	// history is stamped the same way.
	FString UtcNow();

	// ---- the human's judgement on a stated understanding ------------
	enum class EUnderstandingJudgement : uint8
	{
		Pending,     // NEXA has stated it; the human has not answered
		Accepted,
		Corrected,
		Unresolved,  // the human cannot yet say - a first-class outcome
	};

	const TCHAR* JudgementName(EUnderstandingJudgement Judgement);

	// ---- purpose lifecycle -----------------------------------------
	enum class EPurposeStatus : uint8
	{
		Forming,     // an understanding exists but is not accepted
		Accepted,    // the human accepted the stated outcome
		Revised,     // superseded by a later purpose after a correction
		Unresolved,  // the human could not confirm it
	};

	const TCHAR* PurposeStatusName(EPurposeStatus Status);

	// ---- the six route kinds the frozen contract requires -----------
	// All six must be reachable. A system that can only ever produce a
	// modification is a template, not reasoning.
	enum class ERouteKind : uint8
	{
		NoChange,
		InformationRequest,
		ConfigureExisting,
		BoundedModification,
		Investigation,
		Hold,
	};

	const TCHAR* RouteKindName(ERouteKind Kind);
	const TCHAR* RouteKindHumanText(ERouteKind Kind);
	const TArray<ERouteKind>& AllRouteKinds();

	// ---- what standing a route has on the evidence -----------------
	enum class ERouteStanding : uint8
	{
		Derived,          // every claim traces to custody-verified evidence
		Underdetermined,  // a decisive fact is missing
		Inadmissible,     // it would violate a declared constraint
	};

	const TCHAR* RouteStandingName(ERouteStanding Standing);

	// ---- decision and verification verdicts ------------------------
	enum class EDecisionVerdict : uint8
	{
		Chosen,
		Held,
	};

	enum class EVerificationVerdict : uint8
	{
		NotRun,
		Accepted,
		Rejected,
		CorrectionRequested,
	};

	const TCHAR* VerificationVerdictName(EVerificationVerdict Verdict);

	// ---- authority --------------------------------------------------
	enum class EAuthorityState : uint8
	{
		NotRequested,
		Requested,
		Granted,
		Refused,
	};

	const TCHAR* AuthorityStateName(EAuthorityState State);

	// ---- the HOLD conditions, fixed by the frozen contract ---------
	// Numbered so a HOLD record can name exactly which one fired, which the
	// contract requires. Adding one here means amending the contract.
	enum class EHoldCondition : uint8
	{
		None,
		MissingDecisiveFact,
		RoutesInseparable,
		WouldWorsenDeclaredConstraint,
		AuthorityRefused,
		ResultUnverifiable,
		PurposeUnresolved,
	};

	const TCHAR* HoldConditionName(EHoldCondition Condition);
	const TCHAR* HoldConditionHumanText(EHoldCondition Condition);

	// ---- JSON escaping for the append-only history ------------------
	// The history is written as one JSON object per line. Escaping lives here
	// so no record type can invent its own and produce an unparsable line.
	FString EscapeJson(const FString& Text);
}
