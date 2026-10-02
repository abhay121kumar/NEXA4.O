// Slate panel: the whole NEXA Studio interface.
//
// The world is the hero. Everything here floats over it, and only what the person needs right now is on screen:
//
//   the top bar          who this is, whether it is live, and the window controls
//   the left card        what NEXA is doing right now — only while it is creating something
//   the right card       what the person has selected — only when something is selected
//   the tool rail        select, pan, orbit, zoom, measure
//   the command bar      the one box you talk to; the primary interaction in the product
//   the timeline         time as a first-class dimension, bottom left
//   the mode buttons     Real View / Explode / Timeline, bottom right
//   the footer           a quiet line of status, never a dashboard
//
// The parts explorer is not permanently visible. It opens from "Explore parts" on the object card and closes again,
// so the interface never becomes a technical sidebar.
//
// This file draws and nothing else. Every question is asked of the projection subsystem and every change goes back
// through it; no world state is held here. Simple words by default; the "..." on the object card reveals the
// engineering detail, and only when asked.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Animation/CurveSequence.h"
#include "Widgets/Views/SListView.h"

class UNexaProjectionSubsystem;
class ANexaCameraPawn;
class SEditableTextBox;

struct FNexaHierarchyRow { uint64 Entity = 0; int32 Depth = 0; FString Label; };
struct FNexaListRow { FString Label; uint64 Entity = 0; };

/** What the person is pointing at the world with. Measure has no capability behind it and is shown unavailable. */
enum class ENexaTool : uint8 { Select, Pan, Orbit, Zoom, Measure };

#include "NexaWorldSurface.h"

/** Which way the world is being looked at. One of these is always active. */
enum class ENexaMode : uint8 { RealView, Explode, Timeline };

/** The seven plain-language steps of creation, mapped from the nine real synthesis stages. */
enum class ENexaStep : uint8 { Understanding, Planning, Assemblies, Components, Materials, Behaviour, Finalizing };

class SNexaStudioPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaStudioPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UNexaProjectionSubsystem>, Subsystem)
		SLATE_ARGUMENT(TWeakObjectPtr<ANexaCameraPawn>, Camera)
		/** Pick whatever is under this screen position: the controller owns the trace. */
		SLATE_EVENT(FNexaPickAt, OnPick)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	// The surface the player controller uses. Unchanged from the previous interface on purpose.
	void RefreshHierarchy();
	void RefreshDetails();
	void RefreshInventory();
	void RefreshHistory();
	void FocusInstructionBox();
	bool IsTyping() const;
	/** Which tool the rail has active, so the controller can route a left-drag to it. */
	ENexaTool ActiveTool() const { return Tool; }
	/** A sentence typed into the command bar and sent, exactly as a person does it (the conversation harness, C1-W5-QA),
	 *  so the reply line shows NEXA's answer to that sentence. False when NEXA refused it. */
	bool SendAsTyped(const FString& Words, FString& OutReply);

private:
	// ---- the regions
	TSharedRef<SWidget> BuildTopBar();
	TSharedRef<SWidget> BuildCreationCard();
	TSharedRef<SWidget> BuildObjectCard();
	TSharedRef<SWidget> BuildToolRail();
	TSharedRef<SWidget> BuildCommandBar();
	TSharedRef<SWidget> BuildTimeline();
	TSharedRef<SWidget> BuildModeButtons();
	TSharedRef<SWidget> BuildFooter();
	TSharedRef<SWidget> BuildPartsDrawer();
	TSharedRef<SWidget> BuildConceptCard();

	// ---- shared pieces, so every surface in the interface is made the same way
	TSharedRef<SWidget> Surface(TSharedRef<SWidget> Body, float Radius = 14.f);
	TSharedRef<SWidget> StepRow(ENexaStep Step, const FString& Label);
	TSharedRef<SWidget> FactRow(int32 Which);
	TSharedRef<SWidget> CardAction(const FString& Glyph, const FString& Label, TFunction<void()> Fn);
	TSharedRef<SWidget> ToolButton(ENexaTool Tool, const FString& Glyph, const FString& Label, bool bAvailable);
	TSharedRef<SWidget> ModeButton(ENexaMode Mode, const FString& Glyph, const FString& Label);
	TSharedRef<SWidget> DrawerCard(const FString& Heading, TSharedRef<SWidget> Body, bool bFill = false);
	TSharedRef<SWidget> QuietAction(const FString& Label, const FString& Explanation, TFunction<void()> Fn);

	// ---- rows in the parts drawer
	TSharedRef<ITableRow> MakeRow(TSharedPtr<FNexaHierarchyRow> Item, const TSharedRef<STableViewBase>& Owner);
	TSharedRef<ITableRow> MakeListRow(TSharedPtr<FNexaListRow> Item, const TSharedRef<STableViewBase>& Owner);
	void OnRowSelected(TSharedPtr<FNexaHierarchyRow> Item, ESelectInfo::Type Info);
	void OnFoundSelected(TSharedPtr<FNexaListRow> Item, ESelectInfo::Type Info);
	void OnSearchChanged(const FText& Text);

	// ---- what the person does
	void OnInstruction(const FText& Text, ETextCommit::Type Commit);
	void Submit();
	void ShowHowItWorks();
	void ExploreParts();
	void AskToChange(const FString& Sentence);
	void ChooseTool(ENexaTool Tool);
	void ChooseMode(ENexaMode Mode);
	void FrameSelected();

	// ---- what the interface reads back
	int32 CurrentStepIndex() const;
	mutable int32 LastPassStep = -1;   // the pass a repair belongs to
	mutable int32 StructuringPassesSeen = 0;   // 1 while the parts nest, 2 once they connect (see CurrentStepIndex)
	mutable FString LastStructuringNote;       // the note of the structure pass being timed
	// The stopwatch beside every step (owner rule 2026-09-27): seconds so far against what the step usually takes on
	// this machine, and how long since the model last answered - so a person can see time moving and nothing stuck.
	FText StepTimeLabel(int32 Index) const;
	FText WorkingLine() const;
	static float ExpectedSecondsFor(int32 Index);
	double RunStartedAt = 0.0, StepStartedAt = 0.0, NowSeconds = 0.0, LastNoteChangeAt = 0.0;
	int32 StepTimed = -1;
	TArray<double> StepSeconds;
	FString LastNoteSeen;
	bool bConceptRefreshWhenIdle = false;   // sizes on the concept rows are read after the building settles             // -1 when nothing is being created
	FText CreationTitle() const;
	FText SelectedName() const;
	FText SelectedSentence() const;
	FText SelectedFact(int32 Which) const;
	FText SelectedFactKey(int32 Which) const;
	FText TimeLabel() const;
	FText DurationLabel() const;
	FText PlayGlyph() const;
	FText LiveLabel() const;
	FText StatusLabel() const;
	FText WorldLabel() const;
	float GetTimelineValue() const;
	void OnTimelineChanged(float V);
	EVisibility CreationVisibility() const;
	EVisibility ObjectVisibility() const;
	EVisibility DrawerVisibility() const;
	EVisibility FoundVisibility() const;
	EVisibility TechnicalVisibility() const;
	EVisibility TimelineVisibility() const;
	EVisibility ConceptVisibility() const;
	FText ConceptTitle() const;
	FText ConceptVerdict() const;
	void RefreshConcept();
	// ---- the conversation (owner ruling 2026-10-02): one column above the box you type in, holding every line said
	//      and answered this session, newest at the bottom. NEXA's questions are lines in it (C1-W3-FE), each with the
	//      sentence that settles it as a button that sends it. Nothing NEXA says is shown anywhere else, so no size of
	//      screen can hide it.
	struct FNexaLine { bool bYou = false; bool bRefusal = false; FString Text; FString Example; FString SettlesAsk; };
	TArray<FNexaLine> Lines;
	TSharedPtr<SVerticalBox> ThreadBox;
	TSharedPtr<class SScrollBox> ThreadScroll;
	TSharedRef<SWidget> BuildConversation();
	void AddLine(FNexaLine Line);
	void Acknowledge();                      // the outcome of a build, said once in the conversation
	EVisibility ThreadVisibility() const;
	int32 ScrollToEndTicks = 0;              // a new line's height is known a tick later than it is added: scroll again then
	float TimelineSliderWidth() const;       // fits the room between the conversation and the view buttons
	FString LastAcknowledged;
	bool bConceptOpen = false;               // what NEXA understood, part by part: shown when asked for, not by default
	void RefreshQuestions();                 // new open questions become lines; read from the subsystem's list when it changes
	void UseExample(const FString& Words);   // an offered sentence, sent as if typed
	FString QuestionsShown;

	TWeakObjectPtr<UNexaProjectionSubsystem> Subsystem;
	TWeakObjectPtr<ANexaCameraPawn> Camera;

	TArray<TSharedPtr<FNexaHierarchyRow>> Rows;
	TArray<TSharedPtr<FNexaListRow>> Found, Kinds, History;
	TArray<TSharedPtr<FNexaHierarchyRow>> ConceptRows;   // the validated hierarchy, as a tree
	TArray<TSharedPtr<FNexaListRow>> ConceptNotes;         // connections, cycle, sizes, unknowns
	TSharedPtr<SListView<TSharedPtr<FNexaHierarchyRow>>> ConceptList;
	TSharedPtr<SListView<TSharedPtr<FNexaListRow>>> ConceptNoteList;
	int32 ConceptShownForParts = -1;
	TSharedPtr<SListView<TSharedPtr<FNexaHierarchyRow>>> List;
	TSharedPtr<SListView<TSharedPtr<FNexaListRow>>> FoundList, KindList, HistoryList;
	TSharedPtr<SEditableTextBox> SearchBox, InstructionBox;
	TSharedPtr<class STextBlock> Details;

	FString Reply;
	FString Facts[4], FactKeys[4];      // the object card's key/value rows, refreshed with the selection
	FString Sentence;                   // the plain-language description of the selection
	bool bReplyIsARefusal = false;
	bool bWasUnderstanding = false;   // to see the run finish
	bool bStepsDone = false;          // the steps stay up, all ticked, with the acknowledgement, until the next sentence
	bool bStepsOpen = false;          // after a run the steps fold to their title, so the conversation has the column; "Steps" opens them
	bool bTechnical = false;
	bool bDrawerOpen = false;
	ENexaTool Tool = ENexaTool::Select;
	ENexaMode Mode = ENexaMode::RealView;
	float ExplodeValue = 0.f;
	mutable double LastCreationSeen = 0.0;
	mutable bool bReportedSize = false;
	TSharedPtr<class SBox> ObjectCardBox;
	FCurveSequence CardArrival;
	uint64 LastSelected = 0;      // keeps the creation card up briefly after the last stage lands
};
