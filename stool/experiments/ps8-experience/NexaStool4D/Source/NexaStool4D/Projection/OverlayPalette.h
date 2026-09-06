// L2 Projection - the overlay colour palette, in ONE place.
//
// Why this file exists: the render check finds the evidence overlays by
// COLOUR. It counts green pixels to locate the force arrow, yellow for the
// stability ring, cyan for the article centre of mass and magenta for the
// combined one. Those four colour bands are therefore RESERVED - they are
// the measuring instrument.
//
// When the occupant and stability-rose overlays were first added they used
// a green curve, a yellow-orange highlight and a light-blue polygon. The
// render check immediately failed: it counted the rose's green as force
// arrow outside its predicted region, and the ring count jumped from 2361
// to 15929 pixels. Nothing was wrong with the stool - the new drawing had
// contaminated the instrument reading the stool.
//
// So every NEW overlay colour must fall outside all four reserved bands,
// and NexaStool4D.Projection.OverlayPaletteIsDisjoint proves it, using the
// same four predicates the Python render check uses. Add a colour here and
// the test tells you if it collides.

#pragma once

#include "CoreMinimal.h"

namespace NexaProjection
{
	// ---- RESERVED: the evidence overlays the render check measures ----
	inline const FColor EvidenceArrowColor = FColor::Green;
	inline const FColor EvidenceRingColor = FColor::Yellow;
	inline const FColor EvidenceArticleComColor = FColor::Cyan;
	inline const FColor EvidenceCombinedComColor = FColor::Magenta;

	// ---- the occupant and stability layers: all must be disjoint -----
	inline const FColor OccupantBodyColor = FColor(235, 235, 245);
	inline const FColor OccupantUnsupportedColor = FColor(255, 90, 80);
	inline const FColor OccupantWeightCentreColor = FColor(255, 120, 200);
	inline const FColor RoseNormalColor = FColor(140, 140, 255);
	inline const FColor RoseBetweenLegsColor = FColor(255, 150, 255);
	inline const FColor RoseNegativeColor = FColor(255, 80, 80);
	inline const FColor SupportPolygonColor = FColor(170, 170, 200);
	inline const FColor WeakestDirectionColor = FColor(255, 100, 60);
	inline const FColor DeclaredContextColor = FColor(180, 180, 200);
	// a VERIFIED-BUT-NOT-YET-BASELINE change shown in the scene (owner
	// correction 5: the proposal must be inspectable before acceptance).
	// Salmon: fails all four render-check predicates by construction.
	inline const FColor ProposedChangeColor = FColor(255, 175, 145);

	// The render check's four predicates, reproduced EXACTLY so the guard
	// test measures what the instrument measures. If render_check_v11.py
	// changes these thresholds, these must change with it.
	bool RenderCheckIsGreen(const FColor& Color);
	bool RenderCheckIsYellow(const FColor& Color);
	bool RenderCheckIsCyan(const FColor& Color);
	bool RenderCheckIsMagenta(const FColor& Color);

	// every non-reserved overlay colour, for the guard test to sweep
	const TArray<TPair<FString, FColor>>& NonReservedOverlayColors();
}
