<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 479f9bb84868 -->

# ContingencyTable::to_array

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
pluss::Series ContingencyTable::to_array() const
```

## What It Does

Returns the retained contingency tensor as an N-dimensional `pluss::Series`.

Use this when you want the actual dense N-dimensional payload rather than a 2D
rendered `DataFrame`.

- The array axis order is exactly `dims()`.
- `freq()` returns integral count tensors; `share()` and `condition(...)` return
  floating-point tensors.
- `to_array()` exports the current retained object exactly as it stands after any
  slicing or marginalization.

## Parameters

`None`

## Returns

`pluss::Series`
    The dense retained tensor in current value space.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Inspect the dense count tensor's rank, shape, and flattened cell values.

<!-- example: table/reference/dataframe_contingency/to_array_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  auto array = df.contingency("city", "channel")
                 .to_array()
                 .to(pluss::codem::Platform::CPU)
                 .contiguous();
  std::cout << array.dim() << "\n";
  std::cout << array.sizes()[0] << " " << array.sizes()[1] << "\n";

  const auto* raw = reinterpret_cast<const std::int64_t*>(array.raw_data());
  for (std::int64_t i = 0; i < array.numel(); ++i) {
    std::cout << raw[i] << " ";
  }
  std::cout << "\n";
  return 0;
}
```

Output

```text
2
2 2
1 1 1 2 
```
<!-- /example -->

### Example 2

`to_array()` respects the current value interpretation, so shares come back as floating-point tensors.

<!-- example: table/reference/dataframe_contingency/to_array_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  auto array = df.contingency("city", "channel")
                 .share()
                 .to_array()
                 .to(pluss::codem::Platform::CPU)
                 .contiguous();

  const auto* raw = reinterpret_cast<const double*>(array.raw_data());
  for (std::int64_t i = 0; i < array.numel(); ++i) {
    std::cout << raw[i] << " ";
  }
  std::cout << "\n";
  return 0;
}
```

Output

```text
0.2 0.2 0.2 0.4 
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_contingency/to_array_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  DataFrame bad;
  try {
    auto array = bad.contingency("city", "channel")
                   .to_array()
                   .to(pluss::codem::Platform::CPU)
                   .contiguous();
  } catch (const pluss::Error& e) {
    std::cout << "to_array: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_array: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also




