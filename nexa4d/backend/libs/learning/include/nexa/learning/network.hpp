// nexa::learning — one mathematical unit that learns a relationship from examples (owner, 2026-10-19: "a program that
// learns a relationship between the measurements and the outcome ... instead of manually writing every decision rule").
//
// A small dense network: an input layer that receives the numbers, hidden layers that apply successive transformations
// (a weighted sum, then a bend), and an output layer that gives the model's answer - a score for each class, or a
// predicted value. Its parameters (the weights and biases) are learned from examples by the loop the owner described:
// predict with the current parameters, measure the error against the known outcome, adjust the parameters to reduce
// it (gradient descent with momentum), repeat across the examples. Everything is local: the parameters are a JSON
// document on disk, nothing leaves the machine, nothing is fetched.
//
// What this file is and is not: the mechanism (forward, backward, update, save, load), with no knowledge of homes or
// sentences in it. Who feeds it which numbers, and what the outcome means, is the caller's (see ask_decider.hpp).
// Pure, deterministic (the seed is a parameter), header-only, no threads.
//
// Checked, never silent (owner's review, 2026-10-19 - pre-N11 learning checkpoint, step 1): an input or a target of
// the wrong width, or holding a number that is not finite, is refused - `predict` returns nothing, `loss` returns NaN,
// `learn` changes nothing - and `check` says why; a parameter file whose shapes do not agree, or that holds a number
// that is not finite, is refused when read. Until then a short input was silently truncated and a short target read
// past its end.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::learning {

using nexa::foundation::Json;

/** What the output layer gives: scores that sum to one across classes, or plain values. */
enum class Output { Classes, Values };

struct Layer {
  std::vector<std::vector<double>> w;   // [out][in]
  std::vector<double> b;                // [out]
  std::size_t in() const { return w.empty() ? 0 : w[0].size(); }
  std::size_t out() const { return b.size(); }
};

inline bool allFinite(const std::vector<double>& v) { return std::all_of(v.begin(), v.end(), [](double d) { return std::isfinite(d); }); }

/** The normalisation of the inputs the network was trained with: every input is centred and scaled the same way at
 *  training and at use, so a measurement in metres and a count of floors weigh alike. Fitted on the training part
 *  only (training.hpp). */
struct Scaling {
  std::vector<double> mean, scale;
  std::vector<double> apply(const std::vector<double>& x) const {
    std::vector<double> z(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) z[i] = i < mean.size() && i < scale.size() && scale[i] > 0 ? (x[i] - mean[i]) / scale[i] : x[i];
    return z;
  }
};

/** The gradient of one example's error with respect to every weight and bias, in the layers' own shape. */
struct Gradients { std::vector<Layer> layers; double loss = 0.0; };

class Network {
 public:
  Network() = default;
  /** `sizes`: the input width, each hidden width, the output width, e.g. {9, 8, 2}. */
  Network(std::vector<std::size_t> sizes, Output output, std::uint32_t seed = 7) : output_(output), sizes_(std::move(sizes)) {
    std::mt19937 rng(seed);
    for (std::size_t l = 1; l < sizes_.size(); ++l) {
      Layer L; L.b.assign(sizes_[l], 0.0); L.w.assign(sizes_[l], std::vector<double>(sizes_[l - 1], 0.0));
      const double limit = std::sqrt(6.0 / static_cast<double>(sizes_[l - 1] + sizes_[l]));   // Glorot: the usual start
      std::uniform_real_distribution<double> u(-limit, limit);
      for (auto& row : L.w) for (auto& v : row) v = u(rng);
      layers_.push_back(std::move(L));
    }
  }

  std::size_t inputs() const { return sizes_.empty() ? 0 : sizes_.front(); }
  std::size_t outputs() const { return sizes_.empty() ? 0 : sizes_.back(); }
  Output output() const { return output_; }
  const std::vector<std::size_t>& sizes() const { return sizes_; }
  std::size_t parameters() const { std::size_t n = 0; for (const auto& L : layers_) n += L.b.size() + L.b.size() * L.in(); return n; }
  const std::vector<std::string>& inputNames() const { return input_names_; }
  const std::vector<std::string>& outputNames() const { return output_names_; }
  void name(std::vector<std::string> in, std::vector<std::string> out) { input_names_ = std::move(in); output_names_ = std::move(out); }
  void setScaling(Scaling s) { scaling_ = std::move(s); }
  const Scaling& scaling() const { return scaling_; }
  const std::vector<Layer>& layers() const { return layers_; }
  std::vector<Layer>& layers() { return layers_; }

  // ---- what may be handed to the network
  /** Empty when `x` can be an input: as wide as the input layer, every number finite. Otherwise why not. */
  std::string checkInput(const std::vector<double>& x) const {
    if (sizes_.size() < 2 || layers_.empty()) return "the network has no layers";
    if (x.size() != inputs()) return "the input has " + std::to_string(x.size()) + " numbers; the network takes " + std::to_string(inputs());
    if (!allFinite(x)) return "the input holds a number that is not finite";
    return {};
  }
  /** Empty when `target` (and `weights`, when given) can be learned from: as wide as the output layer, finite; a class
   *  target is a set of non-negative scores. Otherwise why not. */
  std::string checkTarget(const std::vector<double>& target, const std::vector<double>& weights = {}) const {
    if (target.size() != outputs()) return "the target has " + std::to_string(target.size()) + " numbers; the network gives " + std::to_string(outputs());
    if (!allFinite(target)) return "the target holds a number that is not finite";
    if (output_ == Output::Classes && std::any_of(target.begin(), target.end(), [](double t) { return t < 0.0; })) return "a class target cannot be negative";
    if (!weights.empty()) {
      if (weights.size() != outputs()) return "the weights have " + std::to_string(weights.size()) + " numbers; the network gives " + std::to_string(outputs());
      if (!allFinite(weights) || std::any_of(weights.begin(), weights.end(), [](double w) { return w < 0.0; })) return "a weight must be finite and not negative";
    }
    return {};
  }

  /** The forward pass: the input layer receives x, each hidden layer applies its transformation, the output layer gives
   *  the answer. Classes: scores that sum to one (softmax). Values: the raw outputs. Empty when `x` is refused. */
  std::vector<double> predict(const std::vector<double>& x) const {
    if (!checkInput(x).empty()) return {};
    std::vector<std::vector<double>> acts;
    return forward(scaling_.apply(x), acts);
  }
  /** The class with the highest score (Classes), with that score; {0, 0} when the input is refused. */
  std::pair<std::size_t, double> classify(const std::vector<double>& x) const {
    const auto p = predict(x);
    std::size_t best = 0; for (std::size_t i = 1; i < p.size(); ++i) if (p[i] > p[best]) best = i;
    return {best, p.empty() ? 0.0 : p[best]};
  }

  /** One example's error against the known outcome: cross-entropy for classes (the target's scores), half the squared
   *  error for values; each output's share weighted by `weights` when given (0 = this output does not count). NaN when
   *  the input or the target is refused. */
  double loss(const std::vector<double>& x, const std::vector<double>& target, const std::vector<double>& weights = {}) const {
    if (!checkInput(x).empty() || !checkTarget(target, weights).empty()) return std::numeric_limits<double>::quiet_NaN();
    return lossOf(predict(x), target, weights);
  }

  /** Back propagation on ONE example: the gradient of its error with respect to every weight and bias, nothing changed.
   *  Empty layers (and NaN loss) when the example is refused. Checked against finite differences in learning_tests. */
  Gradients gradients(const std::vector<double>& x, const std::vector<double>& target, const std::vector<double>& weights = {}) const {
    Gradients g; g.loss = std::numeric_limits<double>::quiet_NaN();
    if (!checkInput(x).empty() || !checkTarget(target, weights).empty()) return g;
    std::vector<std::vector<double>> acts;   // acts[0] = input, acts[l] = output of layer l
    const auto p = forward(scaling_.apply(x), acts);
    g.loss = lossOf(p, target, weights);
    // the error at the output: for softmax with cross-entropy and for values with squared error, both are (p - target);
    // a weighted cross-entropy over classes is (sum(w t) p - w t), which is the same when the weights are all one
    std::vector<double> delta(p.size());
    if (output_ == Output::Classes && !weights.empty()) {
      double wt = 0; for (std::size_t i = 0; i < p.size(); ++i) wt += weights[i] * target[i];
      for (std::size_t i = 0; i < p.size(); ++i) delta[i] = wt * p[i] - weights[i] * target[i];
    } else {
      for (std::size_t i = 0; i < p.size(); ++i) delta[i] = (p[i] - target[i]) * (weights.empty() ? 1.0 : weights[i]);
    }
    g.layers.resize(layers_.size());
    for (std::size_t l = layers_.size(); l-- > 0;) {
      const Layer& L = layers_[l];
      Layer& G = g.layers[l];
      G.b.assign(L.b.size(), 0.0); G.w.assign(L.b.size(), std::vector<double>(L.in(), 0.0));
      const std::vector<double>& in = acts[l];
      std::vector<double> next(in.size(), 0.0);
      for (std::size_t o = 0; o < L.b.size(); ++o) {
        for (std::size_t i = 0; i < in.size(); ++i) { next[i] += delta[o] * L.w[o][i]; G.w[o][i] = delta[o] * in[i]; }
        G.b[o] = delta[o];
      }
      if (l > 0) for (std::size_t i = 0; i < next.size(); ++i) next[i] *= (1.0 - in[i] * in[i]);   // through tanh: derivative 1 - a^2
      delta = std::move(next);
    }
    return g;
  }

  /** Step 2 to 4 of the loop on ONE example: predict, measure the error, adjust every weight and bias a little against
   *  the gradient, with momentum so the adjustments do not zigzag. Returns the error before the step; NaN, and nothing
   *  changed, when the example is refused. */
  double learn(const std::vector<double>& x, const std::vector<double>& target, double rate, double momentum = 0.9, const std::vector<double>& weights = {}) {
    const Gradients g = gradients(x, target, weights);
    if (g.layers.size() != layers_.size()) return g.loss;
    if (velocity_.size() != layers_.size()) velocity_.assign(layers_.size(), Layer{});
    for (std::size_t l = 0; l < layers_.size(); ++l) {
      Layer& L = layers_[l]; Layer& V = velocity_[l]; const Layer& G = g.layers[l];
      if (V.b.size() != L.b.size()) { V.b.assign(L.b.size(), 0.0); V.w.assign(L.b.size(), std::vector<double>(L.in(), 0.0)); }
      for (std::size_t o = 0; o < L.b.size(); ++o) {
        for (std::size_t i = 0; i < L.in(); ++i) { V.w[o][i] = momentum * V.w[o][i] - rate * G.w[o][i]; L.w[o][i] += V.w[o][i]; }
        V.b[o] = momentum * V.b[o] - rate * G.b[o];
        L.b[o] += V.b[o];
      }
    }
    return g.loss;
  }

  // ---- the parameters on disk: one JSON document, read back exactly, refused when it does not agree with itself
  Json toJson() const {
    Json j{{"format", "nexa.learning.network/v1"}, {"output", output_ == Output::Classes ? "classes" : "values"}, {"sizes", sizes_},
           {"input_names", input_names_}, {"output_names", output_names_}, {"scaling", {{"mean", scaling_.mean}, {"scale", scaling_.scale}}}, {"layers", Json::array()}};
    for (const auto& L : layers_) j["layers"].push_back(Json{{"w", L.w}, {"b", L.b}});
    return j;
  }
  /** The model's identity: a hash of its parameters as written, the same after save and load (16 hex digits). */
  std::string identity() const {
    char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(toJson().dump())));
    return b;
  }
  /** Reads a parameter document; false with `why` when it is not one this network can be: an unknown format, sizes
   *  that do not describe at least an input and an output layer, layers whose shapes disagree with the sizes, scaling
   *  or names of the wrong width, or any number that is not finite. */
  static bool parse(const Json& j, Network& out, std::string& why) {
    try {
      if (!j.is_object() || j.value("format", std::string()) != "nexa.learning.network/v1") { why = "not a nexa.learning.network/v1 document"; return false; }
      Network n;
      const std::string kind = j.value("output", std::string("classes"));
      if (kind != "classes" && kind != "values") { why = "the output must be classes or values, not '" + kind + "'"; return false; }
      n.output_ = kind == "values" ? Output::Values : Output::Classes;
      n.sizes_ = j.at("sizes").get<std::vector<std::size_t>>();
      if (n.sizes_.size() < 2 || std::any_of(n.sizes_.begin(), n.sizes_.end(), [](std::size_t s) { return s == 0; })) { why = "the sizes must name an input and an output layer, none empty"; return false; }
      n.input_names_ = j.value("input_names", std::vector<std::string>{}); n.output_names_ = j.value("output_names", std::vector<std::string>{});
      if (!n.input_names_.empty() && n.input_names_.size() != n.sizes_.front()) { why = "the input names do not match the input width"; return false; }
      if (!n.output_names_.empty() && n.output_names_.size() != n.sizes_.back()) { why = "the output names do not match the output width"; return false; }
      if (j.contains("scaling")) { n.scaling_.mean = j["scaling"].value("mean", std::vector<double>{}); n.scaling_.scale = j["scaling"].value("scale", std::vector<double>{}); }
      if (!(n.scaling_.mean.empty() && n.scaling_.scale.empty())) {
        if (n.scaling_.mean.size() != n.sizes_.front() || n.scaling_.scale.size() != n.sizes_.front()) { why = "the scaling does not match the input width"; return false; }
        if (!allFinite(n.scaling_.mean) || !allFinite(n.scaling_.scale) || std::any_of(n.scaling_.scale.begin(), n.scaling_.scale.end(), [](double s) { return s <= 0.0; })) { why = "the scaling holds a number that is not finite or a scale that is not positive"; return false; }
      }
      const auto& lj = j.at("layers");
      if (!lj.is_array() || lj.size() + 1 != n.sizes_.size()) { why = "there must be one layer for each size after the first"; return false; }
      for (std::size_t l = 0; l < lj.size(); ++l) {
        Layer L; L.w = lj[l].at("w").get<std::vector<std::vector<double>>>(); L.b = lj[l].at("b").get<std::vector<double>>();
        if (L.b.size() != n.sizes_[l + 1] || L.w.size() != n.sizes_[l + 1]) { why = "layer " + std::to_string(l + 1) + " has the wrong number of outputs"; return false; }
        for (const auto& row : L.w) if (row.size() != n.sizes_[l] || !allFinite(row)) { why = "layer " + std::to_string(l + 1) + " has a row of the wrong width or a number that is not finite"; return false; }
        if (!allFinite(L.b)) { why = "layer " + std::to_string(l + 1) + " has a bias that is not finite"; return false; }
        n.layers_.push_back(std::move(L));
      }
      out = std::move(n);
      return true;
    } catch (const std::exception& e) { why = std::string("the document cannot be read: ") + e.what(); return false; }
  }
  /** As `parse`, for callers that already trust the document (an empty network when it is refused). */
  static Network fromJson(const Json& j) { Network n; std::string why; if (!parse(j, n, why)) return Network{}; return n; }
  bool save(const std::string& path) const { std::ofstream o(path, std::ios::binary | std::ios::trunc); if (!o) return false; o << toJson().dump(1); return static_cast<bool>(o); }
  static bool load(const std::string& path, Network& out, std::string* why = nullptr) {
    std::string reason;
    std::ifstream in(path, std::ios::binary);
    if (!in) { if (why) *why = "no file at " + path; return false; }
    try { Json j; in >> j; if (parse(j, out, reason)) return true; } catch (const std::exception& e) { reason = std::string("not JSON: ") + e.what(); }
    if (why) *why = reason;
    return false;
  }

 private:
  double lossOf(const std::vector<double>& p, const std::vector<double>& target, const std::vector<double>& weights) const {
    double l = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
      const double w = weights.empty() ? 1.0 : weights[i];
      if (output_ == Output::Classes) { if (target[i] > 0) l -= w * target[i] * std::log(std::max(p[i], 1e-12)); }
      else l += w * 0.5 * (p[i] - target[i]) * (p[i] - target[i]);
    }
    return l;
  }
  std::vector<double> forward(const std::vector<double>& x, std::vector<std::vector<double>>& acts) const {
    acts.clear(); acts.push_back(x);
    std::vector<double> a = x;
    for (std::size_t l = 0; l < layers_.size(); ++l) {
      const Layer& L = layers_[l];
      std::vector<double> z(L.b.size());
      for (std::size_t o = 0; o < L.b.size(); ++o) { double s = L.b[o]; for (std::size_t i = 0; i < a.size() && i < L.w[o].size(); ++i) s += L.w[o][i] * a[i]; z[o] = s; }
      const bool last = l + 1 == layers_.size();
      if (!last) for (auto& v : z) v = std::tanh(v);                       // the bend of a hidden layer
      else if (output_ == Output::Classes) {                                // softmax: scores that sum to one
        const double m = *std::max_element(z.begin(), z.end()); double sum = 0; for (auto& v : z) { v = std::exp(v - m); sum += v; } for (auto& v : z) v /= sum;
      }
      a = z; acts.push_back(a);
    }
    return a;
  }

  Output output_ = Output::Classes;
  std::vector<std::size_t> sizes_;
  std::vector<Layer> layers_, velocity_;
  std::vector<std::string> input_names_, output_names_;
  Scaling scaling_;
};

/**
 * Several networks of one shape trained from different starts (owner's review: a prediction with its uncertainty).
 * The answer is their mean; the spread is their standard deviation per output - how much they disagree, larger where
 * the examples said less (Lakshminarayanan et al., 2017). Generic: no task words.
 */
struct Ensemble {
  std::vector<Network> members;
  std::string checkInput(const std::vector<double>& x) const { if (members.empty()) return "the ensemble has no members"; return members.front().checkInput(x); }
  /** Mean and spread per output; both empty when the input is refused. */
  bool predict(const std::vector<double>& x, std::vector<double>& mean, std::vector<double>& spread) const {
    mean.clear(); spread.clear();
    if (!checkInput(x).empty()) return false;
    std::vector<std::vector<double>> all;
    for (const auto& m : members) { auto p = m.predict(x); if (p.size() != m.outputs()) return false; all.push_back(std::move(p)); }
    const std::size_t k = all.front().size();
    mean.assign(k, 0.0); spread.assign(k, 0.0);
    for (const auto& p : all) for (std::size_t i = 0; i < k; ++i) mean[i] += p[i] / static_cast<double>(all.size());
    for (const auto& p : all) for (std::size_t i = 0; i < k; ++i) spread[i] += (p[i] - mean[i]) * (p[i] - mean[i]) / static_cast<double>(all.size());
    for (auto& s : spread) s = std::sqrt(s);
    return true;
  }
  Json toJson() const { Json j{{"format", "nexa.learning.ensemble/v1"}, {"members", Json::array()}}; for (const auto& m : members) j["members"].push_back(m.toJson()); return j; }
  std::string identity() const {
    char b[24]; std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(nexa::foundation::fnv1a64(toJson().dump())));
    return b;
  }
  /** Every member must parse and have the same sizes and output kind. */
  static bool parse(const Json& j, Ensemble& out, std::string& why) {
    try {
      if (!j.is_object() || j.value("format", std::string()) != "nexa.learning.ensemble/v1" || !j.contains("members") || !j.at("members").is_array() || j.at("members").empty()) { why = "not a nexa.learning.ensemble/v1 document with members"; return false; }
      Ensemble e;
      for (const auto& mj : j.at("members")) {
        Network n; if (!Network::parse(mj, n, why)) { why = "member " + std::to_string(e.members.size() + 1) + ": " + why; return false; }
        if (!e.members.empty() && (n.sizes() != e.members.front().sizes() || n.output() != e.members.front().output())) { why = "the members do not all have the same shape"; return false; }
        e.members.push_back(std::move(n));
      }
      out = std::move(e);
      return true;
    } catch (const std::exception& ex) { why = std::string("the document cannot be read: ") + ex.what(); return false; }
  }
  bool save(const std::string& path, const Json& extra = Json::object()) const {
    Json j = toJson(); for (auto it = extra.begin(); it != extra.end(); ++it) if (it.key() != "format" && it.key() != "members") j[it.key()] = it.value();
    std::ofstream o(path, std::ios::binary | std::ios::trunc); if (!o) return false; o << j.dump(1); return static_cast<bool>(o);
  }
  static bool load(const std::string& path, Ensemble& out, std::string* why = nullptr, Json* document = nullptr) {
    std::string reason;
    std::ifstream in(path, std::ios::binary);
    if (!in) { if (why) *why = "no file at " + path; return false; }
    try { Json j; in >> j; if (parse(j, out, reason)) { if (document) *document = j; return true; } } catch (const std::exception& e) { reason = std::string("not JSON: ") + e.what(); }
    if (why) *why = reason;
    return false;
  }
};

}  // namespace nexa::learning
