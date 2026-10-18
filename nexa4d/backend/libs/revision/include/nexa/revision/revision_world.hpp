// nexa::revision — what the change path needs from a standing world (N8, 2026-10-14).
//
// A change to the understood thing is written into the world through creation's sink contract (every piece that
// changes, as transactions), and taken back or put back through application's revision-log contract (those same
// transactions, undone or redone as one). This one interface joins the two, so the function that applies a change and
// the functions that move it back and forth are written ONCE, for the Studio and the CLI alike (the N8 plan: "the
// Studio and the CLI both go through the same application functions, so the CLI tests prove what the Studio does").
// The Studio adapts its kernel to it; the CLI and the unit tests adapt their log; each in a few lines.
//
// Threads: no state of its own. Whoever implements it says on which thread it may be used (the Studio: the game thread).
#pragma once

#include "nexa/application/revision_history.hpp"
#include "nexa/creation/synthesis.hpp"

namespace nexa::revision {

class IRevisionWorld : public nexa::creation::IWorldSink, public nexa::application::IRevisionLog {
 public:
  ~IRevisionWorld() override = default;
};

}  // namespace nexa::revision
