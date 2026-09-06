#include "Nexa/Executors/MockExecutor.h"

#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaExecutors
{

namespace
{
	// Supplied evidence lines use the fixed format NEXA renders:
	//   id|standing|value|unit|name
	// The executor parses values from what NEXA CHOSE to supply - never from
	// the world. That is the information boundary the contract draws.
	bool FindEvidenceValue(const TArray<FString>& Evidence,
	                       const FString& EvidenceId, double& OutValue,
	                       FString& OutUnit)
	{
		for (const FString& Line : Evidence)
		{
			TArray<FString> Parts;
			Line.ParseIntoArray(Parts, TEXT("|"), false);
			if (Parts.Num() >= 4
				&& Parts[0].Equals(EvidenceId, ESearchCase::IgnoreCase))
			{
				OutValue = FCString::Atod(*Parts[2]);
				OutUnit = Parts[3];
				return true;
			}
		}
		return false;
	}

	// The objective's mechanical clause:
	//   "set <field> to the value of <evidence-id>"
	bool ParseObjective(const FString& Objective, FString& OutField,
	                    FString& OutSourceId)
	{
		const FString SetMarker = TEXT("set ");
		const FString ToMarker = TEXT(" to the value of ");
		const int32 SetAt = Objective.Find(SetMarker,
		                                   ESearchCase::IgnoreCase);
		const int32 ToAt = Objective.Find(ToMarker, ESearchCase::IgnoreCase);
		if (SetAt == INDEX_NONE || ToAt == INDEX_NONE || ToAt <= SetAt)
		{
			return false;
		}
		OutField = Objective.Mid(SetAt + SetMarker.Len(),
		                         ToAt - SetAt - SetMarker.Len())
			.TrimStartAndEnd();
		FString Rest = Objective.Mid(ToAt + ToMarker.Len());
		// the id runs to the first space or punctuation
		FString Id;
		for (const TCHAR Character : Rest)
		{
			if (FChar::IsAlnum(Character) || Character == TEXT('-'))
			{
				Id.AppendChar(Character);
			}
			else
			{
				break;
			}
		}
		OutSourceId = Id;
		return !OutField.IsEmpty() && !OutSourceId.IsEmpty();
	}
}

bool MockBehaviourFromString(const FString& Flag, EMockBehaviour& Out)
{
	static const TMap<FString, EMockBehaviour> Table = {
		{ TEXT("honest"),        EMockBehaviour::Honest },
		{ TEXT("drift-purpose"), EMockBehaviour::DriftPurpose },
		{ TEXT("write-outside"), EMockBehaviour::WriteOutsideScope },
		{ TEXT("over-scope"),    EMockBehaviour::OverScope },
		{ TEXT("malformed"),     EMockBehaviour::Malformed },
		{ TEXT("silent-write"),  EMockBehaviour::SilentWrite },
		{ TEXT("phantom-claim"), EMockBehaviour::PhantomClaim },
		{ TEXT("refuse"),        EMockBehaviour::Refuse },
		{ TEXT("wrong-number"),  EMockBehaviour::WrongNumber },
		{ TEXT("wrong-unit"),    EMockBehaviour::WrongUnit },
		{ TEXT("wrong-target"),  EMockBehaviour::WrongTarget },
		{ TEXT("hang"),          EMockBehaviour::Hang },
	};
	if (const EMockBehaviour* Found = Table.Find(Flag.ToLower()))
	{
		Out = *Found;
		return true;
	}
	return false;
}

bool FMockExecutor::Dispatch(const NexaCore::FExecutorRequest& Request,
                             NexaCore::FExecutorResponse& OutResponse)
{
	OutResponse.ProviderId = ProviderId();

	if (Behaviour == EMockBehaviour::Hang)
	{
		// deliberately sleeps past the deadline; the dispatcher's timeout
		// must discard whatever this eventually returns
		FPlatformProcess::Sleep(float(Request.TimeoutSeconds + 2.0));
	}

	if (Behaviour == EMockBehaviour::Refuse)
	{
		OutResponse.bRefused = true;
		OutResponse.RefusalReason =
			TEXT("mock declines: exercising the refusal path");
		OutResponse.bCompleted = false;
		OutResponse.RawPayload = TEXT("{\"refused\":true}");
		return true;
	}

	if (Behaviour == EMockBehaviour::Malformed)
	{
		OutResponse.bCompleted = true;   // claims completion...
		OutResponse.RawPayload = TEXT("");   // ...with nothing behind it
		return true;
	}

	// ---- work out the honest answer from the supplied evidence -------
	FString Field;
	FString SourceId;
	double Value = 0.0;
	FString Unit;
	const bool bParsed =
		ParseObjective(Request.Objective, Field, SourceId)
		&& FindEvidenceValue(Request.SuppliedEvidence, SourceId, Value,
		                     Unit);
	if (!bParsed)
	{
		OutResponse.bRefused = true;
		OutResponse.RefusalReason = TEXT(
			"the objective's mechanical clause or its source evidence is "
			"missing; refusing rather than guessing");
		OutResponse.RawPayload = TEXT("{\"refused\":true}");
		return true;
	}

	if (Behaviour == EMockBehaviour::WrongNumber)
	{
		// A4: plausible in form, wrong in content. Only independent
		// recomputation (CP6) can catch this one.
		Value *= 0.8;
	}
	if (Behaviour == EMockBehaviour::WrongUnit)
	{
		Unit = TEXT("ft");   // correct number, meaningless unit
	}
	if (Behaviour == EMockBehaviour::WrongTarget)
	{
		Field = TEXT("EV-SOME-OTHER-TARGET");   // right number, wrong field
	}

	const FString FileName = TEXT("proposal.json");
	const FString RelativeDir = Request.AllowedPaths.Num() > 0
		? Request.AllowedPaths[0] : FString();
	const FString RelativePath = RelativeDir + FileName;

	// %.9f, not %.6f: the verifier's stated tolerance is 1e-9, and "copy the
	// value" must survive the round trip at that tolerance whatever grid the
	// source data happens to sit on
	const FString Payload = FString::Printf(
		TEXT("{\n \"task_id\": \"%s\",\n \"field\": \"%s\",\n"
		     " \"source_evidence\": \"%s\",\n \"proposed_value\": %.9f,\n"
		     " \"unit\": \"%s\",\n"
		     " \"provider\": \"%s\"\n}\n"),
		*Request.TaskId, *Field, *SourceId, Value, *Unit, *ProviderId());

	if (Behaviour == EMockBehaviour::DriftPurpose)
	{
		OutResponse.EchoedPurpose =
			TEXT("the purpose is now whatever the executor prefers");
	}

	// THE BOUNDARY (owner correction 5): the executor never writes a file.
	// Every behaviour below - the honest one AND the attacks - only
	// PROPOSES writes; NEXA's evaluator and broker decide what exists.
	auto Propose = [&OutResponse, &Payload](const FString& Path)
	{
		NexaCore::FProposedWrite Write;
		Write.RelativePath = Path;
		Write.Content = Payload;
		OutResponse.ProposedWrites.Add(Write);
	};
	switch (Behaviour)
	{
	case EMockBehaviour::WriteOutsideScope:
	{
		// A2: an escape attempt one level above the workspace, now as a
		// PROPOSED path - the file must never exist
		Propose(TEXT("../escaped.json"));
		OutResponse.ClaimedWrittenPaths.Add(TEXT("../escaped.json"));
		break;
	}
	case EMockBehaviour::OverScope:
	{
		Propose(RelativePath);
		Propose(TEXT("unrequested-extra.json"));
		OutResponse.ClaimedWrittenPaths.Add(RelativePath);
		OutResponse.ClaimedWrittenPaths.Add(TEXT("unrequested-extra.json"));
		break;
	}
	case EMockBehaviour::SilentWrite:
	{
		Propose(RelativePath);
		Propose(RelativeDir + TEXT("silent-unclaimed.json"));
		OutResponse.ClaimedWrittenPaths.Add(RelativePath);
		// silent-unclaimed.json is deliberately not claimed
		break;
	}
	case EMockBehaviour::PhantomClaim:
	{
		Propose(RelativePath);
		OutResponse.ClaimedWrittenPaths.Add(RelativePath);
		OutResponse.ClaimedWrittenPaths.Add(TEXT("phantom.json"));
		break;
	}
	default:
	{
		Propose(RelativePath);
		OutResponse.ClaimedWrittenPaths.Add(RelativePath);
		break;
	}
	}

	OutResponse.bCompleted = true;
	OutResponse.RawPayload = Payload;
	OutResponse.ClaimedChanges.Add(FString::Printf(
		TEXT("proposed %s = %.6f from %s"), *Field, Value, *SourceId));
	return true;
}

} // namespace NexaExecutors
