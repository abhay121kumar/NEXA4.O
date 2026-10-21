// nexa::learning — the examples a relationship is learned from, and the training loop (owner, 2026-10-19).
//
//   Step 1  provide training examples: the measurements and the known outcome, with where each came from
//   Step 2  calculate a prediction with the current weights and biases
//   Step 3  measure the error against the known outcome
//   Step 4  adjust the parameters to reduce it; repeat across the examples, for as many rounds as the report shows
//           the error still falling, with a part of the examples held out so the report says how the model does on
//           examples it never saw
//
// The examples live in one JSON document (or a .jsonl file, one example per line, as a running record appends them);
// the trained parameters in another (network.hpp). Nothing here knows what the numbers mean.
//
// The pre-N11 learning checkpoint (owner's review, 2026-10-19) added: every example is checked before training (its
// widths, its numbers, its weights) and a training run with a bad one is refused with the reason; an example carries
// the GROUP it belongs to (a scenario, a project, a source) and its PROVENANCE; examples can be split by group, so no
// group is on both sides of the line ("random rows of one generated table" is not a held-out test); the scaling is
// fitted on the training part only; and the report never calls the training score a held-out one.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/learning/network.hpp"

namespace nexa::learning {

struct Example {
  std::vector<double> x;      // the measurements (the input layer's numbers), in the order of the model's input names
  std::vector<double> y;      // the known outcome: a one-hot class, or values
  std::string source;         // where it came from ("owner ruling 2026-10-19", "conversation 2026-10-19 15:36 turn 3")
  std::string note;           // in words, for a person reading the file
  std::string group;          // what it belongs to (a scenario, a project, a source): a group is never split across sets
  std::string provenance;     // what kind of knowledge it is ("owner_confirmed", "reference_measured", "solver_synthetic", ...)
  std::vector<double> w;      // per-output weights; empty: every output counts once
  Json toJson() const {
    Json j{{"x", x}, {"y", y}, {"source", source}, {"note", note}};
    if (!group.empty()) j["group"] = group;
    if (!provenance.empty()) j["provenance"] = provenance;
    if (!w.empty()) j["w"] = w;
    return j;
  }
  static Example fromJson(const Json& j) {
    Example e; e.x = j.at("x").get<std::vector<double>>(); e.y = j.at("y").get<std::vector<double>>(); e.source = j.value("source", std::string()); e.note = j.value("note", std::string());
    e.group = j.value("group", std::string()); e.provenance = j.value("provenance", std::string());
    if (j.contains("w")) e.w = j.at("w").get<std::vector<double>>();
    return e;
  }
  /** The example's identity: a hash of what it says (numbers, provenance, group), for the manifest. */
  std::string identity() const {
    char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(toJson().dump())));
    return b;
  }
};

struct Examples {
  std::vector<std::string> input_names, output_names;
  std::vector<Example> items;
  Json toJson() const { Json j{{"format", "nexa.learning.examples/v1"}, {"input_names", input_names}, {"output_names", output_names}, {"items", Json::array()}}; for (const auto& e : items) j["items"].push_back(e.toJson()); return j; }
  static bool load(const std::string& path, Examples& out) {
    std::ifstream in(path, std::ios::binary); if (!in) return false;
    try {
      Json j; in >> j;
      if (j.value("format", std::string()) != "nexa.learning.examples/v1") return false;
      out.input_names = j.value("input_names", std::vector<std::string>{}); out.output_names = j.value("output_names", std::vector<std::string>{});
      out.items.clear(); for (const auto& ij : j.at("items")) out.items.push_back(Example::fromJson(ij));
      return true;
    } catch (const std::exception&) { return false; }
  }
  bool save(const std::string& path) const { std::ofstream o(path, std::ios::binary | std::ios::trunc); if (!o) return false; o << toJson().dump(1); return static_cast<bool>(o); }
  /** One more example appended to a running record (.jsonl): one line, never a rewrite, safe beside a running app. */
  static bool appendLine(const std::string& path, const Example& e) { std::ofstream o(path, std::ios::binary | std::ios::app); if (!o) return false; o << e.toJson().dump() << "\n"; return static_cast<bool>(o); }
  /** Every readable line of a record; a line that cannot be read is counted in `unreadable`, never silently lost. */
  static std::vector<Example> loadLines(const std::string& path, std::size_t* unreadable = nullptr) {
    std::vector<Example> out; std::ifstream in(path, std::ios::binary); std::size_t bad = 0;
    for (std::string line; std::getline(in, line);) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (out.empty() && bad == 0 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);   // a byte-order mark an editor wrote
      if (line.empty()) continue;
      try { out.push_back(Example::fromJson(Json::parse(line))); } catch (const std::exception&) { ++bad; }
    }
    if (unreadable) *unreadable = bad;
    return out;
  }
  /** A hash of every example in order, for the manifest: the same data gives the same hash. */
  std::string identity() const {
    std::string all; for (const auto& e : items) all += e.identity();
    char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(all)));
    return b;
  }
};

/** How the examples are divided before training. */
enum class Split {
  RandomRows,   // a share of rows at random (the ask decider's prototype); NOT a test on independent examples
  ByGroup       // whole groups: a group's hash places it in test, validation or training, fixed before training
};
inline const char* name(Split s) { return s == Split::ByGroup ? "by-group" : "random-rows"; }

/** Where a group goes when splitting by group: "test" (1 in `test_one_in`), "validation" (the next 1 in
 *  `validation_one_in`), else "train". Fixed by the group's name alone, so the test membership is known before training
 *  and never changes when examples are added to other groups. */
inline std::string splitOfGroup(const std::string& group, int test_one_in = 5, int validation_one_in = 5) {
  const std::uint64_t h = nexa::foundation::fnv1a64("nexa.split/v1|" + group);
  if (test_one_in > 0 && h % static_cast<std::uint64_t>(test_one_in) == 0) return "test";
  if (validation_one_in > 0 && (h / 7) % static_cast<std::uint64_t>(validation_one_in) == 0) return "validation";
  return "train";
}

struct TrainingConfig {
  std::vector<std::size_t> hidden{8};   // the hidden layers' widths
  int epochs = 400;                     // rounds over the examples
  double rate = 0.05;                   // how far each adjustment goes
  double momentum = 0.9;
  double holdout = 0.2;                 // RandomRows: the share of rows kept aside
  std::uint32_t seed = 7;
  Output output = Output::Classes;
  Split split = Split::RandomRows;
  int test_one_in = 5, validation_one_in = 5;   // ByGroup
};

struct TrainingReport {
  int epochs = 0; std::size_t trained_on = 0, held_out = 0, validation = 0;
  double first_loss = 0, last_loss = 0;             // mean error per example on the training part, first and last round
  double train_accuracy = 0, holdout_accuracy = std::numeric_limits<double>::quiet_NaN();   // NaN: nothing was held out
  double holdout_loss = std::numeric_limits<double>::quiet_NaN();
  std::vector<double> loss_by_epoch;
  std::string split = "random-rows";
  std::vector<std::string> problems;                // why training was refused; empty when it ran
  bool ok() const { return problems.empty(); }
  bool hasHoldout() const { return held_out > 0; }
  Json toJson() const {
    Json j{{"epochs", epochs}, {"trained_on", trained_on}, {"held_out", held_out}, {"validation", validation}, {"split", split}, {"first_loss", first_loss}, {"last_loss", last_loss}, {"train_accuracy", train_accuracy}, {"problems", problems}};
    j["holdout_accuracy"] = hasHoldout() ? Json(holdout_accuracy) : Json(nullptr);
    j["holdout_loss"] = hasHoldout() ? Json(holdout_loss) : Json(nullptr);
    return j;
  }
  std::string line() const {
    if (!ok()) return "training refused: " + problems.front();
    char b[320];
    if (hasHoldout())
      std::snprintf(b, sizeof b, "%d rounds over %zu examples (%zu held out, split %s): error %.4f -> %.4f; right on %.0f%% of the training examples and %.0f%% of the held-out ones",
                    epochs, trained_on, held_out, split.c_str(), first_loss, last_loss, 100 * train_accuracy, 100 * holdout_accuracy);
    else
      std::snprintf(b, sizeof b, "%d rounds over %zu examples (none held out): error %.4f -> %.4f; right on %.0f%% of the training examples; no held-out score",
                    epochs, trained_on, first_loss, last_loss, 100 * train_accuracy);
    return b;
  }
};

/** Why `data` cannot be trained on, or empty: every example as wide as the names (or the first example), finite, with
 *  weights of the output width; class targets not negative. */
inline std::vector<std::string> checkExamples(const Examples& data) {
  std::vector<std::string> out;
  const std::size_t width = !data.input_names.empty() ? data.input_names.size() : (data.items.empty() ? 0 : data.items.front().x.size());
  const std::size_t outs = !data.output_names.empty() ? data.output_names.size() : (data.items.empty() ? 0 : data.items.front().y.size());
  for (std::size_t k = 0; k < data.items.size() && out.size() < 5; ++k) {
    const Example& e = data.items[k];
    const std::string at = "example " + std::to_string(k + 1) + (e.source.empty() ? std::string() : " (" + e.source + ")");
    if (e.x.size() != width) out.push_back(at + " has " + std::to_string(e.x.size()) + " inputs; " + std::to_string(width) + " expected");
    else if (!allFinite(e.x)) out.push_back(at + " has an input that is not finite");
    if (e.y.size() != outs) out.push_back(at + " has " + std::to_string(e.y.size()) + " outputs; " + std::to_string(outs) + " expected");
    else if (!allFinite(e.y)) out.push_back(at + " has an outcome that is not finite");
    if (!e.w.empty() && (e.w.size() != outs || !allFinite(e.w) || std::any_of(e.w.begin(), e.w.end(), [](double v) { return v < 0.0; }))) out.push_back(at + " has weights that are not one finite, non-negative number per output");
  }
  return out;
}

/** Centre and scale of each input over `items` (the training part only: the held-out parts are never looked at). */
inline Scaling scalingOf(const std::vector<Example>& items, std::size_t width) {
  Scaling s; s.mean.assign(width, 0.0); s.scale.assign(width, 1.0);
  if (items.empty()) return s;
  for (const auto& e : items) for (std::size_t i = 0; i < width && i < e.x.size(); ++i) s.mean[i] += e.x[i];
  for (auto& m : s.mean) m /= static_cast<double>(items.size());
  std::vector<double> var(width, 0.0);
  for (const auto& e : items) for (std::size_t i = 0; i < width && i < e.x.size(); ++i) var[i] += (e.x[i] - s.mean[i]) * (e.x[i] - s.mean[i]);
  for (std::size_t i = 0; i < width; ++i) { const double sd = std::sqrt(var[i] / static_cast<double>(items.size())); s.scale[i] = sd > 1e-9 ? sd : 1.0; }
  return s;
}

/** Classes: the highest score is the known class. Values: the mean absolute difference is under a tenth. */
inline bool right(const Network& n, const Example& e) {
  const auto p = n.predict(e.x);
  if (p.size() != e.y.size() || p.empty()) return false;
  if (n.output() == Output::Classes) { std::size_t best = 0, want = 0; for (std::size_t i = 1; i < p.size(); ++i) { if (p[i] > p[best]) best = i; if (e.y[i] > e.y[want]) want = i; } return best == want; }
  double err = 0; for (std::size_t i = 0; i < p.size(); ++i) err += std::fabs(p[i] - e.y[i]); return err / static_cast<double>(std::max<std::size_t>(1, p.size())) < 0.1;
}

/** The examples of one split, by group ("train", "validation", "test"). */
inline std::vector<Example> examplesIn(const std::vector<Example>& all, const std::string& which, const TrainingConfig& cfg) {
  std::vector<Example> out;
  for (const auto& e : all) if (splitOfGroup(e.group.empty() ? e.source : e.group, cfg.test_one_in, cfg.validation_one_in) == which) out.push_back(e);
  return out;
}

/** The whole loop. Deterministic for a seed. Refused (report.problems, an untrained network) when an example is bad.
 *  RandomRows: rows shuffled, a share held out. ByGroup: the test groups are held out, the validation groups are
 *  reported apart, the network trains on the training groups only. */
inline Network train(const Examples& data, const TrainingConfig& cfg, TrainingReport& report) {
  report = TrainingReport{}; report.split = name(cfg.split);
  report.problems = checkExamples(data);
  std::mt19937 rng(cfg.seed);
  std::vector<Example> all = data.items;
  const std::size_t width = !data.input_names.empty() ? data.input_names.size() : (all.empty() ? 0 : all.front().x.size());
  const std::size_t outs = !data.output_names.empty() ? data.output_names.size() : (all.empty() ? 0 : all.front().y.size());
  std::vector<std::size_t> sizes{width}; for (auto h : cfg.hidden) sizes.push_back(h); sizes.push_back(outs);
  if (!report.ok() || width == 0 || outs == 0) { if (report.ok()) report.problems.push_back("the examples name no inputs or no outputs"); return Network(sizes, cfg.output, cfg.seed); }
  std::vector<Example> test, validation, trainSet;
  if (cfg.split == Split::ByGroup) {
    trainSet = examplesIn(all, "train", cfg); validation = examplesIn(all, "validation", cfg); test = examplesIn(all, "test", cfg);
  } else {
    std::shuffle(all.begin(), all.end(), rng);
    const std::size_t held = all.size() >= 5 ? static_cast<std::size_t>(std::floor(cfg.holdout * static_cast<double>(all.size()))) : 0;
    test.assign(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(held)); trainSet.assign(all.begin() + static_cast<std::ptrdiff_t>(held), all.end());
  }
  Network n(sizes, cfg.output, cfg.seed);
  n.name(data.input_names, data.output_names);
  n.setScaling(scalingOf(trainSet, width));
  report.trained_on = trainSet.size(); report.held_out = test.size(); report.validation = validation.size();
  for (int epoch = 0; epoch < cfg.epochs; ++epoch) {
    std::shuffle(trainSet.begin(), trainSet.end(), rng);
    double sum = 0; for (const auto& e : trainSet) sum += n.learn(e.x, e.y, cfg.rate, cfg.momentum, e.w);
    const double mean = trainSet.empty() ? 0.0 : sum / static_cast<double>(trainSet.size());
    report.loss_by_epoch.push_back(mean);
    if (epoch == 0) report.first_loss = mean;
    report.last_loss = mean; report.epochs = epoch + 1;
  }
  std::size_t ok = 0; for (const auto& e : trainSet) if (right(n, e)) ++ok;
  report.train_accuracy = trainSet.empty() ? 0.0 : static_cast<double>(ok) / static_cast<double>(trainSet.size());
  if (!test.empty()) {
    std::size_t okTest = 0; double testLoss = 0; for (const auto& e : test) { if (right(n, e)) ++okTest; testLoss += n.loss(e.x, e.y, e.w); }
    report.holdout_accuracy = static_cast<double>(okTest) / static_cast<double>(test.size());
    report.holdout_loss = testLoss / static_cast<double>(test.size());
  }
  return n;
}

}  // namespace nexa::learning
