# Save, share and recover

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

This page covers the project file: how to save, reopen, copy, hand over and recover it. Everything is on the **File** tab.

## How it works

A project is one file ending in `.pbw`, with a folder beside it that holds your loaded tables. The file records the steps, the pages, the plots and their styles. Save writes it. Reopening it restores everything.

Between saves, the editor keeps a **recovery copy** of unsaved work, so a closed window or a stopped terminal does not lose it. When you reopen a project that has unsaved changes, the editor offers to recover them or discard them.

## The File commands

**File** is a menu, not a ribbon tab: choose it and a list drops down, and the tab you were on stays where it was. A command marked with an arrow opens a second list beside it. Point at the arrow, or press the right arrow key, to open it.

![The File menu (1) with Open recent (2) and Share (3) opening their submenus (4)](assets/bi_file_menu.png)

| Command | What it does |
|---|---|
| New… | Creates an empty project: choose a folder and give it a name |
| Open… | Lists the projects in a folder, so you can switch to one |
| Open recent ▸ | Lists the projects you opened or saved on this computer; choose one to open it |
| Save | Writes the project file |
| Save as… | Saves a copy under a new name and keeps you working in the copy; the original keeps what it last saved |
| Package | Creates one portable `.pbi` file that holds every table and the full history, to hand to someone else |
| Export… | Writes the current view as a single HTML file beside the project |
| Share ▸ | **As one interactive file** writes the dashboard as one HTML file; **One file for each value…** writes one file for each value of a column, such as one for each region ([below](#share-one-file-for-each-value)) |
| Refresh data… | Reads again every table that came from a file path or a web address ([below](#read-the-source-files-again)) |

New, Open and Save as show their folder browser in the blue sidebar. From the keyboard, press Enter or the down arrow on **File** to open the menu, the up and down arrows to move, the right arrow to open a submenu, the left arrow to close it, and Escape to leave the menu.

A packaged `.pbi` file opens like any project. Its button then reads **Unpack**, which makes an editable `.pbw` and its folder again.

## Large files

**Add table** opens the same folder browser as **Open**, showing the CSV and Excel files in a folder. A file is read from disk by the editor, so a large table never passes through the browser. The browser also offers **Upload from the browser** for a file you would rather send.

How large a file can be follows the computer. A file is read, parsed and copied into the project, so it needs several times its own size in memory, and the largest file is a fixed share of the memory the computer has. ![Settings, Data (1): the largest file to open (2), the rows to read (3) and the note that says what this computer allows (4)](assets/bi_settings_data.png)

Under **Settings**, **Data**, **Largest file to open (MB)** lowers the limit for this computer; leave it blank to use the most the computer can take. The page tells you both numbers. A file over the limit is shown as over the limit in the browser, and choosing it says so.

To look at a large file quickly, set **Rows to read** under the same section. Every CSV file or workbook sheet you add after that keeps only its first rows, and the message after the import says how many. The table is saved with those rows, so reopening the project shows the same ones. Clear the box to read whole files again; a table that was read in part stays in part until you add it again.

## From the terminal

The editor starts from one command.

```bash
pluss bi orders.pbw
```

Add `--no-browser` to print the address without opening a browser, for example when you run the editor on a remote machine and open the address yourself.

To write the shared file without opening the editor, add `--share`. The file is written beside the project, its path is printed, and the command ends.

```bash
pluss bi orders.pbw --share
```

A project closed without saving leaves its changes in a recovery copy, and the editor asks whether to recover them. Add `--resume` to recover them or `--discard` to drop them when you start, and the question is not asked. The editor prints the address at once and reads the project in the background, so a project with many large tables does not delay it.

## Opening a large project

A project with many large tables takes time to read. The editor does not make you wait for it. While the editor is idle it keeps what each page looks like, and the first requests the page makes when it opens, in a file named like the project with `.views` added (`sales.pbw.views`). The file records which project file and which editor it was made from, so a project that changed, or a newer editor, never shows an old drawing.

The next time the project opens, the page appears from that file in about a second and switching between pages is immediate. A note says that the data is still loading; when it is in, the page is drawn from it. Until then the editor answers only what it kept: choosing a page, scrolling the first rows of the table and looking at the page work, and an edit waits with a message to try again in a moment.

The first time a project opens, and after the project changes without the editor running, there is nothing kept yet. The page opens at once with a note that the project is opening and shows it when the data is in; the editor writes the file once it has drawn the pages near the one in view. At most 32 pages are kept in this way, the ones nearest the page in view, so a project of hundreds of pages stays quick to switch through: a page that was not kept is drawn when it is first opened. The `.views` file is only a copy of what the project already holds, so it can be deleted at any time.

## Read files your way

**Settings**, **Reading files** sets how a CSV file is read when you add a table. The settings belong to this computer, not to the project.

| Setting | Effect |
|---|---|
| Delimiter | Auto finds it from the file; or choose comma, semicolon, tab or bar |
| Decimal mark | Point, or comma for files written as `1,5` |
| Thousands separator | None, comma, point, space or apostrophe, for numbers written as `1.234,5` |
| First row holds the column names | Turn off when the file has no header |
| Day comes before month in dates | Reads `03/04/2024` as 3 April |
| Skip lines that start with | Skips comment lines |
| Also read as missing | Texts such as `n/a` that mean a missing value, separated by commas |
| Detect column types | Turn off to keep every column as the text it is written as, so codes such as `007` keep their zeros |
| Excel: first row holds the column names, header row number | The starting choices of the Excel panel, which you can still change for each workbook |
| Excel: find the table inside the sheet | Skips notes and blank rows around the table |

A table read with anything other than the usual settings is kept as it was read, so reopening the project shows the same table. **Rows to read** under **Data** still limits a table to its first rows.

## Share a dashboard as one file

Choose **File**, **Share**, **As one interactive file** to write one HTML file beside the project, named after it. Anyone can open it in a browser, with no server and no sign-in. Its pages are tabs; its slicers filter the plots; a click on a bar, column or pie slice filters the other plots, as in the editor.

### How it works

The file draws its plots with the same drawing code as the editor. The editor's picture is stored in the file and shown as it is until a reader filters; then the file draws the plot again from the filtered numbers, so the picture is the one the editor would draw for those filters. The drawing code travels in the file as a compact module, so no connection is needed.

The file holds numbers, in one of two forms for each page:

- **Totals.** The file holds a total for each combination of the categories the plots and slicers use, with the count of rows and, for each measure, the smallest and largest value and the number of rows that have one. From these it rebuilds a sum, mean, minimum, maximum or count at any filter. A page with more combinations than the file can hold is refused, and the message names the page; remove a slicer or a plot with many categories.
- **Rows.** A page with a plot that needs every row (a median, a scatter, box, histogram or heat map, or an animation) keeps the rows of that page's table, so the plot follows the slicers exactly. This holds up to the row limit set by the editor, 20,000 rows for a table; above it, those plots keep the editor's picture and do not follow the filters. The file then holds the rows of the table, so share it only with readers who may see them.

### What follows the filters

| Plot or feature | Behaviour in the shared file |
|---|---|
| Column, bar, pie, line and area plots | Follow the slicers and the click filter, for sum, mean, minimum, maximum and count |
| Median, and plots of every row (scatter, box, histogram, heat map and the other plots that draw each row) | Follow the filters when the page is in the row form |
| A line with a second column or a band | The second column and both band edges follow the filters, as the same statistic of their columns |
| An animated chart | Plays by itself over the filtered rows, with a pause button and a replay button; with one value left to animate over it shows the editor's message |
| Hover pages, drill-down | Work as in the editor; a hover page shows its first plots for the mark under the pointer |
| A decomposition tree and key influencers | Listed as tables: the tree by level, each part with its value and its share of its group; the influencers with their averages and row counts |
| Summary and statement tables | Follow the slicers and keep their change arrows |
| Cards that divide by a column of another table, the leader card, a race, a table of rows, a matrix, and a plot that takes its column from a parameter | Shown as they were when you shared |

Share again after you change the project.

## Share one file for each value

**File**, **Share**, **One file for each value…** asks for a column and writes one HTML file for each value of it, beside the project. Each file holds the rows of its own value alone, so the reader of the North file never has the rows of the South. Name a text column of the page's table, or of a linked table as `table.column`. Use it to hand each region, branch or customer only their own numbers.

## Read the source files again

When the files behind a project change, choose **File**, **Refresh data…** and confirm. Every table that was added from a file path or a web address is read again from where it came from. Your steps, formats, links and pages stay. If the new rows would break a step, nothing changes and the message says why. Save the project to keep the new rows.

## Where next

- [Concepts](editor-concepts.md) explains what a step records.
