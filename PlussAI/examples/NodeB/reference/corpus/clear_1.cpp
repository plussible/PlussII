#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  chord.clear();
  std::cout << chord.size() << " " << chord.search("risk").size() << "\n";
}
