<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0dfb76ee850 -->

# Stream::compare

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::compare(double other, pluss::table::ShelfBinaryCompareOp op) const
pluss::kindle::Stream pluss::kindle::Stream::compare(std::string_view other, pluss::table::ShelfBinaryCompareOp op) const
pluss::kindle::Stream pluss::kindle::Stream::compare(const pluss::kindle::Stream& other, pluss::table::ShelfBinaryCompareOp op) const
```

## What It Does

Compares every value with `other` using the comparison `op` and gives a true or false for each. `eq`, `ne`, `lt`, `le`, `gt` and `ge` are this method with the comparison already chosen; call `compare` when the comparison is only known at run time. The rules for text, times, kinds and nulls are the ones those methods follow.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What each value is compared with: a number, a text value (also a time literal for a time stream), or a stream of the same length compared position by position. |
| `op` | The comparison: `Eq`, `Ne`, `Lt`, `Le`, `Gt` or `Ge`, from `pluss::table::ShelfBinaryCompareOp`. |

## Returns

A new `Stream` of true and false values with the length of the stream. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when an ordering comparison meets a number stream and a text stream, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

Every one of the six comparisons, chosen by a value: `Eq`, `Ne`, `Lt`, `Le`, `Gt` and `Ge`.

<!-- example: kindle/reference/stream/compare_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const std::vector<std::pair<std::string, pluss::table::ShelfBinaryCompareOp>> ops = {{"Eq", pluss::table::ShelfBinaryCompareOp::Eq}, {"Ne", pluss::table::ShelfBinaryCompareOp::Ne}, {"Lt", pluss::table::ShelfBinaryCompareOp::Lt}, {"Le", pluss::table::ShelfBinaryCompareOp::Le}, {"Gt", pluss::table::ShelfBinaryCompareOp::Gt}, {"Ge", pluss::table::ShelfBinaryCompareOp::Ge}};
  for (const auto& [name, op] : ops) {
    std::cout << name << ": " << data.compare(5.0, op).to_string() << "\n";
  }
  return 0;
}
```

Output

```text
Eq: 0  false
1  true
2  false
3  true
ptype: Series
Ne: 0  true
1  false
2  true
3  false
ptype: Series
Lt: 0  true
1  false
2  false
3  false
ptype: Series
Le: 0  true
1  true
2  false
3  true
ptype: Series
Gt: 0  false
1  false
2  true
3  false
ptype: Series
Ge: 0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 2

Two streams compare position by position.

<!-- example: kindle/reference/stream/compare_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Stream(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.compare(other, pluss::table::ShelfBinaryCompareOp::Ge).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 3

Text is compared as text, in dictionary order.

<!-- example: kindle/reference/stream/compare_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.compare("g", pluss::table::ShelfBinaryCompareOp::Lt).to_string() << "\n";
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

Choosing the operation at run time is what `compare` is for.

<!-- example: kindle/reference/stream/compare_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const bool want_strict = true;
  const auto op = want_strict ? pluss::table::ShelfBinaryCompareOp::Gt : pluss::table::ShelfBinaryCompareOp::Ge;
  std::cout << data.compare(5.0, op).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 5

An error: the two sizes must have the same length.

<!-- example: kindle/reference/stream/compare_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.compare(shorter, pluss::table::ShelfBinaryCompareOp::Lt).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
compare: Stream::compare: positional alignment requires identical lengths
```
<!-- /example -->

## See Also

- [`eq`](eq.md): equal
- [`ne`](ne.md): not equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`ge`](ge.md): greater than or equal
- [`between`](between.md): inside a range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clip.html">
    <span class="label">Previous</span>
    <span class="title">clip</span>
  </a>
  <a class="next-link" href="corr.html">
    <span class="label">Next</span>
    <span class="title">corr</span>
  </a>
</div>
