# `pluss::ai::sonic::Alphabet`

The letters a speech recogniser can write, and their class numbers.

## Signature

```cpp
explicit pluss::ai::sonic::Alphabet::Alphabet(std::string letters = "abcdefghijklmnopqrstuvwxyz '");
```

## Construction

Give the characters in the order of their class numbers. Without an argument the letters are `a` to `z`, the space and the apostrophe.

## State

Class 0 is the blank of the CTC method and stands for no letter. The characters of `letters` are classes 1, 2, and so on.

## Methods

| Method | What it gives |
| --- | --- |
| [`classes`](Alphabet/classes.md) | The number of classes, blank included. |
| [`letters`](Alphabet/letters.md) | The characters. |
| [`encode`](Alphabet/encode.md) | Text to class numbers. |
| [`decode`](Alphabet/decode.md) | Class numbers to text. |

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

Text to numbers and back.

<!-- example: NodeA/reference/text/Alphabet_1.cpp -->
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

  const auto classes = alphabet.encode("go on");

  std::cout << numbers(classes) << "\n";
  std::cout << alphabet.decode(classes) << "\n";
}
```

Output

```text
7 15 27 15 14
go on
```
<!-- /example -->

### Example 2

An alphabet of digits.

<!-- example: NodeA/reference/text/Alphabet_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>
#include <pluss/tils.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto numbers = [](const std::vector<std::int64_t>& v) { return pluss::tils::OutputEngine::join(v, " "); };
  // Your own letters: digits for reading numbers aloud.
  const sonic::Alphabet digits("0123456789");
  std::cout << digits.classes() << " classes: " << numbers(digits.encode("2026")) << "\n";
}
```

Output

```text
11 classes: 3 1 3 7
```
<!-- /example -->

### Example 3

Letters that are refused.

<!-- example: NodeA/reference/text/Alphabet_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const std::string& letters) {
    try {
      const sonic::Alphabet alphabet(letters);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt("");
  attempt("abca");
}
```

Output

```text
sonic::Alphabet: needs at least one letter.
sonic::Alphabet: a letter appears twice.
```
<!-- /example -->

## See Also

- [`ctc_decode`](ctc_decode.md)
- [`SpeechFolderOptions`](../datasets/SpeechFolderOptions.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

Alphabet/Introduction
Alphabet/classes
Alphabet/decode
Alphabet/encode
Alphabet/letters
```
<!-- apiref:toctree:end -->
