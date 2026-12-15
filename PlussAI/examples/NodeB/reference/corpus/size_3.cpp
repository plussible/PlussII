#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  chord.append("Risk limits changed.");

  // A filtered Chord has its own count.
  std::cout << chord.size() << "\n";
  std::cout << chord.where_label("finance").size() << "\n";
}
