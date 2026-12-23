<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c89741a9d4a3 -->

# Stream::sort

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Gives the values in order: numbers by size, text in dictionary order. `arrange` does the same.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (the default) puts the smallest first. |
| `nulls_last` | True (the default) puts missing values at the end, false at the start. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Ascending by default.

<!-- example: kindle/reference/stream/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sort().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  3
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Descending, here for text.

<!-- example: kindle/reference/stream/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.sort(false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  pear
1  kiwi
2  fig
3  fig
4  apple
ptype: Note
```
<!-- /example -->

### Example 3

Missing values go last by default; `false` as the second argument puts them first.

<!-- example: kindle/reference/stream/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.sort().to_string() << "\n";
  std::cout << data.sort(true, false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  4
3  NULL
4  NULL
ptype: Series
0  NULL
1  NULL
2  1
3  3
4  4
ptype: Series
```
<!-- /example -->

### Example 4

Labels move with their values.

<!-- example: kindle/reference/stream/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.sort().to_string() << "\n";
  return 0;
}
```

Output

```text
tue  1
mon  3
wed  4
ptype: Series
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/sort_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.sort().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`arrange`](arrange.md): the same ordering
- [`rank`](rank.md): each value's place in the order
- [`top`](top.md): the largest values
- [`bottom`](bottom.md): the smallest values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="stamp.html">
    <span class="label">Next</span>
    <span class="title">stamp</span>
  </a>
</div>
