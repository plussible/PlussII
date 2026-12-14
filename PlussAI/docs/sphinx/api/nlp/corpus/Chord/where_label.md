<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f29f3cf8d448 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::where_label`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
Chord where_label(std::string_view label) const;
```

## What It Does

Creates a new corpus containing Docs with the requested document label. It checks both `doc_label`, used for a single predicted class, and each label in `doc_labels`, used for multilabel classification. The selected Docs retain their text, spans, tokens, and scores. Their order follows the original corpus, and the returned Chord has its own index.

## Parameters

`label` is matched exactly, including case, against stored document labels.

## Returns

A new Chord, possibly empty.

## Errors

Normal filtering does not throw; allocation failures can propagate.

## Practical Notes

A single Doc may qualify through either label representation. Filtering does not retrain a classifier and does not change its confidence values. The new Chord renumbers selected documents from zero, so preserve external IDs when mapping results back to source records.

## Practical Examples

### Example 1

Select a single document class.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Doc a; a.text = "market"; a.doc_label = "finance";
  nlp::Doc b; b.text = "forest"; b.doc_label = "science";
  const nlp::Chord corpus({a, b});
  std::cout << corpus.where_label("finance").at(0).text << "\n";
}
```

Output

```text
market
```

### Example 2

A multilabel prediction is also included.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Doc doc; doc.text = "report"; doc.doc_labels = {{"finance", 0.8}, {"business", 0.6}};
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_label("business").size() << "\n";
}
```

Output

```text
1
```

### Example 3

A label absent from every Doc returns an empty Chord.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Doc doc; doc.text = "report"; doc.doc_label = "finance";
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_label("sports").empty() << "\n";
}
```

Output

```text
1
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`where_entity`](where_entity.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where_entity.html">
    <span class="label">Previous</span>
    <span class="title">where_entity</span>
  </a>
</div>
<!-- apiref:nav:end -->
