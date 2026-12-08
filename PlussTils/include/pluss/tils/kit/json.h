#pragma once

// A reader for JSON text, for the files libraries meet: annotation files, model headers, settings. read() gives a tree of
// values; bad input raises pluss::Error with the place.

#include <pluss/exception.h>

#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace pluss::json {

class Value {
public:
  using Array = std::vector<Value>;
  using Object = std::map<std::string, Value, std::less<>>;
  using Held = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

  Value() = default;
  explicit Value(Held held) : held_(std::move(held)) {}

  [[nodiscard]] bool is_null() const noexcept { return std::holds_alternative<std::nullptr_t>(held_); }
  [[nodiscard]] bool boolean() const { return as_<bool>("true or false"); }
  [[nodiscard]] double number() const { return as_<double>("a number"); }
  [[nodiscard]] std::int64_t integer() const { return static_cast<std::int64_t>(number()); }
  [[nodiscard]] const std::string& text() const { return as_<std::string>("a string"); }
  [[nodiscard]] const Array& array() const { return as_<Array>("an array"); }
  [[nodiscard]] const Object& object() const { return as_<Object>("an object"); }

  // The member of an object; at() raises when it is missing, find() gives nullptr.
  [[nodiscard]] const Value* find(std::string_view name) const {
    const Object& members = object();
    const auto found = members.find(name);
    return found == members.end() ? nullptr : &found->second;
  }
  [[nodiscard]] const Value& at(std::string_view name) const {
    const Value* found = find(name);
    PLUSS_CHECK(found != nullptr, "pluss::json: no member named " + std::string(name));
    return *found;
  }

private:
  template <class T>
  const T& as_(const char* wanted) const {
    const T* held = std::get_if<T>(&held_);
    PLUSS_CHECK(held != nullptr, std::string("pluss::json: the value is not ") + wanted);
    return *held;
  }

  Held held_{nullptr};
};

namespace detail {

class Reader {
public:
  explicit Reader(std::string_view text) : text_(text) {}

  Value document() {
    Value out = value_(0);
    skip_();
    if (at_ != text_.size()) fail_("something follows the value");
    return out;
  }

private:
  static constexpr int kDeepest = 256;  // nesting beyond this is refused rather than overflowing the stack

  [[noreturn]] void fail_(const char* why) const {
    PLUSS_FAIL("pluss::json: " + std::string(why) + " at byte " + std::to_string(at_));
  }

  void skip_() {
    while (at_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[at_]))) ++at_;
  }
  char peek_() {
    skip_();
    if (at_ >= text_.size()) fail_("the text ends early");
    return text_[at_];
  }
  void expect_(char wanted) {
    if (peek_() != wanted) fail_("unexpected character");
    ++at_;
  }
  // After an element: true to read another, false when `closing` ends the list.
  bool more_(char closing) {
    if (peek_() == ',') {
      ++at_;
      return true;
    }
    expect_(closing);
    return false;
  }
  bool word_(std::string_view word) {
    if (text_.substr(at_, word.size()) != word) return false;
    at_ += word.size();
    return true;
  }

  Value value_(int depth) {
    if (depth > kDeepest) fail_("nested too deeply");
    const char first = peek_();
    if (first == '{') {
      ++at_;
      Value::Object members;
      if (peek_() == '}') {
        ++at_;
        return Value(std::move(members));
      }
      do {
        std::string name = string_();
        expect_(':');
        members.insert_or_assign(std::move(name), value_(depth + 1));
      } while (more_('}'));
      return Value(std::move(members));
    }
    if (first == '[') {
      ++at_;
      Value::Array elements;
      if (peek_() == ']') {
        ++at_;
        return Value(std::move(elements));
      }
      do {
        elements.push_back(value_(depth + 1));
      } while (more_(']'));
      return Value(std::move(elements));
    }
    if (first == '"') return Value(string_());
    if (word_("true")) return Value(true);
    if (word_("false")) return Value(false);
    if (word_("null")) return Value();
    return Value(number_());
  }

  double number_() {
    const std::size_t start = at_;
    while (at_ < text_.size() && (std::isdigit(static_cast<unsigned char>(text_[at_])) || text_[at_] == '-' ||
                                  text_[at_] == '+' || text_[at_] == '.' || text_[at_] == 'e' || text_[at_] == 'E')) {
      ++at_;
    }
    const std::string digits(text_.substr(start, at_ - start));
    char* end = nullptr;
    const double out = std::strtod(digits.c_str(), &end);
    if (digits.empty() || end != digits.c_str() + digits.size()) fail_("not a value");
    return out;
  }

  std::uint32_t hex4_() {
    if (at_ + 4 > text_.size()) fail_("a short \\u escape");
    std::uint32_t code = 0;
    const auto [end, error] = std::from_chars(text_.data() + at_, text_.data() + at_ + 4, code, 16);
    if (error != std::errc{} || end != text_.data() + at_ + 4) fail_("a bad \\u escape");
    at_ += 4;
    return code;
  }

  static void append_utf8_(std::string& out, std::uint32_t code) {
    if (code < 0x80) {
      out += static_cast<char>(code);
      return;
    }
    const int extra = code < 0x800 ? 1 : (code < 0x10000 ? 2 : 3);
    out += static_cast<char>((0xF0 << (3 - extra) & 0xFF) | (code >> (6 * extra)));
    for (int i = extra - 1; i >= 0; --i) out += static_cast<char>(0x80 | ((code >> (6 * i)) & 0x3F));
  }

  std::string string_() {
    expect_('"');
    std::string out;
    while (at_ < text_.size() && text_[at_] != '"') {
      const char c = text_[at_++];
      if (c != '\\') {
        out += c;
        continue;
      }
      if (at_ >= text_.size()) break;
      const char escaped = text_[at_++];
      switch (escaped) {
        case 'n': out += '\n'; break;
        case 't': out += '\t'; break;
        case 'r': out += '\r'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'u': {
          std::uint32_t code = hex4_();
          if (code >= 0xD800 && code < 0xDC00 && word_("\\u")) {  // a character outside the first plane, in two halves
            code = 0x10000 + ((code - 0xD800) << 10) + (hex4_() - 0xDC00);
          }
          append_utf8_(out, code);
          break;
        }
        default: out += escaped;  // quote, backslash, slash
      }
    }
    expect_('"');
    return out;
  }

  std::string_view text_;
  std::size_t at_ = 0;
};

}  // namespace detail

inline Value read(std::string_view text) { return detail::Reader(text).document(); }

}  // namespace pluss::json
