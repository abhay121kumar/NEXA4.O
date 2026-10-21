// nexa::learning (2026-10-19): the unit learns relationships from examples - it is not told them.
//
// L1: a straight line between a measurement and an outcome (values): y = 2x + 1, from 40 examples, predicts unseen
//     points within a tenth. L2: a relationship no single rule of one input gives (classes): the outcome is 1 when
//     exactly one of two inputs is on (the exclusive-or), learned from the four cases repeated with noise. L3: the
//     parameters saved and read back predict the same. L4: the examples file round-trips, including a running .jsonl
//     record. L5: a model with no examples of a case still answers (a score, never a crash), and the report says what
//     it was trained on. L6: the error falls over the rounds, as the owner's loop says it must.
//
//   argv[1] result json      argv[2] a scratch folder
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <string>

#include "../support/harness.hpp"
#include "nexa/learning/network.hpp"
#include "nexa/learning/training.hpp"

using namespace nexa::learning;

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "learning-result.json";
  namespace fs = std::filesystem;
  const fs::path scratch = fs::path(argc > 2 ? argv[2] : ".") / "learning";
  std::error_code ec; fs::create_directories(scratch, ec);

  // ---- L1: a line between a measurement and an outcome
  { Examples data; data.input_names = {"x"}; data.output_names = {"y"};
    for (int i = 0; i < 40; ++i) { const double x = -2.0 + 4.0 * i / 39.0; data.items.push_back({{x}, {2.0 * x + 1.0}, "made", ""}); }
    TrainingConfig cfg; cfg.output = Output::Values; cfg.hidden = {6}; cfg.epochs = 600; cfg.rate = 0.02; cfg.holdout = 0.2;
    TrainingReport r; const Network n = train(data, cfg, r);
    const double at = n.predict({0.37})[0], at2 = n.predict({-1.3})[0];
    h.check("L1_a_line_is_learned_from_examples_and_predicts_unseen_points", std::fabs(at - 1.74) < 0.1 && std::fabs(at2 - (-1.6)) < 0.15 && r.holdout_accuracy >= 0.8,
            std::to_string(at) + " for 1.74, " + std::to_string(at2) + " for -1.6 | " + r.line());
    h.check("L6_the_error_falls_over_the_rounds", r.loss_by_epoch.size() == 600 && r.last_loss < r.first_loss * 0.2, r.line());
  }
  // ---- L2: a relationship no single input gives (exclusive-or), learned as classes
  { Examples data; data.input_names = {"a", "b"}; data.output_names = {"no", "yes"};
    for (int rep = 0; rep < 12; ++rep)
      for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) {
        const double na = a + 0.05 * ((rep % 3) - 1), nb = b + 0.05 * ((rep % 5) - 2);
        data.items.push_back({{na, nb}, (a ^ b) ? std::vector<double>{0, 1} : std::vector<double>{1, 0}, "made", ""});
      }
    TrainingConfig cfg; cfg.hidden = {6}; cfg.epochs = 500; cfg.rate = 0.05; cfg.holdout = 0.2;
    TrainingReport r; Network n = train(data, cfg, r);
    const auto c01 = n.classify({0, 1}), c11 = n.classify({1, 1}), c00 = n.classify({0, 0}), c10 = n.classify({1, 0});
    h.check("L2_exclusive_or_is_learned_from_the_cases", c01.first == 1 && c10.first == 1 && c00.first == 0 && c11.first == 0 && r.holdout_accuracy >= 0.9, r.line());
    h.check("L2_a_score_is_a_probability", c01.second > 0.5 && c01.second <= 1.0 && n.predict({0, 1}).size() == 2 && std::fabs(n.predict({0, 1})[0] + n.predict({0, 1})[1] - 1.0) < 1e-9);
    // ---- L3: saved and read back, the same answers; the names travel with the parameters
    const std::string file = (scratch / "xor.json").string();
    h.check("L3_the_parameters_are_saved", n.save(file));
    Network back; const bool loaded = Network::load(file, back);
    h.check("L3_read_back_the_model_predicts_the_same", loaded && back.classify({0, 1}).first == 1 && std::fabs(back.predict({1, 0})[1] - n.predict({1, 0})[1]) < 1e-12 && back.inputNames().size() == 2 && back.outputNames()[1] == "yes" && back.parameters() == n.parameters());
    // ---- L4: the examples file, whole and as a running record
    const std::string ex = (scratch / "xor-examples.json").string();
    h.check("L4_the_examples_file_round_trips", data.save(ex) && [&] { Examples e; return Examples::load(ex, e) && e.items.size() == data.items.size() && e.input_names == data.input_names; }());
    const std::string lines = (scratch / "record.jsonl").string();
    fs::remove(lines, ec);   // a record left by an earlier run would hold more lines
    Examples::appendLine(lines, data.items[0]); Examples::appendLine(lines, data.items[1]);
    h.check("L4_a_running_record_appends_one_line_per_example", Examples::loadLines(lines).size() == 2 && Examples::loadLines(lines)[1].x == data.items[1].x);
  }
  // ---- L5: no examples at all: a model still answers, and the report is honest about it
  { Examples none; none.input_names = {"a"}; none.output_names = {"no", "yes"};
    TrainingConfig cfg; cfg.epochs = 3; TrainingReport r; const Network n = train(none, cfg, r);
    const auto c = n.classify({1.0});
    h.check("L5_with_no_examples_the_model_answers_a_score_and_the_report_says_trained_on_nothing", r.trained_on == 0 && c.second > 0.0 && c.second <= 1.0 && n.inputs() == 1 && n.outputs() == 2, r.line());
  }
  // ======== the pre-N11 learning checkpoint, step 1 (owner's review, 2026-10-19): checked, never silent
  // ---- L7: an input or a target of the wrong width is refused, and learning from it changes nothing
  { Network n({3, 4, 2}, Output::Values, 11);
    const std::string id = n.identity();
    h.check("L7_a_short_input_is_refused_not_truncated", n.predict({1.0, 2.0}).empty() && !n.checkInput({1.0, 2.0}).empty() && n.predict({1, 2, 3}).size() == 2, n.checkInput({1.0, 2.0}));
    h.check("L7_a_short_target_is_refused_not_read_past_its_end", std::isnan(n.loss({1, 2, 3}, {0.5})) && !n.checkTarget({0.5}).empty(), n.checkTarget({0.5}));
    const double l = n.learn({1, 2, 3}, {0.5}, 0.1);
    h.check("L7_learning_from_a_refused_example_changes_nothing", std::isnan(l) && n.identity() == id);
  }
  // ---- L8: numbers that are not finite are refused
  { Network n({2, 3, 1}, Output::Values, 5);
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    h.check("L8_a_non_finite_input_or_target_is_refused", n.predict({nan, 1.0}).empty() && n.predict({inf, 1.0}).empty() && std::isnan(n.loss({1, 1}, {nan})) && !n.checkTarget({inf}).empty());
  }
  // ---- L9: back propagation agrees with finite differences (double precision, central differences)
  auto gradientCheck = [&](Output kind, const std::vector<double>& x, const std::vector<double>& t, const std::vector<double>& w) {
    Network n({3, 5, 4, 3}, kind, 21);
    const Gradients g = n.gradients(x, t, w);
    double worst = 0.0; const double eps = 1e-6;
    auto rel = [](double analytic, double numeric) { return std::fabs(analytic - numeric) / std::max({std::fabs(analytic), std::fabs(numeric), 1e-8}); };
    for (std::size_t l = 0; l < n.layers().size(); ++l)
      for (std::size_t o = 0; o < n.layers()[l].b.size(); ++o)
        for (std::size_t i = 0; i <= n.layers()[l].in(); ++i) {
          double& p = i < n.layers()[l].in() ? n.layers()[l].w[o][i] : n.layers()[l].b[o];
          const double keep = p;
          p = keep + eps; const double up = n.loss(x, t, w);
          p = keep - eps; const double down = n.loss(x, t, w);
          p = keep;
          const double numeric = (up - down) / (2 * eps);
          const double analytic = i < n.layers()[l].in() ? g.layers[l].w[o][i] : g.layers[l].b[o];
          worst = std::max(worst, rel(analytic, numeric));
        }
    return worst;
  };
  { const double values = gradientCheck(Output::Values, {0.3, -1.2, 0.8}, {0.5, -0.25, 1.0}, {});
    const double classes = gradientCheck(Output::Classes, {0.3, -1.2, 0.8}, {0.0, 1.0, 0.0}, {});
    const double weighted = gradientCheck(Output::Values, {0.3, -1.2, 0.8}, {0.5, -0.25, 1.0}, {1.0, 0.0, 2.0});
    const double weightedClasses = gradientCheck(Output::Classes, {0.3, -1.2, 0.8}, {0.2, 0.8, 0.0}, {1.0, 0.5, 2.0});
    h.check("L9_the_gradient_matches_finite_differences_values_classes_and_weighted", values < 1e-6 && classes < 1e-6 && weighted < 1e-6 && weightedClasses < 1e-6,
            "worst relative error: values " + std::to_string(values) + ", classes " + std::to_string(classes) + ", weighted " + std::to_string(weighted) + ", weighted classes " + std::to_string(weightedClasses));
  }
  // ---- L10: the same seed trains the same parameters; another seed starts elsewhere
  { Examples data; data.input_names = {"x"}; data.output_names = {"y"};
    for (int i = 0; i < 20; ++i) { const double x = -1.0 + 2.0 * i / 19.0; data.items.push_back({{x}, {x * x}, "made", ""}); }
    TrainingConfig cfg; cfg.output = Output::Values; cfg.hidden = {5}; cfg.epochs = 50; cfg.rate = 0.02;
    TrainingReport r1, r2, r3; const Network a = train(data, cfg, r1), b = train(data, cfg, r2);
    TrainingConfig other = cfg; other.seed = 8; const Network c = train(data, other, r3);
    h.check("L10_the_same_seed_trains_the_same_parameters", a.identity() == b.identity() && a.identity() != c.identity(), a.identity() + " / " + b.identity() + " / " + c.identity());
    // ---- L11: saved and read back: the same identity and exactly the same predictions
    const std::string file = (scratch / "same.json").string();
    Network back; std::string why;
    const bool ok = a.save(file) && Network::load(file, back, &why);
    bool same = ok; for (double x : {-0.9, -0.1, 0.33, 0.8}) same = same && back.predict({x}) == a.predict({x});
    h.check("L11_save_and_load_give_the_same_identity_and_the_same_predictions", same && back.identity() == a.identity(), why);
  }
  // ---- L12: a parameter file that does not agree with itself is refused with the reason
  { Network n({2, 3, 1}, Output::Values, 3);
    const nexa::foundation::Json good = n.toJson();
    auto refused = [&](nexa::foundation::Json j, const std::string& label) { Network out; std::string why; const bool ok = Network::parse(j, out, why); h.check("L12_refused_" + label, !ok && !why.empty(), why); };
    { auto j = good; j["format"] = "something/v9"; refused(j, "an_unknown_format"); }
    { auto j = good; j["sizes"] = {2, 4, 1}; refused(j, "sizes_that_disagree_with_the_layers"); }
    { auto j = good; j["layers"].erase(1); refused(j, "a_missing_layer"); }
    { auto j = good; j["layers"][0]["w"][1] = {0.1}; refused(j, "a_row_of_the_wrong_width"); }
    { auto j = good; j["layers"][0]["b"][0] = nullptr; refused(j, "a_number_that_is_not_a_number"); }
    { auto j = good; j["scaling"] = {{"mean", {0.0}}, {"scale", {1.0}}}; refused(j, "a_scaling_of_the_wrong_width"); }
    { auto j = good; j["output"] = "vectors"; refused(j, "an_unknown_output_kind"); }
    Network out; std::string why;
    h.check("L12_the_good_document_is_read", Network::parse(good, out, why) && out.identity() == n.identity(), why);
    const std::string broken = (scratch / "broken.json").string();
    { std::ofstream o(broken, std::ios::binary | std::ios::trunc); o << "{ not json"; }
    h.check("L12_a_file_that_is_not_json_is_refused", !Network::load(broken, out, &why) && !why.empty(), why);
  }
  // ---- L13: a bad example refuses the whole training run, with the reason
  { Examples data; data.input_names = {"a", "b"}; data.output_names = {"y"};
    data.items.push_back({{1.0, 2.0}, {3.0}, "good", ""});
    data.items.push_back({{1.0}, {3.0}, "short", ""});
    TrainingConfig cfg; cfg.output = Output::Values; cfg.epochs = 5; TrainingReport r; train(data, cfg, r);
    h.check("L13_a_bad_example_refuses_training_with_the_reason", !r.ok() && r.line().find("training refused") == 0 && r.line().find("short") != std::string::npos, r.line());
  }
  // ---- L14: splitting by group: no group on both sides, fixed before training; no held-out score is invented
  { Examples data; data.input_names = {"x"}; data.output_names = {"y"};
    for (int g = 0; g < 40; ++g) for (int k = 0; k < 3; ++k) { Example e{{g + 0.1 * k}, {1.0 * g}, "made", ""}; e.group = "scenario-" + std::to_string(g); data.items.push_back(e); }
    TrainingConfig cfg; cfg.output = Output::Values; cfg.split = Split::ByGroup; cfg.epochs = 5; TrainingReport r; train(data, cfg, r);
    std::set<std::string> inTest, inTrain, inVal;
    for (const auto& e : data.items) { const std::string sp = splitOfGroup(e.group); (sp == "test" ? inTest : sp == "validation" ? inVal : inTrain).insert(e.group); }
    bool disjoint = true; for (const auto& gname : inTest) disjoint = disjoint && !inTrain.count(gname) && !inVal.count(gname);
    for (const auto& gname : inVal) disjoint = disjoint && !inTrain.count(gname);
    h.check("L14_a_group_is_on_one_side_only_and_the_sides_are_fixed", disjoint && !inTest.empty() && !inTrain.empty() && splitOfGroup("scenario-7") == splitOfGroup("scenario-7")
            && r.held_out == inTest.size() * 3 && r.trained_on == inTrain.size() * 3 && r.split == "by-group", r.line());
    Examples none = data; for (auto& e : none.items) e.group = "train-only";
    TrainingConfig all = cfg; all.test_one_in = 0; all.validation_one_in = 0; TrainingReport r2; train(none, all, r2);
    h.check("L14_with_nothing_held_out_the_report_says_so_and_gives_no_held_out_score", !r2.hasHoldout() && std::isnan(r2.holdout_accuracy) && r2.line().find("no held-out score") != std::string::npos, r2.line());
  }
  // ---- L15: an output weighted zero does not move; the others learn
  { Network n({2, 3, 2}, Output::Values, 9);
    const auto before = n.layers().back().w[1]; const double bias = n.layers().back().b[1];
    for (int k = 0; k < 50; ++k) n.learn({0.5, -0.5}, {1.0, 9.0}, 0.05, 0.0, {1.0, 0.0});
    h.check("L15_an_output_weighted_zero_is_not_learned", n.layers().back().w[1] == before && n.layers().back().b[1] == bias && std::fabs(n.predict({0.5, -0.5})[0] - 1.0) < 0.05);
  }
  // ---- L16: an ensemble gives a mean and a spread; it is saved and read back whole; mixed shapes are refused
  { Examples data; data.input_names = {"x"}; data.output_names = {"y"};
    for (int i = 0; i < 20; ++i) { const double x = -1.0 + 2.0 * i / 19.0; data.items.push_back({{x}, {2 * x}, "made", ""}); }
    Ensemble e;
    for (std::uint32_t seed : {1u, 2u, 3u}) { TrainingConfig cfg; cfg.output = Output::Values; cfg.hidden = {4}; cfg.epochs = 200; cfg.rate = 0.02; cfg.seed = seed; TrainingReport r; e.members.push_back(train(data, cfg, r)); }
    std::vector<double> mean, spread;
    const bool inRange = e.predict({0.5}, mean, spread) && std::fabs(mean[0] - 1.0) < 0.15;
    std::vector<double> m2, s2; e.predict({8.0}, m2, s2);
    h.check("L16_an_ensemble_predicts_a_mean_and_disagrees_more_far_from_its_examples", inRange && spread.size() == 1 && s2.size() == 1 && s2[0] > spread[0], (spread.empty() ? std::string("no spread") : std::to_string(spread[0])) + " near, " + (s2.empty() ? std::string("none") : std::to_string(s2[0])) + " far");
    const std::string file = (scratch / "ensemble.json").string();
    Ensemble back; std::string why;
    h.check("L16_the_ensemble_is_saved_and_read_back_whole", e.save(file) && Ensemble::load(file, back, &why) && back.identity() == e.identity() && back.members.size() == 3, why);
    auto j = e.toJson(); j["members"][1] = Network({1, 5, 1}, Output::Values, 4).toJson();
    Ensemble mixed; h.check("L16_members_of_different_shapes_are_refused", !Ensemble::parse(j, mixed, why) && !why.empty(), why);
  }
  return h.finish(result);
}
