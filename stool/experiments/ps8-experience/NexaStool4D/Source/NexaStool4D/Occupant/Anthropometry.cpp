#include "Occupant/Anthropometry.h"

#include "Custody/NexaJson.h"
#include "Custody/NexaSha256.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaOccupant
{

namespace
{
	const TCHAR* ExpectedSchema = TEXT("ps8-anthropometry-v1.0");

	// key -> the unit the stool code assumes for that key. A dataset that
	// disagrees is REFUSED rather than silently reinterpreted: a metre read
	// as a millimetre is exactly the class of error that killed the first
	// build of the dataset script.
	struct FRequiredMeasure
	{
		const TCHAR* Key;
		const TCHAR* Unit;
	};

	const FRequiredMeasure Required[] = {
		{ TEXT("stature"),                  TEXT("m")  },
		{ TEXT("sitting_height"),           TEXT("m")  },
		{ TEXT("popliteal_height"),         TEXT("m")  },
		{ TEXT("buttock_popliteal_length"), TEXT("m")  },
		{ TEXT("elbow_rest_height"),        TEXT("m")  },
		{ TEXT("thigh_clearance"),          TEXT("m")  },
		{ TEXT("hip_breadth_sitting"),      TEXT("m")  },
		{ TEXT("shoulder_elbow_length"),    TEXT("m")  },
		{ TEXT("forearm_hand_length"),      TEXT("m")  },
		{ TEXT("biacromial_breadth"),       TEXT("m")  },
		{ TEXT("buttock_knee_length"),      TEXT("m")  },
		{ TEXT("knee_height_sitting"),      TEXT("m")  },
		{ TEXT("acromial_height"),          TEXT("m")  },
		{ TEXT("thumb_tip_reach"),          TEXT("m")  },
		{ TEXT("eye_height_sitting"),       TEXT("m")  },
		{ TEXT("overhead_reach_sitting"),   TEXT("m")  },
		{ TEXT("foot_length"),              TEXT("m")  },
		{ TEXT("lateral_malleolus_height"), TEXT("m")  },
		{ TEXT("weight_kg"),                TEXT("kg") },
	};

	bool ReadMeasure(const NexaCustody::FNexaJsonValue& Node,
	                 const FRequiredMeasure& Spec, const FString& SexLabel,
	                 FMeasure& OutMeasure, FString& OutError)
	{
		const NexaCustody::FNexaJsonValue* Entry = Node.Find(Spec.Key);
		if (!Entry
			|| Entry->Type != NexaCustody::ENexaJsonType::Object)
		{
			OutError = FString::Printf(
				TEXT("measure '%s' missing for %s"), Spec.Key, *SexLabel);
			return false;
		}
		if (!Entry->TryGetString(TEXT("unit"), OutMeasure.Unit))
		{
			OutError = FString::Printf(TEXT("measure '%s' has no unit"),
			                           Spec.Key);
			return false;
		}
		if (!OutMeasure.Unit.Equals(Spec.Unit, ESearchCase::CaseSensitive))
		{
			OutError = FString::Printf(
				TEXT("measure '%s' is in '%s' but this application requires "
				     "'%s' - refusing rather than converting"),
				Spec.Key, *OutMeasure.Unit, Spec.Unit);
			return false;
		}
		Entry->TryGetString(TEXT("purpose"), OutMeasure.Purpose);
		Entry->TryGetString(TEXT("source_column"), OutMeasure.SourceColumn);

		double SampleSize = 0.0;
		if (!Entry->TryGetNumber(TEXT("sample_size"), SampleSize)
			|| SampleSize < 1.0)
		{
			OutError = FString::Printf(
				TEXT("measure '%s' has no usable sample_size"), Spec.Key);
			return false;
		}
		OutMeasure.SampleSize = int32(SampleSize);

		const NexaCustody::FNexaJsonValue* Percentiles =
			Entry->Find(TEXT("percentiles"));
		if (!Percentiles
			|| Percentiles->Type != NexaCustody::ENexaJsonType::Object)
		{
			OutError = FString::Printf(
				TEXT("measure '%s' has no percentiles"), Spec.Key);
			return false;
		}
		const TCHAR* Names[] = { TEXT("p5"), TEXT("p50"), TEXT("p95") };
		double* Targets[] = { &OutMeasure.P5, &OutMeasure.P50,
		                      &OutMeasure.P95 };
		for (int32 Index = 0; Index < 3; ++Index)
		{
			double Value = 0.0;
			if (!Percentiles->TryGetNumber(Names[Index], Value))
			{
				OutError = FString::Printf(
					TEXT("measure '%s' is missing %s"), Spec.Key,
					Names[Index]);
				return false;
			}
			if (!(Value > 0.0))
			{
				OutError = FString::Printf(
					TEXT("measure '%s' %s is not positive"), Spec.Key,
					Names[Index]);
				return false;
			}
			*Targets[Index] = Value;
		}
		// monotonic percentiles: p5 <= p50 <= p95. A dataset that violates
		// this is corrupt or mis-parsed, and must not be used.
		if (OutMeasure.P5 > OutMeasure.P50
			|| OutMeasure.P50 > OutMeasure.P95)
		{
			OutError = FString::Printf(
				TEXT("measure '%s' percentiles are not ordered "
				     "(p5=%.4f p50=%.4f p95=%.4f)"),
				Spec.Key, OutMeasure.P5, OutMeasure.P50, OutMeasure.P95);
			return false;
		}
		return true;
	}
}

double FMeasure::ForPercentile(int32 Percentile) const
{
	switch (Percentile)
	{
	case 5:  return P5;
	case 50: return P50;
	case 95: return P95;
	default: return 0.0;   // callers must check; ResolveDimensions refuses
	}
}

const TMap<FString, FMeasure>* FAnthropometryDataset::ForSex(
	const FString& Sex) const
{
	if (Sex.Equals(TEXT("male"), ESearchCase::CaseSensitive))
	{
		return &Male;
	}
	if (Sex.Equals(TEXT("female"), ESearchCase::CaseSensitive))
	{
		return &Female;
	}
	return nullptr;
}

const TArray<FString>& RequiredMeasureKeys()
{
	static TArray<FString> Keys;
	if (Keys.Num() == 0)
	{
		for (const FRequiredMeasure& Spec : Required)
		{
			Keys.Add(Spec.Key);
		}
	}
	return Keys;
}

const TArray<FPopulationMember>& StandardPopulation()
{
	static TArray<FPopulationMember> People;
	if (People.Num() == 0)
	{
		People.Add({ TEXT("female"),  5, TEXT("smallest woman (5th pct)") });
		People.Add({ TEXT("female"), 50, TEXT("average woman (50th pct)") });
		People.Add({ TEXT("female"), 95, TEXT("largest woman (95th pct)") });
		People.Add({ TEXT("male"),    5, TEXT("smallest man (5th pct)") });
		People.Add({ TEXT("male"),   50, TEXT("average man (50th pct)") });
		People.Add({ TEXT("male"),   95, TEXT("largest man (95th pct)") });
	}
	return People;
}

FString DefaultDatasetPath()
{
	// ProjectDir = .../stool/experiments/ps8-experience/NexaStool4D/
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::ProjectDir(),
		TEXT("../data/anthropometry/PS8-ANTHROPOMETRY-ANSUR2-v1.0.json")));
}

bool LoadAnthropometryFromFile(const FString& FilePath,
                               FAnthropometryDataset& OutDataset,
                               FString& OutError)
{
	OutDataset = FAnthropometryDataset();

	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *FilePath))
	{
		OutError = FString::Printf(
			TEXT("no body-dimension dataset at %s"), *FilePath);
		return false;
	}
	OutDataset.FileSha256 = NexaCustody::Sha256Hex(Bytes);

	FString ParseError;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
		NexaCustody::ParseStrictJson(Bytes, ParseError);
	if (!Root.IsValid()
		|| Root->Type != NexaCustody::ENexaJsonType::Object)
	{
		OutError = FString::Printf(TEXT("dataset is not readable JSON: %s"),
		                           *ParseError);
		return false;
	}

	FString Schema;
	if (!Root->TryGetString(TEXT("schema_version"), Schema)
		|| !Schema.Equals(ExpectedSchema, ESearchCase::CaseSensitive))
	{
		OutError = FString::Printf(
			TEXT("dataset schema is '%s', expected '%s'"), *Schema,
			ExpectedSchema);
		return false;
	}

	// Citation and caveat are MANDATORY. An uncited dataset is an authored
	// answer with extra steps, and the whole point of this layer is that
	// there are none.
	if (!Root->TryGetString(TEXT("dataset_id"), OutDataset.DatasetId)
		|| OutDataset.DatasetId.IsEmpty())
	{
		OutError = TEXT("dataset has no dataset_id");
		return false;
	}
	if (!Root->TryGetString(TEXT("citation"), OutDataset.Citation)
		|| OutDataset.Citation.Len() < 20)
	{
		OutError = TEXT("dataset has no citation - refusing to use "
		                "uncited body dimensions");
		return false;
	}
	if (!Root->TryGetString(TEXT("population_caveat"),
	                        OutDataset.PopulationCaveat)
		|| OutDataset.PopulationCaveat.Len() < 20)
	{
		OutError = TEXT("dataset has no population_caveat - the limits of "
		                "the population must travel with the numbers");
		return false;
	}
	Root->TryGetString(TEXT("percentile_method"),
	                   OutDataset.PercentileMethod);

	// the cross-check between independently hosted copies must have AGREED
	const NexaCustody::FNexaJsonValue* CrossCheck =
		Root->Find(TEXT("cross_check"));
	if (!CrossCheck
		|| CrossCheck->Type != NexaCustody::ENexaJsonType::Object)
	{
		OutError = TEXT("dataset carries no cross_check record");
		return false;
	}
	if (!CrossCheck->TryGetString(TEXT("result"),
	                              OutDataset.CrossCheckResult)
		|| !OutDataset.CrossCheckResult.Equals(TEXT("AGREE"),
		                                       ESearchCase::CaseSensitive))
	{
		OutError = FString::Printf(
			TEXT("dataset cross-check result is '%s', not AGREE"),
			*OutDataset.CrossCheckResult);
		return false;
	}
	if (const NexaCustody::FNexaJsonValue* Copies =
		    CrossCheck->Find(TEXT("copies")))
	{
		if (Copies->Type == NexaCustody::ENexaJsonType::Array)
		{
			for (const TSharedPtr<NexaCustody::FNexaJsonValue>& Item
			     : Copies->Array)
			{
				if (!Item.IsValid()
					|| Item->Type != NexaCustody::ENexaJsonType::Object)
				{
					continue;
				}
				FDatasetCopy Copy;
				Item->TryGetString(TEXT("label"), Copy.Label);
				Item->TryGetString(TEXT("host"), Copy.Host);
				Item->TryGetString(TEXT("male_sha256"), Copy.MaleSha256);
				Item->TryGetString(TEXT("female_sha256"), Copy.FemaleSha256);
				OutDataset.Copies.Add(Copy);
			}
		}
	}
	if (OutDataset.Copies.Num() < 2)
	{
		OutError = TEXT("dataset records fewer than two independent source "
		                "copies - a single copy cannot be cross-checked");
		return false;
	}

	const NexaCustody::FNexaJsonValue* Measures = Root->Find(TEXT("measures"));
	if (!Measures || Measures->Type != NexaCustody::ENexaJsonType::Object)
	{
		OutError = TEXT("dataset has no measures block");
		return false;
	}
	const TCHAR* Sexes[] = { TEXT("male"), TEXT("female") };
	for (const TCHAR* Sex : Sexes)
	{
		const NexaCustody::FNexaJsonValue* Node = Measures->Find(Sex);
		if (!Node || Node->Type != NexaCustody::ENexaJsonType::Object)
		{
			OutError = FString::Printf(TEXT("dataset has no '%s' measures"),
			                           Sex);
			return false;
		}
		TMap<FString, FMeasure>& Target =
			FCString::Strcmp(Sex, TEXT("male")) == 0
				? OutDataset.Male : OutDataset.Female;
		for (const FRequiredMeasure& Spec : Required)
		{
			FMeasure Measure;
			if (!ReadMeasure(*Node, Spec, FString(Sex), Measure, OutError))
			{
				return false;
			}
			Target.Add(Spec.Key, Measure);
		}
	}

	OutDataset.bLoaded = true;
	return true;
}

bool ResolveDimensions(const FAnthropometryDataset& Dataset,
                       const FString& Sex, int32 Percentile,
                       FBodyDimensions& OutDimensions, FString& OutError)
{
	OutDimensions = FBodyDimensions();
	if (!Dataset.bLoaded)
	{
		OutError = TEXT("no body-dimension dataset is loaded, so no occupant "
		                "can be placed");
		return false;
	}
	if (Percentile != 5 && Percentile != 50 && Percentile != 95)
	{
		OutError = FString::Printf(
			TEXT("percentile %d is not in the dataset (it carries 5, 50, 95) "
			     "- refusing to interpolate"), Percentile);
		return false;
	}
	const TMap<FString, FMeasure>* Table = Dataset.ForSex(Sex);
	if (!Table)
	{
		OutError = FString::Printf(TEXT("unknown population group '%s'"),
		                           *Sex);
		return false;
	}

	struct FBinding { const TCHAR* Key; double* Target; };
	const FBinding Bindings[] = {
		{ TEXT("stature"),                  &OutDimensions.StatureM },
		{ TEXT("sitting_height"),           &OutDimensions.SittingHeightM },
		{ TEXT("popliteal_height"),         &OutDimensions.PoplitealHeightM },
		{ TEXT("buttock_popliteal_length"),
		  &OutDimensions.ButtockPoplitealLengthM },
		{ TEXT("elbow_rest_height"),        &OutDimensions.ElbowRestHeightM },
		{ TEXT("thigh_clearance"),          &OutDimensions.ThighClearanceM },
		{ TEXT("hip_breadth_sitting"),
		  &OutDimensions.HipBreadthSittingM },
		{ TEXT("shoulder_elbow_length"),
		  &OutDimensions.ShoulderElbowLengthM },
		{ TEXT("forearm_hand_length"),
		  &OutDimensions.ForearmHandLengthM },
		{ TEXT("biacromial_breadth"),
		  &OutDimensions.BiacromialBreadthM },
		{ TEXT("buttock_knee_length"),
		  &OutDimensions.ButtockKneeLengthM },
		{ TEXT("knee_height_sitting"),
		  &OutDimensions.KneeHeightSittingM },
		{ TEXT("acromial_height"),          &OutDimensions.AcromialHeightM },
		{ TEXT("thumb_tip_reach"),          &OutDimensions.ThumbTipReachM },
		{ TEXT("eye_height_sitting"),
		  &OutDimensions.EyeHeightSittingM },
		{ TEXT("overhead_reach_sitting"),
		  &OutDimensions.OverheadReachSittingM },
		{ TEXT("foot_length"),              &OutDimensions.FootLengthM },
		{ TEXT("lateral_malleolus_height"),
		  &OutDimensions.AnkleHeightM },
		{ TEXT("weight_kg"),                &OutDimensions.WeightKg },
	};
	for (const FBinding& Binding : Bindings)
	{
		const FMeasure* Measure = Table->Find(Binding.Key);
		if (!Measure)
		{
			OutError = FString::Printf(
				TEXT("dataset is missing '%s' for %s"), Binding.Key, *Sex);
			return false;
		}
		const double Value = Measure->ForPercentile(Percentile);
		if (!(Value > 0.0))
		{
			OutError = FString::Printf(
				TEXT("dataset value for '%s' p%d is not usable"),
				Binding.Key, Percentile);
			return false;
		}
		*Binding.Target = Value;
	}

	OutDimensions.Sex = Sex;
	OutDimensions.Percentile = Percentile;
	OutDimensions.DatasetId = Dataset.DatasetId;
	OutDimensions.bResolved = true;
	return true;
}

} // namespace NexaOccupant
