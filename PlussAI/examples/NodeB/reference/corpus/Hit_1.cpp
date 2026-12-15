#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  const auto hits = chord.search("risk");
  std::cout << hits.front().index << " " << hits.front().score << "\n";
}
