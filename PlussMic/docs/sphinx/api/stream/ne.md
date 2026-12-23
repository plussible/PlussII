<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0d18c783aeec -->

# Stream::ne

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::ne(double other) const
pluss::kindle::Stream pluss::kindle::Stream::ne(std::string_view other) const
pluss::kindle::Stream pluss::kindle::Stream::ne(const pluss::kindle::Stream& other) const
```

## What It Does

Tests, at every position, whether the value is not equal to `other` and gives a true or false for each. Use the result as a filter or count it. `ne` is also what the `!=` operator calls. A position that is null on either side is null in the result, not false. Numbers are compared as numbers, text as text (in dictionary order for the ordering comparisons), and times and durations as times and durations; a text literal given to a time column is read as a time. Text that reads as a number (such as "3") is compared as that number, and text that is not a number is never equal to one, so `eq` is false and `ne` is true there. Values of different kinds are never equal: comparing a number stream with a text stream gives false everywhere for `eq` and true everywhere for `ne`.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What each value is compared with: a number, a text value (also a time literal for a time stream), or a stream of the same length compared position by position. |

## Returns

A new `Stream` of true and false values with the length of the stream. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number compared with every value.

<!-- example: kindle/reference/stream/ne_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  std::cout << data.ne(5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 2

Two streams compare position by position.

<!-- example: kindle/reference/stream/ne_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Stream(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.ne(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

Text is compared as text.

<!-- example: kindle/reference/stream/ne_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.ne("pear").to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 4

A time column compares with a time written as text.

<!-- example: kindle/reference/stream/ne_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.ne("2025-06-15").to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 5

A null on either side gives a null; the other positions are decided.

<!-- example: kindle/reference/stream/ne_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.ne(5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  NULL
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 6

Text that reads as a number is compared as that number; other text is never equal to a number.

<!-- example: kindle/reference/stream/ne_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "3", "fig"}));
  std::cout << data.ne(3.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 7

Values of different kinds are not equal, which is not an error.

<!-- example: kindle/reference/stream/ne_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto numbers = Stream(pluss::make_series({1.0, 2.0}));
  const auto words = Stream(pluss::make_note({"a", "b"}));
  std::cout << numbers.ne(words).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
ptype: Series
```
<!-- /example -->

### Example 8

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/ne_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.ne(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ne: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ne: Stream::compare: positional alignment requires identical lengths
```
<!-- /example -->

## See Also

- [`eq`](eq.md): equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`ge`](ge.md): greater than or equal
- [`compare`](compare.md): one method for any of the six comparisons
- [`land`](land.md): combines two true/false results

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="nnan.html">
    <span class="label">Next</span>
    <span class="title">nnan</span>
  </a>
</div>
