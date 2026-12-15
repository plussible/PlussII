<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e005d559e12e -->

# `pluss::ai::nlp::Chord::clear`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Removes every document.

## Signature

```cpp
void pluss::ai::nlp::Chord::clear() noexcept;
```

## What It Does

Empties the documents and the search index.

## Parameters

It takes none.

## Returns

Nothing.

## Errors

It does not fail.

## Practical Examples

### Example 1

Nothing is left to find.

<!-- example: NodeB/reference/corpus/clear_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  chord.clear();
  std::cout << chord.size() << " " << chord.search("risk").size() << "\n";
}
```

Output

```text
0 0
```
<!-- /example -->

### Example 2

Reuse after clearing.

<!-- example: NodeB/reference/corpus/clear_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // The Chord can be filled again.
  chord.clear();
  chord.append("Fresh risk report.");
  std::cout << chord.size() << " " << chord.search("risk").front().index << "\n";
}
```

Output

```text
1 0
```
<!-- /example -->

### Example 3

Old positions are gone.

<!-- example: NodeB/reference/corpus/clear_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  chord.clear();
  try {
    (void)chord.at(0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
Chord::at: document index is out of range.
```
<!-- /example -->

## See Also

- [`empty`](empty.md)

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
