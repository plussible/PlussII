<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 02852086004f -->

# `pluss::ai::nlp::Chord::empty`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Whether there are no documents.

## Signature

```cpp
bool pluss::ai::nlp::Chord::empty() const noexcept;
```

## What It Does

True when [`size`](size.md) is 0. Use it to check that a filter found anything before working with the result.

## Parameters

It takes none.

## Returns

`true` or `false`.

## Errors

It does not fail.

## Practical Examples

### Example 1

A new Chord.

<!-- example: NodeB/reference/corpus/empty_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord chord;
  std::cout << chord.empty() << "\n";
}
```

Output

```text
1
```
<!-- /example -->

### Example 2

An empty string is a document.

<!-- example: NodeB/reference/corpus/empty_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // A document with no text is still a document.
  nlp::Chord chord;
  chord.append("");
  std::cout << chord.empty() << " " << chord.size() << "\n";
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 3

After a filter and after `clear`.

<!-- example: NodeB/reference/corpus/empty_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const nlp::Chord found = chord.where_label("finance");
  if (found.empty()) std::cout << "no document is labelled finance\n";

  chord.clear();
  std::cout << chord.empty() << "\n";
}
```

Output

```text
no document is labelled finance
1
```
<!-- /example -->

## See Also

- [`size`](size.md)
- [`clear`](clear.md)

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
