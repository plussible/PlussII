#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.size() << " documents\n";
  for (const auto& hit : chord.search("hedge")) std::cout << chord.at(hit.index).text << "\n";
}
