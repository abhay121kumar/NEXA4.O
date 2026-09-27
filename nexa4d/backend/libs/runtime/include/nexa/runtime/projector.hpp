// nexa::runtime — IWorldProjector: the seam between the kernel and whatever draws it.
//
// The kernel is the truth; a projection is a disposable picture of it. A renderer (the Unreal projection subsystem, a
// test double, a headless recorder) implements this interface and is handed to the composition root, which owns the
// kernel. The kernel never calls a renderer directly and never knows one exists; the application that owns the tick
// asks the projector to follow the kernel's deltas. Nothing here mentions actors, meshes or an engine.
#pragma once

#include "nexa/runtime/kernel.hpp"

namespace nexa::runtime {

class IWorldProjector {
 public:
  virtual ~IWorldProjector() = default;
  /** A short name for the log: "unreal-actors", "null". */
  virtual const char* projectorId() const = 0;
  /** Project the whole world afresh (a load, a renderer restart). Whatever was projected before is discarded. */
  virtual void projectAll(const WorldKernel& kernel) = 0;
  /** Follow one delta: added entities appear, changed ones are reconfigured, removed ones disappear. */
  virtual void projectDelta(const WorldKernel& kernel, const Delta& delta) = 0;
  /** Drop every projected thing; the kernel is untouched. */
  virtual void clearProjection() = 0;
};

/** A projector that draws nothing: for the CLI, headless runs and tests. */
class NullProjector final : public IWorldProjector {
 public:
  const char* projectorId() const override { return "null"; }
  void projectAll(const WorldKernel&) override { ++projections; }
  void projectDelta(const WorldKernel&, const Delta& d) override { deltas += d.entries.size(); }
  void clearProjection() override { ++clears; }
  std::size_t projections = 0, deltas = 0, clears = 0;
};

}  // namespace nexa::runtime
