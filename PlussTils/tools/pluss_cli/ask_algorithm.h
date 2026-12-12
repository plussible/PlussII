#pragma once

#include "cmake_file_api.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace pluss_cli::ask {
namespace fs = std::filesystem;

inline std::string algorithm_file(const fs::path& path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

inline std::set<std::string> algorithm_words(std::string_view question) {
  std::set<std::string> words;
  std::string word;
  for (const unsigned char ch : question) {
    if (std::isalnum(ch) || ch == '_') word += static_cast<char>(std::tolower(ch));
    else if (!word.empty()) { words.insert(word); word.clear(); }
  }
  if (!word.empty()) words.insert(word);
  return words;
}

inline bool algorithm_basename(std::string_view name, std::string_view suffix) {
  if (name.size() <= suffix.size() || name.substr(name.size() - suffix.size()) != suffix) return false;
  return std::all_of(name.begin(), name.end(), [](unsigned char ch) {
    return std::isalnum(ch) || ch == '_' || ch == '.' || ch == '-';
  });
}

struct AlgorithmContract {
  std::string id, title, code_file, code_marker, description, usage;
  std::vector<std::set<std::string>> required;
  std::set<std::string> accepted;
  std::vector<std::string> inputs, preconditions, checks, references;
};

inline std::optional<AlgorithmContract> parse_algorithm_contract(std::string_view json) {
  const auto parsed = JsonReader(json).parse();
  if (!parsed || parsed->kind != Json::Kind::Object) return std::nullopt;
  const auto* version = parsed->get("version");
  const auto* id = parsed->get("id");
  const auto* title = parsed->get("title");
  const auto* code_file = parsed->get("template");
  const auto* code_marker = parsed->get("code_marker");
  const auto* description = parsed->get("description");
  const auto* usage = parsed->get("usage");
  const auto* match = parsed->get("match");
  const auto* inputs = parsed->get("inputs");
  const auto* preconditions = parsed->get("preconditions");
  const auto* checks = parsed->get("checks");
  const auto* references = parsed->get("references");
  const std::string id_text = id ? id->text() : "";
  if (!version || version->scalar != "2" || !id || !title || !code_file || !code_marker ||
      !description || !usage || !match || !inputs || !preconditions || !checks || !references ||
      id->kind != Json::Kind::String || title->kind != Json::Kind::String ||
      code_file->kind != Json::Kind::String || code_marker->kind != Json::Kind::String ||
      description->kind != Json::Kind::String || usage->kind != Json::Kind::String ||
      match->kind != Json::Kind::Object || inputs->kind != Json::Kind::Array ||
      preconditions->kind != Json::Kind::Array || checks->kind != Json::Kind::Array ||
      references->kind != Json::Kind::Array ||
      !algorithm_basename(code_file->text(), ".cpp") ||
      id_text.empty() || !std::all_of(id_text.begin(), id_text.end(), [](unsigned char ch) {
        return std::isalnum(ch) || ch == '_';
      })) return std::nullopt;
  const auto* required = match->get("required");
  const auto* accepted = match->get("accepted");
  if (!required || !accepted || required->kind != Json::Kind::Array ||
      accepted->kind != Json::Kind::Array || required->array.empty() || required->array.size() > 16 ||
      accepted->array.size() > 256 || references->array.empty() || references->array.size() > 16) return std::nullopt;
  AlgorithmContract contract{id->text(), title->text(), code_file->text(), code_marker->text(),
                             description->text(), usage->text()};
  for (const Json& group : required->array) {
    if (group.kind != Json::Kind::Array || group.array.empty() || group.array.size() > 24) return std::nullopt;
    std::set<std::string> alternatives;
    for (const Json& token : group.array) {
      if (token.kind != Json::Kind::String) return std::nullopt;
      const auto parts = algorithm_words(token.text());
      if (parts.size() != 1 || *parts.begin() != token.text()) return std::nullopt;
      alternatives.insert(token.text());
    }
    contract.required.push_back(std::move(alternatives));
  }
  for (const Json& token : accepted->array) {
    if (token.kind != Json::Kind::String) return std::nullopt;
    const auto parts = algorithm_words(token.text());
    if (parts.size() != 1 || *parts.begin() != token.text()) return std::nullopt;
    contract.accepted.insert(token.text());
  }
  for (const auto& group : contract.required) contract.accepted.insert(group.begin(), group.end());
  auto copy_list = [](const Json& source, std::vector<std::string>& target) {
    if (source.array.empty() || source.array.size() > 32) return false;
    for (const Json& item : source.array) {
      if (item.kind != Json::Kind::String || item.text().empty() || item.text().size() > 512) return false;
      target.push_back(item.text());
    }
    return true;
  };
  if (!copy_list(*inputs, contract.inputs) || !copy_list(*preconditions, contract.preconditions) ||
      !copy_list(*checks, contract.checks)) return std::nullopt;
  for (const Json& reference : references->array) {
    if (reference.kind != Json::Kind::String || reference.text().rfind("https://", 0) != 0) return std::nullopt;
    contract.references.push_back(reference.text());
  }
  if (contract.code_marker.empty() || contract.description.empty() || contract.usage.empty()) return std::nullopt;
  return contract;
}

inline bool matches_algorithm(const AlgorithmContract& contract, const std::set<std::string>& words) {
  for (const auto& group : contract.required) {
    bool found = false;
    for (const auto& token : group) found |= words.count(token) != 0;
    if (!found) return false;
  }
  for (const auto& token : words) if (!contract.accepted.count(token)) return false;
  return true;
}

inline std::optional<std::string> algorithm_contract_answer(const fs::path& prefix, const std::string& question) {
  const fs::path folder = prefix / "share/pluss/ask/algorithms";
  const auto index = JsonReader(algorithm_file(folder / "index.json")).parse();
  if (!index || index->kind != Json::Kind::Array || index->array.empty() || index->array.size() > 64) return std::nullopt;
  const auto words = algorithm_words(question);
  std::optional<AlgorithmContract> chosen;
  std::string code;
  for (const Json& name : index->array) {
    if (name.kind != Json::Kind::String || !algorithm_basename(name.text(), ".json")) return std::nullopt;
    auto contract = parse_algorithm_contract(algorithm_file(folder / name.text()));
    if (!contract || !matches_algorithm(*contract, words)) continue;
    if (chosen) return std::nullopt;  // Ambiguous request: never silently select one algorithm.
    const std::string candidate = algorithm_file(folder / contract->code_file);
    if (candidate.empty() || candidate.find(contract->code_marker) == std::string::npos) continue;
    chosen = std::move(contract);
    code = candidate;
  }
  if (!chosen) return std::nullopt;
  std::ostringstream out;
  out << "pluss ask selected a checked algorithm contract (no model request):\n\n"
      << chosen->title << "\n" << chosen->description << "\n\n"
      << "Inputs: ";
  for (std::size_t i = 0; i < chosen->inputs.size(); ++i)
    out << (i ? ", " : "") << chosen->inputs[i];
  out << "\nPreconditions:\n";
  for (const auto& item : chosen->preconditions) out << "  - " << item << '\n';
  out << "\n" << code << "\n\n"
      << "Save as main.cpp, check with pluss check main.cpp, then run:\n"
      << chosen->usage << "\n"
      << "The generated program was checked against PlussII during development; this particular output was not compiled by pluss ask.\n"
      << "Development checks:\n";
  for (const auto& check : chosen->checks) out << "  - " << check << '\n';
  out << "Algorithm references:\n";
  for (const auto& reference : chosen->references) out << "  " << reference << '\n';
  return out.str();
}
}  // namespace pluss_cli::ask
