# The sample data

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

The pictures and steps in this guide use one small table of orders, so that every result can be checked by hand. You can download it, load it as the guide does, and follow every step with the same numbers.

[Download bi_orders.csv](assets/bi_orders.csv)

## What is in it

The table has 37 rows and five columns.

| Column | Kind | What it holds |
|---|---|---|
| `date` | Timeline | The order date: three orders a month from January through December 2024, on the 1st, 10th and 19th |
| `region` | Note | North, South, East or West, in turn |
| `product` | Note | Chair, Desk or Lamp, in turn |
| `units` | Series | Units ordered, always between 5 and 17 |
| `price` | Series | The unit price: 40 for a Chair, 120 for a Desk, 25 for a Lamp |

The first rows read:

```text
date,region,product,units,price
2024-01-01,North,Chair,5,40
2024-01-10,South,Desk,12,120
2024-01-19,East,Lamp,6,25
```

## Two things are wrong on purpose

The table has two defects, so that the data quality pages have something to find.

- **One missing value.** The `units` cell in row 5 (2024-02-10, North, Desk) is empty.
- **One duplicate row.** The last row is an exact copy of row 10.

[Work with data](editor-data.md) finds both and fixes them.

## Check the load

After you load the table, the editor reports **37 rows** and **5 columns**, and the data quality view reports 1 empty value in `units` and 1 duplicate row. If your numbers differ, the file was not loaded as is.

## The bank tables

The pictures of tables, relations and large files use eight related tables from a Czech bank: `account`, `card`, `client`, `disp`, `district`, `loan`, `order` and `trans`. They link through `account_id`, `client_id`, `disp_id` and `district_id`, and `trans` holds 1,056,320 rows.

The tables are the financial data set of the PKDD'99 Discovery Challenge, prepared by Petr Berka and Marta Sochorová. If you use them, credit the data set and its guide:

> Berka, P. *Guide to the Financial Data Set.* In: PKDD 2000 Discovery Challenge, Lyon, 2000, pp. 87–92. See also the [data set's description](https://sorry.vse.cz/~berka/challenge/pkdd1999/berka.htm) and the [relational data repository's copy](https://relational.fel.cvut.cz/dataset/Financial).

This guide does not ship the files. Get them from one of those sources and read the terms published there before you pass them on.
