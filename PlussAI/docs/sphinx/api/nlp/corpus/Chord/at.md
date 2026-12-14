<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cab8e9eefd88 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::at`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
const Doc& at(std::int64_t index) const;
```

## What It Does

Returns one stored document by its zero-based position. The returned reference exposes the original text and all existing annotations without copying the Doc. It remains valid until an operation changes or destroys the Chord; do not hold it across an append or process call.

## Parameters

`index` is a zero-based signed document position. Negative positions are invalid; this method does not count backward from the end.

## Returns

A read-only reference to the selected Doc.

## Errors

A negative or out-of-range index raises `pluss::Error`.

## Practical Notes

Search hits refer to the Chord on which search was called. If a filtered Chord produced a hit, call `at()` on that filtered Chord. Appends may reallocate the underlying vector, so treat a returned reference as a short-lived view.

## Practical Examples

### Example 1

Read the first document.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha").append("beta");
  std::cout << corpus.at(0).text << "\n";
}
```

Output

```text
alpha
```

### Example 2

Read the last document using the current size.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha").append("beta");
  std::cout << corpus.at(corpus.size() - 1).text << "\n";
}
```

Output

```text
beta
```

### Example 3

Handle an invalid position as a Pluss error.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha");
  try { (void)corpus.at(-1); }
  catch (const pluss::Error&) { std::cout << "invalid index\n"; }
}
```

Output

```text
invalid index
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`docs`](docs.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="append.html">
    <span class="label">Previous</span>
    <span class="title">append</span>
  </a>
  <a class="next-link" href="clear.html">
    <span class="label">Next</span>
    <span class="title">clear</span>
  </a>
</div>
<!-- apiref:nav:end -->
