<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d994c73a09a -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::size`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
std::int64_t size() const noexcept;
```

## What It Does

Reports the number of stored documents. It counts documents, not tokens, sentences, entity spans, or search terms. Appending one document increases this value by one even if that document has empty text.

## Parameters

No parameters.

## Returns

A nonnegative signed 64-bit document count.

## Errors

This read does not throw.

## Practical Notes

This count is the coordinate system for search hits: every `Hit.index` is in `[0, size())`. Filtering makes a new Chord with its own positions, so indexes from one Chord must not be used to address another.

## Practical Examples

### Example 1

A default Chord has no documents.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus;
  std::cout << corpus.size() << "\n";
}
```

Output

```text
0
```

### Example 2

Construction preserves the size of a prepared batch.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus({nlp::Doc{.text = "one"}, nlp::Doc{.text = "two"}});
  std::cout << corpus.size() << "\n";
}
```

Output

```text
2
```

### Example 3

Appending text grows the collection by one.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus;
  corpus.append("first").append("second");
  std::cout << corpus.size() << "\n";
}
```

Output

```text
2
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`empty`](empty.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="search.html">
    <span class="label">Previous</span>
    <span class="title">search</span>
  </a>
  <a class="next-link" href="tfidf_sparse.html">
    <span class="label">Next</span>
    <span class="title">tfidf_sparse</span>
  </a>
</div>
<!-- apiref:nav:end -->
