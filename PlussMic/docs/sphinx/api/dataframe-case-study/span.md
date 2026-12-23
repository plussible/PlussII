<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 20f722b4ffdf -->

# DataFrameCaseStudyAccessor::span

[Back to DataFrameCaseStudyAccessor API Reference](../../dataframe_case_study_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCaseStudyAccessor::span(std::string_view start, std::string_view stop) const
DataFrame DataFrameCaseStudyAccessor::span(std::int64_t start, std::int64_t stop) const
DataFrame DataFrameCaseStudyAccessor::span(double start, double stop) const
DataFrame DataFrameCaseStudyAccessor::span(const Shelf& start, const Shelf& stop) const
```

## What It Does

Selects an inclusive interval on the current case-label axis. The first occurrence of
`start` opens the interval; the last occurrence of `stop` closes it. Every physical
row between those two positions is retained, whether or not its own label equals an
endpoint. This makes `span()` a boundary lookup followed by contiguous row selection,
not a lexical or numeric comparison between labels.

Duplicate endpoint labels are intentionally significant. A repeated start begins at
its first occurrence, while a repeated stop extends through its last occurrence. If
the stop lies before the start, the result is an empty frame. If either endpoint is
absent, the call fails rather than guessing an insertion position.

The numeric overloads format keys exactly as public numeric case labels are rendered.
The `Shelf` overload accepts one scalar value per endpoint and is useful when bounds
already come from table operations; each endpoint Shelf must be defined, strictly 1D,
and contain exactly one value.

- `span()` is a boundary lookup followed by contiguous row selection, not a lexical or
  numeric comparison — rows between the endpoints are retained regardless of their own
  label, and label ordering in the source frame (not sorted order) determines which
  physical rows fall "between" the endpoints.
- A reversed interval returns a valid, empty frame; an absent endpoint throws instead
  of guessing an insertion position — the two failure modes are deliberately
  different.
- `pluss::make_note("X")` (a single string argument, no braces) constructs a scalar
  (0D) Note. The `Shelf` overload's endpoints require a strictly 1D payload, so use
  `pluss::make_note({"X"})` instead — a one-element initializer list — when building a
  `Shelf` endpoint directly.

## Parameters

**start** / **stop** (`std::string_view` / `std::int64_t` / `double` / `const Shelf&`)

The inclusive interval endpoints, in the case axis's own key representation. The
`Shelf` overload requires each argument to be a defined, 1D, single-element
shelf (`pluss::make_note({"X"})`, not the scalar `pluss::make_note("X")` — the
latter constructs a 0D payload that `Shelf`'s own constructor rejects).

## Returns

`DataFrame`
    A new frame containing every case from the first `start` through the last `stop`,
    inclusive. A reversed interval (`stop` before `start`) yields a valid, empty frame
    with the original feature schema rather than throwing.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain label interval; both endpoints are included.

<!-- example: table/reference/dataframe_case_study/span_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));

  auto window = frame.case_study().span("B", "C");
  std::cout << window; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | v   
-----------
B    | 2   
B    | 3   
C    | 4   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The stop endpoint is inclusive, and duplicate starts widen the interval from the first matching row — `"B"` to `"B"` keeps both `B` rows, not zero.

<!-- example: table/reference/dataframe_case_study/span_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  auto all_b = frame.case_study().span("B", "B");
  std::cout << all_b; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | v   
-----------
B    | 2   
B    | 3   
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

Numeric labels can be passed without first converting them to strings.

<!-- example: table/reference/dataframe_case_study/span_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbered = DataFrame({{"v", Shelf(pluss::make_series({4, 9, 16, 25}))}})
      .labels().set(Shelf(pluss::make_series({10, 20, 30, 40})));
  auto numeric = numbered.case_study().span(20, 30);
  std::cout << numeric; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | v   
-----------
20   | 9   
30   | 16  
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Scalar Shelves let computed bounds flow into the selection without leaving the PlussMic value system. Each endpoint must be a strictly 1D, single-element Note — constructed with a one-element initializer list, not the bare-scalar overload.

<!-- example: table/reference/dataframe_case_study/span_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  Shelf begin(pluss::make_note({"A"}));
  Shelf end(pluss::make_note({"C"}));
  auto computed = frame.case_study().span(begin, end).features({"v"});
  std::cout << computed; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | v   
-----------
A    | 1   
B    | 2   
B    | 3   
C    | 4   
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 5

A reversed interval is valid and empty.

<!-- example: table/reference/dataframe_case_study/span_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  auto reversed = frame.case_study().span("D", "A");
  std::cout << "ncases=" << reversed.ncases() << "\n";
  return 0;
}
```

Output

```text
ncases=0
```
<!-- /example -->

### Example 6

An unknown endpoint is not valid — both boundary labels must exist.

<!-- example: table/reference/dataframe_case_study/span_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  try {
    (void)frame.case_study().span("A", "missing");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::case_study: case label not found 'missing'
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_case_study/span_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({1, 2, 3, 4, 5}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "C", "D"})));
  DataFrame bad;
  try {
    auto window = bad.case_study().span("B", "C");
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
span: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameCaseStudyAccessor::slice`](slice.md): the positional, half-open
  counterpart to this label-oriented, inclusive interval.
- [`DataFrameCaseStudyAccessor::labels`](labels.md): exact label matches instead of an
  interval between two endpoints.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html"><span class="label">Previous</span><span class="title">slice</span></a>
  <a class="next-link" href="take.html"><span class="label">Next</span><span class="title">take</span></a>
</div>

