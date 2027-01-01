# Concepts

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

These are the ideas the other pages rely on. Each is short, and the other pages link here.

## Column kinds

Every column has one kind, and the kind decides what you can do with it. The data quality view shows the kind of each column.

| Kind | Holds | Typical use |
|---|---|---|
| Series | Numbers | Values to add up, average, plot on an axis |
| Note | Text | Categories, names, labels |
| Timeline | Dates and times | Ordering, ranges, date parts |
| Duration | Lengths of time | Elapsed time |

A picker that needs numbers lists only Series and Duration columns. When a column holds numbers as text, the data quality view suggests converting it.

## Missing values

The editor separates three things that a table can hold in place of a number.

| Value | Meaning | Where it shows |
|---|---|---|
| null | There is no value | A red, italic `null` in the grid, a dash on a page |
| NaN | The value is not a number, for example zero divided by zero | `NaN` |
| Infinity | The value is too large to represent | `∞` or `−∞` |

They are counted separately in the data quality view, and the Clean command treats them separately. Removing nulls does not remove NaN.

## Steps

Each command you apply is a step. The view is the loaded table with the steps applied in order. A step records what you chose, not the rows it produced, so changing, moving or removing an earlier step recomputes the later ones. This is why the loaded table stays as you loaded it, and why undo can return to any earlier state.

## Families of plots

The family of a plot says what it draws, and the [plots page](editor-plots.md) lists the families. A **discrete** plot has one value for each category. A **continuous** plot draws numeric pairs. A **mixed** plot shows the spread of values within each category. A **distribution** plot shows how one column's values are spread.
