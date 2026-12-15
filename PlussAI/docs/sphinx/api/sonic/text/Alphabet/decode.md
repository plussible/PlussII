<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b2c96df5249 -->

# `pluss::ai::sonic::Alphabet::decode`

[Back to `pluss::ai::sonic::Alphabet`](../Alphabet.md)

Turns class numbers into text.

## Signature

```cpp
std::string pluss::ai::sonic::Alphabet::decode(const std::vector<std::int64_t>& classes) const;
```

## What It Does

Writes the letter of each class and skips blanks. It does not collapse repeats: [`ctc_decode`](../ctc_decode.md) does that on a model's scores.

## Parameters

`const std::vector<std::int64_t>& classes`
: Class numbers from 0 to one below the number of classes.

## Returns

The text.

## Errors

A `pluss::Error` when a number is out of range.

## Practical Examples

### Example 1

Two letters.

<!-- example: NodeA/reference/text/decode_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet;
  std::cout << alphabet.decode({8, 9}) << "\n";
}
```

Output

```text
hi
```
<!-- /example -->

### Example 2

With blanks.

<!-- example: NodeA/reference/text/decode_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  // Blanks, class 0, are left out.
  const sonic::Alphabet alphabet;
  std::cout << alphabet.decode({0, 3, 0, 0, 1, 20, 0}) << "\n";
}
```

Output

```text
cat
```
<!-- /example -->

### Example 3

Numbers out of range.

<!-- example: NodeA/reference/text/decode_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet("ab");
  const auto attempt = [&](const std::vector<std::int64_t>& classes) {
    try {
      alphabet.decode(classes);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({1, 3});
  attempt({-1});
}
```

Output

```text
sonic::Alphabet: class number out of range.
sonic::Alphabet: class number out of range.
```
<!-- /example -->

## See Also

- [`encode`](encode.md)
- [`ctc_decode`](../ctc_decode.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="classes.html">
    <span class="label">Previous</span>
    <span class="title">classes</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>
<!-- apiref:nav:end -->
