<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c2304fe864aa -->

# StreamTimeSeriesAccessor::calendar

[Back to StreamTimeSeriesAccessor API Reference](../../stream_ts_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::StreamTimeSeriesAccessor::calendar(const pluss::kindle::Stream& axis) const
```

## What It Does

Reads the calendar parts of a time axis into keys of a catalog: year, month, day, hour and the name of the weekday, one entry for each time of the axis. The values of the stream itself are not read, so any kind of stream can be used; only `axis` matters.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | A stream of times. Its entries become the entries of the result, and its formatted times label them. |

## Returns

A `Catalog` with the keys `axis_year`, `axis_month`, `axis_day`, `axis_hour` and `axis_weekday`, one entry for each time of `axis`.

## Errors

Raises `pluss::Error` when `axis` is not a stream of times, and when either stream was declared without a value.

## Practical Examples

### Example 1

The calendar parts of three times.

<!-- example: kindle/reference/stream_ts/calendar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto axis = Stream(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z", "2025-01-01T12:00:00Z"}));
  std::cout << axis.ts().calendar(axis) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=5
keys: [axis_year, axis_month, axis_day, axis_hour, axis_weekday]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
axis_year                | Series       | Series[int32]    | 3       | [2024, 2024, 2025]                               
axis_month               | Series       | Series[int32]    | 3       | [3, 12, 1]                                       
axis_day                 | Series       | Series[int32]    | 3       | [14, 25, 1]                                      
axis_hour                | Series       | Series[int32]    | 3       | [9, 0, 12]                                       
axis_weekday             | Note         | Note             | 3       | [Thursday, Wednesday, Wednesday]                 
========================================================================================================================
```
<!-- /example -->

### Example 2

The stream that is asked does not have to hold numbers; only the axis counts.

<!-- example: kindle/reference/stream_ts/calendar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"a", "b", "c"}));
  const auto axis = Stream(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z", "2025-01-01T12:00:00Z"}));
  std::cout << words.ts().calendar(axis) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=5
keys: [axis_year, axis_month, axis_day, axis_hour, axis_weekday]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
axis_year                | Series       | Series[int32]    | 3       | [2024, 2024, 2025]                               
axis_month               | Series       | Series[int32]    | 3       | [3, 12, 1]                                       
axis_day                 | Series       | Series[int32]    | 3       | [14, 25, 1]                                      
axis_hour                | Series       | Series[int32]    | 3       | [9, 0, 12]                                       
axis_weekday             | Note         | Note             | 3       | [Thursday, Wednesday, Wednesday]                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A leap day and the end of a year.

<!-- example: kindle/reference/stream_ts/calendar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto axis = Stream(pluss::make_timeline({"2024-02-29T23:59:59Z", "2023-12-31T00:00:00Z"}));
  std::cout << axis.ts().calendar(axis) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=5
keys: [axis_year, axis_month, axis_day, axis_hour, axis_weekday]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
axis_year                | Series       | Series[int32]    | 2       | [2024, 2023]                                     
axis_month               | Series       | Series[int32]    | 2       | [2, 12]                                          
axis_day                 | Series       | Series[int32]    | 2       | [29, 31]                                         
axis_hour                | Series       | Series[int32]    | 2       | [23, 0]                                          
axis_weekday             | Note         | Note             | 2       | [Thursday, Sunday]                               
========================================================================================================================
```
<!-- /example -->

### Example 4

An axis that is not made of times raises.

<!-- example: kindle/reference/stream_ts/calendar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.ts().calendar(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "calendar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
calendar: TimeSeriesAccessor::calendar: axis must be Timeline
```
<!-- /example -->

### Example 5

A stream declared without a value raises.

<!-- example: kindle/reference/stream_ts/calendar_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  const auto axis = Stream(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z", "2025-01-01T12:00:00Z"}));
  try {
    std::cout << data.ts().calendar(axis) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "calendar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
calendar: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Stream::ts`](../stream/ts.md): the entry that gives this accessor.
- [`StreamTimeSeriesAccessor::lag_block`](lag_block.md): several lags at once.
- [`DataFrameTsAccessor::calendar`](../dataframe-ts/calendar.md): the same for a frame.
