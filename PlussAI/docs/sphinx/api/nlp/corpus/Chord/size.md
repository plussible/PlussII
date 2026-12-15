<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c877eb7ce69d -->

# `pluss::ai::nlp::Chord::size`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

The number of documents.

## Signature

```cpp
std::int64_t pluss::ai::nlp::Chord::size() const noexcept;
```

## What It Does

Counts the stored documents. Valid positions for [`at`](at.md) are 0 to `size() - 1`.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The count grows as you append.

<!-- example: NodeB/reference/corpus/size_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  std::cout << chord.size() << "\n";
  chord.append("first").append("second");
  std::cout << chord.size() << "\n";
}
```

Output

```text
0
2
```
<!-- /example -->

### Example 2

A Chord built from documents.

<!-- example: NodeB/reference/corpus/size_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord chord({nlp::Doc{.text = "one"}, nlp::Doc{.text = "two"}, nlp::Doc{.text = "three"}});
  std::cout << chord.size() << "\n";
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

A filtered result.

<!-- example: NodeB/reference/corpus/size_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  chord.append("Risk limits changed.");

  // A filtered Chord has its own count.
  std::cout << chord.size() << "\n";
  std::cout << chord.where_label("finance").size() << "\n";
}
```

Output

```text
3
0
```
<!-- /example -->

## See Also

- [`empty`](empty.md)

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
