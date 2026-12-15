#include <pluss/nlp.h>

#include <iostream>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");
  const auto show = [&](const std::vector<nlp::Chord::Hit>& hits) {
    for (const auto& hit : hits) std::cout << "  " << hit.index << " " << hit.score << "\n";
  };

  // Only scores above min_score are returned.
  show(chord.search("market risk", {.min_score = 0.9}));
}
