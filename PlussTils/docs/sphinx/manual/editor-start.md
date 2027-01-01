# Get started

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

In this walk-through you open the editor on a new project, load the sample table, draw a column chart and save. It takes about ten steps, and every later page builds on what you create here.

## Before you begin

Download [bi_orders.csv](assets/bi_orders.csv), described in [The sample data](editor-sample-data.md), and put it in a folder you can find again.

## Open a new project

1. In a terminal, go to the folder where you want the project, and run:

   ```bash
   pluss bi orders.pbw
   ```

2. The editor opens in your browser on an empty project. The data view says "Import a CSV or Excel file to start exploring your data."

![The editor on an empty project](assets/bi_empty.png)

## Load the table

3. In the project browser, under **Data sources**, choose **Add table (CSV or Excel)**.
4. The sidebar shows the folders on your computer. Paste the folder that holds `bi_orders.csv` into **Go to folder**, then choose the file. The editor reads it from disk, so nothing is uploaded. The table appears in the data view, named `orders`, with 37 rows.

![Add table (1), the Go to folder box (2) and the files in the folder with their sizes (3)](assets/bi_add_table.png)

The pictures from here on use the eight related bank tables, so that the links between tables can be shown (credited in [The sample data](editor-sample-data.md)). The steps are the same for any table.

![The loaded table](assets/bi_data.png)

The **Columns** section of the project browser lists each column with its type, and a red count where values are missing. The count is the number of empty cells in that column; hold the pointer over it to read it as a sentence, such as "183,114 of 1,056,320 values are missing in operation". The line above the list gives the table's row count and the total of missing values. The list follows the table you have selected.

![The Columns section: its heading with the number of columns (1), the row and missing-value totals (2), a missing-value count (3), the list (4) and the Applied steps heading below it (5)](assets/bi_columns.png)

The list shows five columns at a time and scrolls for the rest. Each section of the project browser, **Data sources**, **Columns** and **Applied steps**, opens and closes when you choose its heading, so a long list in one never pushes another off the screen. The editor remembers which ones you left open. The empty cell in `units` shows as a red, italic `null`. The table is in the project now, and the source file is not changed by anything you do next.

## Draw a first plot

5. Open the **Visuals** tab and choose **Gallery**. The sidebar shows a picture of every kind of plot. Use the search box (1) to find a kind by name, or choose a picture (2).
6. Choose **Column chart**.

   ![The plot gallery](assets/bi_gallery.png)

7. Set **Category** to `region` and **Value** to `units`, then choose **Insert**.

The page view opens with a column chart: one column for each region, each as high as that region's total units. Above the chart, three summary cards show the total units (400), the average (11.111) and the row count (37).

![A page with a column chart: the pages list (1), the plot (2) and the page settings (3)](assets/bi_page.png)

## Save

8. Open the **File** tab and choose **Save**.

The project file `orders.pbw` now holds the table's history, the page and the plot. Close the editor and run `pluss bi orders.pbw` again to find everything where you left it.

## Where next

- [Work with data](editor-data.md) cleans the two defects in this table.
- [Build plots](editor-plots.md) goes through every kind of plot.
- [Save, share and recover](editor-files.md) explains the project file.
