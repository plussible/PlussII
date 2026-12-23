<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 65183f5c7f92 -->

# Stream::eq

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::eq(double other) const
pluss::kindle::Stream pluss::kindle::Stream::eq(std::string_view other) const
pluss::kindle::Stream pluss::kindle::Stream::eq(const pluss::kindle::Stream& other) const
```

## What It Does

Tests, at every position, whether the value is equal to `other` and gives a true or false for each. Use the result as a filter or count it. `eq` is also what the `==` operator calls. A position that is null on either side is null in the result, not false. Numbers are compared as numbers, text as text (in dictionary order for the ordering comparisons), and times and durations as times and durations; a text literal given to a time column is read as a time. Text that reads as a number (such as "3") is compared as that number, and text that is not a number is never equal to one, so `eq` is false and `ne` is true there. Values of different kinds are never equal: comparing a number stream with a text stream gives false everywhere for `eq` and true everywhere for `ne`.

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

<!-- example: kindle/reference/stream/eq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  std::cout << data.eq(5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 2

Two streams compare position by position.

<!-- example: kindle/reference/stream/eq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Stream(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.eq(other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 3

Text is compared as text.

<!-- example: kindle/reference/stream/eq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.eq("pear").to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 4

A time column compares with a time written as text.

<!-- example: kindle/reference/stream/eq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.eq("2025-06-15").to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 5

A null on either side gives a null; the other positions are decided.

<!-- example: kindle/reference/stream/eq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.eq(5.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 6

Text that reads as a number is compared as that number; other text is never equal to a number.

<!-- example: kindle/reference/stream/eq_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "3", "fig"}));
  std::cout << data.eq(3.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 7

Values of different kinds are not equal, which is not an error.

<!-- example: kindle/reference/stream/eq_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto numbers = Stream(pluss::make_series({1.0, 2.0}));
  const auto words = Stream(pluss::make_note({"a", "b"}));
  std::cout << numbers.eq(words).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
ptype: Series
```
<!-- /example -->

### Example 8

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/eq_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.eq(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "eq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
eq: Stream::compare: positional alignment requires identical lengths
```
<!-- /example -->

## See Also

- [`ne`](ne.md): not equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`ge`](ge.md): greater than or equal
- [`compare`](compare.md): one method for any of the six comparisons
- [`land`](land.md): combines two true/false results

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>
