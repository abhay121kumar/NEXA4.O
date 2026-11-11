// nexa::dialogue — the one conversation NEXA holds about a thing, for every front end (the owner's ruling of 2026-11-06:
// "brain should be one").
//
// Until 2026-11-06 the Studio (NexaProjectionSubsystem.cpp) and the CLI (nexa converse) each decided on their own, in
// their own order, what a sentence means in the state the conversation is in - a proposal open, a question pending, an
// assumption just made, a design approved - and each called the backend's functions (propose, approve, amend, change by
// difference, take back, compose the outcome) from its own copy of that flow. Mistake 4 (22 Oct: one rule fixed in the
// CLI, not the Studio) and mistake 118 (30 Oct: a day of Studio changes never run in the engine while the CLI passed)
// are what two copies cost. This class holds the state and the flow ONCE.
//
// Step 1 (2026-11-06, 16:35) moved the CLI's flow here and proved `nexa converse` unchanged by its records. Step 2 made
// the Studio the second consumer: the flow here is now the Studio's (the one the owner uses and the in-engine journeys
// judge), read in the Studio's order, with its wording; where the CLI's untested wording differed, the CLI follows.
//
// A sentence is read in two halves, because a front end reads some words itself between them (a kind word, a request to
// play the build or to look inside, the selected part's name for "it"):
//
//   open(understanding)   a design: planned, admitted and PROPOSED (built on "approve"), or built at once when every
//                         proposal is approved as made (a test, a scripted run); not admitted: not built, with NEXA's
//                         questions open, and the next sentences answer them
//   read(sentence)        the first half: "explain", a bare "why", approve / reject, a "yes" to what NEXA offered or
//                         assumed, a phrase taught or the instruction inside a longer sentence. Handled, or the sentence
//                         to go on with (`continue_from`, with how it was read)
//   change(sentence)      the second half: take back / put back, an appearance, "what would change if", what NEXA
//                         assumed last, the question it asked last, the amendment - proposed, or applied as a difference
//                         (built whole when it cannot be), where it is built, a question answered. `unread` when the rules
//                         did not read it: the front end's other readers go next, then the local model (askedTheModel /
//                         modelAnswered), else refuse()
//   frontEnd(...)         a turn the front end answered itself, composed as every other turn is (the outcome contract)
//   acknowledgement()     the first design's reply, composed anew from what stands
//
// Threads: no locks, no waiting, nothing shared; whoever owns it uses it on one thread (the Studio: the game thread,
// where the world is written; the CLI: its one thread). The local model is never called from here: the front end asks
// it where it likes (a worker thread in the Studio, the same thread in the CLI) and brings the reading back. The world
// is reached only through IRevisionWorld and the few callbacks in Services (clear it for a whole build, keep and bring
// back a snapshot when a whole build stops part-way, the world's own undo for a thing with no design).
#pragma once

#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "nexa/application/ask_decider.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/brief_programme.hpp"
#include "nexa/application/brief_reply.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/place.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/learning/training.hpp"
#include "nexa/revision/bill_of_materials.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/revision/proposal.hpp"
#include "nexa/revision/revision_world.hpp"
#include "nexa/revision/what_would_change.hpp"

namespace nexa::dialogue {

using nexa::application::UnderstandingResult;
using nexa::foundation::Json;

/**
 * What the process running the conversation provides from outside it (its composition root): the CLI and the Studio
 * each fill this once, with what they already had.
 */
struct Services {
  /** How this process plans an understanding at a revision number (knowledge looked up by the request's anchor, then
   *  planned with completion): the Studio and the CLI each have their own, and the change path takes it as a function. */
  std::function<nexa::revision::Planner(const UnderstandingResult&)> planner_for;
  /** The rates a design is priced with; null or unloaded: nothing can be priced, and every estimate says so. */
  const nexa::revision::RateBook* rates = nullptr;
  /** The stores' prices, the official norms and wages a finished house's price list is made from (2026-11-08, the owner:
   *  "which ever store give better deal"); null or unloaded: the reply stays the account it was. */
  const nexa::revision::PriceBook* prices = nullptr;
  /** The words a brief is read with, and the places it may name (checkpoint E); null: no brief part, no place read. */
  const nexa::application::brief::Vocabulary* vocabulary = nullptr;
  const nexa::application::brief::LearnedWords* learned_words = nullptr;
  /** A local model for words the rules do not read (N8 step 5): set up on this machine and allowed in this run. The
   *  front end asks it (askedTheModel / modelAnswered); empty: NEXA says no model is available here. */
  std::function<bool()> model_available;
  /** Where this machine keeps what NEXA learns: the learned ask decider's parameters, the taught phrases, the learning
   *  record and the outcome ledger's folder are found from it (the CLI: the executable's folder; the Studio: the project's). */
  std::filesystem::path exe_dir;
  /** Who writes the outcome ledger ("cli", "studio", "studio-test") and where (empty: logs/outcomes under the repository). */
  std::string ledger_label = "cli";
  std::filesystem::path ledger_dir;
  /** Where an example written to the learning record says it came from ("nexa converse <stamp>", "studio <stamp>"). */
  std::function<std::string()> learning_source;
  /** A test's adds and taught phrases are not a person's: nothing is written or read on this machine. */
  bool learning_off = false;
  /** How the person makes a reading the model offered: "say it" in a terminal, "click it" where there is a button. */
  std::string offer_how = "say it";
  /** A whole build replaces what stands: the world is emptied first (the Studio: a new kernel and no actors; the CLI: an
   *  empty world). Called with why ("understood", "approved", "restored"). */
  std::function<void(const std::string& reason)> clear_world;
  /** What stands, kept before an approved whole design is built, and brought back whole when that build stops part-way.
   *  Either empty: nothing is brought back (the world is emptied). */
  std::function<std::string()> world_snapshot;
  std::function<void(const std::string& snapshot)> world_restore;
  /** The world's own undo and redo, for a thing with no design (a template world): true when something moved. */
  std::function<bool()> world_undo, world_redo;
  /** The stop switch of the request in flight, when there is one (the Studio): planning, admission and a change stop at it. */
  std::function<nexa::foundation::CancellationTokenPtr()> cancel;
};

/** What the front end does with the drawing of an open proposal after a turn. */
enum class Overlay { Keep, Clear, Redraw };

/** One turn of the conversation, as data: what the front end shows and keeps. */
struct Turn {
  std::size_t number = 0;              // 0: the opening (the first design); 1, 2, ...: each sentence said
  std::string said;                    // the sentence as typed (without NEXA's name, without the quotes around it)
  std::vector<std::string> notes;      // said before the reply, in order: how the sentence was read when not as said
  bool applied = false;                // the thing changed (built, changed, taken back, put back): the contract's word
  bool ok = true;                      // not a refusal (the front end shows a refusal in red)
  std::string reply;                   // what the person is told
  std::uint64_t hash = 0;              // the world's content after the turn
  std::size_t pieces = 0;              // what stands after the turn
  nexa::revision::OutcomeContract::Result result = nexa::revision::OutcomeContract::Result::Nothing;
  Json record;                         // the turn's record (what was said, applied or not, the reply, the hash, the outcome, ...)
  // Keys the record of the turn BEFORE this one gains. A slip of the CLI's code until 2026-11-06, kept as it was so that
  // the CLI's records stay the same: an applied add's decision ("decided") was written to the last record pushed, before
  // this turn's own record existed. To be put on its own turn when the owner approves that change.
  Json previous_record = Json::object();
  bool failed = false;                 // open(): the design could not be planned, admitted, proposed or built; `reply` says why
  // read(): the first half did not settle it: go on with `continue_from` (the sentence NEXA offered, a taught phrase's
  // meaning, the instruction inside a longer sentence, or the sentence itself) and `read_note` ("Taking that as ...")
  bool handled = true;
  std::string continue_from, read_note;
  // change(): the rules did not read it. The front end's other readers go next (a change to a thing with no design, a
  // thing to make); a sentence about the thing goes to the local model (askedTheModel), else refuse()
  bool unread = false;
  std::string offered;                 // the sentence NEXA offers now (a button; "yes" takes it); empty: none
  std::string select_part;             // a question about a part was answered: its id, for the front end to select it
  std::vector<std::string> explanation;   // an applied change, line by line (the front end's history)
  bool world_changed = false;          // the world's content moved: the front end redraws its views, saves, rests the clock
  bool design_rebuilt = false;         // the world was emptied and built whole (the selection is found again by name)
  Overlay overlay = Overlay::Keep;     // what to do with the drawing of the open proposal
};

/** A question NEXA asks after a refused build, with a sentence that settles it (the question card). */
struct OpenQuestionShown { std::string ask, example; bool answerable = false; };

class Dialogue {
 public:
  using Revisions = nexa::revision::Revisions;
  using Kind = nexa::revision::OutcomeContract::Result;
  using Proposal = nexa::revision::Proposal;
  using ProposalWord = nexa::revision::ProposalWord;

  /** `world`: where the thing is built and changed, and taken back and put back through its own log. `approveEvery`: every
   *  proposal is approved as it is made - the first design built at once and every change as said (a test, a scripted run
   *  about the change path; NEXA_APPROVE_EVERY_PROPOSAL=1 in the CLI, SetApproveEveryProposal in the Studio). */
  Dialogue(nexa::revision::IRevisionWorld& world, Services services, bool approveEvery)
      : world_(world), services_(std::move(services)), approveEvery_(approveEvery) {}

  void setApproveEvery(bool on) { approveEvery_ = on; }
  bool approvesEvery() const { return approveEvery_; }

  // ---------------------------------------------------------------- a design
  /** A design from `understood`: planned and admitted as a build is, then proposed (nothing built; "approve" builds it) -
   *  or, when every proposal is approved as made, built at once in an emptied world. Not admitted: nothing is built, the
   *  refusal and NEXA's questions stand, and the next sentences answer them. `fromKeptAnswers`: every answer the model gave
   *  was kept on this machine (said in the reply). `failed`: the CLI's word for "nothing stands"; the Studio reads
   *  acknowledgement() either way. */
  Turn open(UnderstandingResult understood, bool fromKeptAnswers = false) {
    Turn t; t.number = 0;
    u_ = std::move(understood); hasDesign_ = true;
    refusal_.clear(); questions_.clear(); lastBuildSeconds_ = u_.seconds_total; fromKeptAnswers_ = fromKeptAnswers;
    beginTurn();
    nexa::application::PlanOutcome outcome = plannerFor(u_)(u_.validated, ++revision_);
    lastSelection_ = outcome.construction;
    const nexa::application::ConstructionAdmission admission = nexa::application::admitConstruction(u_.validated, outcome, cancel(), nexa::application::AdmissionFor::Build);
    nexa::application::NexaApplication::recordSelection(u_, outcome);
    if (!admission.accepted) {
      // NEXA builds only what it can actually make: nothing is drawn, and the person is told what was understood, what is
      // missing and that nothing was built - as plain questions, each with a sentence that settles it
      refusal_ = admission.message();
      lastBuildEntities_ = 0; lastBuildAssumptions_.clear(); lastBuildLimitations_.clear(); lastBuildAssumed_ = Json::array();
      questions_.clear();
      for (const auto& q : nexa::application::openQuestions(u_.validated, outcome, admission)) questions_.push_back({q.ask, q.example, q.answerable_now});
      NEXA_LOG_INFO("Dialogue : not built - " + refusal_ + " (" + std::to_string(questions_.size()) + " question(s) open)");
      t.failed = true; t.result = Kind::NotBuilt; t.reply = refusal_; t.ok = false;
      return endOpen(t);
    }
    logFinalPlan(outcome);
    if (!outcome.ok) { t.failed = true; t.reply = "No plan: " + outcome.detail; t.ok = false; return endOpen(t); }
    loadLearned();
    if (!approveEvery_) {
      // the owner's ruling of 2026-10-30, 20:30 (checkpoint C): NEXA does not construct or replace the active design until the
      // person approves it - the first one too. The final answer is a PROPOSAL: built apart from the world for its checks,
      // priced, drawn by the front end as a draft; the world stays as it stood (nothing, or the approved house)
      const nexa::revision::ProposeOutcome made = nexa::revision::proposeDesign(u_.validated.graph.source_prompt, u_, outcome, admission, revisions_, worldHash(),
                                                                                nullptr, nullptr, nextProposalId_, rates(), estimateContextNow());
      if (made.result != nexa::revision::ProposeOutcome::Result::Proposed) {
        refusal_ = made.reply;
        NEXA_LOG_INFO("Dialogue : refused - " + refusal_);
        t.failed = true; t.result = Kind::NotBuilt; t.reply = made.reply; t.ok = false;
        return endOpen(t);
      }
      ++nextProposalId_;
      open_ = made.proposal; forgetDraftHistory();
      lastProposalSeen_ = *open_; hasProposalSeen_ = true;
      const Proposal& p = *open_;
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " a whole design on " + nexa::revision::versionWords(p.base_version) + " - "
                    + std::to_string(p.trial ? p.trial->state.ids.size() : 0) + " pieces planned, built apart from the world; estimated "
                    + nexa::revision::moneyWords(p.after.total, p.after.currency) + (p.after.complete ? "" : " (preliminary)") + "; nothing built");
      // its contract, once, to the ledger; the front end asks for its words when the run has settled (acknowledgement)
      t.reply = acknowledgement();
      ledger().append(last_);
      t.result = Kind::Proposed; t.overlay = Overlay::Redraw;
      endOpen(t);
      t.record = Json{{"turn", 0}, {"say", u_.validated.graph.source_prompt}, {"applied", false}, {"reply", t.reply}, {"hash", std::to_string(t.hash)}, {"pieces", t.pieces}, {"outcome", last_.toJson()}, {"version", 0}};
      t.record["proposal"] = Json{{"id", p.id}, {"status", nexa::revision::name(p.status)}, {"base_version", p.base_version}, {"new_design", true},
                                  {"planned_pieces", p.trial ? p.trial->state.ids.size() : 0}, {"after", p.after.toJson()}};
      return t;
    }
    // every proposal approved as made: built at once, whole, in an emptied world, and made the active design
    replacing_ = true;
    if (services_.clear_world) services_.clear_world("understood");
    std::string stopped;
    const bool built = buildWhole(outcome.plan, stopped);
    replacing_ = false;
    if (!built) { t.failed = true; t.notes.push_back(stopped); t.reply = "NEXA could not build it."; t.ok = false; revisions_.forget(); return endOpen(t); }
    revisions_.forget();
    revisions_.start({std::string(), u_, outcome.plan, state_, {}, world_.newestTransaction()});
    hashAtRevision_.clear(); hashAtRevision_[0] = worldHash();
    takeBuildNotes(outcome, admission.notes);
    NEXA_LOG_INFO("Dialogue : built " + std::to_string(pieces()) + " pieces from the understanding of '" + u_.validated.graph.subject + "' (hash " + std::to_string(worldHash()) + ")");
    t.reply = acknowledgement();
    ledger().append(last_);
    t.result = Kind::Built; t.applied = true; t.world_changed = true; t.design_rebuilt = true;
    endOpen(t);
    t.record = Json{{"turn", 0}, {"say", "(built)"}, {"applied", true}, {"reply", t.reply}, {"hash", std::to_string(t.hash)}, {"pieces", t.pieces}, {"outcome", last_.toJson()}, {"version", revisions_.current().version}};
    const auto points = nexa::application::assumptionsOf(u_.validated.graph, outcome.plan.assumed, builtSizes());
    Json assumed = Json::array(); for (const auto& p : points) assumed.push_back(p.line());
    t.record["assumed"] = assumed;
    return t;
  }

  /** The rest of a milestone's answer (N10 step 4): the home that stands was built at the sizes milestone; the final answer
   *  (materials, the answered relation question) reaches it as the difference between the plan it was built from and the
   *  plan of the final answer. NEXA finishing its own answer, not something the person said: folded into the first
   *  revision, which keeps its version. `applied` false: the difference could not be applied; the front end builds whole. */
  Turn refine(const UnderstandingResult& final) {
    Turn t; t.number = turns_;
    if (!final.ok || revisions_.empty()) { t.ok = false; return t; }
    const std::uint64_t firstVersion = revisions_.current().version;
    Revisions refined = revisions_;
    UnderstandingResult amended = final;
    const nexa::revision::ChangeOutcome change = nexa::revision::changeByDiff("the rest of the answer", amended, ++revision_, plannerFor(amended), refined, world_, none_, cancel());
    if (!change.applied()) {
      --revision_;
      NEXA_LOG_WARNING("Dialogue : the rest of the answer could not be applied as a difference (" + change.message + ")" + (change.rolled_back ? "; what it had started was undone as one" : "") + "; the home is built again in full");
      t.ok = false; return t;
    }
    lastSelection_ = change.outcome.construction;
    u_ = amended; hasDesign_ = true;
    auto base = refined.current();
    base.sentence.clear(); base.transactions.clear(); base.log_top = world_.newestTransaction();
    base.version = firstVersion;
    revisions_.forget(); revisions_.start(base, true);
    hashAtRevision_.clear(); hashAtRevision_[0] = worldHash();
    takeBuildNotes(change.outcome, change.admission.notes);
    lastBuildSeconds_ = final.seconds_total;
    const nexa::creation::PlanDiff& d = change.regeneration.diff;
    NEXA_LOG_INFO("Dialogue : the rest of the answer applied as a difference - " + std::to_string(d.changed.size()) + " changed, " + std::to_string(d.added.size()) + " added, "
                  + std::to_string(d.removed.size()) + " removed, " + std::to_string(d.unchanged.size()) + " unchanged; " + std::to_string(lastBuildEntities_) + " pieces in all (hash " + std::to_string(worldHash()) + ")");
    int named = 0; for (const auto& p : final.validated.graph.parts) if (!p.material.empty()) ++named;
    const std::string materials = named == 0 ? std::string("the model named no material for any part, so the surfaces stay as NEXA chose them")
                                             : std::to_string(named) + " of " + std::to_string(final.validated.graph.parts.size()) + " parts now have the material the model named";
    t.reply = "The rest of the answer arrived: " + materials + ". " + change.words;
    t.ok = true; t.applied = true; t.world_changed = true; t.hash = worldHash(); t.pieces = pieces();
    return t;
  }

  // ---------------------------------------------------------------- a sentence, in two halves
  /** The first half of a sentence: settled here, or the sentence to go on with. `understanding`: a request is still being
   *  understood (the model works): a phrase is not read against a thing that is still coming. */
  Turn read(const std::string& words, bool understanding = false) {
    Turn t; t.number = ++turns_;
    beginTurn();
    std::string asked = trim(words);
    while (!asked.empty() && (asked[0] == '"' || asked[0] == '\'')) asked.erase(0, 1);
    // NEXA's own name at the start is how the person speaks to it, not part of what they ask (owner's run of 2026-10-23
    // 14:19: "nexa create ground floor house only" was refused as "a nexa create ground floor house")
    const std::string unaddressed = nexa::application::withoutAddress(asked);
    if (unaddressed != asked) { t.notes.push_back("(\"" + asked + "\" read without NEXA's name: \"" + unaddressed + "\")"); asked = unaddressed; }
    said_ = asked;
    // "explain", "I did not understand": the whole account of the last reply; nothing changes, nothing is recorded
    if (nexa::revision::asksForDetail(asked)) {
      const std::string whole = hasOutcome_ ? last_.explain() : nexa::revision::nothingToExplain();
      t.said = asked; t.reply = whole; t.ok = hasOutcome_; t.hash = worldHash(); t.pieces = pieces(); t.result = Kind::Explained;
      t.record = Json{{"turn", t.number}, {"say", asked}, {"applied", false}, {"reply", whole}, {"hash", std::to_string(t.hash)}, {"pieces", t.pieces}};
      turnOpen_ = false;
      return t;
    }
    // Only a bare "why" ("why?", "why not", "why is that", "why did you do that") asks about the last refusal. A question
    // that goes on to name what it asks about is read like any other, so the reader answers it from what was built (the
    // owner's run of 2026-10-23 22:55: "why you have added three different size of chimini ? ..." was answered "There is
    // nothing to explain: the last thing NEXA did was not a refusal.")
    if (bareWhy(asked)) {
      const std::string because = lastRefusalReply_.empty() ? std::string("There is nothing to explain: the last thing NEXA did was not a refusal.") : "Because: " + lastRefusalReply_;
      compose(t, Kind::Nothing, because, true, false);
      return t;
    }
    // a proposal is open (2026-10-30): "approve" (or yes) builds it, "reject" (or no) drops it, "approve over budget" builds
    // one past the person's budget; read before every other meaning of yes, so a yes answers what NEXA asked last
    if (proposalOpen() && !approveEvery_) {
      const ProposalWord word = nexa::revision::proposalWordOrAssent(asked);
      if (word != ProposalWord::None) { answerProposal(t, word); return t; }
    } else if (nexa::revision::proposalWord(asked) != ProposalWord::None) {
      compose(t, Kind::Refused, "There is no proposal to approve or reject right now. Say what to change, and NEXA prices it before anything is built.", false, false);
      return t;
    }
    // "yes", "ok", "do it" after NEXA offered a sentence takes that sentence, as the button does (the owner's run of
    // 2026-10-19 13:02: "yes" to "For example: add a chimini on the Roof" was answered "I do not know the word yes")
    if (isAssentWord(asked)) {
      // what NEXA assumed in the last change is the newest thing it said, so "yes" answers that first and keeps it (the
      // owner's process of 2026-10-22; found by P10_25: "yes" after "add 2 window at 2nd floor" was answered "There is nothing to say yes to right now")
      if (assumedLast_.open()) {
        assumedLast_ = {};
        compose(t, Kind::Answered, "Kept as NEXA made it.", false, false);
        return t;
      }
      if (offered_.empty()) {
        const std::string none = "There is nothing to say yes to right now. Say what to make or change.";
        lastRefusalReply_ = none;
        compose(t, Kind::Refused, none, false, false);
        return t;
      }
      const std::string taken = offered_;
      pending_ = {};   // the example answers the question whole; it is read as a sentence, not folded into one
      t.notes.push_back("(\"" + asked + "\" taken as \"" + taken + "\")");
      t.handled = false; t.continue_from = taken; t.read_note = "Taking that as \"" + taken + "\".";
      return t;
    }
    // 2026-10-19 (owner's run 18:51): a phrase being taught, a phrase taught before, or the instruction inside a longer
    // sentence - decided before anything is read. A teaching is recognised before "take back", so "take back means ...
    // undo" teaches and takes nothing back. On a draft too (2026-11-04: "add 1floor more" was typed on a draft, and the
    // readings that correct a slip ran only once a version stood): read against the draft's own understanding and sizes
    std::string toRead = asked, readNote;
    const bool onDraft = proposalOpen() && !approveEvery_;
    if (hasDesign_ && u_.ok && !understanding && (designStands() || onDraft) && asked.rfind("{", 0) != 0) {
      loadLearned();
      const nexa::application::BuiltSizes draftSizes = onDraft ? nexa::application::builtSizesOf(open_->plan) : builtSizes();
      const nexa::application::SentenceToRead r = nexa::application::sentenceToRead(onDraft ? open_->proposed.validated.graph : u_.validated.graph, asked, taught_, &draftSizes);
      if (r.teaching.is_teaching) {
        if (r.teaching.learned && !services_.learning_off && !nexa::application::AskDecider::recordingOff()) taught_.save(taughtFile_);
        NEXA_LOG_INFO("Dialogue : taught \"" + r.teaching.phrase + "\" -> \"" + r.teaching.meaning + "\" (" + (r.teaching.learned ? "kept" : "not kept") + ")");
        lastRefusalReply_ = r.teaching.learned ? std::string() : r.teaching.reply;
        const bool ok = r.teaching.learned || r.teaching.reply.rfind("NEXA already", 0) == 0;
        compose(t, Kind::Nothing, r.teaching.reply, ok, false);
        t.record["taught"] = Json{{"phrase", r.teaching.phrase}, {"meaning", r.teaching.meaning}, {"learned", r.teaching.learned}};
        return t;
      }
      if (r.sentence != asked) {
        toRead = r.sentence; readNote = r.note;
        t.notes.push_back("(\"" + asked + "\" " + r.note + ")");
      }
    }
    t.handled = false; t.continue_from = toRead; t.read_note = readNote;
    return t;
  }

  /** The second half: the sentence after the front end's own readers. `copiesNote`: " All 8 windows are one part, so they
   *  all change together." when the front end read the selected part's name for "it" (said under Requested). */
  Turn change(const std::string& words, const std::string& readNote = {}, const std::string& copiesNote = {}) {
    Turn t; t.number = turns_;
    if (!turnOpen_) { ++turns_; t.number = turns_; beginTurn(); said_ = trim(words); }
    readNote_ = readNote; copiesNote_ = copiesNote;
    std::string s = trim(words);
    auto isQuote = [](unsigned char c) { return c == '"' || c == '\''; };
    while (!s.empty() && isQuote(static_cast<unsigned char>(s.front()))) s.erase(0, 1);
    while (!s.empty() && isQuote(static_cast<unsigned char>(s.back()))) s.pop_back();
    s = trim(s);
    if (s.empty()) { compose(t, Kind::Refused, "Say what you would like made or changed.", false, true); return t; }
    offered_.clear();
    // only a thing NEXA understood is changed by its words: a template world's sentences are the front end's
    if (!hasDesign_ || !u_.ok) { t.unread = true; t.said = said_; t.continue_from = s; return t; }
    // "take that back" / "put that back" about the understood thing: the same as the Take back and Put back buttons
    // (N8 step 3) - the last sentence's whole change, and what NEXA understood before it; on a draft, its last edit
    if (designStands() || proposalOpen()) {
      const nexa::intent::ModificationIntent h = nexa::intent::ModificationInterpreter::read(s);
      if (h.understood && (h.verb == "undo" || h.verb == "redo")) { if (h.verb == "redo") redo(t); else undo(t); return t; }
    }
    // an appearance (2026-10-31): the finishes NEXA drew the thing with, named with their sources; a colour said of the draft
    if (answerAppearance(t, s)) return t;
    if (designStands()) {
      // "what would change if I make the first floor taller?": answered from a copy; nothing changes (step 4)
      if (const std::string asked = nexa::intent::hypotheticalChange(s); !asked.empty()) {
        const auto& now = revisions_.current();
        const nexa::revision::WhatWouldChange w = nexa::revision::whatWouldChange(asked, now.understanding, now.plan, builtSizes(), revision_ + 1, plannerFor(now.understanding), cancel());
        if (w.wouldApply()) offered_ = asked;   // the front end offers it as a button: one click makes the change
        compose(t, Kind::Answered, w.reply, true, true);
        if (w.wouldApply()) t.record["diff"] = Json{{"changed", w.diff.changed.size()}, {"added", w.diff.added.size()}, {"removed", w.diff.removed.size()}, {"unchanged", w.diff.unchanged.size()}};
        return t;
      }
    }
    // What NEXA assumed in the last change instead of asking (owner's process of 2026-10-22: never ask first - assume,
    // build, say why), changed by these words: "first floor, back" after "add 2 windows" takes that change back and makes
    // it again where they said; "yes" keeps it; anything else is a sentence of its own and the assumption stands
    if (assumedLast_.open()) {
      const nexa::application::PendingAsk was = assumedLast_;
      assumedLast_ = {};
      if (nexa::application::asking::isAssent(nexa::application::asking::wordsOf(nexa::application::asking::foldWords(s)))) {
        compose(t, Kind::Answered, "Kept as NEXA made it.", false, true);
        return t;
      }
      std::string found;
      const std::string again = nexa::application::answerAsk(was, s, &found);
      bool remake = false;
      if (!again.empty()) {
        // with proposals (2026-10-30) the choice was made in a proposal, not built: that proposal is replaced by one made
        // the way they said, on the design that stands; nothing built is taken back
        if (proposalOpen() && !approveEvery_) { open_->status = Proposal::Status::Rejected; t.overlay = Overlay::Clear; remake = true; }
        else {
          const nexa::application::RevisionMove back = nexa::application::undoRevision(revisions_, world_);
          if (back.moved()) { adoptCurrentRevision(); remake = true; }
        }
      }
      if (remake) {
        t.notes.push_back("(\"" + s + "\" read as \"" + again + "\" - " + found + " - instead of what NEXA assumed for \"" + was.sentence + "\")");
        s = again;
      }
    }
    // ASK-NOT-GUESS: NEXA asked which floor and which side; the person's next words are read as that answer first
    // ("first floor, back" -> "add 2 windows on the First Floor at the back"); words that answer nothing of it are a
    // sentence of their own and the question is dropped - one question at a time, never a stale one
    if (pending_.open()) {
      std::string found;
      const std::string completed = nexa::application::answerAsk(pending_, s, &found);
      const std::string askedFor = pending_.sentence;
      pending_ = {};
      // answered: the ask was right; dropped for another sentence: nothing is known of what the person wanted, no example
      for (auto& seen : adds_) if (seen.sentence == askedFor) { if (completed.empty()) seen.settled = true; else recordAdd(seen, nexa::application::Decision::Ask, "answered"); }
      if (!completed.empty()) { t.notes.push_back("(\"" + s + "\" read as \"" + completed + "\" - " + found + " - for \"" + askedFor + "\")"); s = completed; }
    }
    // with a proposal open (2026-10-30), the words change the PROPOSAL: its understanding is the one amended, from the sizes
    // it would build at; the design that stands is not touched
    const bool onProposal = proposalOpen() && !approveEvery_;
    nexa::knowledge::PhysicalGraph trial = onProposal ? open_->proposed.validated.graph : u_.validated.graph;
    const nexa::application::BuiltSizes sizes = onProposal ? nexa::application::builtSizesOf(open_->plan) : builtSizes();
    const nexa::application::Amendment a = nexa::application::amendUnderstanding(trial, s, &sizes);
    lastAmendment_ = a; hasAmendment_ = true;   // for the contract: what the sentence was read to mean
    // where it is built, answering NEXA's question (checkpoint E): words that name a listed place and ask for no change
    if (!a.applied && a.answer.empty() && !approveEvery_ && services_.vocabulary) {
      const nexa::application::place::PlaceRead where = nexa::application::place::placeIn(s, services_.vocabulary->places);
      if (!where.empty()) { hasAmendment_ = false; answerPlace(t, s, where); return t; }
    }
    // a question, or a part's name alone: answered from what NEXA knows; nothing changes, and the part asked about is
    // selected by the front end, so its card is beside the answer (2026-10-02: "there are six windows?" took a window away)
    if (!a.answer.empty()) {
      offered_ = a.suggestion;
      t.select_part = a.part_id;
      compose(t, Kind::Answered, a.answer, true, true);
      return t;
    }
    // the owner's requirement of 2026-10-30: a change is a priced PROPOSAL on the design that stands, drawn over it; nothing
    // is built until the person approves it (answerProposal builds it through changeByDiff)
    if (a.applied && !approveEvery_) { proposeFromAmended(t, s, a, trial); return t; }
    if (a.applied) { applyAsSaid(t, s, a, trial); return t; }
    // understood, refused for a reason the person should hear (which measure, no size known yet, which part) - unless the
    // sentence was simply not about the understanding, which the front end's other readers may still take. A sentence that
    // states a relation, adds or counts something, or says where a part is or what it is, is always about the understanding
    if (a.understood && (a.reply_is_final || !a.relation.empty() || (a.problem.find("nothing in the understanding is called") == std::string::npos
        && a.problem.find("changes how the thing is shown") == std::string::npos))) {
      offered_ = a.suggestion;   // "make the Roof flat" for "make the roop flat"; the front end offers it as a button
      if (a.has_reading) NEXA_LOG_INFO("Dialogue : " + std::string(nexa::application::name(a.decision.decision)) + " for \"" + s + "\" - " + a.decision.why);
      if (a.ask.open()) {
        pending_ = a.ask;
        if (a.has_reading) adds_.push_back({s, a.reading, a.decision.decision, false});
        NEXA_LOG_INFO("Dialogue : \"" + s + "\" needs " + a.ask.what() + "; offered \"" + a.ask.example + "\"");
      }
      compose(t, Kind::Refused, a.problem, false, true);
      if (!a.suggestion.empty()) t.record["offered"] = a.suggestion;
      if (a.ask.open()) t.record["asked"] = Json{{"needs", a.ask.what()}, {"example", a.ask.example}};
      if (a.has_reading) t.record["decided"] = Json{{"decision", nexa::application::name(a.decision.decision)}, {"ask_score", a.decision.ask_score}, {"from_model", a.decision.from_model}};
      return t;
    }
    t.unread = true; t.said = said_; t.continue_from = s;
    return t;
  }

  // ---------------------------------------------------------------- the sentence the rules did not read
  /** A sentence that asks for nothing and names nothing of the home holds nothing the model could find: said plainly, and
   *  the model is not started for it (owner's run of 2026-10-21: "good i am checking that how you respond"). */
  bool worthAskingTheModel(const std::string& s) {
    notForTheModel_.clear();
    if (!hasDesign_ || !u_.ok) return false;
    if (nexa::application::worthAskingTheModel(u_.validated.graph, s)) return true;
    notForTheModel_ = nexa::application::nothingToAskAbout(u_.validated.graph, s);
    return false;
  }
  const std::string& notForTheModel() const { return notForTheModel_; }
  /** The home is a sketch, not a built thing: questions are open, the build was refused, a preview stands, or no revision
   *  exists to change. Nothing can be changed by a sentence then, and the model is not asked. */
  bool homeIsASketch(bool previewOnScreen = false) const { return !questions_.empty() || !refusal_.empty() || previewOnScreen || revisions_.empty(); }
  /** Why a sentence the rules did not read was not handed to the model: the state of the home and what to do, never the one
   *  word NEXA did not know (owner rule 2026-10-02). */
  std::string whyNoReading(bool modelBusy, bool previewOnScreen) const {
    if (!notForTheModel_.empty() && !homeIsASketch(previewOnScreen)) return notForTheModel_;
    if (!questions_.empty())
      return "NEXA could not read that as a change, and the home is not built yet: " + std::to_string(questions_.size()) + " question" + (questions_.size() == 1 ? " is" : "s are")
             + " open above. Answer " + (questions_.size() == 1 ? "it" : "them") + " first.";
    if (!refusal_.empty()) return "NEXA could not read that as a change, and the home is not built yet: " + refusal_;
    if (previewOnScreen || revisions_.empty()) return "NEXA could not read that as a change, and the home is not built yet, so there is nothing to change.";
    if (modelBusy) return "NEXA does not know those words, and the local model is still busy with your last sentence. Give it a moment and say it again.";
    return "NEXA does not know those words, and the local model is not available here to ask what they mean. You can change a part's size or shape, add a part, or say where a part is.";
  }
  /** The local model is being asked what `s` means (by the front end, where it likes): the world as it stands now is
   *  remembered, so a reading of a home that has since changed is not offered. */
  void modelAsked(const std::string& s) {
    askedWords_ = s; askedOnHash_ = worldHash();
    NEXA_LOG_INFO("Dialogue : asking the local model what \"" + s + "\" means, in a closed form");
  }
  /** The reading comes later (a worker thread): this turn is answered as pending. */
  Turn askedTheModel(const std::string& s) {
    Turn t; t.number = turns_;
    modelAsked(s);
    compose(t, Kind::Pending, "NEXA does not know those words, so it is asking the local model what you meant. The answer comes here in a moment; nothing has changed.", true, true);
    return t;
  }
  /** The model's reading came back: checked by the rules on a copy and offered - never applied (step 5). A turn of its own
   *  when the sentence's turn was already answered as pending; else that turn's answer. */
  Turn modelAnswered(const nexa::application::ClosedReading& r) {
    Turn t;
    if (!turnOpen_) { ++turns_; beginTurn(); }
    t.number = turns_;
    said_ = askedWords_;
    NEXA_LOG_INFO("Dialogue : \"" + askedWords_ + "\" -> " + (r.ok ? r.sentence : "not read: " + r.why) + " (" + std::to_string(r.tokens) + " tokens)");
    if (!hasDesign_ || !u_.ok) {
      compose(t, Kind::Refused, "The local model's reading of \"" + askedWords_ + "\" came after the thing was gone. Nothing has changed.", false, false);
      return t;
    }
    // a reading of a home that has changed since it was asked is not offered: "take that back" for "ground flor" arrived
    // after "make roof flat" and would have taken that back (owner's run 2026-10-19 21:48); a reading that found nothing is
    // said as such, whatever changed meanwhile (owner's run of 2026-10-23 11:28)
    if (r.ok && worldHash() != askedOnHash_) {
      compose(t, Kind::Refused, "The local model's reading of \"" + askedWords_ + "\" came after the home had changed, so it is not offered. Say it again if you still want it.", false, false);
      return t;
    }
    const nexa::application::BuiltSizes built = builtSizes();
    const nexa::application::ReadingOffer offer = nexa::application::offerReading(askedWords_, r, u_.validated.graph, &built, services_.offer_how);
    offered_.clear();
    if (offer.offered) offered_ = offer.sentence;
    compose(t, Kind::Answered, offer.reply, !offer.refusal, false);
    t.record["model"] = Json{{"seconds", r.seconds}, {"tokens", r.tokens}, {"answer", r.raw}, {"reading", r.sentence}, {"offered", offer.offered}};
    return t;
  }
  /** A refusal the front end's readers settled on, composed as the contract. `said`: the sentence as typed. */
  Turn refuse(const std::string& said, const std::string& reply) { return frontEnd(said, Kind::Refused, reply, false); }
  /** A turn the front end answered itself (a kind word, a view, a thing a template makes, a request started): composed as
   *  every other turn is. `kind` Nothing with `ok`: what NEXA answered, verbatim. */
  Turn frontEnd(const std::string& said, Kind kind, const std::string& reply, bool ok, const std::string& readNote = {}) {
    Turn t;
    if (!turnOpen_) { ++turns_; beginTurn(); }
    t.number = turns_;
    if (!said.empty()) said_ = said;
    if (!readNote.empty()) readNote_ = readNote;
    compose(t, kind, reply, ok, true);
    return t;
  }

  /** The first design's reply (the outcome contract of the build, or of the whole design proposed), composed anew from what
   *  stands; the front end asks for it once the run has settled. */
  std::string acknowledgement() {
    if (!hasDesign_ || !u_.ok) return {};
    using R = Kind;
    nexa::revision::OutcomeInputs in;
    if (proposalOpen() && open_->new_design) {
      in.said = open_->said.empty() ? std::string() : open_->said.front();
      in.result = R::Proposed;
      fillDesignInputs(in, *open_);
      in.price_list = priceLinesFor(in);   // the account's Cost from the same store price list (2026-11-08)
      last_ = nexa::revision::composeOutcome(in); hasOutcome_ = true;
      const std::string list = priceListReply(in.plan);
      return list.empty() ? last_.reply() : list;
    }
    const std::string old = acknowledgementWords();
    if (old.empty()) return old;
    in.said = u_.validated.graph.source_prompt; in.old_reply = old;
    const bool built = refusal_.empty() && u_.construction_gate.passed && lastBuildEntities_ > 0;
    in.result = built ? R::Built : R::NotBuilt;
    in.graph = &u_.validated.graph; in.gate = &u_.construction_gate; in.assessment = &u_.validated.assessment;
    in.plan = &planApplied(); in.plan_before = in.plan;
    in.limitations = lastBuildLimitations_; in.notes = lastBuildNotes_;
    for (const auto& q : questions_) in.open_questions.push_back(q.ask);
    in.world = world_.view(); in.built = &stateApplied();
    in.after = fingerprintsNow(); in.built_sizes = builtSizes(); in.seconds = lastBuildSeconds_; in.from_kept_answers = fromKeptAnswers_; in.drawing = false;
    // G1 (2026-10-29): what the brief reader read that the request's own reader does not say, and what it could not read
    if (services_.vocabulary && services_.learned_words) {
      const nexa::application::brief::ReplyPart part = nexa::application::brief::replyPart(u_.validated.graph, *services_.vocabulary, *services_.learned_words);
      in.brief_lines = part.lines; in.brief_unread = part.unread; in.brief_site_m = part.site_m;
    }
    // what the design that was built costs, with the rates NEXA has, against the person's budget (2026-10-30)
    in.estimate_context = estimateContextNow();
    if (built) in.estimate = nexa::revision::estimateCost(*in.plan, rates(), in.estimate_context);
    in.design_version = designVersion();
    if (built) in.price_list = priceLinesFor(in);   // the account's Cost from the same store price list (2026-11-08)
    last_ = nexa::revision::composeOutcome(in); hasOutcome_ = true;
    const std::string list = built ? priceListReply(in.plan) : std::string();
    return list.empty() ? last_.reply() : list;
  }

  /**
   * The reply when a house is done, as the owner asked (2026-11-07: "key value pair only ... sofa - Rs5000 / 4window -
   * Rs10k"; 2026-11-08: "which ever store give better deal"): only "item - Rs amount" lines, each item bought where the
   * deal is best, then the labour, the total, the budget and what is left. The whole account it replaces stays on
   * "explain" (last_). Empty when no price book is loaded or the plan measured nothing: the account then stands.
   */
  std::string priceListReply(const nexa::planning::CreationPlan* plan) const {
    if (!plan || !services_.prices || !services_.prices->loaded()) return {};
    const nexa::revision::Bill bill = nexa::revision::billOf(plan->quantities, *services_.prices);
    if (!bill.available || bill.lines.empty()) return {};
    std::string words;
    for (const auto& line : nexa::revision::billLines(bill, *services_.prices, estimateContextNow().budget)) words += (words.empty() ? "" : "\n") + line;
    return words;
  }

  /** The Take back and Put back buttons: the same move as the words (N8 step 3), as a turn of their own. */
  Turn takeBack() { Turn t; ++turns_; t.number = turns_; beginTurn(); said_ = "take back"; undo(t); return t; }
  Turn putBack() { Turn t; ++turns_; t.number = turns_; beginTurn(); said_ = "put back"; redo(t); return t; }
  /** The front end read the sentence itself: what NEXA offered before is no longer on offer (as change() does). */
  void clearOffered() { offered_.clear(); }
  /** A refused milestone build leaves nothing on the card: the final answer decides (N10 step 4). */
  void forgetRefusal() { refusal_.clear(); questions_.clear(); }

  /** The conversation ended: an add that stood to the end is an example of acting (ASK-NOT-GUESS 4b). */
  void close() {
    for (auto& seen : adds_) if (!seen.settled && seen.decided == nexa::application::Decision::Act) recordAdd(seen, nexa::application::Decision::Act, "stood to the end");
  }

  /** The front end replaced the world itself (a template thing made, a preview of an answer still coming): nothing before
   *  it can be taken back through it, and a proposal priced on the design that is going can no longer be approved. */
  void worldReplaced() {
    if (replacing_) return;
    revisions_.forget(); hashAtRevision_.clear();
    if (open_ && open_->open()) open_->status = Proposal::Status::Stale;
  }
  /** A new request began (the model works on another thing): a proposal on the design on screen cannot be approved once
   *  a new thing is being made (2026-10-30). */
  void requestBegan() { if (open_ && open_->open()) open_->status = Proposal::Status::Stale; }
  /** Nothing is understood any more (the thing is gone). */
  void forgetDesign() { hasDesign_ = false; refusal_.clear(); questions_.clear(); }

  // ---------------------------------------------------------------- what stands
  bool hasDesign() const { return hasDesign_ && u_.ok; }
  const UnderstandingResult& understanding() const { return u_; }
  bool designStands() const { return !revisions_.empty(); }
  bool designApproved() const { return designStands(); }
  std::uint64_t designVersion() const { return revisions_.empty() ? 0 : revisions_.current().version; }
  const Revisions& revisions() const { return revisions_; }
  const Proposal* openProposal() const { return open_ ? &*open_ : nullptr; }
  bool proposalOpen() const { return open_ && open_->open(); }
  const nexa::revision::OutcomeContract& last() const { return last_; }
  bool hasOutcome() const { return hasOutcome_; }
  const std::string& refusal() const { return refusal_; }
  const std::vector<OpenQuestionShown>& openQuestions() const { return questions_; }
  bool pendingQuestion() const { return pending_.open(); }
  bool pendingAssumption() const { return assumedLast_.open(); }
  const std::string& offered() const { return offered_; }
  const nexa::planning::CreationPlan& planApplied() const { static const nexa::planning::CreationPlan none; return revisions_.empty() ? none : revisions_.current().plan; }
  const nexa::creation::SynthesisState& stateApplied() const { return revisions_.empty() ? emptyState_ : revisions_.current().built; }
  nexa::application::BuiltSizes builtSizes() const { return nexa::application::builtSizesOf(planApplied()); }
  const nexa::planning::ProviderSelection& lastSelection() const { return lastSelection_; }
  std::size_t lastBuildEntities() const { return lastBuildEntities_; }
  std::uint64_t worldHash() const { return world_.view() ? world_.view()->contentHash() : 0; }
  std::size_t pieces() const { return world_.view() ? world_.view()->entities().size() : 0; }
  std::string ledgerFile() { return ledger().file().string(); }
  /** What an estimate of this thing is for: a place people live in, the structure assumed, the money the brief says, where it is built. */
  nexa::revision::EstimateContext estimateContextNow() const {
    nexa::revision::EstimateContext ctx;
    if (!hasDesign_ || !u_.ok) return ctx;
    const nexa::knowledge::PhysicalGraph& g = u_.validated.graph;
    ctx.residential = nexa::planning::vocabulary::placeToLiveIn(g.source_prompt + " " + g.requested_subject);
    ctx.structure = "rcc_frame"; ctx.structure_why = "NEXA's assumption: nobody said what holds it up";
    if (!g.source_prompt.empty() && services_.vocabulary && services_.learned_words && services_.vocabulary->loaded()) {
      const nexa::application::brief::Brief said = nexa::application::brief::read(g.source_prompt, *services_.vocabulary, *services_.learned_words);
      for (const auto& it : said.items) if (!it.currency.empty() && it.amount > 0.0) { ctx.budget = it.amount; ctx.budget_currency = it.currency; break; }
    }
    ctx.place_name = g.brief.place.name; ctx.place_in = g.brief.place.in; ctx.place_said = g.brief.place.said;
    return ctx;
  }
  nexa::revision::CostEstimate estimateOfStandingDesign() const { return nexa::revision::estimateCost(planApplied(), rates(), estimateContextNow()); }

 private:
  struct AddSeen { std::string sentence; nexa::application::AddReading reading; nexa::application::Decision decided; bool settled = false; };

  // ---- what the process provides, with the conversation's own fallbacks
  nexa::revision::Planner plannerFor(const UnderstandingResult& u) const { return services_.planner_for(u); }
  const nexa::revision::RateBook& rates() const { static const nexa::revision::RateBook none; return services_.rates ? *services_.rates : none; }
  nexa::foundation::CancellationTokenPtr cancel() const { return services_.cancel ? services_.cancel() : nullptr; }
  nexa::revision::OutcomeLedger& ledger() {
    if (!ledger_) ledger_.emplace(services_.ledger_label, services_.ledger_dir, services_.exe_dir);
    return *ledger_;
  }
  void loadLearned() {
    if (learnedLoaded_) return;
    learnedLoaded_ = true;
    // the learned decider's parameters, when the machine has them; the record of every add with what followed (4b)
    nexa::application::AskDecider::instance().load(nexa::application::AskDecider::defaultParameters(services_.exe_dir));
    learningRecord_ = nexa::application::AskDecider::defaultRecord(services_.exe_dir).string();
    // phrases a person taught ("take back means undo"), kept on this machine; a test's run neither reads nor writes them
    taughtFile_ = nexa::application::TaughtWords::defaultFile(services_.exe_dir);
    if (!services_.learning_off && !nexa::application::AskDecider::recordingOff()) taught_.load(taughtFile_);
  }
  void recordAdd(AddSeen& seen, nexa::application::Decision outcome, const std::string& followed) {
    if (seen.settled) return;
    seen.settled = true;
    if (services_.learning_off || nexa::application::AskDecider::recordingOff()) return;   // a test's adds are not a person's
    const std::string source = services_.learning_source ? services_.learning_source() : std::string("nexa dialogue");
    nexa::learning::Examples::appendLine(learningRecord_, nexa::application::AskDecider::exampleOf(seen.reading, outcome, source, seen.sentence + " -> " + followed));
  }

  // ---- words
  static std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0; while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
  }
  static std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
  static bool bareWhy(const std::string& s) {
    static const char* const bare[] = {"why", "not", "is", "was", "that", "this", "so", "it", "did", "do", "does", "you", "u", "nexa", "please", "then", "though"};
    const std::vector<std::string> w = nexa::application::asking::wordsOf(nexa::application::asking::foldWords(s));
    if (w.empty() || w[0] != "why") return false;
    for (const auto& x : w) { bool known = false; for (const char* b : bare) if (x == b) { known = true; break; } if (!known) return false; }
    return true;
  }
  static bool isAssentWord(const std::string& s) {
    static const char* const assents[] = {"yes", "yes please", "yes do it", "ok", "okay", "sure", "do it", "go ahead", "please do", "yeah", "yep", "do that", "that one"};
    std::string bare = lower(s);
    while (!bare.empty() && (bare.back() == '.' || bare.back() == '!')) bare.pop_back();
    bare = trim(bare);
    for (const char* a : assents) if (bare == a) return true;
    return false;
  }

  // ---- the turn's bookkeeping: what stands before the sentence, for the contract
  void beginTurn() {
    turnOpen_ = true;
    hasAmendment_ = false; hasChange_ = false; hasProposalSeen_ = false; copiesNote_.clear(); readNote_.clear(); pricedAnswer_ = false;
    planBefore_ = planApplied(); addedBefore_ = lastBuildAdded_;
    before_ = fingerprintsNow();
    statedBefore_ = hasDesign_ && u_.ok ? nexa::revision::statedFactsOf(u_.validated.graph) : std::vector<nexa::revision::StatedFact>();
    turnStart_ = std::chrono::steady_clock::now();
  }
  nexa::revision::Fingerprints fingerprintsNow() const {
    if (!world_.view()) return nexa::revision::Fingerprints{};
    return nexa::revision::fingerprintsOf(*world_.view(), stateApplied());
  }
  void forgetDraftHistory() { draftHistory_.clear(); draftRedo_.clear(); }
  void adoptCurrentRevision() {
    if (revisions_.empty()) return;
    const auto& now = revisions_.current();
    u_ = now.understanding; hasDesign_ = true;
    refusal_.clear(); questions_.clear(); lastBuildNotes_.clear(); lastBuildAdded_.clear();
    lastBuildEntities_ = now.plan.entities.size();
    lastBuildAssumptions_ = now.plan.assumptions; lastBuildAssumed_ = now.plan.assumed; lastBuildLimitations_ = now.plan.limitations;
  }
  void takeBuildNotes(const nexa::application::PlanOutcome& outcome, const std::vector<std::string>& notes) {
    refusal_.clear(); questions_.clear();
    lastBuildEntities_ = outcome.plan.entities.size();
    lastBuildAssumptions_ = outcome.plan.assumptions; lastBuildAssumed_ = outcome.plan.assumed; lastBuildLimitations_ = outcome.plan.limitations; lastBuildNotes_ = notes;
    lastBuildAdded_.clear();
    // what completion worked out and added for a need nobody named (a door, a window, a staircase): announced, so the
    // person can say otherwise (owner ruling 2026-10-03)
    if (outcome.completion.is_object() && outcome.completion.contains("slots"))
      for (const auto& s : outcome.completion.at("slots"))
        if (s.value("added", false) && s.value("provenance", std::string()) == "derived")
          if (const auto* p = u_.validated.graph.part(s.value("filled_with", std::string()))) lastBuildAdded_.push_back(p->name);
  }
  void logFinalPlan(const nexa::application::PlanOutcome& outcome) const {
    NEXA_LOG_INFO(std::string("Dialogue : gate ") + (outcome.gate.passed ? "PASSED" : "NOT PASSED") + " (" + outcome.gate.scope + ")");
    for (const auto& m : outcome.gate.missing) NEXA_LOG_INFO("Dialogue : gate MISSING: " + m);
    const auto& g = u_.validated.graph;
    NEXA_LOG_INFO("Dialogue : understood subject='" + g.subject + "' | " + std::to_string(g.parts.size()) + " parts | " + std::to_string(g.relationships.size()) + " relations | level="
                  + std::string(nexa::knowledge::name(u_.validated.assessment.generation_status)));
  }

  // ---- a whole build: the plan built in the (emptied) world, all stages, as one
  bool buildWhole(const nexa::planning::CreationPlan& plan, std::string& stopped) {
    state_ = {};
    nexa::creation::Synthesiser synth(plan, world_, none_);
    for (const auto& o : synth.runAll(state_)) if (!o.ok) { stopped = "Building stopped at the " + std::string(nexa::creation::stageName(o.stage)) + " step: " + o.detail; return false; }
    return true;
  }

  // ---- the contract of a sentence, from what its path left behind and what the world shows now; the reply is its four blocks
  void compose(Turn& t, Kind kind, const std::string& old, bool ok, bool fromTheSecondHalf) {
    using R = Kind;
    nexa::revision::OutcomeInputs in;
    in.said = said_;
    std::string note = readNote_;
    if (!copiesNote_.empty()) { if (!note.empty()) note += " "; note += trim(copiesNote_); }
    in.read_note = note; in.old_reply = old;
    in.result = kind == R::Nothing && !ok ? R::Refused : kind;
    // the proposal this sentence made, changed, approved or dropped, with what both designs cost (2026-10-30)
    if (hasProposalSeen_) in.proposal = &lastProposalSeen_;
    in.estimate_context = estimateContextNow();
    if (in.result == R::Dropped) in.estimate = estimateOfStandingDesign();   // what stands now, priced
    if (in.result == R::Answered && pricedAnswer_) in.estimate = estimateOfStandingDesign();   // checkpoint E: priced again for where it is built
    pricedAnswer_ = false;
    in.design_version = designVersion();
    if (hasDesign_ && u_.ok) { in.graph = &u_.validated.graph; in.gate = &u_.construction_gate; in.assessment = &u_.validated.assessment; }
    in.plan_before = &planBefore_; in.plan = &planApplied();
    if (hasAmendment_) in.amendment = &lastAmendment_;
    if (hasChange_) in.change = &lastChange_;
    if ((in.result == R::Changed || in.result == R::Rebuilt || in.result == R::Proposed) && assumedLast_.open()) in.chose = &assumedLast_;
    if (pending_.open()) in.asked = &pending_;
    in.limitations = lastBuildLimitations_; in.notes = lastBuildNotes_;
    for (const auto& a : lastBuildAdded_) { bool before = false; for (const auto& b : addedBefore_) if (b == a) before = true; if (!before) in.added_parts.push_back(a); }
    for (const auto& q : questions_) in.open_questions.push_back(q.ask);
    in.world = world_.view(); in.built = &stateApplied();
    in.before = before_; in.after = fingerprintsNow(); in.stated_before = statedBefore_; in.built_sizes = builtSizes();
    in.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - turnStart_).count(); in.drawing = false;
    if (in.result == R::Started && services_.vocabulary && services_.learned_words) {
      // G1 (2026-10-29): the brief as read from the sentence NEXA is starting on
      const nexa::application::brief::ReplyPart part = nexa::application::brief::replyPart(in.said, *services_.vocabulary, *services_.learned_words);
      in.brief_lines = part.lines; in.brief_unread = part.unread;
    }
    if ((in.result == R::TakenBack || in.result == R::PutBack) && !revisions_.empty()) { const auto it = hashAtRevision_.find(revisions_.cursor()); if (it != hashAtRevision_.end()) in.hash_expected = it->second; }
    // a draft's edit taken back or put back (2026-10-31) changes nothing on screen: what stood before the sentence must stand after it
    if ((in.result == R::TakenBack || in.result == R::PutBack) && proposalOpen()) { in.draft_open = true; if (in.before.known) in.hash_expected = in.before.hash; }
    // a whole design (checkpoint C): proposed or changed - said and checked as a built one is, on its trial world; approved
    // and built - its contract as a built one's, with its cost and the brief as read
    if (hasProposalSeen_ && lastProposalSeen_.new_design) {
      if (in.result == R::Proposed) fillDesignInputs(in, lastProposalSeen_);
      else if (in.result == R::Built && lastProposalSeen_.status == Proposal::Status::Approved && hasDesign_ && u_.ok) {
        in.estimate = nexa::revision::estimateCost(planApplied(), rates(), in.estimate_context);
        if (services_.vocabulary && services_.learned_words) {
          const nexa::application::brief::ReplyPart part = nexa::application::brief::replyPart(u_.validated.graph, *services_.vocabulary, *services_.learned_words);
          in.brief_lines = part.lines; in.brief_unread = part.unread; in.brief_site_m = part.site_m;
        }
      }
    }
    in.price_list = priceLinesFor(in);   // every amount from the one store price list, when one is loaded (2026-11-08)
    last_ = nexa::revision::composeOutcome(in); hasOutcome_ = true;
    ledger().append(last_);
    if (fromTheSecondHalf) lastRefusalReply_ = ok ? std::string() : old;
    t.said = said_; t.ok = ok; t.applied = last_.applied(); t.reply = last_.reply(); t.hash = worldHash(); t.pieces = pieces(); t.result = in.result;
    t.offered = offered_;
    Json r{{"turn", t.number}, {"say", said_}, {"applied", t.applied}, {"reply", t.reply}, {"hash", std::to_string(t.hash)}, {"pieces", t.pieces}, {"outcome", last_.toJson()}, {"version", designVersion()}};
    if (hasProposalSeen_)
      r["proposal"] = Json{{"id", lastProposalSeen_.id}, {"status", nexa::revision::name(lastProposalSeen_.status)}, {"base_version", lastProposalSeen_.base_version},
                           {"added", lastProposalSeen_.diff.added.size()}, {"changed", lastProposalSeen_.diff.changed.size()}, {"removed", lastProposalSeen_.diff.removed.size()},
                           {"before", lastProposalSeen_.before.toJson()}, {"after", lastProposalSeen_.after.toJson()}};
    if (hasChange_ && lastChange_.applied()) { const auto& d = lastChange_.regeneration.diff; r["diff"] = Json{{"changed", d.changed.size()}, {"added", d.added.size()}, {"removed", d.removed.size()}, {"unchanged", d.unchanged.size()}}; }
    if (t.record.is_object()) for (const auto& [k, v] : t.record.items()) r[k] = v;   // what the branch added before composing
    t.record = std::move(r);
    turnOpen_ = false;
  }
  Turn& endOpen(Turn& t) { t.hash = worldHash(); t.pieces = pieces(); turnOpen_ = false; return t; }

  /** The store price list's lines for a reply's Cost section (2026-11-08: never two totals in one conversation): a change says
   *  what it adds or takes off what is priced - "not priced" when it changes nothing the list buys, never Rs 0 - then the
   *  total, the budget and what is left of the design it leaves standing or proposed. Empty when no price book is loaded. */
  std::vector<std::string> priceLinesFor(const nexa::revision::OutcomeInputs& in) const {
    if (!services_.prices || !services_.prices->loaded()) return {};
    const nexa::revision::PriceBook& book = *services_.prices;
    const std::optional<double> budget = estimateContextNow().budget;
    auto totals = [&](const nexa::revision::Bill& b) {
      std::vector<std::string> lines;
      for (const auto& l : nexa::revision::billLines(b, book, budget)) if (l.rfind("Total", 0) == 0 || l.rfind("Budget", 0) == 0 || l.rfind("Left", 0) == 0) lines.push_back(l);
      return lines;
    };
    const bool proposed = in.result == Kind::Proposed && in.proposal;
    const nexa::planning::CreationPlan& shown = proposed ? in.proposal->plan : proposalOpen() ? open_->plan : planApplied();
    const nexa::revision::Bill after = nexa::revision::billOf(shown.quantities, book);
    if (!after.available) return {};
    std::vector<std::string> lines;
    if (proposed && !in.proposal->new_design && !revisions_.empty()) {
      const nexa::revision::Bill before = nexa::revision::billOf(planApplied().quantities, book);
      const double delta = after.total - before.total;
      lines.push_back(std::fabs(delta) < 0.5 ? std::string("this change - not priced (it changes nothing the price list buys)")
                                             : "this change - " + nexa::revision::rupees(std::fabs(delta)) + (delta > 0 ? " more" : " less") + (after.complete && before.complete ? "" : " (of what is priced)"));
    }
    for (const auto& l : totals(after)) lines.push_back(l);
    return lines;
  }
  /** A draft in a few words for take back and put back: its sentences and the total of what is priced, by the store price
   *  list when one is loaded (2026-11-08), else the estimate's words as before. */
  std::string draftSummary(const Proposal& p) const {
    if (services_.prices && services_.prices->loaded()) {
      const nexa::revision::Bill bill = nexa::revision::billOf(p.plan.quantities, *services_.prices);
      if (bill.available) {
        std::string sentences; for (const auto& s : p.said) sentences += (sentences.empty() ? "" : "; ") + s;
        return sentences + ": " + (bill.complete ? "total " : "total of what is priced ") + nexa::revision::rupees(bill.total) + ".";
      }
    }
    return nexa::revision::proposalSummary(p, estimateContextNow());
  }

  /** What a whole design's contract is composed from: its own understanding and plan, its trial world for the checks (said as
   *  planned), what is on screen for "nothing was built", the brief as read, and its cost. */
  void fillDesignInputs(nexa::revision::OutcomeInputs& in, const Proposal& p) const {
    in.proposal = &p;
    in.graph = &p.proposed.validated.graph; in.gate = &p.proposed.construction_gate; in.assessment = &p.proposed.validated.assessment;
    in.plan = &p.plan; in.plan_before = revisions_.empty() ? nullptr : &planApplied();
    in.built_sizes = nexa::application::builtSizesOf(p.plan);
    in.limitations = p.plan.limitations; in.notes = p.validation.notes;
    in.world = p.trial ? &p.trial->world : nullptr; in.built = p.trial ? &p.trial->state : nullptr; in.planned_only = p.trial != nullptr;
    if (!in.before.known) in.before = before_.known ? before_ : fingerprintsNow();
    in.after = fingerprintsNow();
    if (services_.vocabulary && services_.learned_words) {
      const nexa::application::brief::ReplyPart part = nexa::application::brief::replyPart(p.proposed.validated.graph, *services_.vocabulary, *services_.learned_words);
      in.brief_lines = part.lines; in.brief_unread = part.unread; in.brief_site_m = part.site_m;
    }
    in.estimate_context = estimateContextNow(); in.design_version = designVersion();
    in.seconds = lastBuildSeconds_; in.from_kept_answers = fromKeptAnswers_; in.drawing = false;
  }

  /** The first build's account in its older words: the contract's detail. */
  std::string acknowledgementWords() const {
    if (!hasDesign_ || !u_.ok) return {};
    // nothing was built: the reply asks NEXA's question in plain words (owner ruling 2026-10-02); the card lists them all
    if (!refusal_.empty()) {
      const std::string onScreen = pieces() > 0 ? std::string(" What is on screen is unchanged.") : std::string();
      if (questions_.size() == 1) return "Not built yet. NEXA has a question for you:" + onScreen;
      if (questions_.size() > 1) return "Not built yet. NEXA has " + std::to_string(questions_.size()) + " questions for you:" + onScreen;
      return "Not built yet. NEXA could not put why into one question; here is the reason as it stands:" + onScreen;
    }
    const std::string thing = u_.validated.graph.subject;
    std::string line = u_.construction_gate.passed && lastBuildEntities_ > 0
        ? "Your " + thing + " is built as a rough first version. Sizes are guesses; nothing was measured or checked by an engineer."
        : nexa::application::NexaApplication::statusLine(u_);
    line += " " + std::to_string(u_.validated.graph.parts.size()) + " parts, " + std::to_string(lastBuildEntities_) + " pieces you can select and change.";
    for (const auto& n : lastBuildNotes_) line += " " + n;
    if (!lastBuildLimitations_.empty()) {
      const std::size_t n = lastBuildLimitations_.size();
      line += " " + std::to_string(n) + " thing" + (n == 1 ? "" : "s") + " " + (n == 1 ? "is" : "are") + " not done yet; \"Show the parts\" lists " + (n == 1 ? "it" : "them") + ".";
    }
    line += " Took " + plainDuration(lastBuildSeconds_) + (fromKeptAnswers_ ? ": the local model had answered this before, and its answers were kept on this machine" : "") + ".";
    if (u_.construction_gate.passed && lastBuildEntities_ > 0) {
      const std::string account = nexa::application::assumptionsAccount(u_.validated.graph, lastBuildAssumed_, builtSizes());
      if (!account.empty()) line += "\n\n" + account + "\n\n"; else line += " ";
    } else line += " ";
    line += "Click any part, or tell me what to change.";
    return line;
  }
  static std::string plainDuration(double seconds) {
    const int s = seconds < 0.0 ? 0 : static_cast<int>(seconds + 0.5);
    return s < 60 ? std::to_string(s) + " s" : std::to_string(s / 60) + " min " + std::to_string(s % 60) + " s";
  }

  // ---- the branches of the second half
  /** "approve" (or yes), "approve over budget", "reject" (or no) on the open proposal. */
  void answerProposal(Turn& t, ProposalWord word) {
    Proposal& p = *open_;
    const std::string thing = nexa::application::amendment_detail::thingWord(u_.validated.graph);
    const std::string proposalSaid = p.sentence();
    assumedLast_ = {};      // what NEXA chose in it is settled with it
    forgetDraftHistory();   // approved, rejected or stale, the draft's edits are settled with it (2026-10-31)
    if (word == ProposalWord::Reject) {
      p.status = Proposal::Status::Rejected;
      t.overlay = Overlay::Clear;
      lastProposalSeen_ = p; hasProposalSeen_ = true;
      // a whole design rejected (checkpoint C): what stood stays - nothing, or the approved house with what NEXA understood of it
      if (p.new_design && !revisions_.empty()) u_ = revisions_.current().understanding;
      const std::string reply = p.new_design && revisions_.empty()
          ? "Rejected: \"" + proposalSaid + "\". Nothing was built; nothing stands."
          : "Rejected: \"" + proposalSaid + "\". Nothing was built; the " + (p.new_design ? nexa::application::amendment_detail::thingWord(u_.validated.graph) : thing) + " stands as it was (version " + std::to_string(designVersion()) + ").";
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " rejected; the world is as it was (hash " + std::to_string(worldHash()) + ")");
      compose(t, Kind::Dropped, reply, true, false);
      return;
    }
    const std::string blocked = nexa::revision::approvalBlocked(p, revisions_, worldHash(), estimateContextNow(), word == ProposalWord::ApproveOverBudget);
    if (!blocked.empty()) {
      const bool stale = nexa::revision::isStale(p, revisions_, worldHash());
      if (stale) { p.status = Proposal::Status::Stale; t.overlay = Overlay::Clear; }
      lastProposalSeen_ = p; hasProposalSeen_ = true;
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " not built - " + blocked);
      compose(t, stale ? Kind::Dropped : Kind::Refused, blocked, false, false);
      return;
    }
    // a whole design approved (checkpoint C): checked again first (checkpoint H: its understanding validated anew, its plan
    // still whole), then built whole, for real, and made the active design
    if (p.new_design) {
      if (const std::string again = nexa::revision::revalidationBlocked(p); !again.empty()) {
        p.status = Proposal::Status::Failed;
        t.overlay = Overlay::Clear;
        lastProposalSeen_ = p; hasProposalSeen_ = true;
        lastRefusalReply_ = again;
        NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " not built - " + again);
        compose(t, Kind::Refused, again, false, false);
        return;
      }
      approveNewDesign(t, p);
      return;
    }
    // built through the one change path, with its own checks; what NEXA understood of the design that stands comes back
    // if it cannot be built, and the world is then as it was (a failure part-way is undone as one)
    const UnderstandingResult kept = u_;
    const std::uint64_t versionBefore = designVersion();
    u_ = p.proposed;
    u_.narrative.push_back("approved: " + p.sentence());
    t.overlay = Overlay::Clear;
    lastAmendment_ = p.reading; hasAmendment_ = true;   // what the built change is checked against
    if (!changeByDiff(proposalSaid)) {
      u_ = kept;
      p.status = Proposal::Status::Failed;
      lastProposalSeen_ = p; hasProposalSeen_ = true;
      const std::string why = !lastChangeRefusalWords_.empty() ? lastChangeRefusalWords_ : !lastChangeRefusal_.empty() ? lastChangeRefusal_ : std::string("the change could not be applied to the pieces that stand.");
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " approved but not built - " + why + "; the world is as it was (hash " + std::to_string(worldHash()) + ")");
      compose(t, Kind::Refused, "NEXA could not build it, so nothing was built: " + why + " The " + thing + " stands as it was (version " + std::to_string(versionBefore) + ").", false, false);
      return;
    }
    p.status = Proposal::Status::Approved;
    lastProposalSeen_ = p; hasProposalSeen_ = true;
    t.world_changed = true; t.explanation = p.reading.explanation;
    NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(p.id) + " approved and built - version " + std::to_string(versionBefore) + " -> " + std::to_string(designVersion()) + ", hash " + std::to_string(worldHash()));
    compose(t, Kind::Changed, lastChangeWords_ + " Approved and built: version " + std::to_string(versionBefore) + " became version " + std::to_string(designVersion()) + ".", true, false);
  }

  /** A whole design approved: built for real, whole and in this one step, from the plan its checks were made on, and made
   *  the active design (a new version). What stood - nothing, or the approved house a new design replaces - is kept until
   *  the new one stands, and comes back whole if the build stops. */
  void approveNewDesign(Turn& t, Proposal& p) {
    const std::uint64_t versionBefore = designVersion();
    const std::string keptWorld = services_.world_snapshot && pieces() > 0 ? services_.world_snapshot() : std::string();
    const Revisions keptRevisions = revisions_;
    const UnderstandingResult keptUnderstanding = u_;
    p.status = Proposal::Status::Approved;
    lastProposalSeen_ = p; hasProposalSeen_ = true;
    const Proposal granted = p;
    t.overlay = Overlay::Clear;
    open_.reset();   // before the world is emptied, which would call an open proposal stale
    u_ = granted.proposed; hasDesign_ = true;
    u_.narrative.push_back("approved: " + granted.sentence());
    replacing_ = true;
    if (services_.clear_world) services_.clear_world("approved");
    std::string stopped;
    const bool built = buildWhole(granted.plan, stopped);
    if (!built) {
      // the build did not finish: what stood comes back, whole, with its history; nothing of the new design stays
      if (services_.clear_world) services_.clear_world("restored");
      if (!keptWorld.empty() && services_.world_restore) services_.world_restore(keptWorld);
      replacing_ = false;
      revisions_ = keptRevisions; u_ = keptUnderstanding;
      p.status = Proposal::Status::Failed;
      lastProposalSeen_ = p; hasProposalSeen_ = true;
      NEXA_LOG_WARNING("Dialogue : proposal #" + std::to_string(granted.id) + " a whole design approved but not built - " + stopped + "; what stood is back (hash " + std::to_string(worldHash()) + ")");
      compose(t, Kind::Refused, versionBefore == 0 ? std::string("NEXA could not build it, so nothing was built: the build stopped part-way. Nothing stands, as before.")
                                                   : "NEXA could not build it, so nothing was built: the build stopped part-way. What stood is as it was (version " + std::to_string(versionBefore) + ").", false, false);
      return;
    }
    replacing_ = false;
    revisions_.forget();
    revisions_.start({std::string(), u_, granted.plan, state_, {}, world_.newestTransaction()});
    hashAtRevision_.clear(); hashAtRevision_[0] = worldHash();
    refusal_.clear(); questions_.clear();
    lastBuildEntities_ = granted.plan.entities.size();
    lastBuildAssumptions_ = granted.plan.assumptions; lastBuildAssumed_ = granted.plan.assumed; lastBuildLimitations_ = granted.plan.limitations; lastBuildNotes_ = granted.validation.notes; lastBuildAdded_.clear();
    t.world_changed = true; t.design_rebuilt = true;
    NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(granted.id) + " a whole design approved and built - version " + std::to_string(designVersion()) + ", " + std::to_string(pieces()) + " pieces, hash " + std::to_string(worldHash()));
    compose(t, Kind::Built, "Approved and built: version " + std::to_string(designVersion()) + ", " + std::to_string(pieces()) + " pieces.", true, false);
  }

  /** The amended understanding, planned and admitted as a final build is, then applied to the standing world as the difference
   *  from the plan it was built from (N8 step 2). False when a full build must run instead: nothing built yet, the new plan
   *  refused, or the difference not applied. */
  bool changeByDiff(const std::string& sentence) {
    lastChangeRefusal_.clear(); lastChangeRefusalWords_.clear(); lastChangeOffer_.clear(); lastChangePlanRefused_ = false;
    if (!hasDesign_ || !u_.ok || revisions_.empty() || planApplied().entities.empty() || stateApplied().ids.empty() || pieces() == 0) return false;
    const nexa::revision::ChangeOutcome change = nexa::revision::changeByDiff(sentence, u_, ++revision_, plannerFor(u_), revisions_, world_, none_, cancel());
    lastChange_ = change; hasChange_ = true;   // for the contract: the difference, its words, what fits, what was undone
    lastSelection_ = change.outcome.construction;
    if (change.result == nexa::revision::ChangeOutcome::Result::Refused) {
      lastChangeRefusal_ = change.message;
      lastChangePlanRefused_ = change.planRefused();
      lastChangeRefusalWords_ = change.refusal;
      lastChangeOffer_ = change.fits.sentence;
      if (lastChangePlanRefused_) NEXA_LOG_INFO("Dialogue : change refused \"" + sentence + "\" - " + lastChangeRefusalWords_);
      --revision_;
      return false;
    }
    if (!change.applied()) {
      NEXA_LOG_WARNING("Dialogue : the difference could not be applied (" + change.message + ")" + (change.rolled_back ? "; what it had started was undone as one" : "") + "; the home is built again in full");
      return false;
    }
    lastChangeWords_ = change.words;
    takeBuildNotes(change.outcome, change.admission.notes);
    const nexa::creation::PlanDiff& d = change.regeneration.diff;
    NEXA_LOG_INFO("Dialogue : applied as a difference - " + std::to_string(d.changed.size()) + " changed, " + std::to_string(d.added.size()) + " added, " + std::to_string(d.removed.size()) + " removed, "
                  + std::to_string(d.unchanged.size()) + " unchanged; " + std::to_string(change.regeneration.transactions.size()) + " transactions; " + std::to_string(lastBuildEntities_) + " pieces in all (hash "
                  + std::to_string(worldHash()) + ", revision " + std::to_string(revisions_.cursor() + 1) + " of " + std::to_string(revisions_.size()) + ")");
    hashAtRevision_[revisions_.cursor()] = worldHash();   // what "take that back" must give back, checked by the contract
    return true;
  }

  /** Every proposal approved as made (a test, a scripted run): the change reaches the standing home as a difference, through
   *  the one change path; when that is not possible (nothing stands yet, the new plan refused), the amended thing is planned
   *  and judged as a final build: a refused final keeps the home and says why; an admitted one is built whole. */
  void applyAsSaid(Turn& t, const std::string& s, const nexa::application::Amendment& a, const nexa::knowledge::PhysicalGraph& trial) {
    const nexa::knowledge::ValidatedPhysicalGraph before = u_.validated;
    nexa::knowledge::ValidatedPhysicalGraph changed = before; changed.graph = trial;
    u_.validated = nexa::application::WorldPlanningService::revalidate(changed);
    if (before.assessment.degraded) u_.validated.markDegraded(before.original_diagnostics, before.removed_information);
    u_.narrative.push_back("amended: " + s);
    if (a.has_reading) {
      NEXA_LOG_INFO("Dialogue : " + std::string(nexa::application::name(a.decision.decision)) + " for \"" + s + "\" - " + a.decision.why);
      adds_.push_back({s, a.reading, a.decision.decision, false});
      // the decision on an applied add goes to the record of the turn before (Turn::previous_record: the CLI's old slip, kept)
      t.previous_record["decided"] = Json{{"decision", nexa::application::name(a.decision.decision)}, {"ask_score", a.decision.ask_score}, {"from_model", a.decision.from_model}};
    }
    const bool byDiff = changeByDiff(s);
    // a part taken away that the home cannot be built without (2026-10-19), or a change whose plan was refused - it does not
    // fit, it cannot stand (2026-10-21: "add 50 windows on the first floor at the front"): the understanding goes back as it
    // was and the reason is said in plain words, with the number that does fit offered, never a sketch with the solver's
    // words as questions
    const bool removal = a.measure == "removed" || a.measure == "taken";
    if (!byDiff && !lastChangeRefusal_.empty() && (removal || lastChangePlanRefused_)) {
      u_.validated = before;
      if (!u_.narrative.empty()) u_.narrative.pop_back();
      std::string reply = removal ? "NEXA cannot take that away: " + lastChangeRefusal_ + " Nothing has changed."
                        : !lastChangeRefusalWords_.empty() ? lastChangeRefusalWords_ : "NEXA could not build that, so nothing has changed: " + lastChangeRefusal_;
      if (!removal) offered_ = lastChangeOffer_;   // "yes" or the button says the sentence that fits
      // a floor whose rooms do not fit on the floor beside it (2026-11-07, checkpoint 5): the floor with everything on it, offered
      if (removal && !a.suggestion.empty()) { offered_ = a.suggestion; reply += " To take its rooms away with it, say \"" + a.suggestion + "\"."; }
      // nothing was built, so the add says nothing about asking or acting: no example is kept of it
      for (auto it = adds_.rbegin(); it != adds_.rend(); ++it) if (it->sentence == s && !it->settled) { it->settled = true; break; }
      compose(t, Kind::Refused, reply, false, true);
      if (!lastChangeOffer_.empty()) t.record["offered"] = lastChangeOffer_;
      if (hasChange_ && lastChange_.fits.found()) t.record["fits"] = Json{{"asked", lastChange_.fits.asked}, {"fits", lastChange_.fits.fits}};
      return;
    }
    bool rebuilt = false;
    if (!byDiff) rebuilt = rebuildWhole(t);
    std::string reply;
    for (const auto& l : a.explanation) reply += l + " ";
    if (!copiesNote_.empty()) reply += trim(copiesNote_) + " ";
    // the person hears what happened to the thing, not only to what NEXA knows (2026-10-02, C1-W5-QA): built again, with
    // its pieces, or not built and where the open questions are
    if (!refusal_.empty())
      reply += questions_.size() == 1 ? std::string("Still not built; one question is still open.")
             : questions_.size() > 1 ? "Still not built; " + std::to_string(questions_.size()) + " questions are still open."
             : std::string("Still not built; the reason stands.");
    else if (byDiff) reply += lastChangeWords_;   // N8 step 4: what the change did, by part and floor; nothing else changed
    else if (rebuilt && lastBuildEntities_ > 0) reply += "Built again: " + std::to_string(lastBuildEntities_) + " pieces you can select and change.";
    t.explanation = a.explanation;
    t.world_changed = byDiff || rebuilt;
    if (a.assumed.open()) { assumedLast_ = a.assumed; NEXA_LOG_INFO("Dialogue : \"" + s + "\" - NEXA chose " + a.assumed.what() + "; the next words can change it"); }
    compose(t, !refusal_.empty() ? Kind::NotBuilt : byDiff ? Kind::Changed : Kind::Rebuilt, reply, true, true);
    if (a.assumed.open()) t.record["assumed_place"] = Json{{"chose", a.assumed.what()}};
  }

  /** The amended understanding planned and judged as a final build (the N7 path): admitted, the world is emptied and it is
   *  built whole; refused, nothing is drawn, the refusal and NEXA's questions stand. True when built. */
  bool rebuildWhole(Turn& t) {
    nexa::application::PlanOutcome outcome = plannerFor(u_)(u_.validated, ++revision_);
    lastSelection_ = outcome.construction;
    const nexa::application::ConstructionAdmission admission = nexa::application::admitConstruction(u_.validated, outcome, cancel(), nexa::application::AdmissionFor::Build);
    nexa::application::NexaApplication::recordSelection(u_, outcome);
    if (!admission.accepted) {
      refusal_ = admission.message();
      lastBuildEntities_ = 0; lastBuildAssumptions_.clear(); lastBuildLimitations_.clear(); lastBuildAssumed_ = Json::array();
      questions_.clear();
      for (const auto& q : nexa::application::openQuestions(u_.validated, outcome, admission)) questions_.push_back({q.ask, q.example, q.answerable_now});
      NEXA_LOG_INFO("Dialogue : not built - " + refusal_ + " (" + std::to_string(questions_.size()) + " question(s) open)");
      return false;
    }
    refusal_.clear(); questions_.clear();
    logFinalPlan(outcome);
    if (!outcome.ok) { NEXA_LOG_WARNING("Dialogue : nothing built - " + outcome.error_code + ": " + outcome.detail); return false; }
    replacing_ = true;
    if (services_.clear_world) services_.clear_world("understood");
    std::string stopped;
    const bool built = buildWhole(outcome.plan, stopped);
    replacing_ = false;
    if (!built) { NEXA_LOG_WARNING("Dialogue : " + stopped); revisions_.forget(); return false; }
    revisions_.forget();
    revisions_.start({std::string(), u_, outcome.plan, state_, {}, world_.newestTransaction()});
    hashAtRevision_.clear(); hashAtRevision_[0] = worldHash();
    takeBuildNotes(outcome, admission.notes);
    t.design_rebuilt = true;
    NEXA_LOG_INFO("Dialogue : built again, " + std::to_string(pieces()) + " pieces (hash " + std::to_string(worldHash()) + ")");
    return true;
  }

  /** A change proposed on the design that stands, or words said to an open proposal (2026-10-30). `prefix`: words before the
   *  proposal's reply ("Where it is built: ..."); `placeSaid`: the step it records is the place set, not a design made anew. */
  void proposeFromAmended(Turn& t, const std::string& s, const nexa::application::Amendment& reading, const nexa::knowledge::PhysicalGraph& amended,
                          const std::string& prefix = {}, const std::string* placeSaid = nullptr) {
    const bool revising = proposalOpen();
    if (revising && open_->new_design) {
      // words said to an open whole design change it (checkpoint C): planned and admitted again as a final build is, built
      // apart from the world for its checks, priced again - still nothing is built
      UnderstandingResult revised = open_->proposed;
      revised.validated.graph = amended;
      nexa::revision::revalidateAmended(revised.validated);
      revised.narrative.push_back("proposed: " + s);
      nexa::application::PlanOutcome replanned = plannerFor(revised)(revised.validated, ++revision_);
      nexa::application::NexaApplication::recordSelection(revised, replanned);
      const nexa::application::ConstructionAdmission readmitted = nexa::application::admitConstruction(revised.validated, replanned, cancel(), nexa::application::AdmissionFor::Build);
      const nexa::revision::ProposeOutcome remade = nexa::revision::proposeDesign(s, revised, replanned, readmitted, revisions_, worldHash(), &*open_, &reading, nextProposalId_, rates(), estimateContextNow());
      if (remade.result == nexa::revision::ProposeOutcome::Result::Proposed) {
        ++nextProposalId_;
        draftHistory_.push_back(*open_); draftRedo_.clear();   // the draft before this edit, for "take back" (2026-10-31)
        open_ = remade.proposal;   // the changed design replaces the one it changed
        if (placeSaid && !open_->operations.empty()) {
          nexa::revision::ProposedOperation& step = open_->operations.back();
          step.verb = "set"; step.part = "where it is built"; step.measure = "place"; step.said = *placeSaid;
        }
        lastProposalSeen_ = *open_; hasProposalSeen_ = true;
        t.overlay = Overlay::Redraw;
        NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(open_->id) + " a whole design changed by \"" + s + "\" - " + std::to_string(open_->trial ? open_->trial->state.ids.size() : 0)
                      + " pieces planned; estimated " + nexa::revision::moneyWords(open_->after.total, open_->after.currency) + "; nothing built");
        compose(t, Kind::Proposed, prefix + remade.reply, true, true);
        return;
      }
      NEXA_LOG_INFO("Dialogue : proposal refused \"" + s + "\" - " + remade.reply);
      compose(t, Kind::Refused, prefix + remade.reply + " The proposal before stays open.", false, true);
      return;
    }
    // what NEXA would understand after the words: the open proposal's understanding (or the standing one) with them,
    // validated again as a change is; the standing understanding is not touched
    UnderstandingResult proposed = revising ? open_->proposed : u_;
    proposed.validated.graph = amended;
    nexa::revision::revalidateAmended(proposed.validated);
    proposed.narrative.push_back("proposed: " + s);
    const nexa::revision::ProposeOutcome made = nexa::revision::proposeChange(s, reading, proposed, revisions_, worldHash(), revising ? &*open_ : nullptr, nextProposalId_, revision_ + 1,
                                                                             plannerFor(proposed), rates(), estimateContextNow(), cancel());
    if (made.result == nexa::revision::ProposeOutcome::Result::Proposed) {
      ++nextProposalId_;
      if (revising) { draftHistory_.push_back(*open_); draftRedo_.clear(); } else forgetDraftHistory();
      open_ = made.proposal;   // a changed proposal replaces the one it changed
      lastProposalSeen_ = *open_; hasProposalSeen_ = true;
      t.overlay = Overlay::Redraw;
      if (reading.assumed.open()) assumedLast_ = reading.assumed;   // what NEXA chose in it: the next words can change it
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(open_->id) + " on version " + std::to_string(open_->base_version) + " for \"" + s + "\" - " + std::to_string(open_->diff.added.size()) + " added, "
                    + std::to_string(open_->diff.changed.size()) + " changed, " + std::to_string(open_->diff.removed.size()) + " removed; estimated " + nexa::revision::moneyWords(open_->increment(), open_->after.currency)
                    + ", revised total " + nexa::revision::moneyWords(open_->after.total, open_->after.currency) + "; nothing built");
      compose(t, Kind::Proposed, made.reply, true, true);
      return;
    }
    if (made.result == nexa::revision::ProposeOutcome::Result::NothingChanges) {
      // not a question: a change with nothing to do, said as not done with the reason (2026-10-30)
      if (revising) { open_->status = Proposal::Status::Rejected; t.overlay = Overlay::Clear; }
      compose(t, Kind::Refused, made.reply, true, true);
      return;
    }
    // refused by the checks a build runs: the design that stands, and an open proposal, stay as they were
    if (!made.fits.sentence.empty()) offered_ = made.fits.sentence;
    // a floor taken away whose rooms do not fit on the floor beside it (2026-11-07, checkpoint 5): nothing changes, and the
    // floor with everything on it is offered - "yes" or the button takes it
    std::string reply = made.reply;
    if (made.fits.sentence.empty() && reading.measure == "removed" && !reading.suggestion.empty()) {
      offered_ = reading.suggestion;
      reply += " The rooms that stood on it do not fit there. To take them away with it, say \"" + reading.suggestion + "\".";
    }
    NEXA_LOG_INFO("Dialogue : proposal refused \"" + s + "\" - " + reply);
    compose(t, Kind::Refused, reply, false, true);
    if (!offered_.empty()) t.record["offered"] = offered_;
  }

  /** Where it is built (checkpoint E): an open whole design is planned and priced again for the place; the design that stands
   *  takes it into every version when the place's rules size nothing differently, and is priced again. */
  void answerPlace(Turn& t, const std::string& s, const nexa::application::place::PlaceRead& where) {
    nexa::knowledge::BriefPlace place;
    place.name = where.name; place.in = where.in; place.said = s;
    const auto& titles = services_.vocabulary->places.source_titles;
    const auto title = titles.find(where.source);
    place.source = title == titles.end() ? where.source : title->second;
    const std::string named = where.name + (where.in.empty() ? std::string() : ", " + where.in);
    if (proposalOpen() && open_->new_design) {
      // a whole design still proposed: planned and priced again for the place (its rates, its rules); nothing is built. The
      // understanding being designed holds the place too, so the price is made for it
      u_.validated.graph.brief.place = place;
      nexa::knowledge::PhysicalGraph placed = open_->proposed.validated.graph;
      placed.brief.place = place;
      nexa::application::Amendment reading;
      reading.understood = true; reading.applied = true;
      reading.explanation.push_back("Where it is built: " + named + ".");
      proposeFromAmended(t, s, reading, placed, "Where it is built: " + named + ". ", &s);
      NEXA_LOG_INFO("Dialogue : \"" + s + "\" read as " + named + ", on the proposed design");
      return;
    }
    if (proposalOpen()) {
      const std::string reply = "Where it is built: " + named + ". A change is waiting for your answer: approve or reject it first, then say where it is built again.";
      compose(t, Kind::Refused, reply, false, true);
      return;
    }
    // nothing stands and nothing is proposed (checkpoint I): the place is kept on what NEXA understands, for the design it
    // proposes next; nothing is planned, priced or built by it
    if (revisions_.empty()) {
      u_.validated.graph.brief.place = place;
      NEXA_LOG_INFO("Dialogue : \"" + s + "\" read as " + named + "; nothing stands or is proposed, kept for the next design");
      compose(t, Kind::Answered, "Where it is built: " + named + ". Nothing stands or is proposed yet; the next design NEXA proposes is planned and priced for that place.", true, true);
      return;
    }
    // the design that stands: where it is built is a fact about it, written into every version and priced again, when the
    // place's rules size nothing that stands differently; when they would, NEXA says so and sets nothing - a standing design
    // is changed only through a proposal the person approves
    UnderstandingResult placed = u_;
    placed.validated.graph.brief.place = place;
    const nexa::application::PlanOutcome withRules = plannerFor(placed)(placed.validated, revision_ + 1);
    if (!withRules.ok || !nexa::creation::diffPlans(planApplied(), withRules.plan).empty()) {
      compose(t, Kind::Refused, "Where it is built: " + named + ". Its building rules would change the design that stands, and NEXA changes a standing design only through a proposal; the place is not set yet.", false, true);
      return;
    }
    revisions_.noteOnEvery([&place](UnderstandingResult& r) { r.validated.graph.brief.place = place; });
    u_.validated.graph.brief.place = place;
    pricedAnswer_ = true;
    NEXA_LOG_INFO("Dialogue : \"" + s + "\" read as " + named + ", on the design that stands (version " + std::to_string(designVersion()) + ")");
    compose(t, Kind::Answered, "Where it is built: " + named + ". Nothing in the design changes; it is priced again for that place.", true, true);
  }

  /** "take that back": the open draft is the newest thing (2026-10-31) - its last edit, or with no edit the draft itself;
   *  then the last sentence's whole change (N8 step 3); then the world's own undo. */
  void undo(Turn& t) {
    if (proposalOpen() && !approveEvery_) {
      const std::string thing = nexa::application::amendment_detail::thingWord(open_->proposed.validated.graph);
      if (!draftHistory_.empty()) {
        const std::string last = open_->said.empty() ? std::string() : open_->said.back();
        draftRedo_.push_back(*open_);
        open_ = draftHistory_.back(); draftHistory_.pop_back();
        lastProposalSeen_ = *open_; hasProposalSeen_ = true;
        t.overlay = Overlay::Redraw;
        NEXA_LOG_INFO("Dialogue : draft edit \"" + last + "\" taken back; proposal #" + std::to_string(open_->id) + " stands again, " + std::to_string(draftHistory_.size()) + " edit(s) before it");
        compose(t, Kind::TakenBack, "Taken back: \"" + last + "\". The draft is as it was before it: " + draftSummary(*open_) + " Nothing is built.", true, true);
        return;
      }
      const std::string said = open_->sentence();
      const bool whole = open_->new_design;
      open_->status = Proposal::Status::Rejected;
      forgetDraftHistory();
      lastProposalSeen_ = *open_; hasProposalSeen_ = true;
      t.overlay = Overlay::Clear;
      NEXA_LOG_INFO("Dialogue : proposal #" + std::to_string(open_->id) + " withdrawn (no draft edit to take back); the world is as it was (hash " + std::to_string(worldHash()) + ")");
      compose(t, Kind::Dropped, whole && revisions_.empty()
                  ? "Taken back: the draft \"" + said + "\" is withdrawn. Nothing was built; nothing stands. Say what to make."
                  : "Taken back: the proposal \"" + said + "\" is withdrawn. Nothing was built; the " + thing + " stands as it was (version " + std::to_string(designVersion()) + ").", true, true);
      return;
    }
    // N8 step 3: a sentence NEXA applied to the understood thing is taken back whole - all the transactions of its change,
    // and what NEXA understood before it - when it is the newest thing changed. A change made on the world itself after
    // it (a colour) is newer, and goes first, as before
    if (!revisions_.empty()) {
      const nexa::application::RevisionMove moved = nexa::application::undoRevision(revisions_, world_);
      if (moved.moved()) {
        adoptCurrentRevision();
        std::string reply = nexa::application::takenBackWords(moved.sentence);
        // an open proposal was priced on the version that just left the screen (2026-10-30): it stays, and approving it is refused as stale
        if (proposalOpen()) { t.overlay = Overlay::Clear; reply += " The open proposal was priced on the design before this, so it can no longer be approved; say the change again to price it on what stands."; }
        NEXA_LOG_INFO("Dialogue : \"" + moved.sentence + "\" taken back - " + std::to_string(moved.transactions) + " transactions undone as one; revision " + std::to_string(revisions_.cursor() + 1) + " of " + std::to_string(revisions_.size())
                      + " (hash " + std::to_string(worldHash()) + ", " + std::to_string(pieces()) + " pieces)");
        for (auto& seen : adds_) if (seen.sentence == moved.sentence) recordAdd(seen, nexa::application::Decision::Ask, "taken back");
        t.world_changed = true;
        compose(t, Kind::TakenBack, reply, true, true);
        return;
      }
      if (moved.result == nexa::application::RevisionMove::Result::NothingToMove) { compose(t, Kind::Refused, "There is nothing to take back.", false, true); return; }
      if (moved.result == nexa::application::RevisionMove::Result::CouldNotMove) {
        NEXA_LOG_WARNING("Dialogue : the transactions of \"" + moved.sentence + "\" are not the newest on the log; nothing was taken back");
        compose(t, Kind::Refused, "NEXA could not take that back: something else was changed after it.", false, true);
        return;
      }
      // NotNewest: something was changed on the world itself after the sentence; that goes first, below
    }
    if (!services_.world_undo || !services_.world_undo()) { compose(t, Kind::Refused, "There is nothing to take back.", false, true); return; }
    t.world_changed = true;
    compose(t, Kind::TakenBack, "Taken back.", true, true);
  }

  void redo(Turn& t) {
    // a draft edit taken back is put back (2026-10-31)
    if (proposalOpen() && !approveEvery_ && !draftRedo_.empty()) {
      draftHistory_.push_back(*open_);
      open_ = draftRedo_.back(); draftRedo_.pop_back();
      lastProposalSeen_ = *open_; hasProposalSeen_ = true;
      t.overlay = Overlay::Redraw;
      const std::string last = open_->said.empty() ? std::string() : open_->said.back();
      NEXA_LOG_INFO("Dialogue : draft edit \"" + last + "\" put back; proposal #" + std::to_string(open_->id));
      compose(t, Kind::PutBack, "Put back: \"" + last + "\". The draft is as it was with it: " + draftSummary(*open_) + " Nothing is built.", true, true);
      return;
    }
    // N8 step 3: the sentence taken back last is put back whole, when its transactions are the next to redo; otherwise the
    // world's own redo, as before
    if (!revisions_.empty()) {
      const nexa::application::RevisionMove moved = nexa::application::redoRevision(revisions_, world_);
      if (moved.moved()) {
        adoptCurrentRevision();
        std::string reply = nexa::application::putBackWords(moved.sentence);
        if (proposalOpen()) { t.overlay = Overlay::Clear; reply += " The open proposal was priced on the design before this, so it can no longer be approved; say the change again to price it on what stands."; }
        NEXA_LOG_INFO("Dialogue : \"" + moved.sentence + "\" put back - " + std::to_string(moved.transactions) + " transactions redone as one (hash " + std::to_string(worldHash()) + ", " + std::to_string(pieces()) + " pieces)");
        t.world_changed = true;
        compose(t, Kind::PutBack, reply, true, true);
        return;
      }
    }
    if (!services_.world_redo || !services_.world_redo()) { compose(t, Kind::Refused, "There is nothing to put back.", false, true); return; }
    t.world_changed = true;
    compose(t, Kind::PutBack, "Put back.", true, true);
  }

  /** An appearance said of the thing (2026-10-31): "make it look real" names the finishes NEXA drew it with and their sources
   *  (nothing changes); a colour or a material said of the draft's pieces edits the draft ("take back" undoes it). True when
   *  the words were that. */
  bool answerAppearance(Turn& t, const std::string& said) {
    namespace voc = nexa::planning::vocabulary;
    const std::vector<std::string> toks = voc::wordsOf(said);
    auto has = [&](std::initializer_list<const char*> l) { for (const auto& x : toks) for (const char* w : l) if (x == w) return true; return false; };
    const bool draft = proposalOpen() && !approveEvery_;
    const nexa::planning::CreationPlan* plan = draft ? &open_->plan : (!revisions_.empty() ? &planApplied() : nullptr);
    if (!plan) return false;
    auto layerOf = [](const nexa::planning::PlannedEntity& e) { return e.components.is_object() && e.components.contains("detail") && e.components.at("detail").is_object() ? e.components.at("detail").value("layer", std::string()) : std::string(); };
    auto materialOf = [](const nexa::planning::PlannedEntity& e) { return e.components.is_object() && e.components.contains("material") && e.components.at("material").is_object() ? e.components.at("material").value("name", std::string()) : std::string(); };
    if (has({"colour", "color", "colours", "colors", "paint", "painted", "look", "looks", "finish", "finishes", "texture", "material", "materials"}) && has({"real", "realistic", "natural", "proper", "actual", "lifelike"})) {
      // the surfaces a person sees, by what each piece is for, each as the material the model named and the finish NEXA gives
      // it, with the source of the finish's words, or "no source" when it is NEXA's own
      static const std::vector<std::pair<const char*, const char*>> layers = {{"wall", "the outside walls"}, {"roof", "the roof"}, {"partition", "the inside walls"}, {"slab", "the floors"}, {"shell", "the shell"}, {"opening", "the doors and windows"}};
      std::map<std::string, std::set<std::string>> byLayer;
      for (const auto& e : plan->entities) { const std::string layer = layerOf(e), material = materialOf(e); if (layer.empty() || material.empty()) continue; byLayer[layer].insert(material); }
      auto sourceWords = [](const std::string& title, const std::string& kind) { return kind.rfind("a convention", 0) == 0 || title.rfind("NEXA's own", 0) == 0 ? std::string("NEXA's usual colour, no source") : "NEXA's rendering of the words of " + title.substr(0, title.find(" - ")); };
      auto joined = [](const std::set<std::string>& s) { std::string j; std::size_t n = 0; for (const auto& m : s) { if (n > 0) j += n + 1 == s.size() ? " and " : ", "; j += m; ++n; } return j; };
      auto ownLook = [&](const std::string& m) { if (const nexa::creation::Finish* f = nexa::creation::finishOf(m)) return m + " in " + f->shade + " (" + sourceWords(f->source_title, f->source_kind) + ")"; return m + " (NEXA's usual colour, no source)"; };
      std::string lines;
      std::set<std::string> inTheWalls;
      for (const auto& [layer, plain] : layers) {
        const auto it = byLayer.find(layer);
        if (it == byLayer.end()) continue;
        if (std::string(layer) == "opening") { inTheWalls.insert(it->second.begin(), it->second.end()); continue; }
        std::set<std::string> covered, own;
        const nexa::creation::LayerFinish* lf = nullptr;
        for (const auto& m : it->second)
          if (const nexa::creation::LayerFinish* f = nexa::creation::layerFinishOf(layer, m)) { covered.insert(m); lf = f; }
          else if (std::string(layer) == "wall" || std::string(layer) == "partition") inTheWalls.insert(m);
          else own.insert(m);
        std::string part;
        if (lf) part += "built of " + joined(covered) + ", finished as " + lf->finish + " in " + lf->shade + " (" + sourceWords(lf->source_title, lf->source_kind) + ")";
        for (const auto& m : own) part += (part.empty() ? "" : ", ") + ownLook(m);
        if (!part.empty()) lines += (lines.empty() ? "" : "; ") + std::string(plain) + ": " + part;
      }
      if (!inTheWalls.empty()) {
        std::string part;
        for (const auto& m : inTheWalls) part += (part.empty() ? "" : ", ") + ownLook(m);
        lines += (lines.empty() ? "" : "; ") + std::string("the doors and windows in them: ") + part;
      }
      const std::string thing = nexa::application::amendment_detail::thingWord(draft ? open_->proposed.validated.graph : u_.validated.graph);
      const std::string reply = std::string(draft ? "The draft already shows" : "The " + thing + " shows") + " NEXA's suggested finishes - its own rendering of what a source says, not colours you chose: " + lines
                              + ". Nothing changed. To change one, say for example \"paint the walls white\" or \"make the roof grey\".";
      NEXA_LOG_INFO("Dialogue : \"" + said + "\" answered with the finishes of the " + (draft ? "draft" : "design that stands"));
      compose(t, Kind::Answered, reply, true, true);
      return true;
    }
    if (!draft || !open_->new_design) return false;
    const nexa::intent::ModificationIntent m = nexa::intent::ModificationInterpreter::read(said);
    if (!m.understood || (m.verb != "colour" && m.verb != "material")) return false;
    const std::string what = m.verb == "colour" ? m.new_colour : m.new_material;
    const std::vector<double>* rgb = m.verb == "colour" ? nexa::intent::ModificationInterpreter::colourFor(m.new_colour) : nullptr;
    const Json colour = rgb ? Json::array({(*rgb)[0], (*rgb)[1], (*rgb)[2]}) : nexa::creation::colourFor(what);
    const std::string targetWord = m.target_is_whole || m.target.empty() ? std::string() : voc::wordsOf(m.target).empty() ? std::string() : voc::wordsOf(m.target).back();
    auto matches = [&](const nexa::planning::PlannedEntity& e) {
      const std::string layer = layerOf(e), material = materialOf(e);
      if (layer == "service" || layer == "person" || layer == "room" || material.empty()) return false;
      // a window's glass and a door's panel sit in the wall's layer and take no paint with it: a piece is painted with its
      // layer only when the layer's finish covers its material
      if (nexa::creation::layerFinishCatalogue().count(layer) && !nexa::creation::layerFinishOf(layer, material) && !voc::holdsAll(e.name, m.target)) return false;
      if (targetWord.empty()) return layer == "wall" || layer == "shell" || layer == "roof";
      return voc::sameWord(layer, targetWord) || voc::holdsAll(e.name, m.target);
    };
    Proposal edited = *open_;
    int n = 0;
    for (auto& e : edited.plan.entities) {
      if (!matches(e)) continue;
      e.components["material"]["color"] = colour;
      if (m.verb == "material") e.components["material"]["name"] = what; else e.components["material"]["colour_name"] = what;
      ++n;
    }
    if (n == 0) {
      const std::string reply = "The draft has no piece called '" + m.target + "' to " + (m.verb == "colour" ? "paint" : "change") + ". Say which: the walls, the roof, the doors or the windows.";
      compose(t, Kind::Refused, reply, false, true);
      return true;
    }
    edited.said.push_back(said);
    draftHistory_.push_back(*open_); draftRedo_.clear();
    open_ = edited;
    lastProposalSeen_ = *open_; hasProposalSeen_ = true;
    t.overlay = Overlay::Redraw;
    const std::string reply = std::string(m.verb == "colour" ? "Painted " : "Made ") + std::to_string(n) + " piece" + (n == 1 ? "" : "s") + " of the draft (" + (targetWord.empty() ? std::string("the outside") : m.target) + ") " + what
                            + " - NEXA's rendering of the word \"" + what + "\"; the price does not change, as no finish is priced. Nothing is built. Say \"take back\" to undo it, or \"approve\" to build the draft.";
    NEXA_LOG_INFO("Dialogue : \"" + said + "\" - " + std::to_string(n) + " piece(s) of the draft " + (m.verb == "colour" ? "painted " : "made of ") + what + "; proposal #" + std::to_string(open_->id) + " edited, nothing built");
    compose(t, Kind::Proposed, reply, true, true);
    return true;
  }

  // ---- the state of the conversation, once
  nexa::revision::IRevisionWorld& world_;
  Services services_;
  bool approveEvery_ = false;
  bool hasDesign_ = false;                     // something is understood
  bool replacing_ = false;                     // the world is being emptied for a whole build of this conversation's own
  std::size_t turns_ = 0;
  bool turnOpen_ = false;                      // read() began a turn that change() or frontEnd() finishes
  UnderstandingResult u_;                      // what NEXA understands now
  int revision_ = 0;                           // the plan revision number, counted up
  nexa::creation::UserEdits none_;
  nexa::creation::SynthesisState state_;
  const nexa::creation::SynthesisState emptyState_{};
  Revisions revisions_;
  std::optional<Proposal> open_;               // the proposal open now, or the last one
  std::vector<Proposal> draftHistory_, draftRedo_;   // the draft's own history (2026-10-31): the proposal each edit replaced
  std::uint64_t nextProposalId_ = 1;
  Proposal lastProposalSeen_; bool hasProposalSeen_ = false;   // for the contract: the proposal this sentence made, changed, approved or dropped
  nexa::application::Amendment lastAmendment_; bool hasAmendment_ = false;
  nexa::revision::ChangeOutcome lastChange_; bool hasChange_ = false;
  std::string lastChangeWords_;                // what the last change applied as a difference did, in words
  std::string lastChangeRefusal_, lastChangeRefusalWords_, lastChangeOffer_; bool lastChangePlanRefused_ = false;
  std::string refusal_;                        // NEXA understood the thing but could not build it: why, in the plan's words
  std::vector<OpenQuestionShown> questions_;   // the open questions for the last final build; empty once admitted
  std::size_t lastBuildEntities_ = 0; double lastBuildSeconds_ = 0.0; bool fromKeptAnswers_ = false;
  std::vector<std::string> lastBuildAssumptions_, lastBuildLimitations_, lastBuildNotes_, lastBuildAdded_;
  Json lastBuildAssumed_ = Json::array();
  nexa::planning::ProviderSelection lastSelection_;
  nexa::application::PendingAsk pending_;      // ASK-NOT-GUESS: the question NEXA asked last, answered by the next sentence
  nexa::application::PendingAsk assumedLast_;  // 2026-10-22: what NEXA assumed in the last change instead of asking
  std::vector<AddSeen> adds_;                  // every add this conversation, with the decision taken (4b)
  bool learnedLoaded_ = false;
  std::string learningRecord_;
  nexa::application::TaughtWords taught_;
  std::filesystem::path taughtFile_;
  std::string offered_;                        // the sentence NEXA offers now ("yes" or the button takes it)
  std::string lastRefusalReply_;               // the last reply that was a refusal, for a bare "why?"
  std::string notForTheModel_;                 // why the last unread sentence was not handed to the model
  std::string askedWords_; std::uint64_t askedOnHash_ = 0;   // what the model was asked, and the world then
  std::string said_, readNote_, copiesNote_;   // this turn: what was typed, how it was read, the selected part's copies
  bool pricedAnswer_ = false;                  // this turn's answer prices the design again (checkpoint E)
  std::optional<nexa::revision::OutcomeLedger> ledger_;
  nexa::revision::OutcomeContract last_; bool hasOutcome_ = false;
  nexa::planning::CreationPlan planBefore_;
  std::vector<std::string> addedBefore_;
  nexa::revision::Fingerprints before_;
  std::vector<nexa::revision::StatedFact> statedBefore_;
  std::chrono::steady_clock::time_point turnStart_ = std::chrono::steady_clock::now();
  std::map<std::size_t, std::uint64_t> hashAtRevision_;   // the world's content at each revision, so take back / put back are checked exact
};

}  // namespace nexa::dialogue
