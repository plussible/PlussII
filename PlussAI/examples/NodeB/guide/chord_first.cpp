#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  // Support messages as they arrive: plain strings.
  nlp::Chord inbox;
  inbox.append("The invoice total is wrong on my last order.")
       .append("I cannot sign in after changing my password.")
       .append("Where is my order? The tracking page shows nothing.")
       .append("Please send the invoice for March.");

  std::cout << inbox.size() << " messages\n";
  for (const auto& hit : inbox.search("invoice order")) {
    std::cout << hit.score << "  " << inbox.at(hit.index).text << '\n';
  }
}
