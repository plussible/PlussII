# Working with document collections

You have many short texts, such as reports, tickets, abstracts or notices, and you need to find the ones about a
subject, pick those carrying a label or naming an organization, and turn them into numbers for a model. This guide does
that with `pluss::ai::nlp::Chord`.

## How it works

A `Doc` is one text with its annotations. A `Chord` is an ordered collection of them with an index of their words.

- Everything is identified by position. A search returns positions, and positions are those of the Chord you searched.
- Search and ranking read the original text, so they work on raw strings.
- Filters, labels and entities read annotations, which exist only if a workflow or you put them there.
- A filter gives a new Chord. The one you started with is unchanged.

## Worked tour

### Search raw messages

Nothing has to be prepared to search. Each message is appended as plain text and the best matches come first.

<!-- example: NodeB/guide/chord_first.cpp -->
```cpp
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
```

Output

```text
4 messages
1.31885  The invoice total is wrong on my last order.
0.772113  Please send the invoice for March.
0.659427  Where is my order? The tracking page shows nothing.
```
<!-- /example -->

The first result contains both words of the query. The others contain one.

### Filter a set of reports by desk

The next step is to run a workflow once, attach your own labels, and keep your identifiers in a list in the same order
as the documents. This program also builds a feature matrix from the same collection.

<!-- example: NodeB/guide/chord_markets.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"R-101", "R-102", "R-103", "R-104", "R-105", "R-106", "R-107", "R-108"};
  const std::vector<std::string> texts{
      "Options desks raised margin after volatility climbed.",
      "A regional bank revised its lending forecast.",
      "Futures traders hedged commodity exposure overnight.",
      "The exchange reported an options margin shortfall.",
      "A central bank held interest rates steady.",
      "The data team refreshed the pricing dashboard.",
      "Risk officers reviewed volatility limits for options.",
      "Hiring increased across the technology sector.",
  };

  const std::vector<std::string> desks{
      "derivatives", "macro", "derivatives", "derivatives", "macro", "operations", "derivatives", "macro"};

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize(),
                                    nlp::stage::lemmatize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = desks[i];
  const nlp::Chord corpus(std::move(docs));

  std::cout << "reports=" << corpus.size() << '\n';
  std::cout << "derivatives=" << corpus.where_label("derivatives").size() << '\n';
  std::cout << "tfidf_rows=" << corpus.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("options margin risk", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << ids[i] << " [" << corpus.at(hit.index).doc_label << "]\n";
  }
}
```

Output

```text
reports=8
derivatives=4
tfidf_rows=8
R-107 [derivatives]
R-101 [derivatives]
R-104 [derivatives]
```
<!-- /example -->

The hits are the three highest ranked of the reports that contain any of the words, and the label of each comes from the
document itself.

### Keep a queue that grows

When new items keep arriving, prepare each one and append it. Its label is kept, and it can be found at once.

<!-- example: NodeB/guide/chord_incidents.cpp -->
```cpp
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
```

Output

```text
open_tickets=6
sev1_tickets=3
new_ticket_tokens=7
checkout_matches=3
INC-46
INC-44
INC-41
```
<!-- /example -->

The ticket appended last ranks first, and the severity filter counts it.

### Narrow by label and by entity

Filters combine annotations from different sources. Here the organization spans are set by hand, where an entity
recognition stage or a review system would normally supply them.

<!-- example: NodeB/guide/chord_compliance.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"N-01", "N-02", "N-03", "N-04", "N-05", "N-06"};
  const std::vector<std::string> texts{
      "Northstar reported an unusual payment to a supplier.",
      "Orion updated its annual procurement policy.",
      "The committee approved routine travel expenses.",
      "Northstar disclosed a delayed sanctions screening review.",
      "Orion flagged a supplier invoice for audit.",
      "The archive was refreshed after a software update.",
  };
  const std::vector<bool> needs_review{true, false, false, true, true, false};

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) {
    docs[i].doc_label = needs_review[i] ? "review" : "routine";
    if (i != 2 && i != 5) docs[i].entities.push_back({0, 1, "ORG"});
  }
  const nlp::Chord corpus(std::move(docs));
  const auto organizations = corpus.where_entity("ORG");
  const auto review = corpus.where_label("review");

  std::cout << "notices=" << corpus.size() << '\n';
  std::cout << "organization_notices=" << organizations.size() << '\n';
  std::cout << "review_queue=" << review.size() << '\n';
  std::cout << "review_tfidf_rows=" << review.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("supplier audit screening", {.top = 3}))
    std::cout << ids[static_cast<std::size_t>(hit.index)] << '\n';
}
```

Output

```text
notices=6
organization_notices=4
review_queue=3
review_tfidf_rows=3
N-05
N-04
N-01
```
<!-- /example -->

The two filters count different subsets of the six notices, and the matrix of the review queue has one row for each of
its documents.

### Find related documents by meaning

Search matches words. To rank by meaning, train a small embedding model on the collection, take one vector per document,
and compare them with the vector of the query.

<!-- example: NodeB/guide/chord_research.cpp -->
```cpp
#include <pluss/nlp.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"BIO-1", "BIO-2", "BIO-3", "BIO-4", "BIO-5", "BIO-6",
                                     "AST-1", "AST-2", "AST-3", "AST-4"};
  const std::vector<std::string> texts{
      "Protein folding predicts three dimensional structure from amino acid sequences.",
      "Amino acid contacts improve protein structure prediction and folding models.",
      "Cellular proteins adopt stable structures through folding pathways.",
      "Sequence alignment identifies conserved amino acid patterns in proteins.",
      "Molecular simulations estimate protein contacts and structural stability.",
      "Structural biology measures folding changes in protein complexes.",
      "Galaxy surveys measure stellar populations and redshift distributions.",
      "Stellar spectra reveal the chemical evolution of distant galaxies.",
      "A telescope survey maps galactic structure across the night sky.",
      "Redshift measurements locate galaxies in a large stellar survey.",
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::lemmatize()}};
  const nlp::Chord library = nlp::Chord::from_texts(texts, workflow);

  nlp::embed::Embedder model({.width = 24, .window = 3, .negative_samples = 2,
                              .epochs = 12, .batch_size = 32, .seed = 17});
  const auto trained = model.learn(library.docs());
  if (!trained.ok()) { std::cerr << trained.message << '\n'; return 1; }
  const auto paper_vectors = library.embed(model);
  const auto query_doc = workflow.infer("amino acid protein folding structure");
  auto query_vector = model.embed(query_doc);
  if (!query_vector.ok()) { std::cerr << query_vector.status().message << '\n'; return 1; }

  std::vector<std::pair<std::size_t, double>> ranked;
  for (std::size_t i = 0; i < paper_vectors.size(); ++i)
    ranked.emplace_back(i, nlp::embed::Embedder::similarity(query_vector.value(), paper_vectors[i]));
  std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
    return a.second == b.second ? a.first < b.first : a.second > b.second;
  });

  std::cout << "indexed_abstracts=" << library.size() << '\n';
  std::cout << "vector_width=" << paper_vectors.front().size() << '\n';
  std::cout << "top_papers=" << ids[ranked[0].first] << ","
            << ids[ranked[1].first] << '\n';
}
```

Output

```text
indexed_abstracts=10
vector_width=24
top_papers=BIO-1,BIO-2
```
<!-- /example -->

Both of the nearest abstracts are from the biology group. A model trained on so few texts only separates clearly
different subjects; train on a much larger collection for real use.

## Decisions

| Choose | When |
| --- | --- |
| `Chord::from_texts` | You start from raw strings and want them all annotated |
| `Chord(docs)` | You already have documents, with labels or spans of your own |
| `append(doc)` | New items arrive one at a time |
| `append(text)` | You only need to search them |
| `search` | The words matter |
| `embed` | The meaning matters and the wording varies |
| `tfidf_sparse()` | One fixed collection needs features |
| A `vectorize::Mapper` of your own | Later documents must use the same columns |

## Pitfalls

### Expecting other forms of a word to match

<!-- example: NodeB/guide/chord_words.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord corpus;
  corpus.append("Buying an option limits the loss.").append("Options were traded heavily.");

  // Search compares whole words; a plural is a different word.
  for (const std::string query : {"option", "options", "option options"}) {
    std::cout << '"' << query << "\": " << corpus.search(query).size() << " matches\n";
  }
}
```

Output

```text
"option": 1 matches
"options": 1 matches
"option options": 2 matches
```
<!-- /example -->

Only the exact word is found. Put the forms you care about into the query.

### Filtering documents that were never annotated

<!-- example: NodeB/guide/chord_raw.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord corpus;
  corpus.append("Orion hired Ada.").append("Orion opened an office.");
  std::cout << "tokens: " << corpus.at(0).tokens.size() << ", ORG documents: " << corpus.where_entity("ORG").size() << '\n';

  // process adds what the workflow produces: tokens, but no entities without a stage that finds them.
  corpus.process({.stages = {nlp::stage::tokenize()}});
  std::cout << "tokens: " << corpus.at(0).tokens.size() << ", ORG documents: " << corpus.where_entity("ORG").size() << '\n';
}
```

Output

```text
tokens: 0, ORG documents: 0
tokens: 4, ORG documents: 0
```
<!-- /example -->

Text appended as a string has no tokens or entities. `process` adds what its stages produce and nothing more.

### Processing after labelling by hand

<!-- example: NodeB/guide/chord_labels.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};
  auto docs = words.infer(std::vector<std::string>{"Refund my order.", "Great service."});
  docs[0].doc_label = "complaint";
  nlp::Chord corpus(std::move(docs));
  std::cout << "complaints: " << corpus.where_label("complaint").size() << '\n';

  corpus.process(words);
  std::cout << "complaints after process: " << corpus.where_label("complaint").size() << '\n';
}
```

Output

```text
complaints: 1
complaints after process: 0
```
<!-- /example -->

`process` starts again from the text. Attach labels after it, or prepare each new document and `append` it.

### Using a position from one collection in another

<!-- example: NodeB/guide/chord_positions.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const std::vector<std::string> ids{"A-1", "B-2", "C-3"};
  nlp::Chord corpus;
  corpus.append("orchid care").append("margin call").append("margin report");
  nlp::Chord recent;
  recent.append(corpus.at(1)).append(corpus.at(2));

  // A hit's index is a position in the Chord you searched.
  const auto hit = recent.search("report").front();
  std::cout << "position " << hit.index << " in the subset\n";
  std::cout << "wrong id: " << ids[hit.index] << '\n';

  const std::vector<std::string> recent_ids{ids[1], ids[2]};
  std::cout << "right id: " << recent_ids[hit.index] << '\n';
}
```

Output

```text
position 1 in the subset
wrong id: B-2
right id: C-3
```
<!-- /example -->

Keep a list of identifiers for each collection you search.

### Comparing matrices with different columns

<!-- example: NodeB/guide/chord_columns.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};
  const auto old_docs = words.infer(std::vector<std::string>{"rates rose", "rates fell"});
  const auto new_docs = words.infer(std::vector<std::string>{"oil jumped sharply today"});

  // Each call to tfidf_sparse learns its own columns.
  std::cout << "old " << nlp::Chord(old_docs).tfidf_sparse().cols << " columns, new "
            << nlp::Chord(new_docs).tfidf_sparse().cols << " columns\n";

  // A Mapper learns once and keeps the columns.
  nlp::vectorize::Mapper mapper;
  if (!mapper.learn(old_docs).ok()) return 1;
  std::cout << "old " << mapper.tfidf_sparse(old_docs).value().cols << " columns, new "
            << mapper.tfidf_sparse(new_docs).value().cols << " columns\n";
}
```

Output

```text
old 3 columns, new 4 columns
old 3 columns, new 3 columns
```
<!-- /example -->

Columns line up only when one vocabulary produces both matrices. The `Mapper` drops the words it did not learn.

## Where next

- [`Chord`](api/nlp/corpus/Chord.md): [`from_texts`](api/nlp/corpus/Chord/from_texts.md),
  [`append`](api/nlp/corpus/Chord/append.md), [`process`](api/nlp/corpus/Chord/process.md),
  [`size`](api/nlp/corpus/Chord/size.md), [`at`](api/nlp/corpus/Chord/at.md),
  [`search`](api/nlp/corpus/Chord/search.md), [`where_label`](api/nlp/corpus/Chord/where_label.md),
  [`where_entity`](api/nlp/corpus/Chord/where_entity.md), [`tfidf_sparse`](api/nlp/corpus/Chord/tfidf_sparse.md),
  [`embed`](api/nlp/corpus/Chord/embed.md)
- [`SearchOptions`](api/nlp/corpus/SearchOptions.md) and [`Hit`](api/nlp/corpus/Hit.md)
- [`Doc`](api/nlp/core/Doc.md), [`Workflow`](api/nlp/workflow/Workflow.md),   [the `nlp` workflow stages](api/nlp/workflow.md)
- [`Mapper`](api/nlp/vectorize/Mapper.md) and [`Embedder`](api/nlp/embed/Embedder.md)
