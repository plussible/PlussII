<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cc1aa1135957 -->

# Shelf::transform

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::transform(const std::function<ShelfValue(const ShelfValue&)>& fn) const
Shelf Shelf::transform(
    const std::function<Shelf(const Shelf&)>& fn,
    ResultShape shape = ResultShape::Preserve) const
```

## What It Does

`transform()` is the common entry point for two different callback granularities. The
callback type determines whether the operation visits individual values or receives the
entire shelf:

- A callback taking `const ShelfValue&` runs once for each valid row. This overload has
  the same contract as [`map()`](map.md): invalid rows bypass the callback, every callback
  result must contain one value, and all returned values must have the same payload kind.
- A callback taking `const Shelf&` runs exactly once with the complete shelf. This
  overload has the same contract as [`fold()`](fold.md), except that `transform()` defaults
  `shape` to `ResultShape::Preserve`. A whole-shelf transform is therefore expected to
  retain the input row count unless the caller explicitly requests reduction or an
  unconstrained result.

```{important} The whole-shelf default is Preserve, not Reduce
`fold(shelf_fn)` defaults to `ResultShape::Reduce`, but `transform(shelf_fn)` defaults to
`ResultShape::Preserve`. The implementations share the same validation kernel; only their
public defaults differ. Write `transform(fn, ResultShape::Reduce)` when a transform should
produce one row. Omitting the policy while returning one row from a longer input is an
error rather than an implicit reduction.
```

This distinction keeps ordinary transformations safe: a callback cannot accidentally
remove or add rows while its result is about to be assigned back into a frame. Use
`ResultShape::Infer` or `ResultShape::Expand` when a deliberately shape-changing callback
needs no row-count constraint. Those two policies currently perform the same validation
(none), but communicate different intent at the call site.

- `transform(value_fn)` delegates to `map(value_fn)`. `transform(shelf_fn, shape)`
  delegates to `fold(shelf_fn, shape)`, but supplies `Preserve` when the caller omits
  `shape`; calling `fold(shelf_fn)` directly instead supplies `Reduce`.
- Overload selection is compile-time and depends on the callback signature, not a runtime
  mode.
- [`Shelf::flow`](flow.md) is a related whole-shelf transform but is **not** one of
  `transform()`'s targets. It accepts any returned size without asking the caller to state
  a shape policy.

## Parameters

**fn**

Either a per-value callback with the form `ShelfValue(const ShelfValue&)`, or a
whole-shelf callback with the form `Shelf(const Shelf&)`. State the lambda parameter
type explicitly when both forms could be inferred through a generic lambda; it makes
overload selection unambiguous and records the intended granularity.

**shape** (`ResultShape`, default `Preserve`, whole-shelf overload only)

Validates the row count returned by the callback. `Preserve` requires the input row
count; `Reduce` requires exactly one row; `Infer` and `Expand` accept any row count.

## Returns

`Shelf`
    A newly produced shelf. The value callback assembles one output lane per input lane;
    the whole-shelf callback returns its shelf after the requested shape check. Neither
    overload mutates the receiver.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A `ShelfValue` callback selects the per-value overload. Each valid value is doubled independently and the four results are assembled in their original order.

<!-- example: table/reference/shelf/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));

  auto out = scores.transform([](const ShelfValue& v) {
    return ShelfValue(v.shelf() * 2.0);
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  40
2  60
3  80
ptype: Series
```
<!-- /example -->

### Example 2

A `Shelf` callback selects the whole-shelf overload. Omitting `shape` applies the `Preserve` default, so this four-row result is accepted.

<!-- example: table/reference/shelf/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.transform([](const Shelf& t) {
    return t + 0.5;
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10.5
1  20.5
2  30.5
3  40.5
ptype: Series
```
<!-- /example -->

### Example 3

Reduction is explicit. `ResultShape::Reduce` accepts the one-row total that the default `Preserve` policy would reject.

<!-- example: table/reference/shelf/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.transform([](const Shelf& t) {
    return Shelf(pluss::make_series({t.sum().to_dbl()}));
  }, ResultShape::Reduce);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  100
ptype: Series
```
<!-- /example -->

### Example 4

`Infer` and `Expand` both permit deliberate row-count changes. The names carry intent even though the current validator imposes no size rule for either policy.

<!-- example: table/reference/shelf/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto inferred = scores.transform([](const Shelf&) {
    return Shelf(pluss::make_series({7.0, 8.0}));
  }, ResultShape::Infer);

  auto expanded = scores.transform([](const Shelf&) {
    return Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  }, ResultShape::Expand);

  std::cout << inferred << "\n\n" << expanded;
  return 0;
}
```

Output

```text
0  7
1  8
ptype: Series


0  1
1  2
2  3
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 5

Returning a reduction while relying on the default policy fails. The callback runs once and creates a valid one-row `Shelf`; the error is specifically that one row does not preserve the four-row input shape.

<!-- example: table/reference/shelf/transform_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  try {
    auto out = scores.transform([](const Shelf& t) {
      return Shelf(pluss::make_series({t.sum().to_dbl()}));
    });
  } catch (const pluss::Error& e) {
    std::string message(e.message());
    std::cout << message.substr(0, message.find('\n'));
  }
  return 0;
}
```

Output

```text
Shelf::fold: Preserve requires input length
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/transform_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out = bad.transform([](const Shelf& t) {
      return t + 0.5;
    });
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Shelf::add(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::map`](map.md): what the `ShelfValue`-callback overload forwards to — row-by-row
  transformation.
- [`Shelf::fold`](fold.md): what the `Shelf`-callback overload forwards to — whole-shelf
  transformation with a size check.
- [`Shelf::flow`](flow.md): whole-shelf transformation with no size check at all, not
  reachable through `transform()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="truediv.html">
    <span class="label">Next</span>
    <span class="title">truediv</span>
  </a>
</div>

