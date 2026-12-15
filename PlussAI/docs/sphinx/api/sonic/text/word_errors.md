<!-- pluss-hand-authored -->

# `pluss::ai::sonic::word_errors`

Edit distance between transcripts, counted in words.

## Signature

```cpp
double pluss::ai::sonic::word_errors(
    const std::vector<std::string>& heard, const std::vector<std::string>& truth);
```

## What It Does

Counts the words that must be inserted, deleted or replaced to turn each heard text into the true one, and divides
the total by the number of words in the true texts. 0 is perfect. Words are what white space separates.

## Parameters

`const std::vector<std::string>& heard`
: What the recogniser wrote.

`const std::vector<std::string>& truth`
: What was said, one per heard text.

## Returns

The error rate.

## Errors

A `pluss::Error` when the two lists differ in length or the true texts are empty.

## Practical Examples

### Example 1

No error, one wrong word, one missing.

<!-- example: NodeA/reference/text/word_errors_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  std::cout << sonic::word_errors({"turn left now"}, {"turn left now"}) << "\n";
  std::cout << sonic::word_errors({"turn lift now"}, {"turn left now"}) << "\n";
  std::cout << sonic::word_errors({"turn now"}, {"turn left now"}) << "\n";
}
```

Output

```text
0
0.333333
0.333333
```
<!-- /example -->

### Example 2

Several texts, and a rate above 1.

<!-- example: NodeA/reference/text/word_errors_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Over several texts the edits are added up before dividing, so long texts weigh more.
  const std::vector<std::string> truth{"a long sentence with many words in it", "no"};
  const std::vector<std::string> heard{"a long sentence with many words in it", "yes"};
  std::cout << sonic::word_errors(heard, truth) << "\n";
  // Extra words can take the rate above 1.
  std::cout << sonic::word_errors({"yes indeed it is"}, {"yes"}) << "\n";
}
```

Output

```text
0.111111
3
```
<!-- /example -->

### Example 3

The errors.

<!-- example: NodeA/reference/text/word_errors_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>
#include <string>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const std::vector<std::string>& heard, const std::vector<std::string>& truth) {
    try {
      sonic::word_errors(heard, truth);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({"a"}, {});
  attempt({"a"}, {""});
}
```

Output

```text
sonic::word_errors: needs one true text per heard text.
sonic::word_errors: the true texts are empty.
```
<!-- /example -->

## See Also

- [`char_errors`](char_errors.md)
- [`ctc_decode`](ctc_decode.md)
