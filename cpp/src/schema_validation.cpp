#include "driftglass/core.hpp"

#include <algorithm>

#include <cmath>
#include <regex>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace driftglass {
namespace {

class SchemaIssue final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string child_path(const std::string& parent, const std::string& child) {
    return parent + "." + child;
}

std::size_t utf8_length(const std::string& value) {
    std::size_t length = 0;
    for (const char raw_byte : value) {
        const auto byte = static_cast<unsigned char>(raw_byte);
        if ((byte & 0xc0U) != 0x80U) ++length;
    }
    return length;
}

bool type_matches(const Json& value, const std::string& type) {
    if (type == "object") return value.is_object();
    if (type == "array") return value.is_array();
    if (type == "string") return value.is_string();
    if (type == "boolean") return value.is_boolean();
    if (type == "null") return value.is_null();
    if (type == "integer") {
        if (value.is_number_integer() || value.is_number_unsigned()) return true;
        return value.is_number_float() && std::isfinite(value.get<double>())
            && std::floor(value.get<double>()) == value.get<double>();
    }
    if (type == "number") return value.is_number();
    throw SchemaIssue("unsupported JSON Schema type '" + type + "'");
}

std::vector<std::string> reference_tokens(const std::string& reference) {
    if (reference == "#") return {};
    if (!reference.starts_with("#/")) {
        throw SchemaIssue("only local JSON Schema references are supported");
    }

    std::vector<std::string> tokens;
    std::size_t start = 2;
    while (start <= reference.size()) {
        const auto end = reference.find('/', start);
        std::string token = reference.substr(start, end == std::string::npos
            ? std::string::npos : end - start);
        std::string decoded;
        for (std::size_t index = 0; index < token.size(); ++index) {
            if (token[index] == '~') {
                if (index + 1 >= token.size()) {
                    throw SchemaIssue("invalid JSON Pointer escape in schema reference");
                }
                const char escaped = token[++index];
                if (escaped == '0') decoded.push_back('~');
                else if (escaped == '1') decoded.push_back('/');
                else throw SchemaIssue("invalid JSON Pointer escape in schema reference");
            } else {
                decoded.push_back(token[index]);
            }
        }
        tokens.push_back(std::move(decoded));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return tokens;
}

const Json& resolve_reference(const Json& root, const std::string& reference) {
    const Json* current = &root;
    for (const auto& token : reference_tokens(reference)) {
        if (current->is_object() && current->contains(token)) {
            current = &current->at(token);
        } else {
            throw SchemaIssue("JSON Schema reference does not resolve: " + reference);
        }
    }
    return *current;
}

const std::set<std::string>& supported_keywords() {
    static const std::set<std::string> keywords{
        "$schema", "$id", "$defs", "$ref", "title", "description", "default",
        "examples", "$comment", "deprecated", "readOnly", "writeOnly",
        "type", "const", "enum", "required", "properties", "additionalProperties",
        "items", "minItems", "maxItems", "uniqueItems", "minProperties",
        "maxProperties", "minLength", "maxLength", "pattern", "propertyNames",
        "minimum", "maximum", "format", "anyOf", "oneOf", "allOf", "if", "then"
    };
    return keywords;
}

bool bounded_schema_pattern(const std::string& pattern) {
    if (pattern.size() < 2U || pattern.front() != '^' || pattern.back() != '$') return false;

    bool in_character_class = false;
    bool previous_atom = false;
    std::size_t repetition_count = 0U;

    for (std::size_t index = 0; index < pattern.size(); ++index) {
        const char value = pattern[index];
        if (in_character_class) {
            if (value == '[') return false;
            if (value == ']') {
                in_character_class = false;
                previous_atom = true;
            }
            continue;
        }

        if (value == '[') {
            in_character_class = true;
            previous_atom = false;
        } else if (value == ']') {
            return false;
        } else if (value == '(' || value == ')' || value == '|' || value == '\\') {
            return false;
        } else if (value == '*' || value == '+' || value == '?') {
            if (!previous_atom || ++repetition_count > 1U) return false;
            previous_atom = false;
        } else if (value == '{') {
            if (!previous_atom || ++repetition_count > 1U) return false;
            const auto closing = pattern.find('}', index + 1U);
            if (closing == std::string::npos) return false;
            bool has_digit = false;
            bool comma_seen = false;
            for (std::size_t part = index + 1U; part < closing; ++part) {
                if (pattern[part] >= '0' && pattern[part] <= '9') {
                    has_digit = true;
                } else if (pattern[part] == ',' && !comma_seen) {
                    comma_seen = true;
                } else {
                    return false;
                }
            }
            if (!has_digit) return false;
            index = closing;
            previous_atom = false;
        } else if (value == '^') {
            if (index != 0U) return false;
            previous_atom = false;
        } else if (value == '$') {
            if (index + 1U != pattern.size()) return false;
            previous_atom = false;
        } else {
            previous_atom = true;
        }
    }

    return !in_character_class;
}

bool nonnegative_schema_integer(const Json& value) {
    const long double safe_limit = std::min(
        9007199254740991.0L,
        static_cast<long double>(std::numeric_limits<std::size_t>::max()));
    if (value.is_number_unsigned()) {
        return static_cast<long double>(value.get<Json::number_unsigned_t>()) <= safe_limit;
    }
    if (value.is_number_integer()) {
        const auto number = value.get<Json::number_integer_t>();
        return number >= 0 && static_cast<long double>(number) <= safe_limit;
    }
    if (value.is_number_float()) {
        const double number = value.get<double>();
        return std::isfinite(number) && number >= 0.0
            && std::floor(number) == number
            && static_cast<long double>(number) <= safe_limit;
    }
    return false;
}

void check_schema_keywords(const Json& schema, std::size_t depth, const Json& root) {
    if (depth > 128U) throw SchemaIssue("JSON Schema nesting exceeds the supported limit");
    if (schema.is_boolean()) return;
    if (!schema.is_object()) throw SchemaIssue("a JSON Schema must be an object or boolean");

    for (auto it = schema.begin(); it != schema.end(); ++it) {
        if (!supported_keywords().contains(it.key())) {
            throw SchemaIssue("unsupported JSON Schema keyword '" + it.key() + "'");
        }
    }

    for (const auto* keyword : {"$schema", "$id", "title", "description", "$comment", "$ref",
                                "pattern", "format"}) {
        if (schema.contains(keyword) && !schema.at(keyword).is_string()) {
            throw SchemaIssue("JSON Schema '" + std::string(keyword) + "' must be a string");
        }
    }
    for (const auto* keyword : {"deprecated", "readOnly", "writeOnly", "uniqueItems"}) {
        if (schema.contains(keyword) && !schema.at(keyword).is_boolean()) {
            throw SchemaIssue("JSON Schema '" + std::string(keyword) + "' must be a boolean");
        }
    }
    for (const auto* keyword : {"minLength", "maxLength", "minItems", "maxItems",
                                "minProperties", "maxProperties"}) {
        if (schema.contains(keyword) && !nonnegative_schema_integer(schema.at(keyword))) {
            throw SchemaIssue("JSON Schema '" + std::string(keyword)
                              + "' must be a non-negative safe integer");
        }
    }
    for (const auto* keyword : {"minimum", "maximum"}) {
        if (schema.contains(keyword)
            && (!schema.at(keyword).is_number()
                || !std::isfinite(schema.at(keyword).get<double>()))) {
            throw SchemaIssue("JSON Schema '" + std::string(keyword) + "' must be a finite number");
        }
    }

    if (schema.contains("type")) {
        static const std::set<std::string> types{
            "object", "array", "string", "boolean", "null", "integer", "number"
        };
        const auto validate_type_name = [&](const Json& value) {
            if (!value.is_string()) {
                throw SchemaIssue("JSON Schema type entries must be strings");
            }
            const auto name = value.get<std::string>();
            if (!types.contains(name)) {
                throw SchemaIssue("unsupported JSON Schema type '" + name + "'");
            }
            return name;
        };
        const auto& type = schema.at("type");
        if (type.is_string()) {
            (void)validate_type_name(type);
        } else if (type.is_array() && !type.empty()) {
            std::set<std::string> seen_types;
            for (const auto& item : type) {
                if (!seen_types.insert(validate_type_name(item)).second) {
                    throw SchemaIssue("JSON Schema type arrays must not contain duplicates");
                }
            }
        } else {
            throw SchemaIssue("JSON Schema type must be a string or non-empty array");
        }
    }

    if (schema.contains("enum")
        && (!schema.at("enum").is_array() || schema.at("enum").empty())) {
        throw SchemaIssue("JSON Schema enum must be a non-empty array");
    }
    if (schema.contains("required")) {
        const auto& required = schema.at("required");
        if (!required.is_array()) throw SchemaIssue("JSON Schema required must be an array");
        std::set<std::string> names;
        for (const auto& name : required) {
            if (!name.is_string()) throw SchemaIssue("JSON Schema required entries must be strings");
            if (!names.insert(name.get<std::string>()).second) {
                throw SchemaIssue("JSON Schema required entries must be unique");
            }
        }
    }

    if (schema.contains("$ref")) {
        const auto& target = resolve_reference(root, schema.at("$ref").get<std::string>());
        if (!target.is_object() && !target.is_boolean()) {
            throw SchemaIssue("JSON Schema reference target must be an object or boolean schema");
        }
    }
    if (schema.contains("format") && schema.at("format") != "date-time") {
        throw SchemaIssue("unsupported JSON Schema format '" + schema.at("format").get<std::string>() + "'");
    }
    if (schema.contains("pattern")) {
        const auto pattern = schema.at("pattern").get<std::string>();
        if (pattern.size() > 256U) throw SchemaIssue("JSON Schema pattern exceeds the 256-character limit");
        if (!bounded_schema_pattern(pattern)) {
            throw SchemaIssue("JSON Schema pattern uses constructs outside the bounded regular-expression subset");
        }
        try {
            (void)std::regex(pattern);
        } catch (const std::regex_error&) {
            throw SchemaIssue("JSON Schema pattern is not a valid regular expression");
        }
    }

    for (auto it = schema.begin(); it != schema.end(); ++it) {
        const auto& key = it.key();
        const auto& value = it.value();
        if (key == "$defs" || key == "properties") {
            if (!value.is_object()) throw SchemaIssue("JSON Schema '" + key + "' must be an object");
            for (auto child = value.begin(); child != value.end(); ++child) {
                check_schema_keywords(child.value(), depth + 1U, root);
            }
        } else if (key == "items" || key == "additionalProperties" || key == "propertyNames"
            || key == "if" || key == "then") {
            if (!value.is_object() && !value.is_boolean()) {
                throw SchemaIssue("JSON Schema '" + key + "' must be an object or boolean");
            }
            check_schema_keywords(value, depth + 1U, root);
        } else if (key == "anyOf" || key == "oneOf" || key == "allOf") {
            if (!value.is_array() || value.empty()) {
                throw SchemaIssue("JSON Schema '" + key + "' must be a non-empty array");
            }
            for (const auto& child : value) check_schema_keywords(child, depth + 1U, root);
        }
    }
}

void validate_node(const Json& instance, const Json& schema, const Json& root,
                   const std::string& path, std::size_t depth);

bool matches_schema(const Json& instance, const Json& schema, const Json& root,
                    const std::string& path, std::size_t depth) {
    try {
        validate_node(instance, schema, root, path, depth + 1U);
        return true;
    } catch (const SchemaIssue&) {
        return false;
    }
}

void validate_node(const Json& instance, const Json& schema, const Json& root,
                   const std::string& path, std::size_t depth) {
    if (depth > 128U) throw SchemaIssue(path + ": schema evaluation exceeds the nesting limit");
    if (schema.is_boolean()) {
        if (!schema.get<bool>()) throw SchemaIssue(path + ": value is rejected by a false schema");
        return;
    }
    if (!schema.is_object()) throw SchemaIssue(path + ": schema node must be an object or boolean");

    if (schema.contains("$ref")) {
        if (!schema.at("$ref").is_string()) throw SchemaIssue(path + ": schema $ref must be a string");
        validate_node(instance, resolve_reference(root, schema.at("$ref").get<std::string>()),
                      root, path, depth + 1U);
    }

    if (schema.contains("type")) {
        const auto& type = schema.at("type");
        bool matched = false;
        if (type.is_string()) {
            matched = type_matches(instance, type.get<std::string>());
        } else if (type.is_array() && !type.empty()) {
            for (const auto& item : type) {
                if (!item.is_string()) throw SchemaIssue(path + ": schema type entries must be strings");
                matched = matched || type_matches(instance, item.get<std::string>());
            }
        } else {
            throw SchemaIssue(path + ": schema type must be a string or non-empty array");
        }
        if (!matched) throw SchemaIssue(path + ": value has the wrong JSON type");
    }

    if (schema.contains("const") && instance != schema.at("const")) {
        throw SchemaIssue(path + ": value does not match schema const");
    }
    if (schema.contains("enum")) {
        const auto& values = schema.at("enum");
        if (!values.is_array() || values.empty()) throw SchemaIssue(path + ": schema enum must be a non-empty array");
        if (std::find(values.begin(), values.end(), instance) == values.end()) {
            throw SchemaIssue(path + ": value is not one of the allowed enum values");
        }
    }

    if (instance.is_string()) {
        const auto value = instance.get<std::string>();
        const auto length = utf8_length(value);
        if (schema.contains("minLength") && length < schema.at("minLength").get<std::size_t>()) {
            throw SchemaIssue(path + ": string is shorter than minLength");
        }
        if (schema.contains("maxLength") && length > schema.at("maxLength").get<std::size_t>()) {
            throw SchemaIssue(path + ": string exceeds maxLength");
        }
        if (schema.contains("pattern")) {
            try {
                if (!std::regex_search(value, std::regex(schema.at("pattern").get<std::string>()))) {
                    throw SchemaIssue(path + ": string does not match pattern");
                }
            } catch (const std::regex_error&) {
                throw SchemaIssue(path + ": schema pattern is not a valid regular expression");
            }
        }
        if (schema.contains("format") && schema.at("format") == "date-time") {
            static const std::regex date_time(
                R"(^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}(\.[0-9]+)?(Z|[+-][0-9]{2}:[0-9]{2})$)");
            if (!std::regex_match(value, date_time)) {
                throw SchemaIssue(path + ": string is not an RFC 3339 date-time");
            }
        }
    }

    if (instance.is_number()) {
        const double value = instance.get<double>();
        if (schema.contains("minimum") && value < schema.at("minimum").get<double>()) {
            throw SchemaIssue(path + ": number is below minimum");
        }
        if (schema.contains("maximum") && value > schema.at("maximum").get<double>()) {
            throw SchemaIssue(path + ": number exceeds maximum");
        }
    }

    if (instance.is_object()) {
        if (schema.contains("minProperties")
            && instance.size() < schema.at("minProperties").get<std::size_t>()) {
            throw SchemaIssue(path + ": object has fewer than minProperties");
        }
        if (schema.contains("maxProperties")
            && instance.size() > schema.at("maxProperties").get<std::size_t>()) {
            throw SchemaIssue(path + ": object exceeds maxProperties");
        }

        if (schema.contains("required")) {
            const auto& required = schema.at("required");
            if (!required.is_array()) throw SchemaIssue(path + ": schema required must be an array");
            for (const auto& name : required) {
                if (!name.is_string()) throw SchemaIssue(path + ": schema required entries must be strings");
                const auto key = name.get<std::string>();
                if (!instance.contains(key)) throw SchemaIssue(child_path(path, key) + ": required property is missing");
            }
        }

        const Json properties = schema.value("properties", Json::object());
        if (!properties.is_object()) throw SchemaIssue(path + ": schema properties must be an object");
        if (schema.contains("propertyNames")) {
            for (auto it = instance.begin(); it != instance.end(); ++it) {
                validate_node(it.key(), schema.at("propertyNames"), root,
                              child_path(path, "<property-name>"), depth + 1U);
            }
        }
        for (auto it = instance.begin(); it != instance.end(); ++it) {
            if (properties.contains(it.key())) {
                validate_node(it.value(), properties.at(it.key()), root,
                              child_path(path, it.key()), depth + 1U);
            } else if (schema.contains("additionalProperties")) {
                const auto& additional = schema.at("additionalProperties");
                if (additional.is_boolean()) {
                    if (!additional.get<bool>()) {
                        throw SchemaIssue(child_path(path, it.key()) + ": additional property is not allowed");
                    }
                } else {
                    validate_node(it.value(), additional, root, child_path(path, it.key()), depth + 1U);
                }
            }
        }
    }

    if (instance.is_array()) {
        if (schema.contains("minItems") && instance.size() < schema.at("minItems").get<std::size_t>()) {
            throw SchemaIssue(path + ": array has fewer than minItems");
        }
        if (schema.contains("maxItems") && instance.size() > schema.at("maxItems").get<std::size_t>()) {
            throw SchemaIssue(path + ": array exceeds maxItems");
        }
        if (schema.contains("uniqueItems") && schema.at("uniqueItems").is_boolean()
            && schema.at("uniqueItems").get<bool>()) {
            std::set<std::string> values;
            for (const auto& value : instance) {
                if (!values.insert(canonical_json(value)).second) {
                    throw SchemaIssue(path + ": array items must be unique");
                }
            }
        }
        if (schema.contains("items")) {
            std::size_t index = 0;
            for (const auto& value : instance) {
                validate_node(value, schema.at("items"), root,
                              path + "[" + std::to_string(index++) + "]", depth + 1U);
            }
        }
    }

    for (const auto* keyword : {"anyOf", "oneOf", "allOf"}) {
        if (!schema.contains(keyword)) continue;
        const auto& choices = schema.at(keyword);
        std::size_t matches = 0;
        for (const auto& candidate : choices) {
            if (matches_schema(instance, candidate, root, path, depth)) ++matches;
        }
        if (std::string(keyword) == "anyOf" && matches == 0U) {
            throw SchemaIssue(path + ": value does not match anyOf branches");
        }
        if (std::string(keyword) == "oneOf" && matches != 1U) {
            throw SchemaIssue(path + ": value must match exactly one oneOf branch");
        }
        if (std::string(keyword) == "allOf" && matches != choices.size()) {
            throw SchemaIssue(path + ": value does not match every allOf branch");
        }
    }

    if (schema.contains("if")) {
        if (matches_schema(instance, schema.at("if"), root, path, depth) && schema.contains("then")) {
            validate_node(instance, schema.at("then"), root, path, depth + 1U);
        }
    }
}

} // namespace

void validate_json_schema(const Json& instance, const Json& schema) {
    try {
        check_schema_keywords(schema, 0U, schema);
        validate_node(instance, schema, schema, "$", 0U);
    } catch (const SchemaIssue& error) {
        throw Error(std::string("JSON Schema validation failed: ") + error.what());
    } catch (const Json::exception&) {
        throw Error("JSON Schema contains a keyword with an invalid value or type");
    }
}

void validate_json_schema_file(const Json& instance, const std::filesystem::path& schema_path) {
    if (schema_path.empty()) return;
    const auto schema = load_json_file(schema_path, 4U * 1024U * 1024U);
    validate_json_schema(instance, schema);
}

} // namespace driftglass
