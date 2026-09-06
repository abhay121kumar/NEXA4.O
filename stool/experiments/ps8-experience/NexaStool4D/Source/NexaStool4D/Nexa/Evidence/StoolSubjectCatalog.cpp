#include "Nexa/Evidence/StoolSubjectCatalog.h"

#include "Domain/StoolRecords.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"

namespace NexaEvidence
{

using NexaCore::ESubjectCategory;
using NexaCore::FSubjectHandle;

void FStoolSubjectCatalog::Add(const FString& Id, const FString& Name,
                               const TArray<FString>& Terms,
                               const FString& WhatItIs,
                               ESubjectCategory Category,
                               const FString& PartOf,
                               const TArray<FString>& EvidenceIds,
                               const FString& Provenance, bool bClickable)
{
	FSubjectHandle Handle;
	Handle.SubjectId = Id;
	Handle.HumanName = Name;
	Handle.HumanTerms = Terms;
	Handle.WhatItIs = WhatItIs;
	Handle.Category = Category;
	Handle.PartOfSubjectId = PartOf;
	Handle.EvidenceIds = EvidenceIds;
	Handle.ProvenanceNote = Provenance;
	Handle.bClickable = bClickable;
	List.Add(Handle);
}

void FStoolSubjectCatalog::Build(
	const NexaDomain::FEvidencePackage* Package,
	const NexaOccupant::FWorkContext* Context,
	const NexaOccupant::FAnthropometryDataset* Anthropometry)
{
	List.Reset();
	bBuilt = true;

	// ---- the VERIFIED article: the only geometry calculations use ----
	if (Package)
	{
		const FString Provenance = FString::Printf(
			TEXT("custody-verified article v%s, definition hash %s..."),
			*Package->Baseline.ArticleVersion,
			*Package->Baseline.DefinitionSha256.Left(12));

		Add(TEXT("base"), TEXT("the base"),
		    { TEXT("base"), TEXT("foot"), TEXT("feet of the stool"),
		      TEXT("legs"), TEXT("leg"), TEXT("star"), TEXT("bottom") },
		    TEXT("the star-shaped foot the whole stool stands on; its "
		         "reach is what resists tipping"),
		    ESubjectCategory::VerifiedGeometry, FString(),
		    { TEXT("EV-SUPPORT-RADIUS") }, Provenance, true);

		Add(TEXT("column"), TEXT("the column"),
		    { TEXT("column"), TEXT("post"), TEXT("stem"), TEXT("pillar"),
		      TEXT("shaft"), TEXT("middle"), TEXT("gas lift") },
		    TEXT("the upright between the base and the seat; it carries "
		         "the load down to the base"),
		    ESubjectCategory::VerifiedGeometry, FString(), {}, Provenance,
		    true);

		Add(TEXT("seat"), TEXT("the seat"),
		    { TEXT("seat"), TEXT("top"), TEXT("pan"), TEXT("saddle"),
		      TEXT("where you sit"), TEXT("sitting surface") },
		    TEXT("the surface a person sits on; its height above the floor "
		         "decides whether their feet reach"),
		    ESubjectCategory::VerifiedGeometry, FString(),
		    { TEXT("EV-SEAT-HEIGHT"), TEXT("EV-SEAT-RADIUS") },
		    Provenance, true);

		Add(TEXT("floor_contact_plane"), TEXT("the floor"),
		    { TEXT("floor"), TEXT("ground"), TEXT("plane") },
		    TEXT("the flat level floor the stool is assumed to stand on; "
		         "an assumption, not a measurement of your room"),
		    ESubjectCategory::DeclaredContext, FString(),
		    { TEXT("EV-FRICTION") },
		    TEXT("declared assumption inside the frozen article boundary"),
		    true);
	}

	// ---- the PRESENTATION shell: shown, never calculated with ---------
	// Every one of these is a real clickable shape in the view, and every
	// one of them would be mistaken for the article if NEXA did not say
	// what it is. That is the whole reason this catalogue has categories.
	const FString ShellNote =
		TEXT("presentation shell: aesthetic estimates only, excluded from "
		     "every stability, fit and load calculation");
	Add(TEXT("presentation_only.seat_upholstery"), TEXT("the seat cushion"),
	    { TEXT("cushion"), TEXT("upholstery"), TEXT("padding"),
	      TEXT("fabric"), TEXT("cover") },
	    TEXT("the padding drawn over the verified seat disc"),
	    ESubjectCategory::PresentationOnly, TEXT("seat"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.backrest"), TEXT("the backrest"),
	    { TEXT("backrest"), TEXT("back rest"), TEXT("back"),
	      TEXT("orange part"), TEXT("back support") },
	    TEXT("the curved back shape; it is NOT part of the verified "
	         "article and no calculation includes it"),
	    ESubjectCategory::PresentationOnly, TEXT("seat"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.back_support"), TEXT("the back support arm"),
	    { TEXT("support arm"), TEXT("arm"), TEXT("bracket") },
	    TEXT("the arm that visually carries the backrest"),
	    ESubjectCategory::PresentationOnly, TEXT("seat"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.lift_sleeve"), TEXT("the lift sleeve"),
	    { TEXT("sleeve"), TEXT("cylinder cover"), TEXT("gas cylinder") },
	    TEXT("the cover drawn around the column"),
	    ESubjectCategory::PresentationOnly, TEXT("column"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.lift_chrome"), TEXT("the chrome collar"),
	    { TEXT("chrome"), TEXT("collar"), TEXT("ring on the column") },
	    TEXT("a decorative band on the column"),
	    ESubjectCategory::PresentationOnly, TEXT("column"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.footrest"), TEXT("the drawn footrest"),
	    { TEXT("footrest"), TEXT("foot rest") },
	    TEXT("a footrest shape drawn on the column. Careful: this is NOT "
	         "the declared footring the fit calculation uses - that one is "
	         "the dashed ring on the floor"),
	    ESubjectCategory::PresentationOnly, TEXT("column"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.base_dome"), TEXT("the base cap"),
	    { TEXT("dome"), TEXT("cap"), TEXT("hub") },
	    TEXT("the cap drawn over the centre of the base"),
	    ESubjectCategory::PresentationOnly, TEXT("base"), {}, ShellNote,
	    true);
	Add(TEXT("presentation_only.studio_backdrop"), TEXT("the backdrop"),
	    { TEXT("backdrop"), TEXT("wall"), TEXT("background"),
	      TEXT("room") },
	    TEXT("the studio wall behind the stool, so the shapes read "
	         "clearly"),
	    ESubjectCategory::PresentationOnly, FString(), {}, ShellNote, true);

	// ---- the DECLARED context: told to NEXA, drawn as guides ----------
	if (Context && Context->bFootringDeclared)
	{
		Add(TEXT("declared.footring"), TEXT("the footring"),
		    { TEXT("footring"), TEXT("foot ring"), TEXT("ring"),
		      TEXT("dashed ring"), TEXT("dashed circle") },
		    TEXT("the ring the smallest user's feet could rest on, drawn "
		         "dashed on the floor at its declared height"),
		    ESubjectCategory::DeclaredContext, FString(),
		    { TEXT("EV-FOOTRING-HEIGHT") },
		    TEXT("declared workstation context, with provenance"), false);
	}
	if (Context && Context->bDeclared)
	{
		Add(TEXT("declared.bench"), TEXT("the workbench"),
		    { TEXT("bench"), TEXT("workbench"), TEXT("desk"),
		      TEXT("work surface"), TEXT("table") },
		    TEXT("the work surface the person works at; it is a declared "
		         "height, not a measured one, and it is not drawn"),
		    ESubjectCategory::DeclaredContext, FString(),
		    { TEXT("EV-BENCH-HEIGHT"), TEXT("EV-WORK-DISTANCE") },
		    TEXT("declared workstation context, with provenance"), false);
	}

	// ---- the ANALYTICAL overlays: results, not objects ----------------
	Add(TEXT("overlay.force_arrow"), TEXT("the force arrow"),
	    { TEXT("arrow"), TEXT("green arrow"), TEXT("force"),
	      TEXT("load arrow") },
	    TEXT("where the load is pressing and how hard, at the moment "
	         "shown on the timeline"),
	    ESubjectCategory::AnalyticalOverlay, FString(), {},
	    TEXT("computed from the frozen load cases"), false);
	Add(TEXT("overlay.stability_ring"), TEXT("the stability boundary"),
	    { TEXT("yellow ring"), TEXT("boundary"), TEXT("stability ring"),
	      TEXT("tipping line") },
	    TEXT("the line the combined weight must stay inside; cross it and "
	         "the stool tips"),
	    ESubjectCategory::AnalyticalOverlay, FString(),
	    { TEXT("EV-SUPPORT-RADIUS"), TEXT("EV-MARGIN-THRESHOLD") },
	    TEXT("computed from the verified support geometry"), false);
	Add(TEXT("overlay.article_com"), TEXT("the stool's centre of mass"),
	    { TEXT("cyan dot"), TEXT("blue dot"), TEXT("centre of mass"),
	      TEXT("center of mass"), TEXT("com") },
	    TEXT("where the stool's own weight acts, with nobody on it"),
	    ESubjectCategory::AnalyticalOverlay, FString(), {},
	    TEXT("computed from the verified mass properties"), false);
	Add(TEXT("overlay.combined_com"), TEXT("the combined centre of mass"),
	    { TEXT("magenta dot"), TEXT("pink dot"), TEXT("combined centre") },
	    TEXT("where the weight of the stool AND the person acts together - "
	         "this is the one that decides tipping"),
	    ESubjectCategory::AnalyticalOverlay, FString(), {},
	    TEXT("computed from the verified mass properties and the modelled "
	         "person"), false);
	Add(TEXT("overlay.stability_rose"), TEXT("the stability rose"),
	    { TEXT("rose"), TEXT("violet curve"), TEXT("purple curve"),
	      TEXT("petal") },
	    TEXT("how much tipping resistance there is in every direction; the "
	         "orange spur points at the weakest one"),
	    ESubjectCategory::AnalyticalOverlay, FString(), {},
	    TEXT("computed per direction from the verified geometry"), false);

	// ---- the PERSON: a dataset, not a drawing -------------------------
	if (Anthropometry && Anthropometry->bLoaded)
	{
		const FString PersonNote = FString::Printf(
			TEXT("body sizes from dataset %s; the shapes are simple "
			     "cylinders, the DIMENSIONS are real percentile figures"),
			*Anthropometry->DatasetId);
		Add(TEXT("occupant"), TEXT("the person on the stool"),
		    { TEXT("person"), TEXT("human"), TEXT("body"), TEXT("she"),
		      TEXT("he"), TEXT("user"), TEXT("operator"), TEXT("figure"),
		      TEXT("occupant"), TEXT("man"), TEXT("woman") },
		    TEXT("the person currently seated, modelled from measured "
		         "percentile body dimensions"),
		    ESubjectCategory::Person, FString(),
		    { TEXT("EV-SMALLEST-KNEE-HEIGHT"),
		      TEXT("EV-SMALLEST-ELBOW-REST"), TEXT("EV-LARGEST-WEIGHT") },
		    PersonNote, false);
		Add(TEXT("occupant.legs"), TEXT("the person's lower legs"),
		    { TEXT("legs of the person"), TEXT("lower leg"),
		      TEXT("shin"), TEXT("red legs"), TEXT("her legs") },
		    TEXT("the lower legs. When they are drawn RED it means the "
		         "feet reach nothing - no floor, no footring"),
		    ESubjectCategory::Person, TEXT("occupant"),
		    { TEXT("EV-SMALLEST-KNEE-HEIGHT") }, PersonNote, false);
		Add(TEXT("occupant.arms"), TEXT("the person's arms"),
		    { TEXT("arms"), TEXT("elbow"), TEXT("hand"), TEXT("hands") },
		    TEXT("the arms reaching toward the work surface; the elbow "
		         "height against the bench is what decides comfort"),
		    ESubjectCategory::Person, TEXT("occupant"),
		    { TEXT("EV-SMALLEST-ELBOW-REST"), TEXT("EV-BENCH-HEIGHT") },
		    PersonNote, false);
	}
}

} // namespace NexaEvidence
