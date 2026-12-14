<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 67f4b3a1ea2a -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::append`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
Chord& append(Doc doc);
Chord& append(std::string_view text);
```

## What It Does

Adds one document to the end and updates the inverted index for that document only. Passing a Doc preserves its annotations. Passing text creates a Doc whose text is set but whose annotation layers remain empty until `process()` runs a workflow. The returned reference allows chained calls.

## Parameters

`doc` is moved into the Chord. `text` is copied into owned storage; the input view may be temporary.

## Returns

A reference to this Chord after insertion.

## Errors

A Pluss error from text processing or allocation can propagate. Previously inserted documents remain addressable.

## Practical Notes

The text overload is useful for immediate lexical retrieval. It does not tokenize or infer entities; pass a prepared Doc when a new item needs those layers or should already carry a label. Appending does not change the indexes of earlier documents.

## Practical Examples

### Example 1

Append raw text and search it immediately.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("Options hedge risk.");
  std::cout << corpus.search("hedge").size() << "\n";
}
```

Output

```text
1
```

### Example 2

Append a prepared Doc and preserve its label.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Doc doc; doc.text = "finance note"; doc.doc_label = "finance";
  nlp::Chord corpus; corpus.append(std::move(doc));
  std::cout << corpus.where_label("finance").size() << "\n";
}
```

Output

```text
1
```

### Example 3

Chain additions while preserving insertion order.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("first").append("second");
  std::cout << corpus.size() << " " << corpus.at(1).text << "\n";
}
```

Output

```text
2 second
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`process`](process.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="at.html">
    <span class="label">Next</span>
    <span class="title">at</span>
  </a>
</div>
<!-- apiref:nav:end -->
