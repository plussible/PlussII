<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0201b9c9ec70 -->

# `pluss::ai::nlp::Chord::where_label`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

The documents with a given label.

## Signature

```cpp
pluss::ai::nlp::Chord pluss::ai::nlp::Chord::where_label(std::string_view label) const;
```

## What It Does

Returns a new Chord of the documents whose `doc_label` is `label` or whose `doc_labels` contain it. The labels must already be there, from a text classification stage or set by you. Positions in the result are its own.

## Parameters

`std::string_view label`
: The label, matched exactly.

## Returns

A new Chord with copies of the matching documents, in order.

## Errors

It raises no errors of its own; no match gives an empty Chord.

## Practical Examples

### Example 1

Single and multiple labels.

<!-- example: NodeB/reference/corpus/where_label_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Doc market{.text = "Markets moved."}, bank{.text = "A bank reported earnings."}, plant{.text = "Orchids bloomed."};
  market.doc_label = "finance";
  bank.doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  plant.doc_label = "science";
  const nlp::Chord chord({plant, market, bank});

  for (const auto& doc : chord.where_label("finance").docs()) std::cout << doc.text << "\n";
}
```

Output

```text
Markets moved.
A bank reported earnings.
```
<!-- /example -->

### Example 2

Exact matching.

<!-- example: NodeB/reference/corpus/where_label_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Doc market{.text = "Markets moved."}, bank{.text = "A bank reported earnings."}, plant{.text = "Orchids bloomed."};
  market.doc_label = "finance";
  bank.doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  plant.doc_label = "science";
  const nlp::Chord chord({plant, market, bank});

  // Both the single label and the list of labels are read; names must match exactly.
  std::cout << chord.where_label("business").size() << "\n";
  std::cout << chord.where_label("Finance").size() << "\n";
}
```

Output

```text
1
0
```
<!-- /example -->

### Example 3

The result is independent.

<!-- example: NodeB/reference/corpus/where_label_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Doc market{.text = "Markets moved."}, bank{.text = "A bank reported earnings."}, plant{.text = "Orchids bloomed."};
  market.doc_label = "finance";
  bank.doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  plant.doc_label = "science";
  const nlp::Chord chord({plant, market, bank});

  // The result is a Chord of its own: search it, and the original is unchanged.
  const nlp::Chord finance = chord.where_label("finance");
  std::cout << finance.search("bank").front().index << " in the result, " << chord.search("bank").front().index << " in the original\n";
  std::cout << chord.size() << "\n";
}
```

Output

```text
1 in the result, 2 in the original
3
```
<!-- /example -->

## See Also

- [`where_entity`](where_entity.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where_entity.html">
    <span class="label">Previous</span>
    <span class="title">where_entity</span>
  </a>
</div>
<!-- apiref:nav:end -->
