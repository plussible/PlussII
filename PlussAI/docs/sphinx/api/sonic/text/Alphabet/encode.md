<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 792513fa4694 -->

# `pluss::ai::sonic::Alphabet::encode`

[Back to `pluss::ai::sonic::Alphabet`](../Alphabet.md)

Turns text into class numbers.

## Signature

```cpp
std::vector<std::int64_t> pluss::ai::sonic::Alphabet::encode(const std::string& text) const;
```

## What It Does

Gives one class number per character. A character that is not in the letters is tried in lower case before it is refused.

## Parameters

`const std::string& text`
: The transcript.

## Returns

A vector as long as the text.

## Errors

A `pluss::Error` naming the first character the alphabet does not have.

## Practical Examples

### Example 1

A word.

<!-- example: NodeA/reference/text/encode_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  const sonic::Alphabet alphabet;
  std::cout << numbers(alphabet.encode("cab")) << "\n";
}
```

Output

```text
3 1 2
```
<!-- /example -->

### Example 2

Upper case.

<!-- example: NodeA/reference/text/encode_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  // Upper case is read as lower case when only lower case is in the letters.
  const sonic::Alphabet alphabet;
  std::cout << numbers(alphabet.encode("Don't")) << "\n";
  std::cout << numbers(sonic::Alphabet("aA").encode("aA")) << "\n";
}
```

Output

```text
4 15 14 28 20
1 2
```
<!-- /example -->

### Example 3

A character that is not there.

<!-- example: NodeA/reference/text/encode_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const sonic::Alphabet alphabet;
  try {
    alphabet.encode("route 66");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
sonic::Alphabet: '6' in "route 66" is not one of the letters "abcdefghijklmnopqrstuvwxyz '". Give an alphabet that has it, or clean the transcripts.
```
<!-- /example -->

## See Also

- [`decode`](decode.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="decode.html">
    <span class="label">Previous</span>
    <span class="title">decode</span>
  </a>
  <a class="next-link" href="letters.html">
    <span class="label">Next</span>
    <span class="title">letters</span>
  </a>
</div>
<!-- apiref:nav:end -->
