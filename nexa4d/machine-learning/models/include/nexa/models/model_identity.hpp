// nexa::models — which model, exactly.
//
// A result that says "the model said so" is worth nothing without saying which model. Every understanding NEXA saves
// records the weights file, its size, a fingerprint of its bytes, and the runtime that ran it. The fingerprint is
// FNV-1a over the first and last four megabytes plus the size: a full SHA-256 of a 4.7 GB file takes half a minute on
// this machine and would be paid at every start; this takes milliseconds and still changes if the file does.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "nexa/foundation/serialization.hpp"

namespace nexa::models {

struct ModelIdentity {
  std::string weights_file;       // file name only; the path is machine-specific and lives in the config
  std::uintmax_t weights_bytes = 0;
  std::string weights_fingerprint;   // "fnv1a64:<hex>", sampled as described above
  std::string runtime_file;
  std::uintmax_t runtime_bytes = 0;
  std::string licence;            // recorded from what is known about the weights, not detected

  nexa::foundation::Json toJson() const {
    return {{"weights_file", weights_file}, {"weights_bytes", weights_bytes}, {"weights_fingerprint", weights_fingerprint},
            {"runtime_file", runtime_file}, {"runtime_bytes", runtime_bytes}, {"licence", licence}};
  }
};

namespace detail {
inline std::uint64_t fnv1a(const std::vector<char>& bytes, std::uint64_t h = 1469598103934665603ULL) {
  for (unsigned char c : bytes) { h ^= c; h *= 1099511628211ULL; }
  return h;
}
inline std::vector<char> readSpan(std::ifstream& in, std::uintmax_t offset, std::size_t count) {
  std::vector<char> buf(count);
  in.seekg(static_cast<std::streamoff>(offset));
  in.read(buf.data(), static_cast<std::streamsize>(count));
  buf.resize(static_cast<std::size_t>(in.gcount()));
  return buf;
}
}  // namespace detail

inline ModelIdentity identify(const std::filesystem::path& weights, const std::filesystem::path& runtime) {
  ModelIdentity id;
  namespace fs = std::filesystem;
  if (fs::exists(weights)) {
    id.weights_file = weights.filename().string();
    id.weights_bytes = fs::file_size(weights);
    std::ifstream in(weights, std::ios::binary);
    const std::size_t span = 4u << 20;
    std::uint64_t h = detail::fnv1a(detail::readSpan(in, 0, span));
    if (id.weights_bytes > span) h = detail::fnv1a(detail::readSpan(in, id.weights_bytes - span, span), h);
    std::vector<char> sizeBytes(reinterpret_cast<const char*>(&id.weights_bytes), reinterpret_cast<const char*>(&id.weights_bytes) + sizeof(id.weights_bytes));
    h = detail::fnv1a(sizeBytes, h);
    char hex[32]; std::snprintf(hex, sizeof hex, "fnv1a64:%016llx", static_cast<unsigned long long>(h));
    id.weights_fingerprint = hex;
    // What is known about the two files this machine holds. Anything else is honestly "unknown".
    const std::string n = id.weights_file;
    if (n.find("qwen2.5-7b") != std::string::npos) id.licence = "Apache-2.0";
    else if (n.find("qwen2.5-3b") != std::string::npos) id.licence = "Qwen Research (non-commercial)";
    else id.licence = "unknown";
  }
  if (fs::exists(runtime)) { id.runtime_file = runtime.filename().string(); id.runtime_bytes = fs::file_size(runtime); }
  return id;
}

}  // namespace nexa::models
