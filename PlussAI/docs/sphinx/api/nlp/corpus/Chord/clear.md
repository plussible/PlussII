<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 94d7bc329d0e -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::clear`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
void clear() noexcept;
```

## What It Does

Removes all documents and postings. A cleared Chord can be used again: new appends begin at index zero and build a new search index. Calling clear more than once has the same effect as calling it once.

## Parameters

No parameters.

## Returns

Nothing.

## Errors

This operation does not throw.

## Practical Notes

Clearing also discards all derived search postings and document lengths; the next append starts a fresh corpus. An external application should clear its parallel ID array at the same time if it maps hit indexes to IDs.

## Practical Examples

### Example 1

Remove an existing collection.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("old"); corpus.clear();
  std::cout << corpus.size() << "\n";
}
```

Output

```text
0
```

### Example 2

Search no longer sees deleted text.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("old term"); corpus.clear();
  std::cout << corpus.search("term").size() << "\n";
}
```

Output

```text
0
```

### Example 3

Reuse the same object after clearing.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("old"); corpus.clear(); corpus.append("new");
  std::cout << corpus.at(0).text << " " << corpus.search("old").size() << "\n";
}
```

Output

```text
new 0
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`search`](search.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="at.html">
    <span class="label">Previous</span>
    <span class="title">at</span>
  </a>
  <a class="next-link" href="describe.html">
    <span class="label">Next</span>
    <span class="title">describe</span>
  </a>
</div>
<!-- apiref:nav:end -->
