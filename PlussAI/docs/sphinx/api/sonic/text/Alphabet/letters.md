<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e861fdb6dde2 -->

# `pluss::ai::sonic::Alphabet::letters`

[Back to `pluss::ai::sonic::Alphabet`](../Alphabet.md)

The characters of the alphabet.

## Signature

```cpp
const std::string& pluss::ai::sonic::Alphabet::letters() const noexcept;
```

## What It Does

Returns the characters in class order: class `i` is the character at position `i - 1`.

## Parameters

It takes none.

## Returns

A reference to the string.

## Errors

It does not fail.

## Practical Examples

### Example 1

The default letters.

<!-- example: NodeA/reference/text/letters_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << "[" << sonic::Alphabet().letters() << "]\n";
}
```

Output

```text
[abcdefghijklmnopqrstuvwxyz ']
```
<!-- /example -->

### Example 2

Your own.

<!-- example: NodeA/reference/text/letters_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet("ACGT");
  std::cout << alphabet.letters() << "\n";
}
```

Output

```text
ACGT
```
<!-- /example -->

### Example 3

Class numbers beside letters.

<!-- example: NodeA/reference/text/letters_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Class i is letters()[i - 1]; class 0 is the blank and has no letter.
  const sonic::Alphabet alphabet("xyz");
  for (std::int64_t i = 1; i < alphabet.classes(); ++i) std::cout << i << " = " << alphabet.letters()[i - 1] << "\n";
}
```

Output

```text
1 = x
2 = y
3 = z
```
<!-- /example -->

## See Also

- [`classes`](classes.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
</div>
<!-- apiref:nav:end -->
