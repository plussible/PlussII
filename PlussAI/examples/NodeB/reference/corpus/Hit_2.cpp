#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // index points back into the Chord.
  for (const auto& hit : chord.search("shade risk")) std::cout << chord.at(hit.index).text << "\n";
}
