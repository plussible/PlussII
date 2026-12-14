<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a39da318442f -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::where_entity`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
Chord where_entity(std::string_view label) const;
```

## What It Does

Creates a new corpus containing any Doc with an entity span bearing the requested label. A document is selected once even if several spans share that label. The operation reads the existing `entities` layer; it does not run an entity recognizer or infer labels from raw text.

## Parameters

`label` is matched exactly against `Span::label` for each document entity.

## Returns

A new Chord containing matching Docs in their previous order.

## Errors

Normal filtering does not throw; allocation failures can propagate.

## Practical Notes

Entity spans are annotations produced by an entity stage or supplied by an upstream system. Their token ranges should refer to the same Doc in which they are stored. Filtering checks their labels; it does not inspect entity text or guess new entities from the original sentence.

## Practical Examples

### Example 1

Select a document with an organization entity.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  auto docs = wf.infer(std::vector<std::string>{"Acme grows.", "Trees grow."});
  docs[0].entities.push_back({0, 1, "ORG"});
  const nlp::Chord corpus(std::move(docs));
  std::cout << corpus.where_entity("ORG").at(0).text << "\n";
}
```

Output

```text
Acme grows.
```

### Example 2

Several matching spans still select one Doc.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  auto docs = wf.infer(std::vector<std::string>{"Alice and Bob"});
  docs[0].entities = {{0, 1, "PERSON"}, {2, 3, "PERSON"}};
  const nlp::Chord corpus(std::move(docs));
  std::cout << corpus.where_entity("PERSON").size() << "\n";
}
```

Output

```text
1
```

### Example 3

An unmatched entity label returns an empty collection.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Doc doc; doc.text = "plain text";
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_entity("LOCATION").empty() << "\n";
}
```

Output

```text
1
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`describe`](describe.md) -- a related corpus operation.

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
