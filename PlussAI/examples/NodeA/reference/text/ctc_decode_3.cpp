#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Scores for a path through the classes of an alphabet: 1 for the class of each frame, 0 for the others.
  const auto scores_of = [](const std::vector<std::int64_t>& path, std::int64_t classes) {
    const auto all = pluss::series::arange(0, classes, pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const std::int64_t frames = static_cast<std::int64_t>(path.size());
    return pluss::make_series(path, {1, frames, 1}).eq(all).to(pluss::ScalarType::Float32);
  };
  // Two rows of different lengths, and another class as the blank.
  const sonic::Alphabet alphabet("ab");
  const pluss::Series rows = scores_of({1, 0, 2, 2}, 3).unite({scores_of({2, 0, 1, 1}, 3)}, 0, true);

  for (const auto& classes : sonic::ctc_decode(rows, pluss::make_series(std::vector<std::int64_t>{4, 2}, {2}))) {
    std::cout << alphabet.decode(classes) << "\n";
  }
  std::cout << "blank 2: " << sonic::ctc_decode(rows, {}, 2)[0].size() << " classes\n";
}
