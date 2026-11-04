// Minimal test harness shared by nexa4d tests. PASS/FAIL checks, detection-power controls, JSON result.
#pragma once
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>

#include "nexa/foundation/logger.hpp"

namespace nexa::test {

struct Row { std::string name; bool pass; std::string detail; };
struct Harness {
  std::vector<Row> checks, controls;
  std::vector<std::pair<std::string, double>> timings_ms;
  // NEXA's own log lines for a suite, when a folder is named (2026-10-31: a planning check that failed in the suite and
  // passed on the command line could not be read without them): set NEXA_TEST_LOG_DIR to a folder on D:
  Harness() { if (const char* dir = std::getenv("NEXA_TEST_LOG_DIR")) if (*dir) nexa::foundation::Logger::instance().openDaily(dir, "test-"); }

  void check(const std::string& name, bool ok, const std::string& detail = "") {
    checks.push_back({name, ok, ok ? "" : detail});
    std::printf("%s %s%s%s\n", ok ? "PASS" : "FAIL", name.c_str(), ok ? "" : " : ", ok ? "" : detail.c_str());
  }
  // a detection control passes when the injected fault made the named check go RED
  void control(const std::string& name, bool wentRed, const std::string& detail = "") {
    controls.push_back({name, wentRed, wentRed ? "" : detail});
    std::printf("%s %s%s%s\n", wentRed ? "RED-AS-EXPECTED" : "DETECTION-FAILURE", name.c_str(), wentRed ? "" : " : ", wentRed ? "" : detail.c_str());
  }
  void timing(const std::string& name, double ms) { timings_ms.push_back({name, ms}); std::printf("TIME %s = %.2f ms\n", name.c_str(), ms); }

  int finish(const std::string& resultPath) {
    int pass = 0, fail = 0, red = 0, notRed = 0;
    for (auto& r : checks) (r.pass ? pass : fail)++;
    for (auto& r : controls) (r.pass ? red : notRed)++;
    std::printf("TOTAL checks=%zu PASS=%d FAIL=%d | controls=%zu RED-AS-EXPECTED=%d DETECTION-FAILURE=%d\n",
                checks.size(), pass, fail, controls.size(), red, notRed);
    std::ofstream out(resultPath);
    out << "{\n  \"checks\": [\n";
    for (size_t i = 0; i < checks.size(); ++i) out << "    {\"name\": \"" << checks[i].name << "\", \"pass\": " << (checks[i].pass ? "true" : "false") << "}" << (i + 1 < checks.size() ? "," : "") << "\n";
    out << "  ],\n  \"detection_controls\": [\n";
    for (size_t i = 0; i < controls.size(); ++i) out << "    {\"name\": \"" << controls[i].name << "\", \"went_red_as_expected\": " << (controls[i].pass ? "true" : "false") << "}" << (i + 1 < controls.size() ? "," : "") << "\n";
    out << "  ],\n  \"timings_ms\": {\n";
    for (size_t i = 0; i < timings_ms.size(); ++i) out << "    \"" << timings_ms[i].first << "\": " << timings_ms[i].second << (i + 1 < timings_ms.size() ? "," : "") << "\n";
    out << "  },\n  \"summary\": {\"checks\": " << checks.size() << ", \"pass\": " << pass << ", \"fail\": " << fail
        << ", \"controls\": " << controls.size() << ", \"red_as_expected\": " << red << ", \"detection_failures\": " << notRed << "}\n}\n";
    return (fail == 0 && notRed == 0) ? 0 : 1;
  }
};

struct Stopwatch {
  std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
  double ms() const { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
};

}  // namespace nexa::test
