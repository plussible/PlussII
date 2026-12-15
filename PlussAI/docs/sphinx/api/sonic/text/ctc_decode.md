<!-- pluss-hand-authored -->

# `pluss::ai::sonic::ctc_decode`

Reads the letters out of a recogniser's frame scores.

## Signature

```cpp
std::vector<std::vector<std::int64_t>> pluss::ai::sonic::ctc_decode(
    const pluss::Series& scores, const pluss::Series& lengths = {}, std::int64_t blank = 0);
```

## What It Does

For every frame it takes the highest-scoring class, merges runs of the same class into one and drops the blanks. This
is the simplest decoding of a model trained with the CTC loss. The answer is read back to the CPU.

## Parameters

`const pluss::Series& scores`
: `[N, frames, classes]`, any scale: only which class is largest matters.

`const pluss::Series& lengths`
: `[N]`, how many frames of each row count. Leave it out to use all.

`std::int64_t blank`
: The class that stands for nothing. 0 matches [`Alphabet`](Alphabet.md).

## Returns

One vector of class numbers for each row.

## Errors

A `pluss::Error` when `scores` is not three-dimensional or `lengths` does not have one value per row.

## Practical Examples

### Example 1

A word read from frames.

<!-- example: NodeA/reference/text/ctc_decode_1.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Scores for a path through the classes of an alphabet: 1 for the class of each frame, 0 for the others.
  const auto scores_of = [](const std::vector<std::int64_t>& path, std::int64_t classes) {
    const auto all = pluss::series::arange(0, classes, pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const std::int64_t frames = static_cast<std::int64_t>(path.size());
    return pluss::make_series(path, {1, frames, 1}).eq(all).to(pluss::ScalarType::Float32);
  };
  const sonic::Alphabet alphabet;
  // frames saying: blank g g blank o o o
  const pluss::Series scores = scores_of({0, 7, 7, 0, 15, 15, 15}, alphabet.classes());

  const auto heard = sonic::ctc_decode(scores);

  std::cout << alphabet.decode(heard[0]) << "\n";
}
```

Output

```text
go
```
<!-- /example -->

### Example 2

Repeats and doubled letters.

<!-- example: NodeA/reference/text/ctc_decode_2.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Scores for a path through the classes of an alphabet: 1 for the class of each frame, 0 for the others.
  const auto scores_of = [](const std::vector<std::int64_t>& path, std::int64_t classes) {
    const auto all = pluss::series::arange(0, classes, pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const std::int64_t frames = static_cast<std::int64_t>(path.size());
    return pluss::make_series(path, {1, frames, 1}).eq(all).to(pluss::ScalarType::Float32);
  };
  // A doubled letter survives when a blank separates the two.
  const sonic::Alphabet alphabet;
  std::cout << alphabet.decode(sonic::ctc_decode(scores_of({12, 12, 12}, 29))[0]) << "\n";
  std::cout << alphabet.decode(sonic::ctc_decode(scores_of({12, 0, 12}, 29))[0]) << "\n";
}
```

Output

```text
l
ll
```
<!-- /example -->

### Example 3

Lengths and another blank.

<!-- example: NodeA/reference/text/ctc_decode_3.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <cstdint>
#include <iostream>
#include <vector>

namespace sonic = pluss::ai::sonic;

int main() {
  // Scores for a path through the classes of an alphabet: 1 for the class of each frame, 0 for the others.
  const auto scores_of = [](const std::vector<std::int64_t>& path, std::int64_t classes) {
    const auto all = pluss::series::arange(0, classes, pluss::Config{}.with_dtype(pluss::ScalarType::Int64));
    const std::int64_t frames = static_cast<std::int64_t>(path.size());
    return pluss::make_series(path, {1, frames, 1}).eq(all).to(pluss::ScalarType::Float32);
  };
  // Two rows of different lengths, and another class as the blank.
  const sonic::Alphabet alphabet("ab");
  const pluss::Series rows = scores_of({1, 0, 2, 2}, 3).unite({scores_of({2, 0, 1, 1}, 3)}, 0, true);

  for (const auto& classes : sonic::ctc_decode(rows, pluss::make_series(std::vector<std::int64_t>{4, 2}, {2}))) {
    std::cout << alphabet.decode(classes) << "\n";
  }
  std::cout << "blank 2: " << sonic::ctc_decode(rows, {}, 2)[0].size() << " classes\n";
}
```

Output

```text
ab
b
blank 2: 2 classes
```
<!-- /example -->

### Example 4

The errors.

<!-- example: NodeA/reference/text/ctc_decode_4.cpp -->
```cpp
#include <pluss/ai/sonic.h>

#include <iostream>

namespace sonic = pluss::ai::sonic;

int main() {
  const auto attempt = [](const pluss::Series& scores, const pluss::Series& lengths) {
    try {
      sonic::ctc_decode(scores, lengths);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt(pluss::series::zeros({4, 3}), {});
  attempt(pluss::series::zeros({2, 4, 3}), pluss::make_series({4}));
}
```

Output

```text
sonic::ctc_decode: expected [N, frames, classes].
sonic::ctc_decode: one length per row.
```
<!-- /example -->

## See Also

- [`Alphabet`](Alphabet.md)
- [`char_errors`](char_errors.md)
