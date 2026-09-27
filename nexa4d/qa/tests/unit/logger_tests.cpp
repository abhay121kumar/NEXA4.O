// The debug log format (owner rule 2026-09-27): every line WHEN | level | line | file | function | WHAT, a Created
// banner on open and an Ended banner on close, a per-run file that receives the same lines while a run is open, a
// console mirror, begin/end pairs with elapsed time, and lines that survive four threads writing at once.
//
//   argv[1] result json      argv[2] scratch directory
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/foundation/logger.hpp"

using nexa::foundation::Logger;
using nexa::foundation::LogLevel;

namespace {
std::string slurp(const std::filesystem::path& p) { std::ifstream in(p, std::ios::binary); std::stringstream s; s << in.rdbuf(); return s.str(); }
int count(const std::string& hay, const std::string& needle) { int n = 0; for (auto at = hay.find(needle); at != std::string::npos; at = hay.find(needle, at + 1)) ++n; return n; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "logger-result.json";
  const std::filesystem::path scratch = argc > 2 ? argv[2] : "logger-scratch";
  std::error_code ec; std::filesystem::remove_all(scratch, ec); std::filesystem::create_directories(scratch, ec);

  // ---- the line format, exactly the company's
  const std::string line = nexa::foundation::formatLogLine(LogLevel::Info, "D:\\a\\b\\nexa_cli.cpp", "nexa::application::NexaApplication::understand", 214, "Pass B1 (systems) begin");
  const std::regex shape(R"(^\d\d-\d\d-\d{4} \d\d:\d\d:\d\d \| Info \| 214 \| nexa_cli\.cpp \| understand \| Pass B1 \(systems\) begin$)");
  h.check("F1_a_line_is_when_level_line_file_function_message", std::regex_match(line, shape), line);
  h.check("F1_the_file_loses_its_path_and_the_function_its_namespaces", line.find("D:\\") == std::string::npos && line.find("nexa::") == std::string::npos);
  h.check("F1_every_level_has_its_company_name", std::string(nexa::foundation::logLevelName(LogLevel::Debug)) == "Debug" && std::string(nexa::foundation::logLevelName(LogLevel::Warning)) == "Warning"
          && std::string(nexa::foundation::logLevelName(LogLevel::Error)) == "Error" && std::string(nexa::foundation::logLevelName(LogLevel::Critical)) == "Critical");

  // ---- a process file named for the day, with its banners
  Logger& L = Logger::instance();
  std::vector<std::string> console;
  L.setConsole([&](LogLevel, const std::string& text) { console.push_back(text); });
  const auto daily = L.openDaily(scratch / "cli", "nexa-cli");
  h.check("F2_the_process_file_is_named_for_the_day", std::regex_match(daily.filename().string(), std::regex(R"(nexa-cli\d{8}\.txt)")), daily.filename().string());
  NEXA_LOG_INFO("Executing main function");
  NEXA_LOG_DEBUG("Command line argument count : 3");
  NEXA_LOG_WARNING("The knowledge pack was not found; this run answers unaided");
  NEXA_LOG_ERROR("The model runtime did not answer");
  const std::string text = slurp(daily);
  h.check("F2_the_file_opens_with_a_created_banner", text.rfind("----------------------------------------------------------------------\n Created: ", 0) == 0, text.substr(0, 90));
  h.check("F2_every_line_names_this_file_and_main", count(text, "| logger_tests.cpp | main |") == 4, text);
  h.check("F2_levels_appear_as_written", count(text, "| Info |") == 1 && count(text, "| Debug |") == 1 && count(text, "| Warning |") == 1 && count(text, "| Error |") == 1);
  h.check("F2_lines_end_with_crlf_like_the_companys", count(text, "\r\n") >= 4);
  h.check("F2_the_console_saw_the_same_four_lines", console.size() == 4 && console[3].find("| Error |") != std::string::npos);

  // ---- a run file receives every line while the run is open, and nothing after
  const auto runFile = L.beginRun(scratch / "runs" / "20260927-000000" / "nexa-run.txt");
  NEXA_LOG_INFO("Understanding the request begin");
  L.endRun();
  NEXA_LOG_INFO("After the run");
  const std::string run = slurp(runFile);
  h.check("F3_the_run_file_has_its_own_banners_and_the_lines_of_the_run", run.find(" Created: ") != std::string::npos && run.find(" Ended: ") != std::string::npos && count(run, "Understanding the request begin") == 1);
  h.check("F3_a_line_after_endrun_is_not_in_the_run_file", run.find("After the run") == std::string::npos);
  h.check("F3_the_process_file_still_has_both", count(slurp(daily), "Understanding the request begin") == 1 && count(slurp(daily), "After the run") == 1);

  // ---- begin/end pairs with elapsed time
  { NEXA_LOG_SCOPE(scope, "Pass B1 (systems)"); scope.note("612 tokens, 3 systems"); }
  const std::string paired = slurp(daily);
  h.check("F4_a_scope_writes_begin_and_end_with_seconds_and_the_note", count(paired, "Pass B1 (systems) begin") == 1 && std::regex_search(paired, std::regex(R"(Pass B1 \(systems\) end : \d+\.\d s, 612 tokens, 3 systems)")));

  // ---- minimum level
  L.setMinimumLevel(LogLevel::Warning);
  NEXA_LOG_INFO("dropped");
  NEXA_LOG_WARNING("kept");
  L.setMinimumLevel(LogLevel::Debug);
  const std::string filtered = slurp(daily);
  h.check("F5_lines_below_the_minimum_level_are_dropped", filtered.find("| dropped") == std::string::npos && filtered.find("| kept") != std::string::npos);

  // ---- four threads, no torn or lost lines
  {
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t) ts.emplace_back([t] { for (int i = 0; i < 200; ++i) NEXA_LOG_INFO("thread " + std::to_string(t) + " line " + std::to_string(i)); });
    for (auto& t : ts) t.join();
    const std::string all = slurp(daily);
    int complete = 0; std::istringstream in(all); std::string l;
    while (std::getline(in, l)) if (l.find("| thread ") != std::string::npos && std::regex_search(l, std::regex(R"(\| thread \d line \d+\r?$)"))) ++complete;
    h.check("F6_800_lines_from_four_threads_all_arrive_whole", complete == 800, std::to_string(complete));
  }

  // ---- close writes the ended banner, and logging after close is silently dropped
  L.close();
  NEXA_LOG_INFO("after close");
  const std::string closed = slurp(daily);
  h.check("F7_close_writes_the_ended_banner_and_nothing_after", closed.find(" Ended: ") != std::string::npos && closed.find("after close") == std::string::npos && !L.isOpen());

  return h.finish(result);
}
