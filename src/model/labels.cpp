// MyAstroDisplay - translated texts.
#include "labels.h"

#include <ArduinoJson.h>

#include <cstdio>

#include "format.h"

namespace mad {

const char* label_or(const Labels& labels, const char* key, const char* fallback) {
    auto found = labels.find(key);
    if (found == labels.end() || found->second.empty()) {
        return fallback;
    }
    return found->second.c_str();
}

bool labels_from_json(const char* json, std::size_t length, Labels& out) {
    JsonDocument doc;
    if (deserializeJson(doc, json, length) != DeserializationError::Ok) {
        return false;
    }
    JsonObjectConst object = doc.as<JsonObjectConst>();
    if (object.isNull()) {
        return false;
    }
    Labels labels;
    for (JsonPairConst pair : object) {
        if (pair.value().is<const char*>()) {
            labels[pair.key().c_str()] = pair.value().as<const char*>();
        }
    }
    out = std::move(labels);
    return true;
}

std::string labels_to_json(const Labels& labels) {
    JsonDocument doc;
    JsonObject object = doc.to<JsonObject>();
    for (const auto& [key, value] : labels) {
        object[key] = value;
    }
    std::string json;
    serializeJson(doc, json);
    return json;
}

std::string format_decimal(std::optional<float> value, int decimals, const Labels& labels) {
    if (!value) {
        return kUnknownValue;
    }
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, static_cast<double>(*value));
    std::string text = buffer;
    const std::string separator = label_or(labels, "decimal_separator", ".");
    const std::size_t dot = text.find('.');
    if (dot != std::string::npos) {
        text.replace(dot, 1, separator);
    }
    return text;
}

}  // namespace mad
