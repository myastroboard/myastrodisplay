// MyAstroDisplay - /summary parser.
#include "summary.h"

#include <ArduinoJson.h>

#include <cmath>
#include <cstring>
#include <utility>

namespace mad {
namespace {

std::optional<int> opt_int(JsonVariantConst value) {
    if (value.is<long>()) {
        return static_cast<int>(value.as<long>());
    }
    if (value.is<double>()) {
        return static_cast<int>(std::lround(value.as<double>()));
    }
    return std::nullopt;
}

std::optional<float> opt_float(JsonVariantConst value) {
    if (value.is<double>() || value.is<long>()) {
        return value.as<float>();
    }
    return std::nullopt;
}

std::string str(JsonVariantConst value) {
    const char* text = value.as<const char*>();
    return text != nullptr ? std::string(text) : std::string();
}

Verdict parse_verdict(JsonVariantConst value) {
    const char* text = value.as<const char*>();
    if (text == nullptr) {
        return Verdict::Unknown;
    }
    if (std::strcmp(text, "go") == 0) {
        return Verdict::Go;
    }
    if (std::strcmp(text, "bof") == 0) {
        return Verdict::Bof;
    }
    if (std::strcmp(text, "nogo") == 0) {
        return Verdict::NoGo;
    }
    return Verdict::Unknown;
}

}  // namespace

const char* Summary::label(const char* key, const char* fallback) const {
    auto found = labels.find(key);
    if (found == labels.end() || found->second.empty()) {
        return fallback;
    }
    return found->second.c_str();
}

ParseError parse_summary(const char* json, std::size_t length, Summary& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json, length) != DeserializationError::Ok) {
        return ParseError::InvalidJson;
    }
    JsonObjectConst root = doc.as<JsonObjectConst>();
    if (root.isNull()) {
        return ParseError::NotAnObject;
    }
    std::optional<int> api = opt_int(root["api"]);
    if (!api || *api != kSummaryApi) {
        return ParseError::UnsupportedApi;
    }

    Summary parsed;
    parsed.api = *api;
    parsed.next_poll_s = opt_int(root["next_poll_s"]);
    parsed.language = str(root["language"]);
    parsed.time_format = str(root["time_format"]);

    JsonObjectConst location = root["location"];
    parsed.location.id = str(location["id"]);
    parsed.location.name = str(location["name"]);
    parsed.location.tz = str(location["tz"]);
    parsed.location.tz_posix = str(location["tz_posix"]);

    JsonObjectConst now = root["now"];
    parsed.now.score = opt_int(now["score"]);
    parsed.now.verdict = parse_verdict(now["verdict"]);
    parsed.now.clouds_pct = opt_int(now["clouds_pct"]);
    parsed.now.seeing = opt_float(now["seeing"]);
    parsed.now.transparency = opt_float(now["transparency"]);

    parsed.moon_phase_pct = opt_int(root["night"]["moon"]["phase_pct"]);

    for (JsonPairConst pair : root["labels"].as<JsonObjectConst>()) {
        if (pair.value().is<const char*>()) {
            parsed.labels[pair.key().c_str()] = pair.value().as<const char*>();
        }
    }

    out = std::move(parsed);
    return ParseError::None;
}

const char* parse_error_name(ParseError error) {
    switch (error) {
        case ParseError::None:
            return "none";
        case ParseError::InvalidJson:
            return "invalid JSON";
        case ParseError::NotAnObject:
            return "not a JSON object";
        case ParseError::UnsupportedApi:
            return "unsupported api version";
    }
    return "unknown";
}

}  // namespace mad
