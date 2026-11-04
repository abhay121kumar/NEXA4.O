// nexa::application — the revisions of what NEXA understood, so a sentence can be taken back and put back (N8 step 3).
//
// Every sentence that changes the thing makes a new revision: what was said, what NEXA understood after it, the plan
// the world was built from, the builder's own record of that world, and the world transactions that took the standing
// world there from the revision before. "Take that back" moves to the revision before, "put that back" to the one after;
// a new sentence after taking something back drops what was taken back, as every undo history does.
//
// This type only holds the record. Moving the WORLD is the caller's: it undoes (or redoes) the revision's transactions
// as one group through the world's own transaction log, which restores ids and content exactly, and only then moves the
// cursor here. Holding the record apart from the log keeps one thing per type (the log knows transactions, this knows
// sentences and understandings) and keeps this layer free of the builder: `Built` is whatever the caller's builder keeps
// about a world it built (the synthesiser's key-to-entity state), opaque here.
//
// Threads: a value type with no locks. The Studio uses it on the game thread only, where the world is written; the CLI
// on its one thread. Nothing in it waits or calls out, so it cannot deadlock.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nexa/application/nexa_application.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::application {

template <class Built>
class RevisionHistory {
 public:
  struct Revision {
    std::string sentence;                     // what the person said ("" for the first build)
    UnderstandingResult understanding;        // what NEXA understood after it
    nexa::planning::CreationPlan plan;        // the plan the standing world was built from
    Built built;                              // the builder's record of that world
    std::vector<std::uint64_t> transactions;  // what took the world here from the revision before, in the order applied
    // the world log's newest transaction when this revision became current: while the log's newest is still this one,
    // nothing else has been changed since, and "take that back" means this revision (else it means the newer change)
    std::uint64_t log_top = 0;
    // the design's version (2026-10-30, the owner's budget-aware design): given when the revision is kept, from a count
    // that never goes back, so no two revisions of a session ever share one - a proposal names the version it was priced
    // on, and an approval is refused when another version stands. Taking back and putting back return to a revision with
    // the version it had.
    std::uint64_t version = 0;
  };

  /** `keep`: how many revisions are kept; the oldest go first, and then cannot be returned to. Bounded memory: a
   *  revision holds an understanding and a plan (tens of kilobytes for a home). */
  explicit RevisionHistory(std::size_t keep = 32) : keep_(keep < 2 ? 2 : keep) {}

  /** A thing built anew: the history starts again from it (nothing before it can be returned to through the world).
   *  `keepItsVersion`: the same design started again (its first build finished in two steps: the rest of the answer refined
   *  what stood), so it keeps the version it had (2026-10-30: the owner's first house was "version 3"). */
  void start(Revision first, bool keepItsVersion = false) {
    if (!keepItsVersion || first.version == 0) first.version = next_version_++;
    revisions_.clear(); revisions_.push_back(std::move(first)); cursor_ = 0;
  }
  /** A sentence applied: what was taken back and not put back is dropped, and this becomes the current revision. */
  void push(Revision next) {
    if (revisions_.empty()) { start(std::move(next)); return; }
    next.version = next_version_++;
    revisions_.resize(cursor_ + 1);
    revisions_.push_back(std::move(next)); cursor_ = revisions_.size() - 1;
    while (revisions_.size() > keep_) { revisions_.erase(revisions_.begin()); --cursor_; }
  }
  /** Nothing kept any more; the count of versions goes on, so a version is never given twice in a session. */
  void forget() { revisions_.clear(); cursor_ = 0; }
  /** A fact about the thing itself, said after it was made, that changes nothing in any version of it (2026-10-30,
   *  checkpoint E: where it is built, when its rules size nothing differently): written into every kept version's
   *  understanding, so taking a change back never loses it. No version, plan or world changes. */
  template <class Note> void noteOnEvery(Note&& note) { for (auto& r : revisions_) note(r.understanding); }

  bool empty() const { return revisions_.empty(); }
  std::size_t size() const { return revisions_.size(); }
  std::size_t cursor() const { return cursor_; }
  const Revision& current() const { return revisions_.at(cursor_); }

  /** The revision "take that back" leaves (its transactions are the ones to undo, newest first); null when there is none. */
  const Revision* toTakeBack() const { return !revisions_.empty() && cursor_ > 0 ? &revisions_[cursor_] : nullptr; }
  /** The revision "put that back" returns to (its transactions are the ones to redo, in order); null when there is none. */
  const Revision* toPutBack() const { return cursor_ + 1 < revisions_.size() ? &revisions_[cursor_ + 1] : nullptr; }
  /** Called once the world has been moved: the cursor follows it. */
  void tookBack() { if (cursor_ > 0) --cursor_; }
  void putBack() { if (cursor_ + 1 < revisions_.size()) ++cursor_; }

 private:
  std::vector<Revision> revisions_;
  std::size_t cursor_ = 0;
  std::size_t keep_;
  std::uint64_t next_version_ = 1;   // the next version given; never reset
};

// ---- moving the world with the revisions (N8 step 3; one function for the Studio and the CLI, 2026-10-14)
//
// The plan asked that "take that back" and "put that back" go through ONE application function, so what the CLI proves
// is what the Studio does. The world's log is reached through this small contract: the Studio's kernel and the CLI's
// log each adapt to it in a few lines. No world type is named here, so this layer stays free of the world and the
// builder, as the dependency contract requires.
class IRevisionLog {
 public:
  virtual ~IRevisionLog() = default;
  /** Undo exactly these transactions as one, all or none; false (and nothing moved) when they are not the newest. */
  virtual bool undoGroup(const std::vector<std::uint64_t>& numbers) = 0;
  /** Redo exactly these transactions as one, all or none; false (and nothing moved) when they are not the next to redo. */
  virtual bool redoGroup(const std::vector<std::uint64_t>& numbers) = 0;
  virtual bool canRedoGroup(const std::vector<std::uint64_t>& numbers) const = 0;
  /** The newest transaction on the log (0 when the log is empty). */
  virtual std::uint64_t newestTransaction() const = 0;
};

struct RevisionMove {
  enum class Result {
    Moved,          // the world and the cursor moved together
    NothingToMove,  // no revision to take back (or put back)
    NotNewest,      // something was changed on the world after the sentence: it must go first
    CouldNotMove    // the log refused the group although it looked next; nothing moved
  } result = Result::NothingToMove;
  std::string sentence;          // the sentence taken back or put back, without its own end mark (for quoting)
  std::size_t transactions = 0;  // how many transactions moved as one
  bool moved() const { return result == Result::Moved; }
};

/** A sentence quoted back without its own end mark: "Make the first floor 50 cm taller." -> Make the first floor 50 cm taller */
inline std::string sentenceForQuoting(std::string s) {
  while (!s.empty() && (s.back() == '.' || s.back() == '?' || s.back() == '!')) s.pop_back();
  return s;
}
inline std::string takenBackWords(const std::string& said) { return "Taken back: \"" + said + "\". The home is as it was."; }
inline std::string putBackWords(const std::string& said) { return "Put back: \"" + said + "\"."; }

/** "Take that back": the current revision's whole change is undone through the log and the cursor moves to the revision
 *  before - only when that change is still the newest thing on the log. The world moves first, the cursor only then. */
template <class Built>
RevisionMove undoRevision(RevisionHistory<Built>& revisions, IRevisionLog& log) {
  RevisionMove m;
  if (revisions.empty()) return m;
  if (log.newestTransaction() != revisions.current().log_top) { m.result = RevisionMove::Result::NotNewest; return m; }
  const auto* leaving = revisions.toTakeBack();
  if (!leaving) return m;
  m.sentence = sentenceForQuoting(leaving->sentence);
  m.transactions = leaving->transactions.size();
  if (!log.undoGroup(leaving->transactions)) { m.result = RevisionMove::Result::CouldNotMove; return m; }
  revisions.tookBack();
  m.result = RevisionMove::Result::Moved;
  return m;
}

/** "Put that back": the revision taken back last is redone through the log and becomes current again - when its
 *  transactions are the next to redo (a change without transactions needs the log untouched since). */
template <class Built>
RevisionMove redoRevision(RevisionHistory<Built>& revisions, IRevisionLog& log) {
  RevisionMove m;
  if (revisions.empty()) return m;
  const auto* returning = revisions.toPutBack();
  if (!returning) return m;
  m.sentence = sentenceForQuoting(returning->sentence);
  m.transactions = returning->transactions.size();
  const bool next = log.canRedoGroup(returning->transactions) && (!returning->transactions.empty() || log.newestTransaction() == revisions.current().log_top);
  if (!next) { m.result = RevisionMove::Result::NotNewest; return m; }
  if (!log.redoGroup(returning->transactions)) { m.result = RevisionMove::Result::CouldNotMove; return m; }
  revisions.putBack();
  m.result = RevisionMove::Result::Moved;
  return m;
}

}  // namespace nexa::application
