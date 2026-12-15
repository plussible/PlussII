#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.size() << " documents, " << chord.search("risk").size() << " match risk\n";
  chord.append("A risk review is due.");
  std::cout << chord.size() << " documents, " << chord.search("risk").size() << " match risk\n";
}
