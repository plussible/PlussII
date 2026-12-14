<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 40ebe76ce4f0 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::empty`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
bool empty() const noexcept;
```

## What It Does

Tests whether the document collection has zero members. A document containing an empty string is still one document, so a Chord holding it is not empty. This check reads collection state without searching or tokenizing text.

## Parameters

No parameters.

## Returns

`true` exactly when `size()` is zero.

## Errors

This read does not throw.

## Practical Notes

Use this before `at(0)` or before indexing a result vector. `search()` already returns an empty result for an empty corpus, but access to a missing document is an error rather than an empty Doc.

## Practical Examples

### Example 1

A newly constructed collection is empty.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus;
  std::cout << corpus.empty() << "\n";
}
```

Output

```text
1
```

### Example 2

An empty string is still a stored document.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus;
  corpus.append("");
  std::cout << corpus.empty() << " " << corpus.size() << "\n";
}
```

Output

```text
0 1
```

### Example 3

Clearing returns a collection to its empty state.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus;
  corpus.append("text"); corpus.clear();
  std::cout << corpus.empty() << "\n";
}
```

Output

```text
1
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`at`](at.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="embed.html">
    <span class="label">Previous</span>
    <span class="title">embed</span>
  </a>
  <a class="next-link" href="from_texts.html">
    <span class="label">Next</span>
    <span class="title">from_texts</span>
  </a>
</div>
<!-- apiref:nav:end -->
