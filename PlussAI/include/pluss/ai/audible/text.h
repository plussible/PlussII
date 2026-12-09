#pragma once

// What a speech recogniser needs around it: letters as class numbers, reading a model's output back into letters, and
// counting how far a transcript is from the truth.

#include <pluss/core.h>

#include <cstdint>
#include <string>
#include <vector>

namespace pluss::ai::audible {

// Class 0 is the CTC blank; the characters of `letters` are classes 1, 2, ... Upper case is read as lower case when
// the letters have only lower case.
class Alphabet {
public:
  explicit Alphabet(std::string letters = "abcdefghijklmnopqrstuvwxyz '");

  [[nodiscard]] std::int64_t classes() const noexcept { return static_cast<std::int64_t>(letters_.size()) + 1; }
  [[nodiscard]] const std::string& letters() const noexcept { return letters_; }
  [[nodiscard]] std::vector<std::int64_t> encode(const std::string& text) const;
  [[nodiscard]] std::string decode(const std::vector<std::int64_t>& classes) const;

private:
  std::string letters_;
};

// The best class of each frame, repeats collapsed and blanks dropped. `scores` is [N, frames, classes]; `lengths`
// [N] says how many frames of each row count (all of them when not given). The result is on the CPU.
std::vector<std::vector<std::int64_t>> ctc_decode(const ::pluss::Series& scores,
                                                  const ::pluss::Series& lengths = {}, std::int64_t blank = 0);

// Edits (insert, delete, replace) needed to turn one text into the other, as a share of the truth's length: of its
// characters, or of its words. Both sum over all the pairs before dividing.
double char_errors(const std::vector<std::string>& heard, const std::vector<std::string>& truth);
double word_errors(const std::vector<std::string>& heard, const std::vector<std::string>& truth);

}  // namespace pluss::ai::audible
