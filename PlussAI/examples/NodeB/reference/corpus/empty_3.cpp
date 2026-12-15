#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const nlp::Chord found = chord.where_label("finance");
  if (found.empty()) std::cout << "no document is labelled finance\n";

  chord.clear();
  std::cout << chord.empty() << "\n";
}
