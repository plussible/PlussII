#include "pluss/ai/audible/text.h"

#include <algorithm>
#include <numeric>
#include <sstream>

namespace pluss::ai::audible {
namespace {

// Levenshtein distance, one row of the table at a time.
template <class Sequence>
[[nodiscard]] std::size_t edits_(const Sequence& a, const Sequence& b) {
  std::vector<std::size_t> row(b.size() + 1);
  std::iota(row.begin(), row.end(), std::size_t{0});
  for (std::size_t i = 1; i <= a.size(); ++i) {
    std::size_t diagonal = row[0];
    row[0] = i;
    for (std::size_t j = 1; j <= b.size(); ++j) {
      const std::size_t above = row[j];
      row[j] = std::min({above + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)});
      diagonal = above;
    }
  }
  return row.back();
}

[[nodiscard]] std::vector<std::string> words_(const std::string& text) {
  std::istringstream stream(text);
  std::vector<std::string> out;
  for (std::string word; stream >> word;) out.push_back(word);
  return out;
}

template <class Split>
[[nodiscard]] double rate_(const std::vector<std::string>& heard, const std::vector<std::string>& truth, Split split,
                           const char* who) {
  PLUSS_CHECK(heard.size() == truth.size(), std::string(who) + ": needs one true text per heard text.");
  std::size_t wrong = 0, total = 0;
  for (std::size_t i = 0; i < truth.size(); ++i) {
    const auto wanted = split(truth[i]);
    wrong += edits_(split(heard[i]), wanted);
    total += wanted.size();
  }
  PLUSS_CHECK(total > 0, std::string(who) + ": the true texts are empty.");
  return static_cast<double>(wrong) / static_cast<double>(total);
}

}  // namespace

double char_errors(const std::vector<std::string>& heard, const std::vector<std::string>& truth) {
  return rate_(heard, truth, [](const std::string& text) { return text; }, "audible::char_errors");
}

double word_errors(const std::vector<std::string>& heard, const std::vector<std::string>& truth) {
  return rate_(heard, truth, words_, "audible::word_errors");
}

}  // namespace pluss::ai::audible
