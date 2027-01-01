# pluss new

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss new` makes a folder holding a small, working project: a program, its `plussmap.toml`, and files for those who build
with CMake or open the folder in an editor that reads them.

## Usage

```text
pluss new name
```

The name uses letters, digits, `_` and `-`. The folder must not exist, or must be empty. In the build files a `-` in the
name becomes `_`.

| File | What it is |
|---|---|
| `main.cpp` | a program that reads a built-in dataset |
| `plussmap.toml` | the project, as `pluss` reads it |
| `CMakeLists.txt`, `CMakePresets.json` | the same program for CMake, pointing at this download |
| `.vscode/c_cpp_properties.json` | points VS Code's IntelliSense at `plussmap.commands.json`, the list of how each file is compiled that every build writes beside `plussmap.toml` |
| `README.md`, `.gitignore` | the usual two |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | the project was created |
| `1` | the folder is not empty |
| `2` | the name is missing or not allowed |

## Examples

### Example 1: a new project, ready to run

```bash
pluss new orders
```

```text
created ~/new1/orders

  cd orders
  pluss run --project
```

```bash
ls -A orders
```

```text
.gitignore
.vscode
CMakeLists.txt
CMakePresets.json
README.md
main.cpp
plussmap.toml
```

```bash
cat orders/plussmap.toml
```

```text
[project]
name = "orders"

[target.orders]
sources = ["main.cpp"]
deps = ["pluss"]
```

```bash
cd orders && pluss run --project
```

```text
=================================================
     | city      month    units  revenue  returns
-------------------------------------------------
0    | Accra     2024-01  116    27.84    3
1    | Tema      2024-01  90     19.8     2
2    | Kumasi    2024-01  144    33.84    4
3    | Takoradi  2024-01  80     17.6     1
4    | Accra     2024-02  116    27.84    0
5    | Tema      2024-02  100    22       2
-------------------------------------------------
[6 cs x 5 feat]
=============================================
      | units        revenue      returns
---------------------------------------------
count | 24           24           24
mean  | 120.875      27.82666667  2.041666667
std   | 28.45333709  7.328680803  1.267629306
min   | 80           17.6         0
25%   | 97.25        21.395       1
50%   | 117.5        27.23        2
75%   | 141.25       33.315       3
max   | 177          41.6         4
---------------------------------------------
[8 cs x 3 feat]
```

### Example 2: growing it

Add a header and its source, list the source in `plussmap.toml`, and use it.

```bash
pluss new tax-tool
```

```text
created ~/new2/tax-tool

  cd tax-tool
  pluss run --project
```

With `tax.h`, `tax.cpp` and a `main.cpp` that prints `tax_on(80)` added, and `sources = ["main.cpp", "tax.cpp"]` in
`plussmap.toml`:

```bash
cd tax-tool && cat plussmap.toml
```

```text
[project]
name = "tax_tool"

[target.tax_tool]
sources = ["main.cpp", "tax.cpp"]
deps = ["pluss"]
```

```bash
cd tax-tool && pluss run --project
```

```text
===================
     | amount  tax
-------------------
0    | 80      12
1    | 250     37.5
2    | 19      2.85
-------------------
[3 cs x 2 feat]
```

### Example 3: names that are refused

```bash
pluss new "my project"
```

```text
pluss new: give one project name made of letters, digits, '_' and '-', for example: pluss new myproject
```

The command ends with exit code 2.

```bash
pluss new orders
```

```text
created ~/new3/orders

  cd orders
  pluss run --project
```

```bash
pluss new orders
```

```text
pluss new: '~/new3/orders' already exists and is not empty
```

The command ends with exit code 1.

## See also

[`pluss init`](cli-init.md) · [`plussmap.toml`](cli-project-file.md)
