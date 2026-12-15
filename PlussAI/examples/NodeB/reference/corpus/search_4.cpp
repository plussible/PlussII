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

  // k1 sets how much repeating a word adds.
  for (const double k1 : {0.1, 1.2, 5.0}) {
    std::cout << "k1 " << k1 << "\n";
    show(chord.search("risk", {.k1 = k1}));
  }
}
