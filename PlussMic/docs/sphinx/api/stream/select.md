<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ec8c7f7a89b -->

# Stream::select

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
static pluss::kindle::Stream pluss::kindle::Stream::select(pluss::RangeView<pluss::table::Shelf> conditions, pluss::RangeView<pluss::kindle::Stream> choices, const pluss::kindle::Stream& default_value)
static pluss::kindle::Stream pluss::kindle::Stream::select(std::initializer_list<pluss::table::Shelf> conditions, std::initializer_list<pluss::kindle::Stream> choices, const pluss::kindle::Stream& default_value)
```

## What It Does

Builds a result position by position from several choices: at each position the choice belonging to the first true condition is taken. It is called on the class, not on a value.

## Parameters

| Parameter | Meaning |
|---|---|
| `conditions` | One column of true and false for each choice. |
| `choices` | One `Stream` for each condition. |
| `default_value` | Used where no condition is true. |

## Returns

A new `Stream`.

## Errors

Raises `pluss::Error` when there is no choice, when the numbers of conditions and choices differ, when lengths differ, and when a value was declared without one.

## Practical Examples

### Example 1

The first true condition picks the choice; where none is true the default is used.

<!-- example: kindle/reference/stream/select_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Stream(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Stream(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Stream(pluss::make_note({"mid", "mid", "mid", "mid"}));
  std::cout << Stream::select({low, high}, {small, large}, other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  small
1  mid
2  mid
3  large
ptype: Note
```
<!-- /example -->

### Example 2

The lists can also be vectors.

<!-- example: kindle/reference/stream/select_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <vector>

using pluss::kindle::Stream;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Stream(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Stream(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Stream(pluss::make_note({"mid", "mid", "mid", "mid"}));
  const std::vector<pluss::table::Shelf> conditions{low, high};
  const std::vector<Stream> choices{small, large};
  std::cout << Stream::select(conditions, choices, other).to_string() << "\n";
  return 0;
}
```

Output

```text
0  small
1  mid
2  mid
3  large
ptype: Note
```
<!-- /example -->

### Example 3

Where two conditions are true, the first wins.

<!-- example: kindle/reference/stream/select_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto yes = pluss::table::Shelf(pluss::make_series({true, true}));
  const auto a = Stream(pluss::make_series({1.0, 2.0}));
  const auto b = Stream(pluss::make_series({10.0, 20.0}));
  std::cout << Stream::select({yes, yes}, {a, b}, b).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: each condition needs a choice.

<!-- example: kindle/reference/stream/select_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto low = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto high = pluss::table::Shelf(pluss::make_series({false, false, false, true}));
  const auto small = Stream(pluss::make_note({"small", "small", "small", "small"}));
  const auto large = Stream(pluss::make_note({"large", "large", "large", "large"}));
  const auto other = Stream(pluss::make_note({"mid", "mid", "mid", "mid"}));
  try {
    std::cout << Stream::select({low, high}, {small}, other).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
select: Stream::select: condition/choice count mismatch
```
<!-- /example -->

## See Also

- [`put`](put.md): replace values where one mask is true
- [`filter`](filter.md): keep positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="se.html">
    <span class="label">Previous</span>
    <span class="title">se</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>
