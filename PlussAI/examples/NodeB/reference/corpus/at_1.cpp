#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.at(0).text << "\n";
  std::cout << chord.at(chord.size() - 1).text << "\n";
}
