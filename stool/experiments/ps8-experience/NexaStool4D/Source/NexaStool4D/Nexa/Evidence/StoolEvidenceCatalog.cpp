#include "Nexa/Evidence/StoolEvidenceCatalog.h"

#include "Domain/StoolRecords.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"

namespace NexaEvidence
{

using NexaCore::EEvidenceStanding;
using NexaCore::FEvidenceHandle;

void FStoolEvidenceCatalog::Add(const FString& Id, const FString& Name,
                                const TArray<FString>& Terms,
                                const FString& Unit,
                                EEvidenceStanding Standing, double Value,
                                const FString& SourceNote)
{
	FEvidenceHandle Handle;
	Handle.EvidenceId = Id;
	Handle.HumanName = Name;
	Handle.HumanTerms = Terms;
	Handle.Unit = Unit;
	Handle.Standing = Standing;
	Handle.bNumeric = true;
	Handle.Value = Value;
	Handle.SourceNote = SourceNote;
	HandleList.Add(Handle);
}

void FStoolEvidenceCatalog::AddAbsent(const FString& Id, const FString& Name,
                                      const TArray<FString>& Terms,
                                      const FString& Unit,
                                      const FString& WhyAbsent)
{
	FEvidenceHandle Handle;
	Handle.EvidenceId = Id;
	Handle.HumanName = Name;
	Handle.HumanTerms = Terms;
	Handle.Unit = Unit;
	Handle.Standing = EEvidenceStanding::Absent;
	Handle.bNumeric = true;
	Handle.SourceNote = WhyAbsent;
	HandleList.Add(Handle);
}

void FStoolEvidenceCatalog::Build(
	const NexaDomain::FEvidencePackage* Package,
	const NexaOccupant::FWorkContext* Context,
	const NexaOccupant::FAnthropometryDataset* Anthropometry)
{
	HandleList.Reset();
	Notes.Reset();

	// ---- VERIFIED: the frozen article ------------------------------
	if (Package)
	{
		const NexaDomain::FArticleRecord& Article = Package->Baseline;
		// the vocabulary is the CATALOGUE's job, not the interpreter's:
		// every ordinary way a person names this quantity belongs here
		Add(TEXT("EV-SEAT-HEIGHT"), TEXT("seat height"),
		    { TEXT("seat height"), TEXT("seat"), TEXT("sit height"),
		      TEXT("high"), TEXT("height of the seat"),
		      TEXT("how high"), TEXT("seat top"), TEXT("tall"),
		      TEXT("seat level"), TEXT("how tall is the seat"),
		      TEXT("sitting height"), TEXT("perch height"),
		      // the owner said "stool height" meaning this quantity (the
		      // column sets it) - live failure 2026-09-03
		      TEXT("stool height"), TEXT("overall height"),
		      TEXT("column height"), TEXT("height of the stool") },
		    TEXT("m"), EEvidenceStanding::Verified, Article.SeatTopZ,
		    FString::Printf(
			    TEXT("custody-verified article v%s, hash %s..."),
			    *Article.ArticleVersion,
			    *Article.DefinitionSha256.Left(12)));

		Add(TEXT("EV-SUPPORT-RADIUS"), TEXT("base support radius"),
		    { TEXT("base"), TEXT("support radius"), TEXT("footprint"),
		      TEXT("legs"), TEXT("leg"), TEXT("foot print"),
		      TEXT("how wide"), TEXT("spread"), TEXT("base radius"),
		      TEXT("base width"), TEXT("base size"), TEXT("star"),
		      TEXT("reach of the base"), TEXT("how far the legs reach"),
		      TEXT("stance") },
		    TEXT("m"), EEvidenceStanding::Verified, Article.SupportRadius,
		    TEXT("custody-verified article geometry"));

		for (const NexaDomain::FComponentRecord& Component
		     : Article.Components)
		{
			if (Component.Name.Equals(TEXT("seat"),
			                          ESearchCase::CaseSensitive))
			{
				Add(TEXT("EV-SEAT-RADIUS"), TEXT("seat radius"),
				    { TEXT("seat radius"), TEXT("seat size"),
				      TEXT("seat width"), TEXT("seat depth"),
				      TEXT("seat diameter"), TEXT("cushion"),
				      TEXT("how wide is the seat"), TEXT("pan size"),
				      TEXT("how big is the seat") },
				    TEXT("m"), EEvidenceStanding::Verified, Component.Radius,
				    TEXT("custody-verified component record"));
			}
		}

		Add(TEXT("EV-MARGIN-THRESHOLD"), TEXT("stability margin threshold"),
		    { TEXT("stability"), TEXT("tip"), TEXT("tipping"),
		      TEXT("stable"), TEXT("margin"), TEXT("safety"),
		      TEXT("threshold"), TEXT("limit"), TEXT("minimum margin"),
		      TEXT("safety margin"), TEXT("how much margin"),
		      TEXT("allowed margin") },
		    TEXT("N.m"), EEvidenceStanding::Verified,
		    Package->MarginThresholdNm,
		    TEXT("frozen contract threshold"));

		if (Package->StabilityAnchors.Num() > 0)
		{
			// the worst frozen margin: the number stability arguments turn on
			double Worst = Package->StabilityAnchors[0].MarginNm;
			FString WorstId = Package->StabilityAnchors[0].Id;
			for (const NexaDomain::FScenarioAnchor& Anchor
			     : Package->StabilityAnchors)
			{
				if (Anchor.MarginNm < Worst)
				{
					Worst = Anchor.MarginNm;
					WorstId = Anchor.Id;
				}
			}
			Add(TEXT("EV-WORST-MARGIN"),
			    TEXT("worst frozen stability margin"),
			    { TEXT("stability margin"), TEXT("worst case"),
			      TEXT("tip over"), TEXT("worst margin"),
			      TEXT("how close to tipping"), TEXT("actual margin"),
			      TEXT("real margin"), TEXT("how stable is it"),
			      TEXT("is it stable") },
			    TEXT("N.m"), EEvidenceStanding::Verified, Worst,
			    FString::Printf(TEXT("frozen anchor for scenario %s"),
			                    *WorstId));
		}
		Notes.Add(TEXT("article geometry and stability anchors: VERIFIED"));
	}
	else
	{
		AddAbsent(TEXT("EV-SEAT-HEIGHT"), TEXT("seat height"),
		          { TEXT("seat height"), TEXT("seat") }, TEXT("m"),
		          TEXT("the verified evidence package did not load"));
		Notes.Add(TEXT("article: ABSENT - custody refused or not loaded"));
	}

	// ---- DECLARED: the workstation context -------------------------
	if (Context && Context->bDeclared)
	{
		Add(TEXT("EV-BENCH-HEIGHT"), TEXT("bench height"),
		    { TEXT("bench"), TEXT("worktop"), TEXT("work surface"),
		      TEXT("table"), TEXT("desk"), TEXT("counter"),
		      TEXT("bench height"), TEXT("table height"),
		      TEXT("worktop height"), TEXT("counter height"),
		      TEXT("how high is the bench") },
		    TEXT("m"), EEvidenceStanding::Declared, Context->BenchHeightM,
		    FString::Printf(TEXT("declared, not measured: %s"),
		                    *Context->Provenance.Left(80)));

		Add(TEXT("EV-WORK-DISTANCE"), TEXT("distance to the work"),
		    { TEXT("reach"), TEXT("distance to the work"), TEXT("far"),
		      TEXT("away"), TEXT("how far"), TEXT("work distance"),
		      TEXT("how far away"), TEXT("distance") },
		    TEXT("m"), EEvidenceStanding::Declared, Context->WorkDistanceM,
		    TEXT("declared workstation context"));
	}
	else
	{
		AddAbsent(TEXT("EV-BENCH-HEIGHT"), TEXT("bench height"),
		          { TEXT("bench"), TEXT("worktop"), TEXT("work surface"),
		            TEXT("table"), TEXT("desk") },
		          TEXT("m"),
		          TEXT("no workstation context has been declared"));
	}

	if (Context && Context->bFootringDeclared)
	{
		FEvidenceHandle Footring;
		Footring.EvidenceId = TEXT("EV-FOOTRING-HEIGHT");
		Footring.HumanName = TEXT("footring height");
		Footring.HumanTerms = { TEXT("footring"), TEXT("foot ring"),
		                        TEXT("footring height"),
		                        TEXT("ring height"),
		                        TEXT("how high is the footring"),
		                        TEXT("foot support"), TEXT("rest"),
		                        TEXT("footrest"), TEXT("foot rest"),
		                        TEXT("feet") };
		Footring.Unit = TEXT("m");
		Footring.Standing = EEvidenceStanding::Declared;
		Footring.bNumeric = true;
		Footring.Value = Context->FootringHeightM;
		// A footring is adjustable in a way the article is not: setting it is
		// CONFIGURE_EXISTING, not a modification. The core needs to know that
		// distinction exists; only this file knows which things have it.
		Footring.bAdjustable = true;
		Footring.AdjustableMin = 0.05;
		Footring.AdjustableMax = FMath::Max(0.05, Context->FootringHeightM
			+ 0.25);
		Footring.SourceNote = TEXT("declared workstation context; the ring "
		                           "position is adjustable without changing "
		                           "the article");
		HandleList.Add(Footring);
	}
	else
	{
		AddAbsent(TEXT("EV-FOOTRING-HEIGHT"), TEXT("footring height"),
		          { TEXT("footring"), TEXT("foot ring"), TEXT("footrest"),
		            TEXT("foot rest") },
		          TEXT("m"), TEXT("no footring has been declared"));
	}

	// ---- VERIFIED-SOURCE: the population --------------------------
	if (Anthropometry && Anthropometry->bLoaded)
	{
		NexaOccupant::FBodyDimensions Small;
		FString Error;
		if (NexaOccupant::ResolveDimensions(*Anthropometry, TEXT("female"), 5,
		                                    Small, Error))
		{
			Add(TEXT("EV-SMALLEST-KNEE-HEIGHT"),
			    TEXT("smallest user's knee-to-floor height"),
			    { TEXT("shorter person"), TEXT("short person"),
			      TEXT("smaller person"), TEXT("smallest"),
			      TEXT("shorter"), TEXT("small user"), TEXT("her"),
			      TEXT("knee height"), TEXT("knee to floor"),
			      TEXT("popliteal"), TEXT("lower leg length"),
			      TEXT("leg length"), TEXT("how long are her legs"),
			      TEXT("shin") },
			    TEXT("m"), EEvidenceStanding::Verified,
			    Small.PoplitealHeightM,
			    FString::Printf(
				    TEXT("5th-percentile female, dataset %s, recomputed "
				         "from raw subject rows"), *Anthropometry->DatasetId));

			Add(TEXT("EV-SMALLEST-ELBOW-REST"),
			    TEXT("smallest user's elbow height above the seat"),
			    { TEXT("elbow"), TEXT("shoulders"), TEXT("wrist"),
			      TEXT("elbow height"), TEXT("elbow rest"),
			      TEXT("arm height"), TEXT("forearm") },
			    TEXT("m"), EEvidenceStanding::Verified,
			    Small.ElbowRestHeightM,
			    TEXT("5th-percentile female, sourced dataset"));
		}
		NexaOccupant::FBodyDimensions Large;
		if (NexaOccupant::ResolveDimensions(*Anthropometry, TEXT("male"), 95,
		                                    Large, Error))
		{
			// The owner asked "what is the weight of human seating in the
			// chair?" and this handle could not be matched, because the
			// plain words for it were missing from its own vocabulary.
			// Naming a quantity is the catalogue's job, and this is what
			// that job looks like done properly.
			Add(TEXT("EV-LARGEST-WEIGHT"),
			    TEXT("largest user's body mass"),
			    { TEXT("heavier person"), TEXT("heavy"), TEXT("largest"),
			      TEXT("taller person"), TEXT("bigger person"),
			      TEXT("weight"), TEXT("mass"), TEXT("body weight"),
			      TEXT("body mass"), TEXT("how heavy"), TEXT("kilos"),
			      TEXT("kg"), TEXT("weigh"), TEXT("weighs"),
			      TEXT("human weight"), TEXT("person weight"),
			      TEXT("weight of the person"),
			      TEXT("weight of human") },
			    TEXT("kg"), EEvidenceStanding::Verified, Large.WeightKg,
			    TEXT("95th-percentile male, sourced dataset"));
		}
		Notes.Add(FString::Printf(
			TEXT("population: %s (%s)"), *Anthropometry->DatasetId,
			*Anthropometry->PopulationCaveat.Left(60)));
	}
	else
	{
		AddAbsent(TEXT("EV-SMALLEST-KNEE-HEIGHT"),
		          TEXT("smallest user's knee-to-floor height"),
		          { TEXT("shorter person"), TEXT("short person"),
		            TEXT("smaller person"), TEXT("shorter") },
		          TEXT("m"),
		          TEXT("no sourced body-dimension dataset is loaded, so "
		               "nothing can be said about any person"));
	}

	// ---- genuinely ABSENT, and named so ---------------------------
	// Recorded deliberately: these are the facts most likely to decide a
	// question about this stool, and none of them is available. Naming them
	// is what lets NEXA reach an INFORMATION_REQUEST or a HOLD honestly
	// instead of guessing.
	AddAbsent(TEXT("EV-SEAT-TRAVEL"), TEXT("seat height adjustment range"),
	          { TEXT("adjust"), TEXT("adjustable"), TEXT("raise"),
	            TEXT("lower"), TEXT("gas lift"), TEXT("travel"),
	            TEXT("adjustment"), TEXT("adjustment range"),
	            TEXT("height range"), TEXT("can it go up"),
	            TEXT("does it adjust"), TEXT("up and down"),
	            TEXT("stroke") },
	          TEXT("m"),
	          TEXT("the verified article declares ONE seat height; no "
	               "adjustment range has been declared, so it is unknown "
	               "whether this stool adjusts at all"));

	AddAbsent(TEXT("EV-FRICTION"), TEXT("floor friction coefficient"),
	          { TEXT("slip"), TEXT("slide"), TEXT("sliding"),
	            TEXT("friction"), TEXT("floor"), TEXT("slippery"),
	            TEXT("grip"), TEXT("mu"), TEXT("coefficient"),
	            TEXT("will it slide"), TEXT("does it slip") },
	          TEXT(""),
	          TEXT("mu was never supplied; every stability statement in this "
	               "project is conditional on a no-sliding assumption"));

	bBuilt = true;
}

FString FStoolEvidenceCatalog::DomainDescription() const
{
	int32 Verified = 0;
	int32 Declared = 0;
	int32 Absent = 0;
	for (const FEvidenceHandle& Handle : HandleList)
	{
		switch (Handle.Standing)
		{
		case EEvidenceStanding::Verified: ++Verified; break;
		case EEvidenceStanding::Declared: ++Declared; break;
		case EEvidenceStanding::Absent:   ++Absent;   break;
		default: break;
		}
	}
	return FString::Printf(
		TEXT("one work stool and its workstation - %d verified quantities, "
		     "%d declared, %d I know I am missing"),
		Verified, Declared, Absent);
}

} // namespace NexaEvidence
