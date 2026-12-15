<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1100ad49ca30 -->

# `pluss::ai::sonic::Alphabet::classes`

[Back to `pluss::ai::sonic::Alphabet`](../Alphabet.md)

How many classes a model needs.

## Signature

```cpp
std::int64_t pluss::ai::sonic::Alphabet::classes() const noexcept;
```

## What It Does

The number of letters plus one for the blank. Use it as the size of a recogniser's output.

## Parameters

It takes none.

## Returns

The count.

## Errors

It does not fail.

## Practical Examples

### Example 1

The default alphabet.

<!-- example: NodeA/reference/text/classes_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet;
  std::cout << alphabet.letters().size() << " letters, " << alphabet.classes() << " classes\n";
}
```

Output

```text
28 letters, 29 classes
```
<!-- /example -->

### Example 2

Smaller and larger alphabets.

<!-- example: NodeA/reference/text/classes_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << sonic::Alphabet("yn").classes() << "\n";
  std::cout << sonic::Alphabet("abcdefghijklmnopqrstuvwxyz '.,?").classes() << "\n";
}
```

Output

```text
3
32
```
<!-- /example -->

### Example 3

Sizing a model's output.

<!-- example: NodeA/reference/text/classes_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // The size of a recogniser's output layer is the number of classes.
  const sonic::Alphabet alphabet("abc ");
  const pluss::Series scores = pluss::series::zeros({1, 10, alphabet.classes()});
  std::cout << scores.size(2) << " scores a frame\n";
}
```

Output

```text
5 scores a frame
```
<!-- /example -->

## See Also

- [`letters`](letters.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="decode.html">
    <span class="label">Next</span>
    <span class="title">decode</span>
  </a>
</div>
<!-- apiref:nav:end -->
