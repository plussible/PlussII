#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  std::vector<std::string> ids{"INC-41", "INC-42", "INC-43", "INC-44", "INC-45"};
  const std::vector<std::string> texts{
      "Checkout times out when an invoice has many lines.",
      "Search results load slowly for broad queries.",
      "The dashboard displays a stale currency symbol.",
      "Checkout returns a timeout after payment confirmation.",
      "A report download omits the final row.",
  };
  const std::vector<std::string> severities{"sev1", "sev2", "sev3", "sev1", "sev2"};

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = severities[i];
  nlp::Chord queue(std::move(docs));

  nlp::Doc incoming = workflow.infer("Checkout timeout repeats for large invoices.");
  incoming.doc_label = "sev1";
  queue.append(std::move(incoming));
  ids.push_back("INC-46");

  std::cout << "open_tickets=" << queue.size() << '\n';
  std::cout << "sev1_tickets=" << queue.where_label("sev1").size() << '\n';
  std::cout << "new_ticket_tokens=" << queue.at(queue.size() - 1).tokens.size() << '\n';
  std::cout << "checkout_matches=" << queue.search("checkout timeout").size() << '\n';
  for (const auto& hit : queue.search("checkout timeout", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << ids[i] << '\n';
  }
}
