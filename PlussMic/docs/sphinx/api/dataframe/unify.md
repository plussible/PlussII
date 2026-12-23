<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b43ad493f0d4 -->

# DataFrame::unify

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::unify(std::string_view left_on, const DataFrame& right, std::string_view right_on = "", std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
DataFrame DataFrame::unify(pluss::RangeView<std::string_view> left_on, const DataFrame& right, pluss::RangeView<std::string_view> right_on = {}, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
template <typename LeftRange> DataFrame DataFrame::unify(const LeftRange& left_on, const DataFrame& right, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
template <typename LeftRange, typename RightRange> DataFrame DataFrame::unify(const LeftRange& left_on, const DataFrame& right, const RightRange& right_on, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
DataFrame DataFrame::unify(std::initializer_list<std::string_view> left_on, const DataFrame& right, std::initializer_list<std::string_view> right_on = {}, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
```

## What It Does

A relational, key-value join between this frame and `right` — matching rows by the
*values* in `left_on`/`right_on`, not by case label or row position. This is
distinct from [`combine()`](combine.md)/[`join()`](join.md)/[`align()`](align.md),
which all match rows by **case-label value**; `unify()` matches by an arbitrary key
feature (or several), the same shape as a SQL `JOIN` or a dataframe merge.

`right_on` defaults to reusing `left_on`'s names when left and right share the same
key column name(s); pass it explicitly when the two frames name their keys
differently.

- `unify()` matches rows by key **value**, never by case label or row position —
  this is the key distinction from [`combine()`](combine.md),
  [`join()`](join.md), and [`align()`](align.md).
- Repeated key values expand to every matching pair on the opposing side — a key
  that appears twice on the left and three times on the right produces six paired
  rows in the joined result (subject to `how`).
- `right_suffix` is only ever applied to right-hand, **non-key** feature names that
  collide with an existing left-hand name — the shared key column itself is never
  suffixed.
- The result's case labels are always a fresh default index, regardless of `how` —
  neither input frame's case labels carry through.

## Parameters

**left_on** / **right_on**

Key feature name(s) on this frame / on `right` used to match rows. `right_on`
defaults (empty) to reusing `left_on`'s names.

**right** (`const DataFrame&`)

The right-hand frame to join against.

**how** (`std::string_view`, default `"common"`)

The join mode. Matching is case-insensitive, and an empty string is treated the same
as `"common"`:

- `"common"` (aliases `"inner"`): keep only rows whose key values match on both
  sides.
- `"keep_left"` (aliases `"keep-left"`, `"left"`): keep every row from this frame,
  attaching a match from `right` where one exists (`NULL` on `right`'s columns
  otherwise).
- `"keep_right"` (aliases `"keep-right"`, `"right"`): the mirror image, keeping every
  row from `right`.
- `"unite"` (aliases `"outer"`/`"full"`): keep the union of keys from both sides.
- `"cross"`: the cartesian product of every row in both frames; `left_on`/`right_on`
  must both be empty for this mode.
- `"left_only"` (aliases `"left-only"`, `"left_anti"`): keep only this frame's rows
  whose key does **not** occur on the right — an anti-join.
- `"right_only"` (aliases `"right-only"`, `"right_anti"`): the mirror image anti-join,
  keeping only `right`'s unmatched rows.

Passing anything else throws with the message
`"DataFrame::unify: supported modes are 'common', 'keep_left', 'keep_right', 'unite', 'cross', 'left_only', and 'right_only'"`
(the canonical names only — the message itself doesn't list the shorthand aliases
above, even though they're all accepted).

**right_suffix** (`std::string`, default `"_right"`)

Suffix appended to a right-hand, non-key feature name that would otherwise collide
with an existing left-hand feature name.

**validate** (`std::string_view`, default `"many_to_many"`)

An optional key-cardinality check: `"many_to_many"` (no constraint, the default),
`"one_to_one"` (each key must appear at most once on both sides), `"one_to_many"`
(unique on the left, duplicates allowed on the right), or `"many_to_one"` (the
mirror image). A violated constraint throws.

## Returns

`DataFrame`
    The joined frame, following the requested `how` and `validate` rules. Case
    labels are not preserved from either input — the result gets a fresh default
    case index.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default `how = "common"` (inner join): only keys present on **both** sides survive.

<!-- example: table/reference/dataframe/unify_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto common = customers.unify("id", orders);
  std::cout << common; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 2     Bola  100   
1    | 3     Chen  200   
-------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

`how = "keep_left"`: every `customers` row survives; unmatched cells from `orders` become `NULL`.

<!-- example: table/reference/dataframe/unify_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto keep_left = customers.unify("id", orders, "id", "keep_left");
  std::cout << keep_left; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 1     Ada   NULL  
1    | 2     Bola  100   
2    | 3     Chen  200   
-------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

`how = "keep_right"`: every `orders` row survives instead; unmatched cells from `customers` become `NULL`.

<!-- example: table/reference/dataframe/unify_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto keep_right = customers.unify("id", orders, "id", "keep_right");
  std::cout << keep_right; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 2     Bola  100   
1    | 3     Chen  200   
2    | 4     NULL  300   
-------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

`how = "unite"`: every key from **either** side survives — the union.

<!-- example: table/reference/dataframe/unify_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto united = customers.unify("id", orders, "id", "unite");
  std::cout << united; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 1     Ada   NULL  
1    | 2     Bola  100   
2    | 3     Chen  200   
3    | 4     NULL  300   
-------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 5

`how = "left_only"`: an anti-join — keep only `customers` rows with **no** match in `orders`.

<!-- example: table/reference/dataframe/unify_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto left_only = customers.unify("id", orders, "id", "left_only");
  std::cout << left_only; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 1     Ada   NULL  
-------------------------
[1 cs x 3 feat]
```
<!-- /example -->

### Example 6

`how = "right_only"`: the mirror-image anti-join — `orders` rows with no match in `customers`.

<!-- example: table/reference/dataframe/unify_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto right_only = customers.unify("id", orders, "id", "right_only");
  std::cout << right_only; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    name  amount
-------------------------
0    | 4     NULL  300   
-------------------------
[1 cs x 3 feat]
```
<!-- /example -->

### Example 7

`how = "cross"`: the cartesian product of every row in both frames. `left_on`/`right_on` must both be empty for this mode — there is no key to match on, every row pairs with every row.

<!-- example: table/reference/dataframe/unify_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small_customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola"}))},
  });
  auto small_orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0}))},
  });

  auto crossed = small_customers.unify({}, small_orders, {}, "cross");
  std::cout << crossed; std::cout << "\n";
  return 0;
}
```

Output

```text
===================================
     | id    name  id_right  amount
-----------------------------------
0    | 1     Ada   2         100   
1    | 1     Ada   3         200   
2    | 2     Bola  2         100   
3    | 2     Bola  3         200   
-----------------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 8

`right_suffix` applies to **any** colliding non-key column name, not just `"cross"`'s unkeyed columns — here both frames happen to have their own `"name"` feature.

<!-- example: table/reference/dataframe/unify_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto common = customers.unify("id", orders);
  auto orders_with_names = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"name",   Shelf(pluss::make_note({"Ba", "Ch", "Da"}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });

  auto default_suffix = customers.unify("id", orders_with_names);
  std::cout << default_suffix; std::cout << "\n";

  auto custom_suffix = customers.unify("id", orders_with_names, "id", "common", "_o");
  std::cout << custom_suffix; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================================
     | id    name  name_right  amount
-------------------------------------
0    | 2     Bola  Ba          100   
1    | 3     Chen  Ch          200   
-------------------------------------
[2 cs x 4 feat]
=================================
     | id    name  name_o  amount
---------------------------------
0    | 2     Bola  Ba      100   
1    | 3     Chen  Ch      200   
---------------------------------
[2 cs x 4 feat]
```
<!-- /example -->

### Example 9

`validate = "one_to_one"` throws when either side has a repeated key — here `customers` has `id = 2` twice.

<!-- example: table/reference/dataframe/unify_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  auto common = customers.unify("id", orders);
  auto dup_customers = DataFrame({
      {"id",   Shelf(pluss::make_series({2.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });

  try {
    auto bad = dup_customers.unify("id", orders, "id", "common", "_right", "one_to_one");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::unify: validate='one_to_one' requires unique left keys
```
<!-- /example -->

### Example 10

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/unify_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.unify("nope", other);
    std::cout << "unify: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::unify: left key feature not found 'nope'
```
<!-- /example -->

### Example 11

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/unify_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto customers = DataFrame({
      {"id",   Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"name", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  auto orders = DataFrame({
      {"id",     Shelf(pluss::make_series({2.0, 3.0, 4.0}))},
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 300.0}))},
  });
  DataFrame bad;
  try {
    auto common = bad.unify("id", orders);
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unify: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::combine`](combine.md), [`DataFrame::join`](join.md),
  [`DataFrame::update`](update.md): the case-label-matched family of merges, a
  different alignment model from this key-value join.
- [`DataFrame::align`](align.md): the lower-level case-label alignment primitive
  those methods build on.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="unsqueeze.html">
    <span class="label">Next</span>
    <span class="title">unsqueeze</span>
  </a>
</div>

