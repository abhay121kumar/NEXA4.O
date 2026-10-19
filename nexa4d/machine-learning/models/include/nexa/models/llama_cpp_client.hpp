// nexa::models — talking to the local runtime.
//
// One call: a system instruction, a user message and a JSON schema go in; text that is valid against the schema comes
// back, or an error does. The schema is sent as `response_format: json_schema`, which llama-server turns into a
// grammar so the model cannot produce anything else. This is the server path on purpose: the CLI's own grammar option
// applies the grammar to the chat template's special tokens and fails, which was measured before this was written.
//
// It implements nexa::intent::IStructuredTextModel, the seam libs/intent already had for a model, so nothing in the
// intent layer learns a new interface. Localhost only. No fallback to anything.
#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "nexa/foundation/serialization.hpp"
#include "nexa/intent/model_provider.hpp"
#include "nexa/models/llama_cpp_config.hpp"
#include "nexa/models/model_error.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#endif

namespace nexa::models {

namespace detail {
#ifdef _WIN32
struct WinHttpHandle {
  HINTERNET h = nullptr;
  explicit WinHttpHandle(HINTERNET x) : h(x) {}
  ~WinHttpHandle() { if (h) WinHttpCloseHandle(h); }
  explicit operator bool() const { return h != nullptr; }
};
inline std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

/** A request over WinHTTP. Returns the HTTP status, or 0 with `error` set. */
inline int request(const std::string& host, int port, const std::string& method, const std::string& path,
                   const std::string& body, int timeout_ms, std::string& out, std::string& error) {
  WinHttpHandle session(WinHttpOpen(L"NEXA/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
  if (!session) { error = "WinHttpOpen failed"; return 0; }
  WinHttpSetTimeouts(session.h, timeout_ms, timeout_ms, timeout_ms, timeout_ms);
  WinHttpHandle connect(WinHttpConnect(session.h, wide(host).c_str(), static_cast<INTERNET_PORT>(port), 0));
  if (!connect) { error = "no connection to " + host; return 0; }
  WinHttpHandle req(WinHttpOpenRequest(connect.h, wide(method).c_str(), wide(path).c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0));
  if (!req) { error = "could not open request"; return 0; }
  const wchar_t* headers = L"Content-Type: application/json\r\n";
  if (!WinHttpSendRequest(req.h, headers, static_cast<DWORD>(-1), body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data()),
                          static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0)) {
    error = "send failed (" + std::to_string(GetLastError()) + ")"; return 0;
  }
  if (!WinHttpReceiveResponse(req.h, nullptr)) { error = "no response (" + std::to_string(GetLastError()) + ")"; return 0; }
  DWORD status = 0, size = sizeof status;
  WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
  out.clear();
  for (;;) {
    DWORD avail = 0;
    if (!WinHttpQueryDataAvailable(req.h, &avail) || avail == 0) break;
    std::string chunk(avail, '\0'); DWORD read = 0;
    if (!WinHttpReadData(req.h, chunk.data(), avail, &read)) break;
    out.append(chunk.data(), read);
  }
  return static_cast<int>(status);
}
#endif
}  // namespace detail

inline bool httpGetIsOk(const std::string& host, int port, const std::string& path, int timeout_ms, std::string* body) {
#ifdef _WIN32
  std::string out, err;
  const int status = detail::request(host, port, "GET", path, "", timeout_ms, out, err);
  if (body) *body = out;
  return status == 200;
#else
  (void)host; (void)port; (void)path; (void)timeout_ms; (void)body; return false;
#endif
}

class LlamaCppClient final : public nexa::intent::IStructuredTextModel {
 public:
  explicit LlamaCppClient(LlamaCppConfig config) : config_(std::move(config)) {
    // NEXA_MODEL_TRANSCRIPT=<dir>: every request body and raw response is written there, numbered. Evidence, not a log:
    // the first grammar probe kept only the server's timings, and its findings had to be taken on trust.
    if (const char* t = std::getenv("NEXA_MODEL_TRANSCRIPT")) if (*t) transcript_dir_ = t;
  }

  /**
   * Where every request body and raw response is written. NEXA_MODEL_TRANSCRIPT still wins when it is set; otherwise a
   * composition root names a folder here, so a run through the application leaves the same evidence a bench run does.
   * Passing an empty string turns recording off.
   */
  void setTranscriptDir(const std::string& dir) { if (std::getenv("NEXA_MODEL_TRANSCRIPT") == nullptr) transcript_dir_ = dir; }
  const std::string& transcriptDirectory() const { return transcript_dir_; }

  using nexa::intent::IStructuredTextModel::completeJson;

  nexa::intent::ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt) override {
    return completeJson(instruction, user_prompt, nexa::foundation::Json::object());
  }

  nexa::intent::ModelResponse completeJson(const std::string& instruction, const std::string& user_prompt,
                                           const nexa::foundation::Json& schema) override {
    using nexa::foundation::Json;
    // N10: `cache_prompt` asks the server to keep a slot's KV cache and skip the prefix a new request shares with it
    // (the system prompt of a pass is the same on its repair). Measured on the owner's run of 2026-10-19: prompt
    // reading was 150 s of 593 s at ~17 tokens/s.
    Json body = {{"messages", Json::array({Json{{"role", "system"}, {"content", instruction}}, Json{{"role", "user"}, {"content", user_prompt}}})},
                 {"temperature", 0.2}, {"max_tokens", max_tokens_}, {"cache_prompt", true}};
    if (schema.is_object() && !schema.empty())
      body["response_format"] = {{"type", "json_schema"}, {"json_schema", {{"name", "nexa_contract"}, {"strict", true}, {"schema", schema}}}};

    const auto t0 = std::chrono::steady_clock::now();
    std::string out, err;
#ifdef _WIN32
    int status = detail::request(config_.host, config_.port, "POST", "/v1/chat/completions", body.dump(), config_.request_timeout_s * 1000, out, err);
    // N10: a call that failed before any byte came back (a dropped keep-alive: "no response (12030)" on 2026-10-19
    // 07:40:28, 17.5 s lost and the question left open) is sent once more on a fresh connection. A call that failed
    // after the server began answering is not: it may have been half done. The server's log shows what it received.
    if (status == 0 && out.empty() && err.rfind("no response", 0) == 0) {
      NEXA_LOG_WARNING("Model request : no response before any byte (" + err + "); sent once more on a fresh connection");
      err.clear();
      status = detail::request(config_.host, config_.port, "POST", "/v1/chat/completions", body.dump(), config_.request_timeout_s * 1000, out, err);
    }
#else
    const int status = 0; err = "no HTTP client on this platform";
#endif
    last_seconds_ = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    last_tokens_ = 0;
    keepTranscript(body, status, out, err);
    { char b[32]; std::snprintf(b, sizeof b, "%.1f", last_seconds_);
      NEXA_LOG_DEBUG("Model request : POST /v1/chat/completions answered HTTP " + std::to_string(status) + " in " + std::string(b) + " s, "
                     + std::to_string(out.size()) + " bytes back, " + std::to_string(max_tokens_) + " tokens allowed" + (err.empty() ? "" : ", error " + err)); }
    if (status == 0) return {false, {}, "REQUEST_FAILED", "The model runtime did not answer: " + err + "."};
    if (status != 200) return {false, {}, "REQUEST_FAILED", "The model runtime answered " + std::to_string(status) + ": " + out.substr(0, 300)};
    try {
      const Json r = Json::parse(out);
      const std::string text = r.at("choices").at(0).at("message").at("content").get<std::string>();
      if (r.contains("usage") && r["usage"].contains("completion_tokens")) last_tokens_ = r["usage"]["completion_tokens"].get<int>();
      const std::string finish = r.at("choices").at(0).value("finish_reason", std::string{});
      // A grammar guarantees valid JSON only if generation finished. A cut-off document is not a document.
      if (finish == "length") return {false, text, "BAD_RESPONSE", "The model ran out of room before finishing (" + std::to_string(last_tokens_) + " tokens)."};
      return {true, text, {}, {}};
    } catch (const std::exception& e) {
      return {false, out, "BAD_RESPONSE", std::string("The model runtime's reply could not be read: ") + e.what()};
    }
  }

  double lastSeconds() const override { return last_seconds_; }
  int lastTokens() const override { return last_tokens_; }
  void setMaxTokens(int n) override { max_tokens_ = n; }
  int maxTokens() const override { return max_tokens_; }
  const std::string& transcriptDir() const { return transcript_dir_; }

 private:
  void keepTranscript(const nexa::foundation::Json& body, int status, const std::string& raw, const std::string& err) {
    if (transcript_dir_.empty()) return;
    namespace fs = std::filesystem;
    std::error_code ec; fs::create_directories(transcript_dir_, ec);
    char n[8]; std::snprintf(n, sizeof n, "%03d", ++calls_);
    const fs::path dir(transcript_dir_);
    nexa::foundation::Json req{{"call", calls_}, {"weights", config_.model_gguf.string()}, {"runtime", config_.server_exe.string()},
                               {"url", config_.baseUrl() + "/v1/chat/completions"}, {"body", body}};
    { std::ofstream o(dir / (std::string(n) + "-request.json"), std::ios::binary | std::ios::trunc); if (o) o << req.dump(1); }
    nexa::foundation::Json res{{"call", calls_}, {"http_status", status}, {"seconds", last_seconds_}, {"error", err}, {"raw", raw}};
    { std::ofstream o(dir / (std::string(n) + "-response.json"), std::ios::binary | std::ios::trunc); if (o) o << res.dump(1); }
  }

  LlamaCppConfig config_;
  std::string transcript_dir_;
  int calls_ = 0;
  int max_tokens_ = 3000;
  double last_seconds_ = 0.0;
  int last_tokens_ = 0;
};

}  // namespace nexa::models
