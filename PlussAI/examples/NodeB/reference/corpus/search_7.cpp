#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const auto attempt = [&](const nlp::Chord::SearchOptions& options) {
    try {
      (void)chord.search("risk", options);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({.top = -1});
  attempt({.k1 = 0.0});
  attempt({.b = 2.0});
  attempt({.min_score = -1.0});
}
