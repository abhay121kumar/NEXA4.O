#pragma once
#include <chrono>
#include <fstream>
#include <string>

#include "json.hpp"
#include "common/iso_time.hpp"

// Append-only JSONL event log, schema nexa.q1.v4.
// Every line carries the envelope: evt, seq, t_iso (UTC), t_ms (monotonic),
// subject_id, session_id. Flushed per line so a crash loses at most one event.
class JsonlLogger {
public:
    JsonlLogger(const std::string& path, std::string subject_id, std::string session_id)
        : out_(path, std::ios::app),
          subject_(std::move(subject_id)),
          session_(std::move(session_id)),
          t0_(std::chrono::steady_clock::now()) {}

    bool ok() const { return out_.is_open(); }

    double elapsed_ms() const {
        return std::chrono::duration<double, std::milli>(
                   std::chrono::steady_clock::now() - t0_)
            .count();
    }

    void log(const std::string& evt, nlohmann::ordered_json fields = {}) {
        nlohmann::ordered_json j;
        j["evt"] = evt;
        j["seq"] = seq_++;
        j["t_iso"] = utc_now_iso8601_ms();
        j["t_ms"] = elapsed_ms();
        j["subject_id"] = subject_;
        j["session_id"] = session_;
        if (!fields.is_null()) j.update(fields);
        out_ << j.dump() << '\n';
        out_.flush();
    }

private:
    std::ofstream out_;
    std::string subject_, session_;
    std::chrono::steady_clock::time_point t0_;
    long long seq_ = 0;
};
