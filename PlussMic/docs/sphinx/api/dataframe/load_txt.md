<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cf2d815ed24b -->

# DataFrame::load_txt

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
static DataFrame load_txt(std::string_view filepath)
static DataFrame load_txt(std::string_view filepath, const pluss::loader::Config& config)
static DataFrame load_txt(std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries)
```

## What It Does

`DataFrame`'s static constructor for plain delimited text files that aren't
necessarily comma-separated — the same underlying parser and type-inference machinery
as [`load_csv()`](load_csv.md), read through a `Config`/`ConfigEntry` settings scribble
instead of `load_csv()`'s rich set of dedicated positional/typed overloads.

- `load_txt()` shares its type-inference engine with [`load_csv()`](load_csv.md) —
  numeric-looking columns become `Series`, everything else becomes `Note`, and empty
  cells become missing values, exactly as documented there.
- There is no dedicated `ReadTxtOptions` or positional overload the way
  [`load_csv()`](load_csv.md) has — the `Config`/`ConfigEntry` overloads are the only
  way to customize parsing.
- The corresponding writer, [`save_txt()`](save_txt.md), *does* default to a tab
  separator on the write side unless you override it — but `load_txt()`'s read side
  has no such default; specify `sep` explicitly to match whatever delimiter the file
  actually uses.

## Parameters

**filepath** (`std::string_view`)

Path to the text file to read.

**config** (`const pluss::loader::Config&`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`)

A reusable or inline settings scribble. Recognizes the same kind of keys `load_csv()`'s
`Config` overload does (`sep`, `header`, `ncases`, `case`, `usefeats`, and so on) —
`load_txt()` doesn't default to a different delimiter on the read side; pass
`{"sep", "\t"}` explicitly for tab-separated input, the same as you would for
[`load_csv()`](load_csv.md).

## Returns

`DataFrame`
    A new, fully typed frame, with the same numeric/text type inference behavior as
    [`load_csv()`](load_csv.md).

## Errors

Raises `pluss::Error` when the file does not exist or cannot be read as this format.

## Practical Examples

### Example 1

Load a tab-separated text file by naming the delimiter explicitly.

<!-- example: table/reference/dataframe/load_txt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.txt");
    file << "id\tcity\tunits\n";
    file << "101\tAccra\t2\n";
    file << "102\tTema\t1\n";
    file << "103\tKumasi\t4\n";
  }
  using namespace pluss::table;

  pluss::loader::Config config{{"sep", std::string("\t")}};
  auto orders = DataFrame::load_txt("orders.txt", config);
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    city    units
--------------------------
0    | 101   Accra   2    
1    | 102   Tema    1    
2    | 103   Kumasi  4    
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Cap the number of rows read with an inline config entry.

<!-- example: table/reference/dataframe/load_txt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.txt");
    file << "id\tcity\tunits\n101\tAccra\t2\n102\tTema\t1\n103\tKumasi\t4\n";
  }
  auto preview = DataFrame::load_txt("orders.txt", {
      {"sep", std::string("\t")},
      {"ncases", std::int64_t{2}},
  });
  std::cout << preview; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    city   units
-------------------------
0    | 101   Accra  2    
1    | 102   Tema   1    
-------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 3

An error: the file does not exist.

<!-- example: table/reference/dataframe/load_txt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto frame = DataFrame::load_txt("missing.txt");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
loader::read_txt_raw_batch: failed to open file 'missing.txt'
```
<!-- /example -->

## See Also

- [`DataFrame::load_csv`](load_csv.md): the fuller explanation of the shared parsing
  and type-inference behavior, plus the richer overload set (typed options,
  `case_col`, `usefeats`, `on_bad_lines`).
- [`DataFrame::save_txt`](save_txt.md): the write-side counterpart.
- [`DataFrame::load`](load.md): the format-switched entry point that can dispatch to
  `load_txt()` via `source_type = "txt"`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_parquet.html">
    <span class="label">Previous</span>
    <span class="title">load_parquet</span>
  </a>
  <a class="next-link" href="log.html">
    <span class="label">Next</span>
    <span class="title">log</span>
  </a>
</div>

