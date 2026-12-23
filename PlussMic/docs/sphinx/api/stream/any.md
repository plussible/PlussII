<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6afd9d904a8a -->

# Stream::any

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::any(bool skipnull = true) const
```

## What It Does

Answers whether at least one present value is true. Use it after a comparison to ask the question of a whole stream. A stream of only missing values gives false.

## Parameters

| Parameter | Meaning |
|---|---|
| `skipnull` | True (the default) ignores missing values. False raises when a value is missing. |

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`, `to_int()` or `to_str()`, or take the Pluss value with `as_series()`, `as_note()`, `as_timeline()` or `as_duration()`. The value is true or false; `to_int()` reads it as 1 or 0.

## Errors

Raises `pluss::Error` when the values are not true or false, when `skipnull` is false and a value is missing, and when the stream was declared without a value.

## Practical Examples

### Example 1

A column of true and false values, with one of each.

<!-- example: kindle/reference/stream/any_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto mixed_flags = Stream(pluss::make_series({true, false, true}));
  const auto yes = Stream(pluss::make_series({true, true}));
  const auto no = Stream(pluss::make_series({false, false}));
  std::cout << "mixed: " << mixed_flags.any().to_int() << "\n";
  std::cout << "all true: " << yes.any().to_int() << "\n";
  std::cout << "all false: " << no.any().to_int() << "\n";
  return 0;
}
```

Output

```text
mixed: 1
all true: 1
all false: 0
```
<!-- /example -->

### Example 2

A comparison turns a question about numbers into one about true and false.

<!-- example: kindle/reference/stream/any_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "any or all above 0: " << data.gt(0.0).any().to_int() << "\n";
  std::cout << "any or all above 4: " << data.gt(4.0).any().to_int() << "\n";
  return 0;
}
```

Output

```text
any or all above 0: 1
any or all above 4: 1
```
<!-- /example -->

### Example 3

Missing values are skipped. With nothing present the answer is false.

<!-- example: kindle/reference/stream/any_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({true, false}), pluss::make_series({true, false}));
  const auto none = Stream(pluss::make_series({true, false}), pluss::make_series({false, false}));
  std::cout << "with a gap: " << gaps.any().to_int() << "\n";
  std::cout << "nothing present: " << none.any().to_int() << "\n";
  return 0;
}
```

Output

```text
with a gap: 1
nothing present: 0
```
<!-- /example -->

### Example 4

`skipnull` false insists that no value is missing, and is refused when one is.

<!-- example: kindle/reference/stream/any_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({true, false}), pluss::make_series({true, false}));
  const auto full = Stream(pluss::make_series({true, false, true}));
  std::cout << "no gaps: " << full.any(false).to_int() << "\n";
  try {
    std::cout << "any: " << gaps.any(false).to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "with a gap: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
no gaps: 1
any: with a gap: Stream::any(skipnull=false) is not supported for nullable Bool Series payload
```
<!-- /example -->

### Example 5

An error: numbers are not true or false values.

<!-- example: kindle/reference/stream/any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << "any: " << data.any().to_int() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "numbers: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: numbers: Stream::any is only valid for Bool Series payload
```
<!-- /example -->

## See Also

- [`all`](all.md): the companion question
- [`count`](count.md): how many are true
- [`gt`](gt.md): compare to make true and false values
- [`land`](land.md): combine conditions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="all.html">
    <span class="label">Previous</span>
    <span class="title">all</span>
  </a>
  <a class="next-link" href="append.html">
    <span class="label">Next</span>
    <span class="title">append</span>
  </a>
</div>
