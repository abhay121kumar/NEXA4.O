// One request's stop switch.
//
// Why this exists: on 2026-09-20 the owner closed the Studio window 297.8 s into a run. The engine logged
// `PreExit Game`, and 130 ms later NEXA reported a pass, derived five relations, and then sent a *new* model request -
// 4.2 s of work, and one more question asked of a runtime that was already being torn down. Killing the model process
// is not cancellation: the pipeline never learned that nobody was waiting for the answer any more.
//
// A token is created per request and shared with whatever does the work. Cancelling is one-way and thread-safe: any
// thread may call cancel(); every other thread sees it on its next check. The reason is written before the flag is
// raised, so a reader that observes cancelled() always sees the reason that caused it.
//
// This lives in foundation because both ends need it and foundation is the one layer everything may depend on: the
// model seam (intent) and the understanding pipeline (application) each check the same token.
#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

namespace nexa::foundation {

class CancellationToken {
 public:
  /** Stop this request. The first reason wins, so the original cause is not overwritten by a later, vaguer one. */
  void cancel(std::string reason) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (reason_.empty()) reason_ = reason.empty() ? std::string("the request was cancelled") : std::move(reason);
    }
    cancelled_.store(true, std::memory_order_release);
  }

  bool cancelled() const { return cancelled_.load(std::memory_order_acquire); }

  /** Why it stopped, in words a person can read. Empty until cancel() is called. */
  std::string reason() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return reason_;
  }

 private:
  std::atomic<bool> cancelled_{false};
  mutable std::mutex mutex_;
  std::string reason_;
};

using CancellationTokenPtr = std::shared_ptr<CancellationToken>;

/** True only when a token exists and has been cancelled. No token means nothing asked to stop. */
inline bool stopRequested(const CancellationTokenPtr& token) { return token && token->cancelled(); }

/** The reason, or a neutral one, so a caller never has to test the pointer twice to build a message. */
inline std::string stopReason(const CancellationTokenPtr& token) {
  if (!token) return {};
  const std::string why = token->reason();
  return why.empty() ? std::string("the request was cancelled") : why;
}

}  // namespace nexa::foundation
