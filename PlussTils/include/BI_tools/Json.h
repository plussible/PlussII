#pragma once

#include <cctype>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Small JSON reader for the versioned PlussBI project manifest. It accepts
// nested objects/arrays and rejects truncated input; callers validate schema.
namespace pluss::bi::editor {
struct Json {
  std::string scalar;
  std::map<std::string, Json> object;
  std::vector<Json> array;
  enum class Kind { String, Object, Array, Other } kind{Kind::Other};
  const Json* get(std::string_view key) const {
    const auto it = object.find(std::string(key));
    return it == object.end() ? nullptr : &it->second;
  }
  const Json* at(std::size_t index) const { return index < array.size() ? &array[index] : nullptr; }
  std::string text() const { return kind == Kind::String ? scalar : std::string{}; }
};

class JsonReader {
 public:
  explicit JsonReader(std::string_view input) : input_(input) {}
  std::optional<Json> parse() {
    auto value = read_value(0);
    whitespace();
    if (!value || pos_ != input_.size()) return std::nullopt;
    return value;
  }

 private:
  void whitespace() {
    while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) ++pos_;
  }
  std::optional<std::string> read_string() {
    if (pos_ >= input_.size() || input_[pos_++] != '"') return std::nullopt;
    std::string result;
    while (pos_ < input_.size()) {
      const char c = input_[pos_++];
      if (c == '"') return result;
      if (static_cast<unsigned char>(c) < 0x20) return std::nullopt;
      if (c != '\\') { result += c; continue; }
      if (pos_ == input_.size()) return std::nullopt;
      const char escaped = input_[pos_++];
      switch (escaped) {
        case '"': case '\\': case '/': result += escaped; break;
        case 'n': result += '\n'; break;
        case 'r': result += '\r'; break;
        case 't': result += '\t'; break;
        case 'b': result += '\b'; break;
        case 'f': result += '\f'; break;
        case 'u': {
          if (pos_ + 4 > input_.size()) return std::nullopt;
          unsigned code = 0;
          for (int i = 0; i < 4; ++i) {
            const char h = input_[pos_++];
            code <<= 4;
            if (h >= '0' && h <= '9') code += h - '0';
            else if (h >= 'a' && h <= 'f') code += h - 'a' + 10;
            else if (h >= 'A' && h <= 'F') code += h - 'A' + 10;
            else return std::nullopt;
          }
          if (code == 0 || (code >= 0xd800 && code <= 0xdfff)) return std::nullopt;
          if (code < 0x80) result += static_cast<char>(code);
          else if (code < 0x800) {
            result += static_cast<char>(0xc0 | (code >> 6));
            result += static_cast<char>(0x80 | (code & 0x3f));
          } else {
            result += static_cast<char>(0xe0 | (code >> 12));
            result += static_cast<char>(0x80 | ((code >> 6) & 0x3f));
            result += static_cast<char>(0x80 | (code & 0x3f));
          }
          break;
        }
        default: return std::nullopt;
      }
    }
    return std::nullopt;
  }
  std::optional<Json> read_value(unsigned depth) {
    if (depth > 64) return std::nullopt;
    whitespace();
    if (pos_ == input_.size()) return std::nullopt;
    Json result;
    const char c = input_[pos_];
    if (c == '"') {
      auto value = read_string();
      if (!value) return std::nullopt;
      result.kind = Json::Kind::String;
      result.scalar = std::move(*value);
    } else if (c == '{' || c == '[') {
      const bool object = c == '{';
      result.kind = object ? Json::Kind::Object : Json::Kind::Array;
      ++pos_;
      whitespace();
      if (pos_ < input_.size() && input_[pos_] == (object ? '}' : ']')) { ++pos_; return result; }
      while (pos_ < input_.size()) {
        if (object) {
          auto key = read_string();
          if (!key) return std::nullopt;
          whitespace();
          if (pos_ == input_.size() || input_[pos_++] != ':') return std::nullopt;
          auto value = read_value(depth + 1);
          if (!value) return std::nullopt;
          if (!result.object.emplace(std::move(*key), std::move(*value)).second) return std::nullopt;
        } else {
          auto value = read_value(depth + 1);
          if (!value) return std::nullopt;
          result.array.push_back(std::move(*value));
        }
        whitespace();
        if (pos_ == input_.size()) return std::nullopt;
        if (input_[pos_] == (object ? '}' : ']')) { ++pos_; return result; }
        if (input_[pos_++] != ',') return std::nullopt;
        whitespace();
      }
      return std::nullopt;
    } else {
      const std::size_t begin = pos_;
      while (pos_ < input_.size() && input_[pos_] != ',' && input_[pos_] != '}' &&
             input_[pos_] != ']' && !std::isspace(static_cast<unsigned char>(input_[pos_]))) ++pos_;
      const auto token = input_.substr(begin, pos_ - begin);
      if (token != "null" && token != "true" && token != "false" &&
          (token.empty() || (token.front() != '-' && (token.front() < '0' || token.front() > '9'))))
        return std::nullopt;
      result.scalar = std::string(token);
    }
    return result;
  }
  std::string_view input_;
  std::size_t pos_{0};
};
}  // namespace pluss::bi::editor
