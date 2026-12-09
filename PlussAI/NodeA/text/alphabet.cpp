#include "pluss/ai/audible/text.h"

#include <algorithm>
#include <cctype>

namespace pluss::ai::audible {

Alphabet::Alphabet(std::string letters) : letters_(std::move(letters)) {
  PLUSS_CHECK(!letters_.empty(), "audible::Alphabet: needs at least one letter.");
  std::string sorted = letters_;
  std::sort(sorted.begin(), sorted.end());
  PLUSS_CHECK(std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end(),
              "audible::Alphabet: a letter appears twice.");
}

std::vector<std::int64_t> Alphabet::encode(const std::string& text) const {
  std::vector<std::int64_t> out;
  out.reserve(text.size());
  for (char c : text) {
    std::size_t at = letters_.find(c);
    if (at == std::string::npos) at = letters_.find(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    PLUSS_CHECK(at != std::string::npos,
                std::string("audible::Alphabet: '") + c + "' in \"" + text + "\" is not one of the letters \"" +
                    letters_ + "\". Give an alphabet that has it, or clean the transcripts.");
    out.push_back(static_cast<std::int64_t>(at) + 1);
  }
  return out;
}

std::string Alphabet::decode(const std::vector<std::int64_t>& classes) const {
  std::string out;
  out.reserve(classes.size());
  for (const std::int64_t c : classes) {
    PLUSS_CHECK(c >= 0 && c < this->classes(), "audible::Alphabet: class number out of range.");
    if (c > 0) out.push_back(letters_[static_cast<std::size_t>(c - 1)]);
  }
  return out;
}

}  // namespace pluss::ai::audible
