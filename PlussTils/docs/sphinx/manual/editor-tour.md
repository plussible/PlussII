# Tour of the editor

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

This page names the parts of the window, so the other pages can refer to them. Every picture is the real editor with the sample table loaded.

![The editor with its six areas numbered](assets/bi_tour.png)

## The six areas

1. **The title bar** shows the project name. At its right are **Undo**, **Redo**, **Save project** and **Export view**. On the Pages view the last button reads **Share dashboard** and writes the same one-file dashboard as File ▸ Share ▸ As one interactive file.
2. **The icon rail** switches between the four main views: Pages, Data view, Project steps and Settings.
3. **The project browser** lists the data sources, and under them either the applied steps (in the Data view) or the pages (in the Pages view). A search box above filters the loaded rows. Each section has a heading that opens and closes it, and the browser remembers which you left open; the list of columns shows five at a time and scrolls.
4. **The ribbon** holds the commands. Its tabs are File, Home, Data, Visuals and View, and the row under them lists the commands of the chosen tab.
5. **The workspace** shows your data grid in the Data view, and the current page in the Pages view.
6. **The tools sidebar** is the blue column. Every ribbon command opens its controls here, in sections that you can open and close.

The ribbon holds the commands; hold the pointer over one to read what it does. The workspace holds your data and your plots. The blue sidebar holds every control. A control never appears in the workspace itself.

## The ribbon

Choose a tab to see its commands.

| Tab | Commands | Use them to |
|---|---|---|
| File | A menu: New, Open, Open recent, Save, Save as, Package, Export, Share, Refresh data | Manage the project file; it drops a list and leaves the ribbon on the tab you were using |
| Home | Filter, Sort, Clean, Tables | Do the everyday data tasks |
| Data | Data view, Data quality, Relations, Format, Assign, Summarize, Operations, Formula | Inspect, shape and describe the table |
| Visuals | Gallery, Discrete, Continuous, Mixed, Distribution, KPI, Table, Matrix, Style, Layout | Add a visual, choose its kind, bind its columns, style it |
| View | New page, Page filter, Slicers, Interactions | Narrow what a page shows, filter one plot from another, drill into a plot |

## The tools sidebar

The sidebar has its own rail at the far right with four views.

| Icon | View | What it holds |
|---|---|---|
| Sliders | Data tools | The controls of the ribbon command you last chose in Home or Data |
| Two sliders | Style | The format of the selected plot |
| Page | Page | Page filter, slicers and page style, and the Edit plot button |
| Layers | Layers | The plots on the page |

A section in the sidebar can hold subsections, and those can hold one more level. The sidebar remembers which sections you opened and closed.

## The data view and the pages view

The **Data view** (the table icon) shows the table as it is after the applied steps. Above the grid, the tabs switch between the grid itself and **Data quality**. Select cells in the grid and the line under it reports the count, sum and average of the selection.

The **Pages view** (the chart icon) shows one report page at a time. Pages are tabs along the bottom, and the plus button adds another. A page holds summary cards and plots.

![A page with two plots](assets/bi_slicers.png)

## Where next

- [Get started](editor-start.md) puts the pieces to work.
- [Work with data](editor-data.md) covers each Home and Data command.
