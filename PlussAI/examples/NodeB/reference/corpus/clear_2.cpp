#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // The Chord can be filled again.
  chord.clear();
  chord.append("Fresh risk report.");
  std::cout << chord.size() << " " << chord.search("risk").front().index << "\n";
}
