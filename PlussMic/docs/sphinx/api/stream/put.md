<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 68ca5c8b2417 -->

# Stream::put

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::put(const pluss::table::Shelf& bool_mask, const pluss::kindle::Stream& value) const
pluss::kindle::Stream pluss::kindle::Stream::put(const pluss::table::Shelf& bool_mask, double value) const
pluss::kindle::Stream pluss::kindle::Stream::put(const pluss::table::Shelf& bool_mask, std::string_view value) const
pluss::kindle::Stream pluss::kindle::Stream::put(const pluss::table::Shelf& bool_mask, pluss::null_t value) const
```

## What It Does

Gives a copy with the positions chosen by the mask replaced.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | A column of true and false with one entry per position. |
| `value` | The replacement: a number, a text value, `pluss::null`, or a stream of the same length. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the mask or a replacement stream has another length, and when a value was declared without one.

## Practical Examples

### Example 1

A number written where the mask is true.

<!-- example: kindle/reference/stream/put_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, 0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  0
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Values taken from another stream, position by position.

<!-- example: kindle/reference/stream/put_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  const auto other = Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  std::cout << data.put(mask, other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  10
1  1
2  30
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 3

A text value written into text.

<!-- example: kindle/reference/stream/put_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, "lime").to_string() << "\n";
  return 0;
}
```

Output

```text
0  lime
1  apple
2  lime
3  fig
4  kiwi
ptype: Note
```
<!-- /example -->

### Example 4

`pluss::null` marks the chosen positions missing.

<!-- example: kindle/reference/stream/put_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true, false, true, false, false}));
  std::cout << data.put(mask, pluss::series::null).to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  1
2  NULL
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 5

An error: the mask needs one entry for each position.

<!-- example: kindle/reference/stream/put_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto mask = pluss::table::Shelf(pluss::make_series({true}));
  try {
    std::cout << data.put(mask, 0.0).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  0
1  0
2  0
3  0
4  0
ptype: Series
```
<!-- /example -->

## See Also

- [`filter`](filter.md): keep the positions of a mask
- [`select`](select.md): choose among several
- [`fillnull`](fillnull.md): replace missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ptype.html">
    <span class="label">Previous</span>
    <span class="title">ptype</span>
  </a>
  <a class="next-link" href="radd.html">
    <span class="label">Next</span>
    <span class="title">radd</span>
  </a>
</div>
