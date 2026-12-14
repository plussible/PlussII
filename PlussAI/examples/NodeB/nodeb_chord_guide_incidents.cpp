#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Ticket { std::string id, text, severity; };
  const std::vector<Ticket> backlog{
      {"INC-41", "Checkout times out when an invoice has many lines.", "sev1"},
      {"INC-42", "Search results load slowly for broad queries.", "sev2"},
      {"INC-43", "The dashboard displays a stale currency symbol.", "sev3"},
      {"INC-44", "Checkout returns a timeout after payment confirmation.", "sev1"},
      {"INC-45", "A report download omits the final row.", "sev2"},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  std::vector<std::string> texts;
  for (const auto& ticket : backlog) texts.push_back(ticket.text);
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = backlog[i].severity;
  nlp::Chord queue(std::move(docs));

  nlp::Doc incoming = workflow.infer("Checkout timeout repeats for large invoices.");
  incoming.doc_label = "sev1";
  queue.append(std::move(incoming));

  std::cout << "open_tickets=" << queue.size() << '\n';
  std::cout << "sev1_tickets=" << queue.where_label("sev1").size() << '\n';
  std::cout << "new_ticket_tokens=" << queue.at(queue.size() - 1).tokens.size() << '\n';
  std::cout << "checkout_matches=" << queue.search("checkout timeout").size() << '\n';
  for (const auto& hit : queue.search("checkout timeout", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << (i < backlog.size() ? backlog[i].id : "INC-46") << '\n';
  }
}
