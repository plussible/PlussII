// pluss ask: a program that charts the columns of a data file, written from the question by rules and not by a model.
//
// "scatter plot of sales against cost from data.csv, save it to chart.svg" becomes a program that loads the file, draws
// that chart with the documented DataFramePlotAccessor call, gives it a headline and saves the image.
//
// Nothing about a particular chart is in this file. The kinds of chart, the words that name them, the roles of their
// columns, the call each shape of request uses, the files that can be read and the images that can be saved are rows of
// plot_knowledge.json (its description says how to add one). This reads the question against those rows: it finds the
// data file, the images to save, the kind, the options and the columns, picks the form of the kind that fits the columns
// it was given, and writes the program from that form's documented call. A call is used only while the page that
// documents it still does. A question it cannot write a program for comes back with the reason, so that the caller can
// say what is missing.
#pragma once

#include "ask_compose.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace pluss_cli::ask {

struct PlotOutcome {
  std::optional<Program> program;
  std::string reason;  // when the question is about a chart but no program was written: what to change or what is missing
};

namespace plot_detail {

inline std::vector<std::string> strings_of(const Json* list) {
  std::vector<std::string> out;
  if (list && list->kind == Json::Kind::Array) {
    for (const Json& item : list->array) {
      if (item.kind == Json::Kind::String) out.push_back(item.scalar);
    }
  }
  return out;
}

inline int number_of(const Json* node, int otherwise) {
  if (!node || node->scalar.empty() || node->scalar.find_first_not_of("0123456789") != std::string::npos) return otherwise;
  return std::stoi(node->scalar);
}

inline std::string escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (std::string_view("\\^$.|?*+()[]{}").find(c) != std::string_view::npos) out += '\\';
    out += c;
  }
  return out;
}

// A phrase as a pattern: its words in order, with any run of spaces or a hyphen between them, on word edges.
inline std::string phrase_pattern(const std::string& phrase) {
  std::string out = "\\b";
  for (const char c : phrase) out += (c == ' ' || c == '-') ? "[\\s-]+" : escaped(std::string(1, c));
  return out + "\\b";
}

inline std::string any_of(const std::vector<std::string>& phrases) {
  std::string out = "(?:";
  for (std::size_t i = 0; i < phrases.size(); ++i) out += (i ? "|" : "") + phrase_pattern(phrases[i]);
  return out + ")";
}

inline bool identifier(const std::string& word) {
  if (word.empty() || !(std::isalpha(static_cast<unsigned char>(word[0])) || word[0] == '_')) return false;
  return std::all_of(word.begin(), word.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; });
}

inline std::string braced(const std::vector<std::string>& names) {
  std::string out = "{";
  for (std::size_t i = 0; i < names.size(); ++i) out += (i ? ", " : "") + cpp_quote(names[i]);
  return out + "}";
}

inline std::string listed(const std::vector<std::string>& names) {
  std::string out;
  for (std::size_t i = 0; i < names.size(); ++i) out += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
  return out;
}

// What a name stands for in a template: {role} is the first value, {role[]} all of them. `quote` says whether values are
// written as C++ strings (a call) or as they are (a title).
inline std::string substitute(std::string text, const std::unordered_map<std::string, std::vector<std::string>>& values, bool quote,
                              const std::set<std::string>& plain = {}) {
  for (std::size_t at = text.find('{'); at != std::string::npos; at = text.find('{', at)) {
    const auto end = text.find('}', at);
    if (end == std::string::npos) return {};
    std::string name = text.substr(at + 1, end - at - 1);
    const bool all = name.size() > 2 && name.compare(name.size() - 2, 2, "[]") == 0;
    if (all) name.resize(name.size() - 2);
    const auto found = values.find(name);
    if (found == values.end() || found->second.empty()) return {};
    std::string replacement;
    if (!quote) replacement = all ? listed(found->second) : found->second.front();
    else if (plain.count(name) != 0) replacement = found->second.front();  // a number
    else replacement = all ? braced(found->second) : cpp_quote(found->second.front());
    text.replace(at, end - at + 1, replacement);
    at += replacement.size();
  }
  return text;
}

// Whether `count` values satisfy a condition: 0, 1, 2+, 1+ or any.
inline bool fits(const std::string& condition, std::size_t count) {
  if (condition.empty() || condition == "any") return true;
  const bool more = condition.back() == '+';
  const std::size_t n = std::stoul(more ? condition.substr(0, condition.size() - 1) : condition);
  return more ? count >= n : count == n;
}

// The text of the question as it was written, for the part at [begin, begin + length) of its lower-case copy.
inline std::string as_written(const std::string& question, const std::string& lowered, std::size_t begin, std::size_t length) {
  return lowered.size() == question.size() ? question.substr(begin, length) : lowered.substr(begin, length);
}

}  // namespace plot_detail

// The words that make a question one that wants a program or something done, from ask_grammar.json.
inline bool asks_for_code(const fs::path& prefix, const std::string& question) {
  const auto grammar = json_file(prefix / "share/pluss/docs/ask_grammar.json");
  if (!grammar) return false;
  const auto words = plot_detail::strings_of(grammar->get("task_words"));
  if (words.empty()) return false;
  return std::regex_search(lower(question), std::regex(plot_detail::any_of(words)));
}

// What pluss ask writes programs for, one phrase each, from the knowledge files that are installed.
inline std::vector<std::string> coverage(const fs::path& prefix) {
  namespace d = plot_detail;
  std::vector<std::string> out;
  for (const char* name : {"series_knowledge.json", "dataframe_knowledge.json", "plot_knowledge.json"}) {
    const auto file = json_file(prefix / "share/pluss/docs" / name);
    if (!file) continue;
    std::string covers = value(*file, "covers");
    if (covers.empty()) continue;
    if (const auto at = covers.find("{kinds}"); at != std::string::npos) {
      std::vector<std::string> labels;
      if (const Json* kinds = file->get("kinds"); kinds && kinds->kind == Json::Kind::Array) {
        for (const Json& kind : kinds->array) labels.push_back(value(kind, "label").empty() ? value(kind, "name") : value(kind, "label"));
      }
      covers.replace(at, 7, d::listed(labels));
    }
    out.push_back(covers);
  }
  if (const auto algorithms = json_file(prefix / "share/pluss/ask/algorithms/index.json"); algorithms && algorithms->kind == Json::Kind::Array) {
    for (const Json& entry : algorithms->array) {
      if (entry.kind != Json::Kind::String) continue;
      if (const auto card = json_file(prefix / "share/pluss/ask/algorithms" / entry.scalar)) {
        if (const std::string title = value(*card, "title"); !title.empty()) out.push_back("the algorithm " + title);
      }
    }
  }
  return out;
}

inline PlotOutcome compose_plot(const fs::path& prefix, const SearchIndex& index, const std::string& question) {
  namespace d = plot_detail;
  PlotOutcome outcome;
  const auto knowledge = json_file(prefix / "share/pluss/docs/plot_knowledge.json");
  if (!knowledge || !knowledge->get("version") || knowledge->get("version")->scalar != "2") return outcome;
  const Json* kinds = knowledge->get("kinds");
  const Json* checks = knowledge->get("checks");
  if (!kinds || kinds->kind != Json::Kind::Array || !checks || checks->kind != Json::Kind::Array) return outcome;
  std::unordered_map<std::string, const Json*> rules;
  for (const Json& check : checks->array) rules.emplace(value(check, "rule"), &check);

  const std::string text = lower(question);
  const auto fail = [&](std::string why) {
    outcome.reason = std::move(why);
    return outcome;
  };

  // Is this about a chart at all: a request word, a kind's name, or the name of a chart not written yet.
  std::vector<std::string> request = d::strings_of(knowledge->get("request_words"));
  for (const Json& kind : kinds->array) {
    for (const auto& alias : d::strings_of(kind.get("aliases"))) request.push_back(alias);
  }
  const Json* unsupported = knowledge->get("unsupported");
  if (unsupported && unsupported->kind == Json::Kind::Array) {
    for (const Json& other : unsupported->array) {
      const auto words = d::strings_of(other.get("words"));
      if (!words.empty() && std::regex_search(text, std::regex(d::any_of(words)))) {
        return fail("a " + value(other, "name") + " chart is documented, but pluss ask does not write programs for it yet");
      }
    }
  }
  if (request.empty() || !std::regex_search(text, std::regex(d::any_of(request)))) return outcome;

  std::string rest = text;
  const auto blank = [&](std::size_t begin, std::size_t length) { std::fill(rest.begin() + begin, rest.begin() + begin + length, ' '); };
  const auto edge = std::string(R"([a-z0-9_./-]+)");

  if (std::regex_search(text, std::regex(R"(\[[^\]]*\])"))) {
    return fail("charting numbers written in the question is not supported yet; put them in a file and name it, for example: from data.csv");
  }

  // The data: exactly one file of a kind that can be read, as in "from data.csv".
  std::vector<std::string> load_extensions;
  std::unordered_map<std::string, std::string> load_rule;
  if (const Json* loaders = knowledge->get("loaders"); loaders && loaders->kind == Json::Kind::Array) {
    for (const Json& loader : loaders->array) {
      load_extensions.push_back(d::escaped(value(loader, "extension")));
      load_rule[lower(value(loader, "extension"))] = value(loader, "rule");
    }
  }
  const auto extension_pattern = [](const std::vector<std::string>& extensions) {
    std::string out = "(?:";
    for (std::size_t i = 0; i < extensions.size(); ++i) out += (i ? "|" : "") + extensions[i];
    return out + ")";
  };
  if (load_extensions.empty()) return outcome;
  const std::regex data_clause("(?:\\b(?:from|in|using|with|load|loading|read|reading|open)\\s+(?:the\\s+)?(?:file\\s+)?)?(" + edge + "\\." +
                               extension_pattern(load_extensions) + ")\\b");
  std::set<std::string> files;
  std::string file_as_written;
  for (auto it = std::sregex_iterator(text.begin(), text.end(), data_clause), end = std::sregex_iterator(); it != end; ++it) {
    files.insert((*it)[1].str());
    file_as_written = d::as_written(question, text, static_cast<std::size_t>((*it)[1].first - text.begin()), (*it)[1].length());
    blank(static_cast<std::size_t>(it->position()), static_cast<std::size_t>(it->length()));
  }
  if (files.empty()) {
    std::string names;
    for (const auto& extension : load_rule) names += (names.empty() ? "" : " or ") + std::string(".") + extension.first;
    return fail("say which data file holds the numbers, for example: from data" + std::string(".") + load_rule.begin()->first + " (a " + names + " file)");
  }
  if (files.size() > 1) return fail("name one data file; this question names " + std::to_string(files.size()));
  const std::string load = load_rule[lower(file_as_written.substr(file_as_written.rfind('.') + 1))];

  // The images to save, one of each kind: "save it to chart.svg".
  std::vector<std::string> save_extensions;
  std::unordered_map<std::string, std::string> save_rule;
  if (const Json* outputs = knowledge->get("outputs"); outputs && outputs->kind == Json::Kind::Array) {
    for (const Json& output : outputs->array) {
      save_extensions.push_back(d::escaped(value(output, "extension")));
      save_rule[lower(value(output, "extension"))] = value(output, "rule");
    }
  }
  std::vector<std::pair<std::string, std::string>> images;  // (file as written, rule)
  std::set<std::string> taken;
  if (!save_extensions.empty()) {
    const std::string one = edge + "\\." + extension_pattern(save_extensions);
    const std::regex save_clause("\\b(?:save|saving|export|write)\\s+(?:it|them|the\\s+(?:chart|plot|figure|graph|image)s?)?\\s*(?:to|as|in|into)\\s+((?:" +
                                 one + ")(?:\\s*(?:,|and)\\s*(?:" + one + "))*)\\b");
    const std::regex each(one);
    const std::string snapshot = rest;
    for (auto it = std::sregex_iterator(snapshot.begin(), snapshot.end(), save_clause), end = std::sregex_iterator(); it != end; ++it) {
      const std::string group = (*it)[1].str();
      const std::size_t group_begin = static_cast<std::size_t>((*it)[1].first - snapshot.begin());
      for (auto name = std::sregex_iterator(group.begin(), group.end(), each); name != std::sregex_iterator(); ++name) {
        const std::string file = d::as_written(question, text, group_begin + static_cast<std::size_t>(name->position()), static_cast<std::size_t>(name->length()));
        const std::string extension = lower(file.substr(file.rfind('.') + 1));
        if (!taken.insert(extension).second) return fail("name one file for each kind of image, so one .svg and one .png at most");
        images.emplace_back(file, save_rule[extension]);
      }
      blank(static_cast<std::size_t>(it->position()), static_cast<std::size_t>(it->length()));
    }
  }
  const bool defaulted = images.empty();
  if (defaulted) {
    const std::string name = value(*knowledge, "default_output");
    const auto dot = name.rfind('.');
    if (name.empty() || dot == std::string::npos || save_rule.count(name.substr(dot + 1)) == 0) return outcome;
    images.emplace_back(name, save_rule[name.substr(dot + 1)]);
  }

  // The kind: the longest of its names in the question, else the kind marked as the default.
  const Json* chosen = nullptr;
  std::size_t best = 0, best_begin = 0;
  for (const Json& kind : kinds->array) {
    for (const auto& alias : d::strings_of(kind.get("aliases"))) {
      std::smatch found;
      const std::regex pattern(d::phrase_pattern(alias));
      if (std::regex_search(rest, found, pattern) && alias.size() > best) {
        best = alias.size();
        best_begin = static_cast<std::size_t>(found.position());
        chosen = &kind;
      }
    }
  }
  if (chosen) {
    // blank every name of the kind that is in the question, so that "line chart" leaves nothing of "line" behind
    for (const auto& alias : d::strings_of(chosen->get("aliases"))) {
      const std::regex pattern(d::phrase_pattern(alias));
      for (std::smatch found; std::regex_search(rest, found, pattern);) blank(static_cast<std::size_t>(found.position()), static_cast<std::size_t>(found.length()));
    }
    (void)best_begin;
  } else {
    for (const Json& kind : kinds->array) {
      if (kind.get("default") && kind.get("default")->scalar == "true") chosen = &kind;
    }
    if (!chosen) return fail("say which kind of chart to draw");
  }
  const Json& kind = *chosen;
  const std::string kind_name = value(kind, "name");
  const std::string hint = value(kind, "shape") + ", for example: " + value(kind, "example");

  // The options the kind has, such as "with 10 bins".
  std::unordered_map<std::string, std::vector<std::string>> values;
  std::set<std::string> numeric;
  if (const Json* options = kind.get("options"); options && options->kind == Json::Kind::Array) {
    for (const Json& option : options->array) {
      const std::regex pattern(value(option, "pattern"));
      std::smatch found;
      if (!std::regex_search(rest, found, pattern)) continue;
      const std::string given = found[1].str();
      const int low = d::number_of(option.get("min"), 0), high = d::number_of(option.get("max"), 1 << 30);
      if (given.size() > 9 || std::stoi(given) < low || std::stoi(given) > high) {
        return fail(value(option, "name") + " is a whole number from " + std::to_string(low) + " to " + std::to_string(high));
      }
      values[value(option, "name")] = {given};
      numeric.insert(value(option, "name"));
      blank(static_cast<std::size_t>(found.position()), static_cast<std::size_t>(found.length()));
    }
  }

  // The columns: what is left, as names joined by "," or "and", with at most one connector word between the sides.
  std::vector<std::string> words;
  for (std::size_t at = 0; at < rest.size();) {
    while (at < rest.size() && std::isspace(static_cast<unsigned char>(rest[at]))) ++at;
    std::string current;
    for (; at < rest.size() && !std::isspace(static_cast<unsigned char>(rest[at])); ++at) {
      if (rest[at] == ',') {
        if (!current.empty()) words.push_back(current);
        words.push_back(",");
        current.clear();
      } else {
        current += rest[at];
      }
    }
    if (!current.empty()) words.push_back(current);
  }
  const auto connectors = d::strings_of(knowledge->get("connectors"));
  const auto filler = d::strings_of(knowledge->get("filler"));
  std::vector<std::string> before, after;
  std::vector<std::string>* into = &before;
  bool crossed = false, expect_name = true;
  for (std::string word : words) {
    while (word.size() > 1 && (word.back() == '.' || word.back() == ';' || word.back() == ':')) word.pop_back();
    if (std::find(connectors.begin(), connectors.end(), word) != connectors.end()) {
      if (crossed) return fail("name one column for the other axis; this question has two of the words " + d::listed(connectors));
      crossed = true;
      into = &after;
      expect_name = true;
      continue;
    }
    if (word == "," || word == "and") {
      expect_name = true;
      continue;
    }
    if (std::find(filler.begin(), filler.end(), word) != filler.end()) continue;
    if (!d::identifier(word)) return fail("'" + word + "' is not a column name I can use; write columns as plain names such as sales or unit_price");
    if (!expect_name) return fail("I could not tell which words are columns; separate the columns with commas or 'and'");
    // columns keep the capitals the question gave them
    std::string written = word;
    for (std::size_t from = 0, at; (at = text.find(word, from)) != std::string::npos; from = at + 1) {
      const bool left = at == 0 || !(std::isalnum(static_cast<unsigned char>(text[at - 1])) || text[at - 1] == '_');
      const bool right = at + word.size() >= text.size() || !(std::isalnum(static_cast<unsigned char>(text[at + word.size()])) || text[at + word.size()] == '_');
      if (left && right) { written = d::as_written(question, text, at, word.size()); break; }
    }
    into->push_back(written);
    expect_name = false;
  }

  // Hand the columns to the roles, side by side, in order.
  const Json* roles = kind.get("roles");
  if (!roles || roles->kind != Json::Kind::Array) return outcome;
  for (const char* side : {"before", "after"}) {
    const auto& names = std::string(side) == "before" ? before : after;
    std::size_t used = 0;
    for (const Json& role : roles->array) {
      if (value(role, "side") != side) continue;
      const std::size_t take = std::min<std::size_t>(names.size() - used, static_cast<std::size_t>(d::number_of(role.get("max"), 1)));
      values[value(role, "name")] = std::vector<std::string>(names.begin() + used, names.begin() + used + take);
      used += take;
    }
    if (used != names.size()) return fail("there are more columns than " + kind_name + " takes; " + hint);
  }
  for (const Json& role : roles->array) {
    const auto& given = values[value(role, "name")];
    if (static_cast<int>(given.size()) < d::number_of(role.get("min"), 0)) return fail(hint);
  }
  {
    std::vector<std::string> everything;
    for (const Json& role : roles->array) for (const auto& name : values[value(role, "name")]) everything.push_back(name);
    std::sort(everything.begin(), everything.end());
    if (std::adjacent_find(everything.begin(), everything.end()) != everything.end()) return fail("name each column once");
  }

  // The form of the kind that fits what was given: every condition holds, and the one with the most conditions wins.
  const Json* chosen_form = nullptr;
  std::size_t most = 0;
  if (const Json* forms = kind.get("forms"); forms && forms->kind == Json::Kind::Array) {
    for (const Json& form : forms->array) {
      const Json* when = form.get("when");
      bool all = true;
      for (const auto& [name, condition] : when ? when->object : std::map<std::string, Json>{}) {
        const auto found = values.find(name);
        all = all && d::fits(condition.scalar, found == values.end() ? 0 : found->second.size());
      }
      if (all && (!chosen_form || (when ? when->object.size() : 0) > most)) {
        chosen_form = &form;
        most = when ? when->object.size() : 0;
      }
    }
  }
  if (!chosen_form) return fail(hint);

  // Every call named must still be documented.
  const std::string accessor = value(*knowledge, "accessor"), headline = value(*knowledge, "headline");
  std::vector<std::string> used{load, accessor, value(*chosen_form, "rule"), headline};
  for (const auto& image : images) used.push_back(image.second);
  std::vector<std::string> sources;
  for (const auto& name : used) {
    const auto found = rules.find(name);
    if (found == rules.end() || !documented(index, *found->second)) return outcome;  // the knowledge is out of date: say nothing
    const std::string slug = value(*found->second, "slug");
    if (std::find(sources.begin(), sources.end(), slug) == sources.end()) sources.push_back(slug);
  }
  const auto expression = [&](const std::string& rule, std::unordered_map<std::string, std::vector<std::string>> arguments, const std::string& input) {
    arguments["input0"] = {input};
    return d::substitute(value(*rules.at(rule), "expression"), arguments, true, [&] {
      std::set<std::string> plain = numeric;
      plain.insert("input0");
      return plain;
    }());
  };
  const std::string title = d::substitute(value(*chosen_form, "title"), values, false);
  std::ostringstream code;
  code << "#include <pluss/table/table.h>\n\nint main() {\n  using pluss::table::DataFrame;\n"
       << "  auto data = " << expression(load, {{"path", {file_as_written}}}, "") << ";\n"
       << "  auto chart = " << expression(value(*chosen_form, "rule"), values, expression(accessor, {}, "data")) << ";\n"
       << "  " << expression(headline, {{"title", {title}}}, "chart") << ";\n";
  if (defaulted) code << "  // No file was named, so the chart is saved as " << images.front().first << ".\n";
  for (const auto& image : images) code << "  " << expression(image.second, {{"path", {image.first}}}, "chart") << ";\n";
  code << "}";
  outcome.program = Program{code.str(), sources};
  return outcome;
}

}  // namespace pluss_cli::ask
