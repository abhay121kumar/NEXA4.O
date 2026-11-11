// Slate panel: the whole NEXA Studio interface.
//
// The world is the hero. Everything here floats over it, and only what the person needs right now is on screen:
//
//   the top bar          who this is, whether it is live, and the window controls
//   the one card         on the left, with tabs, as a browser has (owner, 2026-10-02: "only one card, and in it
//                        multiple tabs, like Chrome"): Conversation, Steps, Understood, Part, Parts. Each tab is one of
//                        the cards that used to float on their own; nothing in them was removed. The card is stretched
//                        by its right edge (wider) and its top edge (taller); the box you type in is at its foot.
//   the tool rail        select, pan, orbit, zoom, measure
//   the timeline         time as a first-class dimension, between the card and the mode buttons
//   the mode buttons     Real View / Inside / Timeline, bottom right
//   the footer           a quiet line of status, never a dashboard
//
// A tab appears once it has something to show. Clicking a part in the world opens the Part tab; a model run opens
// Steps and its answer brings back Conversation; a sentence sent always shows Conversation, where the reply is.
//
// This file draws and nothing else. Every question is asked of the projection subsystem and every change goes back
// through it; no world state is held here. Simple words by default; the "..." on the object card reveals the
// engineering detail, and only when asked.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Containers/Ticker.h"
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
enum class ENexaMode : uint8 { RealView, Inside, Timeline };   // Inside (2026-10-27): the envelope as glass where it hides the rooms, the services
                                                              // flowing; Explode left 2026-10-28 (the owner: it showed nothing a person can use)

/** The seven plain-language steps of creation, mapped from the nine real synthesis stages. */
enum class ENexaStep : uint8 { Understanding, Planning, Assemblies, Components, Materials, Behaviour, Finalizing };

/** The tabs of the one card, in the order they are drawn. */
enum class ENexaTab : uint8 { Conversation, Steps, Understood, Part, Parts };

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
	virtual ~SNexaStudioPanel();
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	// The surface the player controller uses. Unchanged from the previous interface on purpose.
	void RefreshHierarchy();
	void RefreshDetails();
	void RefreshInventory();
	void RefreshHistory();
	void FocusInstructionBox();
	bool IsTyping() const;
	/** What is typed in the sentence box now, not yet sent (the typing check of 2026-10-23 reads it). */
	FString InstructionText() const;
	/** Which tool the rail has active, so the controller can route a left-drag to it. */
	ENexaTool ActiveTool() const { return Tool; }
	/** A sentence typed into the command bar and sent, exactly as a person does it (the conversation harness, C1-W5-QA),
	 *  so the reply line shows NEXA's answer to that sentence. False when NEXA refused it. */
	bool SendAsTyped(const FString& Words, FString& OutReply);
	/** A control pressed by name through its own handler ("realview", "inside", "timeline", "play", "pause", "scrub:0.5",
	 *  "takeback", "putback"), for the picture harness; returns the state after it, for the log (2026-10-31). */
	FString PressControl(const FString& Name);
	/** The name the card shows at the top right ("House - sketch, still working"), for the harness's log beside a picture. */
	FString CardLabel() const { return WorldLabel().ToString(); }
	/** What the timeline strip reads, "time | stage | duration", for the harness's log beside a picture (2026-11-07). */
	FString TimelineWords() const;
	/** The share of the view's width the left column takes, so the camera frames the thing in the rest of it. */
	float LeftColumnFraction() const;
	/** The share a card open on the right takes. Every card is a tab of the one card on the left now, so it is 0. */
	float RightCardFraction() const;
	/** The person clicked a part in the world: its tab opens. */
	void ShowPartTab();
	/** Open a tab by its place (0 Conversation .. 4 Parts) if it has something to show; the picture harness uses it. */
	void ShowTab(int32 Index);
	/** Where a mode button is on the screen now (absolute, pixels), for the run report's control click (the game mode
	 *  presses Inside and reads the view back); false before the button is laid out. */
	bool ModeButtonCentre(ENexaMode Mode, FVector2D& OutCentre) const;
	/** The rooms named on screen in the last frame drawn, and their names (2026-11-04), for the harness's log beside a picture. */
	int32 RoomTagsShown() const;
	FString RoomTagNames() const;

private:
	// ---- the look of a building (2026-11-04, the owner's request: NEXA-3's room tags, its times of day, a floor at a time)
	TSharedRef<SWidget> BuildTimeChips();     // in the top bar, outdoors: Morning, Afternoon, Evening, Night, Day passing
	TSharedRef<SWidget> BuildFloorChooser();  // beside the tool rail, while looking inside a building of two storeys or more
	void RefreshTimeChips();                  // the chips, built again when the times of day change (read from the look file)
	void RefreshFloorChooser();               // the floors, built again when the storeys drawn change
	TSharedPtr<SHorizontalBox> TimeChipsBox;
	TSharedPtr<SVerticalBox> FloorBox;
	FString TimeChipsFor, FloorsFor;          // what the buttons were last built for
	TSharedPtr<class SNexaRoomTags> RoomTagsLayer;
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
	void FrameEverything();   // the camera steps back (or in) to show every piece, from the angle the person chose

	// ---- what the interface reads back
	/** The mode button lit: the view on screen, which a sentence ("show inside", "real view") or an open proposal changes
	 *  without a click (2026-10-30: "Real View" stayed lit while the inside was shown); the timeline while it is chosen. */
	ENexaMode ShownMode() const;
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
	// The stopwatch is kept on the engine's clock, every frame, drawn or not (2026-10-22): a minimised window is not
	// drawn, its widgets are not ticked, and every step the model went through meanwhile was charged to the step it was
	// on when the window went away. UpdateStopwatch runs from Tick and from this core ticker; bStopwatchSawRun is its own
	// "was a run going", so the two callers never reset each other.
	void UpdateStopwatch(double Now);
	bool OnStopwatchTick(float DeltaSeconds);
	FTSTicker::FDelegateHandle StopwatchTicker;
	bool bStopwatchSawRun = false;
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
	FText StageLabel() const;   // N9: the construction stage at the current time
	FText DurationLabel() const;
	bool ThinkingWithNothingToPlay() const;   // 2026-11-07: the strip says NEXA is thinking, not 0.00 s
	FText PlayGlyph() const;
	FText LiveLabel() const;
	FText StatusLabel() const;
	FText WorldLabel() const;
	float GetTimelineValue() const;
	void OnTimelineChanged(float V);
	EVisibility FoundVisibility() const;
	EVisibility TechnicalVisibility() const;
	EVisibility TimelineVisibility() const;
	FText ConceptTitle() const;
	FText ConceptVerdict() const;
	void RefreshConcept();
	// ---- the conversation (owner ruling 2026-10-02): one column above the box you type in, holding every line said
	//      and answered this session, newest at the bottom. NEXA's questions are lines in it (C1-W3-FE), each with the
	//      sentence that settles it as a button that sends it. Nothing NEXA says is shown anywhere else, so no size of
	//      screen can hide it.
	struct FNexaLine { bool bYou = false; bool bRefusal = false; FString Text; FString Example; FString SettlesAsk; uint64 HomeHash = 0; };   // HomeHash: the home an offered sentence was made for
	TArray<FNexaLine> Lines;
	bool IsLiveOffer(int32 Index) const;     // the newest offered sentence, while the home is as it was when offered
	TSharedPtr<SVerticalBox> ThreadBox;
	TSharedPtr<class SScrollBox> ThreadScroll;
	TSharedRef<SWidget> BuildCard();         // the one card, its tabs and the box you type in at its foot
	TSharedRef<SWidget> BuildThread();       // the Conversation tab
	TSharedRef<SWidget> TabButton(ENexaTab Tab, const FString& Label, const FString& Tip);
	bool TabAvailable(ENexaTab Tab) const;   // a tab is drawn once it has something to show
	ENexaTab ShownTab() const;               // the active tab, or Conversation when the active one has nothing now
	EVisibility CardVisibility() const;      // the card is drawn once anything has been said or made
	float CardHeightNow() const;             // the height asked for by dragging, within the room there is
	void AddLine(FNexaLine Line);
	void Acknowledge();                      // the outcome of a build, said once in the conversation
	int32 ScrollToEndTicks = 0;              // a new line's height is known a tick later than it is added: scroll again then
	float TimelineSliderWidth() const;       // fits the room between the conversation and the view buttons
	float TimelineRoom() const;              // that room, measured from the view buttons' own width
	TSharedPtr<class SBox> ModeButtonsBox;
	TMap<ENexaMode, TSharedPtr<SWidget>> ModeButtonWidgets;   // each mode's button, for ModeButtonCentre
	FString LastAcknowledged;
	ENexaTab ActiveTab = ENexaTab::Conversation;
	ENexaTab TabBeforePart = ENexaTab::Conversation;   // where the card goes back to when the selection goes
	void RefreshQuestions();                 // new open questions become lines; read from the subsystem's list when it changes
	void UseExample(const FString& Words);   // an offered sentence, sent as if typed
	FString QuestionsShown;
	// ---- every tab can be read whole (owner, 2026-10-02): the card is stretched by its right edge and its top edge, the
	//      text size is set with A- and A+, "Full view" stretches the card as large as the window allows (and back), and
	//      the whole conversation can be copied or saved to a file, so nothing said is ever cut off by the size of a card
	float TextScale = 1.0f;
	float ConversationWidth = 440.f;         // the card's width (the name it had as the conversation column's)
	float CardHeight = 100000.f;             // as tall as there is room for, until the top edge is dragged
	bool bThreadFull = false;                // "Full view": the card stretched as large as the window allows
	float WidthBeforeFull = 440.f, HeightBeforeFull = 100000.f;
	FSlateFontInfo ScaledFont(int32 Size, bool bBold = false) const;
	void ScaleText(float By);
	FString ConversationText() const;        // every line said this session, in order, as plain text
	void CopyConversation();
	void SaveConversation();
	float LeftColumnRight() const;           // where the left column ends, for the timeline's room
	TSharedRef<SWidget> SmallButton(TFunction<FText()> Label, const FString& Tip, TFunction<void()> Fn);
	TSharedPtr<class SScrollBox> ObjectScroll;
	TSharedPtr<SVerticalBox> ConceptBox, ConceptNoteBox;   // the parts card's rows: plain text, so no two lists can overlap

	TWeakObjectPtr<UNexaProjectionSubsystem> Subsystem;
	TWeakObjectPtr<ANexaCameraPawn> Camera;

	TArray<TSharedPtr<FNexaHierarchyRow>> Rows;
	TArray<TSharedPtr<FNexaListRow>> Found, Kinds, History;
	TArray<TSharedPtr<FNexaHierarchyRow>> ConceptRows;   // the validated hierarchy, as a tree
	TArray<TSharedPtr<FNexaListRow>> ConceptNotes;         // connections, cycle, sizes, unknowns
	int32 ConceptShownForParts = -1;
	int32 ConceptShownForStamp = -1;   // the Studio's ShownStamp() the card's rows were last read for (N8)
	TSharedPtr<SListView<TSharedPtr<FNexaHierarchyRow>>> List;
	TSharedPtr<SListView<TSharedPtr<FNexaListRow>>> FoundList, KindList, HistoryList;
	TSharedPtr<SEditableTextBox> SearchBox, InstructionBox;
	TSharedPtr<class STextBlock> Details;

	FString Reply;
	FString Facts[4], FactKeys[4];      // the object card's key/value rows, refreshed with the selection
	FString Sentence;                   // the plain-language description of the selection
	bool bReplyIsARefusal = false;
	bool bWasUnderstanding = false;   // to see the run finish
	bool bStepsDone = false;          // the last run finished with an answer: every step ticked, until the next run
	bool bAcknowledgePending = false; // the run's reply is owed, and waits until the pieces stand (said once, of what stands)
	bool bStepsStopped = false;       // the last run ended with no answer: the steps it reached ticked, the one it stopped at marked
	int32 StoppedAtStep = -1;
	bool bStepsOpen = false;          // after a run the steps fold to their title, so the conversation has the column; "Steps" opens them
	bool bTechnical = false;
	ENexaTool Tool = ENexaTool::Select;
	ENexaMode Mode = ENexaMode::RealView;
	mutable bool bReportedSize = false;
	TSharedPtr<class SBox> ObjectCardBox;
	FCurveSequence CardArrival;
	uint64 LastSelected = 0;      // keeps the creation card up briefly after the last stage lands
};
