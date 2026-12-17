<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 187acd714ea9 -->

# Stream::tl

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamTimelineAccessor pluss::kindle::Stream::tl() const
```

## What It Does

Opens the calendar accessor: parts of a date, rounding, formatting and time zones, applied to each value.

## Parameters

None.

## Returns

A `pluss::kindle::StreamTimelineAccessor`.

## Errors

Raises `pluss::Error` when the values are not times.

## Practical Examples

### Example 1

Parts of each date.

<!-- example: kindle/reference/stream/tl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().year().to_string() << "\n";
  std::cout << data.tl().month().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025
1  2025
ptype: Series
0  1
1  6
ptype: Series
```
<!-- /example -->

### Example 2

Names and positions in the week.

<!-- example: kindle/reference/stream/tl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().weekday_name().to_string() << "\n";
  return 0;
}
```

Output

```text
0  Wednesday
1  Sunday
ptype: Note
```
<!-- /example -->

### Example 3

Test whether a date starts its month.

<!-- example: kindle/reference/stream/tl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().month_start().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: calendar operations need times.

<!-- example: kindle/reference/stream/tl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.tl().year().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Stream::tl: expected Timeline payload
```
<!-- /example -->

## See Also

- [`cast`](cast.md): read text as times
- [`ts`](ts.md): operations along a series

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="to_json.html">
    <span class="label">Next</span>
    <span class="title">to_json</span>
  </a>
</div>
