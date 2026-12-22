<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d53377578d92 -->

# AxelTimelineAccessor::month_end

[Back to AxelTimelineAccessor API Reference](../../axel_timeline_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelTimelineAccessor::month_end() const
```

## What It Does

Flags the timestamps that fall on the last day of their month.

## Parameters

None.

## Returns

An `Axel` of true and false.

## Errors

Raises `pluss::Error` when a track of the axel is not a timeline, and when the axel was declared without a value.

## Practical Examples

### Example 1

Apply it to two dates.

<!-- example: scribble/reference/axel_timeline/month_end_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Series | 2      | [true, true]
========================================================================================================================
```
<!-- /example -->

### Example 2

A leap February ends on the 29th.

<!-- example: scribble/reference/axel_timeline/month_end_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-02-29T00:00:00Z", "2023-02-28T00:00:00Z", "2023-02-27T00:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Series | 3      | [true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing timestamp gives a missing result.

<!-- example: scribble/reference/axel_timeline/month_end_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}), pluss::make_series({true, false}))}}),
      Registry({{"when", Slot(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  std::cout << data.tl().month_end().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Series | 2      | [true, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a track that is not a timeline.

<!-- example: scribble/reference/axel_timeline/month_end_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}, {"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  try {
    std::cout << data.tl().month_end().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "month_end: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
month_end: Axel::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_timeline/month_end_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().month_end().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "month_end: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
month_end: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnat`](isnat.md): a neighbour
- [`valid`](valid.md): a neighbour
- [`year`](year.md): a neighbour
- [`month`](month.md): a neighbour
- [`day`](day.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="month.html">
    <span class="label">Previous</span>
    <span class="title">month</span>
  </a>
  <a class="next-link" href="month_name.html">
    <span class="label">Next</span>
    <span class="title">month_name</span>
  </a>
</div>
