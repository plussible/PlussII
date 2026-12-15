#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord chord({nlp::Doc{.text = "one"}, nlp::Doc{.text = "two"}, nlp::Doc{.text = "three"}});
  std::cout << chord.size() << "\n";
}
