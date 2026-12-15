<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 190352c21088 -->

# `pluss::ai::nlp::Chord::where_entity`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

The documents that mention a kind of entity.

## Signature

```cpp
pluss::ai::nlp::Chord pluss::ai::nlp::Chord::where_entity(std::string_view label) const;
```

## What It Does

Returns a new Chord of the documents that have at least one entity span with the label. The spans must already be there, from an entity recognition stage or set by you.

## Parameters

`std::string_view label`
: The entity label, such as `ORG`, matched exactly.

## Returns

A new Chord with copies of the matching documents, in order.

## Errors

It raises no errors of its own; no match gives an empty Chord.

## Practical Examples

### Example 1

Documents naming a person.

<!-- example: NodeB/reference/corpus/where_entity_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  auto docs = tokenizer().infer(std::vector<std::string>{"Orion hired Ada.", "Ada moved to Lima.", "It rained."});
  docs[0].entities = {{0, 1, "ORG"}, {2, 3, "PERSON"}};
  docs[1].entities = {{0, 1, "PERSON"}, {3, 4, "PLACE"}};
  const nlp::Chord chord(std::move(docs));

  for (const auto& doc : chord.where_entity("PERSON").docs()) std::cout << doc.text << "\n";
}
```

Output

```text
Orion hired Ada.
Ada moved to Lima.
```
<!-- /example -->

### Example 2

Two filters in a row.

<!-- example: NodeB/reference/corpus/where_entity_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  auto docs = tokenizer().infer(std::vector<std::string>{"Orion hired Ada.", "Ada moved to Lima.", "It rained."});
  docs[0].entities = {{0, 1, "ORG"}, {2, 3, "PERSON"}};
  docs[1].entities = {{0, 1, "PERSON"}, {3, 4, "PLACE"}};
  const nlp::Chord chord(std::move(docs));

  // Filters can follow one another: documents with both.
  const nlp::Chord both = chord.where_entity("PERSON").where_entity("ORG");
  std::cout << both.size() << ": " << both.at(0).text << "\n";
}
```

Output

```text
1: Orion hired Ada.
```
<!-- /example -->

### Example 3

A label that is nowhere.

<!-- example: NodeB/reference/corpus/where_entity_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  auto docs = tokenizer().infer(std::vector<std::string>{"Orion hired Ada.", "Ada moved to Lima.", "It rained."});
  docs[0].entities = {{0, 1, "ORG"}, {2, 3, "PERSON"}};
  docs[1].entities = {{0, 1, "PERSON"}, {3, 4, "PLACE"}};
  const nlp::Chord chord(std::move(docs));

  std::cout << chord.where_entity("DATE").empty() << "\n";
}
```

Output

```text
1
```
<!-- /example -->

## See Also

- [`where_label`](where_label.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tfidf_sparse.html">
    <span class="label">Previous</span>
    <span class="title">tfidf_sparse</span>
  </a>
  <a class="next-link" href="where_label.html">
    <span class="label">Next</span>
    <span class="title">where_label</span>
  </a>
</div>
<!-- apiref:nav:end -->
