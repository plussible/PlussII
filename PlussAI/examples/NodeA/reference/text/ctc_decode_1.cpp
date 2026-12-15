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
  const sonic::Alphabet alphabet;
  // frames saying: blank g g blank o o o
  const pluss::Series scores = scores_of({0, 7, 7, 0, 15, 15, 15}, alphabet.classes());

  const auto heard = sonic::ctc_decode(scores);

  std::cout << alphabet.decode(heard[0]) << "\n";
}
