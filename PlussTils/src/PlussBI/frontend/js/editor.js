if (location.search) history.replaceState(null, '', location.pathname + location.hash);
const $ = id => document.getElementById(id);
let state = null;
let formulaEditor, expressionWorkspace, toolSections;
let decimalsControl;
let criteria;
let editingId = null;
let activeView = 'data', reportView, ribbonScroll;
let gridView = null;
let gridObserver = null;
let formatTableName = null;

function stopEditing() {
  editingId = null;
  $('apply').textContent = 'Apply';
  $('cancel-edit').hidden = true;
}

const notice = BIUI.notify;

function searchRows() {
  const query = $('workspace-search').value.trim().toLocaleLowerCase();
  let visible = 0;
  for (const row of $('preview').querySelectorAll('.data-grid tbody tr[data-row]')) {
    const match = !query || row.textContent.toLocaleLowerCase().includes(query);
    row.hidden = !match;
    if (match) ++visible;
  }
  $('workspace-search').title = query ? `${visible} loaded rows match` : '';
}

function gridRowHeight(grid) {
  return parseFloat(getComputedStyle(grid).getPropertyValue('--grid-row-height'));
}

function gridColumnMinimum(grid) {
  return parseFloat(getComputedStyle(grid).getPropertyValue('--grid-column-min-width'));
}

function sizeGridViewport(view) {
  const header = view.element.querySelector('thead');
  if (!header) return;
  const rows = state.limits.gridVisibleRows;
  view.element.style.maxHeight = `${header.getBoundingClientRect().height + rows * gridRowHeight(view.element)}px`;
}

function spacer(height, columns) {
  const row = document.createElement('tr');
  row.className = 'grid-spacer-row';
  const cell = document.createElement('td');
  cell.colSpan = columns + 1;
  cell.style.height = `${height}px`;
  row.append(cell);
  return row;
}

function drawGrid(view, page) {
  const table = document.createElement('table');
  const rowNumberWidth = parseFloat(getComputedStyle(view.element).getPropertyValue('--grid-row-number-width'));
  const defaultWidth = parseFloat(getComputedStyle(view.element).getPropertyValue('--grid-column-width'));
  const columnWidth = index => view.widths.get(index) ?? defaultWidth;
  const updateTableWidth = () => {
    const widths = page.columns.map((_, index) => columnWidth(index));
    const last = widths.length - 1;
    if (last >= 0 && !view.widths.has(last)) {
      const prior = widths.slice(0, last).reduce((sum, width) => sum + width, 0);
      widths[last] = Math.max(defaultWidth, view.element.clientWidth - rowNumberWidth - prior);
    }
    table.style.width = `${rowNumberWidth + widths.reduce((sum, width) => sum + width, 0)}px`;
    for (const [index, width] of widths.entries()) colElements[index].style.width = `${width}px`;
  };
  const colgroup = document.createElement('colgroup');
  const rowNumberCol = document.createElement('col');
  rowNumberCol.style.width = `${rowNumberWidth}px`;
  colgroup.append(rowNumberCol);
  const colElements = page.columns.map((_, index) => {
    const col = document.createElement('col');
    col.style.width = `${columnWidth(index)}px`;
    colgroup.append(col);
    return col;
  });
  updateTableWidth();
  view.updateWidths = updateTableWidth;
  const head = document.createElement('thead');
  const heading = document.createElement('tr');
  const number = document.createElement('th');
  number.className = 'row-number';
  number.scope = 'col';
  number.textContent = '#';
  heading.append(number);
  for (const [index, column] of page.columns.entries()) {
    const cell = document.createElement('th');
    cell.scope = 'col';
    cell.title = column.kind;
    cell.textContent = column.name;
    BIControls.makeDraggable(cell, () => column.name);
    if (state.numericColumns?.includes(column.name)) {
      cell.classList.add('format-column-header');
      cell.title = `${column.kind} · click to format this column`;
      cell.addEventListener('click', event => {
        if (event.target.closest('.grid-resize-handle')) return;
        $('format-scope').checked = false;
        $('format-column').value = column.name;
        syncNumberFormatControls();
        openTool($('format-panel'), true);
      });
    }
    const handle = document.createElement('span');
    handle.className = 'grid-resize-handle';
    handle.setAttribute('role', 'separator');
    handle.setAttribute('aria-orientation', 'vertical');
    handle.setAttribute('aria-label', `Resize ${column.name} column`);
    handle.addEventListener('pointerdown', event => {
      event.preventDefault();
      const initialX = event.clientX;
      const initialWidth = colElements[index].getBoundingClientRect().width;
      let changed = false;
      handle.setPointerCapture(event.pointerId);
      const move = moved => {
        if (moved.clientX === initialX) return;
        changed = true;
        const width = Math.max(gridColumnMinimum(view.element), Math.round(initialWidth + moved.clientX - initialX));
        view.widths.set(index, width);
        updateTableWidth();
        sizeGridViewport(view);
      };
      const stop = () => {
        handle.removeEventListener('pointermove', move);
        handle.removeEventListener('pointerup', stop);
        handle.removeEventListener('pointercancel', stop);
        if (changed) loadGrid(view, true);
      };
      handle.addEventListener('pointermove', move);
      handle.addEventListener('pointerup', stop);
      handle.addEventListener('pointercancel', stop);
    });
    handle.addEventListener('dblclick', async event => {
      event.preventDefault();
      event.stopPropagation();
      try {
        const sample = await request(`/api/grid/width?column=${index}`);
        if (gridView !== view) return;
        const canvas = document.createElement('canvas');
        const context = canvas.getContext('2d');
        const style = getComputedStyle(cell);
        context.font = style.font;
        const space = ['paddingLeft', 'paddingRight', 'borderLeftWidth', 'borderRightWidth']
          .reduce((sum, property) => sum + parseFloat(style[property]), 0);
        const width = Math.max(gridColumnMinimum(view.element),
          Math.ceil(context.measureText(sample.longest).width + space));
        view.widths.set(index, width);
        updateTableWidth();
        sizeGridViewport(view);
        loadGrid(view, true);
      } catch (error) { notice(error.message, true); }
    });
    cell.append(handle);
    heading.append(cell);
  }
  head.append(heading);
  const body = document.createElement('tbody');
  const height = gridRowHeight(view.element);
  if (page.start) body.append(spacer(page.start * height, page.columns.length));
  for (const [offset, values] of page.rows.entries()) {
    const row = document.createElement('tr');
    const index = page.start + offset;
    row.dataset.row = String(index);
    const label = document.createElement('th');
    label.scope = 'row';
    label.className = 'row-number';
    label.textContent = String(index + 1);
    row.append(label);
    for (const [columnIndex, value] of values.entries()) {
      const cell = document.createElement('td');
      cell.dataset.column = String(columnIndex);
      if (view.selection.has(`${index}:${columnIndex}`)) {
        cell.classList.add('selected-cell');
        cell.setAttribute('aria-selected', 'true');
      }
      if (page.columns[columnIndex].numeric) cell.classList.add('numeric');
      if (value === null) {
        cell.classList.add('null-cell');
        const empty = document.createElement('span');
        empty.className = 'null-value';
        empty.textContent = 'null';
        cell.append(empty);
      } else cell.textContent = value;
      row.append(cell);
    }
    body.append(row);
  }
  const remaining = page.totalRows - page.start - page.rows.length;
  if (remaining) body.append(spacer(remaining * height, page.columns.length));
  if (!page.totalRows) {
    const row = document.createElement('tr');
    const empty = document.createElement('td');
    empty.className = 'empty-grid';
    empty.colSpan = page.columns.length + 1;
    empty.textContent = 'No rows match this view.';
    row.append(empty);
    body.append(row);
  }
  table.append(colgroup, head, body);
  view.element.replaceChildren(table);
  sizeGridViewport(view);
  searchRows();
}

async function updateSelectionStatus(view) {
  const status = $('grid-status');
  const requestId = ++view.statusRequestId;
  if (!view.selection.size) {
    status.textContent = 'Select cells to see Count, Sum, and Average';
    return;
  }
  const body = new URLSearchParams();
  for (const key of view.selection) body.append('cell', key);
  try {
    const summary = await request('/api/selection', body,
      {'Content-Type': 'application/x-www-form-urlencoded'});
    if (gridView !== view || requestId !== view.statusRequestId) return;
    const numbers = new Intl.NumberFormat(undefined, {maximumFractionDigits: 6});
    status.textContent = `${summary.selected} selected · ${summary.filled} filled` +
      (summary.numericCount ? ` · Sum ${numbers.format(summary.sum)} · Average ${numbers.format(summary.average)}` : '');
  } catch (error) {
    if (gridView === view && requestId === view.statusRequestId) notice(error.message, true);
  }
}

function selectGridCell(view, event) {
  const cell = event.target.closest('td[data-column]');
  const row = cell?.closest('tr[data-row]');
  if (!row || !view.element.contains(cell)) return;
  const point = {row: Number(row.dataset.row), column: Number(cell.dataset.column)};
  const key = `${point.row}:${point.column}`;
  if (event.shiftKey && view.anchor) {
    const top = Math.min(point.row, view.anchor.row);
    const bottom = Math.max(point.row, view.anchor.row);
    const left = Math.min(point.column, view.anchor.column);
    const right = Math.max(point.column, view.anchor.column);
    const count = (bottom - top + 1) * (right - left + 1);
    if (count > state.limits.maxSelectionCells) {
      notice(`Select at most ${state.limits.maxSelectionCells} cells at once`, true);
      return;
    }
    view.selection.clear();
    for (let r = top; r <= bottom; ++r)
      for (let c = left; c <= right; ++c) view.selection.add(`${r}:${c}`);
  } else if (event.metaKey || event.ctrlKey) {
    if (view.selection.has(key)) view.selection.delete(key);
    else if (view.selection.size < state.limits.maxSelectionCells) view.selection.add(key);
    else { notice(`Select at most ${state.limits.maxSelectionCells} cells at once`, true); return; }
    view.anchor = point;
  } else {
    view.selection.clear();
    view.selection.add(key);
    view.anchor = point;
  }
  for (const selected of view.element.querySelectorAll('td[data-column]')) {
    const selectedRow = selected.closest('tr[data-row]');
    const active = view.selection.has(`${selectedRow.dataset.row}:${selected.dataset.column}`);
    selected.classList.toggle('selected-cell', active);
    selected.setAttribute('aria-selected', String(active));
  }
  updateSelectionStatus(view);
}

async function loadGrid(view, force = false) {
  if (gridView !== view || !state?.table || view.element.clientHeight === 0) return;
  const height = gridRowHeight(view.element);
  if (!Number.isFinite(height) || height <= 0) return;
  const headerHeight = view.element.querySelector('thead')?.offsetHeight ?? height;
  const first = Math.max(0, Math.floor((view.element.scrollTop - headerHeight) / height));
  const visible = Math.ceil(view.element.clientHeight / height) + 1;
  const overscan = state.limits.gridOverscanRows;
  const maxRows = state.limits.maxWindowRows;
  const requiredStart = Math.max(0, first - overscan);
  const requiredEnd = Math.min(view.page?.totalRows ?? Number.MAX_SAFE_INTEGER,
    first + visible + overscan);
  if (!force && view.page && view.page.start <= requiredStart &&
      view.page.start + view.page.rows.length >= requiredEnd) return;
  const count = Math.min(maxRows, visible + overscan * 2);
  const start = requiredStart;
  if (!force && view.pendingStart === start && view.pendingCount === count) return;
  view.pendingStart = start;
  view.pendingCount = count;
  const requestId = ++view.requestId;
  try {
    const page = await request(`/api/grid?start=${start}&count=${count}`);
    if (gridView !== view || requestId !== view.requestId) return;
    view.page = page;
    drawGrid(view, page);
    if (view.restoreScroll) {
      restorePosition(view.element, view.restoreScroll);
      view.restoreScroll = null;
    }
  } catch (error) {
    if (gridView === view && requestId === view.requestId) notice(error.message, true);
  } finally {
    if (requestId === view.requestId) view.pendingStart = null;
  }
}

function mountGrid() {
  gridObserver?.disconnect();
  gridView = null;
  const element = $('preview').querySelector('.data-grid');
  $('grid-status').hidden = !element;
  if (!element) return;
  const view = {element, page: null, widths: new Map(), requestId: 0, pendingStart: null, pendingCount: null,
    selection: new Set(), anchor: null, statusRequestId: 0};
  gridView = view;
  $('grid-status').textContent = 'Select cells to see Count, Sum, and Average';
  element.addEventListener('click', event => selectGridCell(view, event));
  element.addEventListener('scroll', () => {
    if (!view.scheduled) {
      view.scheduled = true;
      requestAnimationFrame(() => { view.scheduled = false; loadGrid(view); });
    }
  });
  gridObserver = new ResizeObserver(() => { view.updateWidths?.(); sizeGridViewport(view); loadGrid(view); });
  gridObserver.observe(element);
  loadGrid(view);
}

function showView(view) {
  activeView = view;
  reportView.show(view === 'report');
  for (const link of document.querySelectorAll('.rail-icon'))
    link.classList.toggle('active', link.hash === ({report: '#view', steps: '#steps'}[view] || '#data-view'));
  $('preview').hidden = view !== 'data';
  $('quality').hidden = view !== 'quality';
  $('relations-view').hidden = view !== 'relations';
  $('steps-view').hidden = view !== 'steps';
  $('grid-status').hidden = view !== 'data' || !gridView;
  const heading = {quality: ['Data quality', 'Nulls, nonfinite values, and duplicate rows'],
    steps: ['Project steps', 'Every step applied to this table, in order. Move, preview, edit or remove them.'],
    relations: ['Relations', 'Links between tables, by matching columns']}[view] ||
    ['Data view', 'Inspect and prepare your dataset'];
  [$('view-title').textContent, $('view-description').textContent] = heading;
  for (const name of ['data', 'quality', 'relations']) {
    const button = $(`view-${name}`);
    button.classList.toggle('active', name === view);
    button.setAttribute('aria-pressed', String(name === view));
  }
  // Relations has its own inspector; leaving it hands the inspector back.
  const wasRelations = !$('relations-inspector').hidden;
  if (view === 'relations') {
    for (const pane of document.querySelectorAll('.inspector-content')) pane.hidden = pane.id !== 'relations-inspector';
  } else if (wasRelations) {
    $('relations-inspector').hidden = true;
    reportView.showInspector(view === 'report', false, '');
    if (view !== 'report') $('data-inspector').hidden = false;
  }
  if (view === 'data' && gridView) loadGrid(gridView, true);
}

function commandScroller(rows, previous, next) {
  const visible = () => rows.find(row => !row.hidden);
  function update() {
    const row = visible();
    if (!row) return;
    const end = row.scrollWidth - row.clientWidth;
    // Browser scroll positions may be fractional.
    previous.hidden = row.scrollLeft <= 1;
    next.hidden = row.scrollLeft >= end - 1;
  }
  const resize = new ResizeObserver(update);
  for (const row of rows) {
    resize.observe(row);
    row.addEventListener('scroll', update, {passive: true});
  }
  for (const [button, direction] of [[previous, -1], [next, 1]]) {
    button.addEventListener('click', () => {
      const row = visible();
      const page = Math.max(1, row.clientWidth - 2 * button.offsetWidth);
      row.scrollBy({left: direction * page});
    });
  }
  update();
  return {update};
}

function initializeReport() {
  let current, plotSchema, layout, busy = false, pendingAction;
  const pendingTabs = [];
  const tabs = $('page-tabs');
  let pendingCell = 0, pendingCard = '';
  const picker = BIControls.create('LayoutPicker', {trigger: $('plot-layout'), run: command});
  const cardMenu = BIControls.create('CardMenu', {trigger: $('card-tools'), run: command});
  // On a canvas page the Section command picks up a new section to put where the next click lands, instead of opening a menu.
  $('container-tools').addEventListener('click', event => {
    const page = current?.pages[current.active];
    if (!page?.canvas) return;
    event.stopImmediatePropagation();
    if (!page.locked && !busy) canvas.carry('new', {});
  }, true);
  $('canvas-blink').addEventListener('click', () => canvas.blink());
  const containerMenu = BIControls.create('ContainerMenu', {trigger: $('container-tools'), run: command});
  // What is in focus on a canvas page decides what the Style panel holds: its own settings, over what the box around it passes down.
  $('report-visuals').addEventListener('canvasfocus', event => {
    const target = event.detail, panel = $('box-style-section');
    panel.hidden = !target || !boxFormat;
    if (panel.hidden) return;
    const page = current.pages[current.active];
    const section = page.panels.find(p => p.name === (target.kind === 'section' ? target.name : page.visuals[target.visual]?.panel));
    const card = target.kind === 'section' ? null : page.visuals[target.visual];
    const pass = (outer, own) => { const merged = {}; for (const key of ['align', 'ink', 'font', 'size']) if (outer?.[key] !== undefined) merged[key] = outer[key]; return Object.assign(merged, own); };
    const cardLook = card ? pass(section?.style, card.cardStyle) : {};
    let own = section?.style, outer = {}, label = target.name;
    if (target.kind === 'card') { own = card.cardStyle; outer = pass(section?.style, {}); label = 'Card in ' + card.panel; }
    if (target.kind === 'pocket') {
      own = target.pocket === 'main' ? card.mainStyle : card.pockets.find(p => p.id === target.pocket)?.style;
      outer = cardLook;
      label = (target.pocket === 'main' ? 'Main pocket' : target.pocket) + ' in ' + card.panel;
    }
    $('box-style-target').textContent = label;
    boxFormat.syncDefaults(own || {}, outer);
  });
  const plotTitle = BITiles.plotTitle, foldShape = BITiles.foldShape;
  const canvas = BIControls.create('VisualCanvas', {
    plotTitle,
    host: $('report-visuals'), template: $('plot-template'), run: command, render: (tile, page, summary) => tiles.renderPlot(tile, page, summary),
    // The frame of a card of several plots wears the style of its first plot; the plots inside wear none of their own.
    card(group, first, members) {
      // A plot that keeps an own card inside the card wears its own look; the frame takes the first plot that does not.
      const base = members.find(tile => !tile.classList.contains('solo'));
      for (const name of ['--tile-background', '--tile-ink', '--tile-edge', '--tile-fold'])
        group.style.setProperty(name, base ? base.style.getPropertyValue(name) : '');
      for (const name of ['edged', 'folded']) group.classList.toggle(name, !!base && base.classList.contains(name));
      for (const tile of members) { if (!tile.classList.contains('solo')) tile.classList.remove('edged', 'folded'); foldShape(tile, '--tile-fold'); }
      foldShape(group, '--tile-fold');
    },
    insert(cell, card = '') {
      if (busy) return;
      pendingCell = cell;
      pendingCard = card;
      showRibbon('plot');
    },
    select(visual, style) {
      if (busy) return;
      const page = current.pages[current.active];
      if (pendingCell || visual !== Number(page.selected)) command('selectVisual', {visual});
      if (!plotting()) showRibbon('plot');
      if (style) openStyle();
    }
  });
  const autoplay = () => appSettings.get('autoplay') === 'true';
  const raceStage = BIControls.create('RaceStage', {autoplay});
  const dataStage = BIControls.create('DataStage', {});
  const frameStage = BIControls.create('FrameStage', {autoplay});
  let racePlayer, framePlayer;
  const slicerList = BIControls.create('SlicerList', {
    host: $('slicer-list'), run: (...args) => command(...args), mount: node => toolSections.mount(node),
    separators: {get list() { return layout.slicer.listSeparator; }, get range() { return layout.slicer.rangeSeparator; }}
  });
  const slicerColumn = BIControls.create('ColumnPicker', {
    host: $('slicer-column'), field: {label: 'Column'}, id: 'slicer-feature', name: 'feature'
  });
  const askSection = $('ask-section');
  $('plot-ask-command').addEventListener('click', () => {
    showInspector(true);
    toolSections.focus($('ask-question'), true);
    askSection.scrollIntoView({block: 'nearest'});
  });
  $('ask-form').addEventListener('submit', async event => {
    event.preventDefault();
    const question = $('ask-question').value.trim();
    if (!question) return;
    const before = current.pages[current.active].visuals.length;
    await command('ask', current.pages[current.active].canvas ? {question, name: pendingCard} : {question});
    if (current.pages[current.active].visuals.length > before) $('ask-question').value = '';   // an answer was added; a refusal keeps the words to edit
  });
  const slicersSection = $('slicers-section');
  $('show-slicers').addEventListener('click', () => {
    toolSections.focus(slicerColumn.trigger, true);
    slicersSection.scrollIntoView({block: 'nearest'});
  });
  $('show-interactions').addEventListener('click', () => {
    toolSections.focus($('pick-clear'), true);
    $('interactions-section').scrollIntoView({block: 'nearest'});
  });
  $('card-layout-copy').addEventListener('click', () => command('copyLayout', {visual: Number(current.pages[current.active].selected)}));
  $('pick-clear').addEventListener('click', () => command('pick', {visual: 0, mode: 'clear'}));
  // Drill-down: the levels are chosen here, and a click on a bar opens it at the next level.
  const drillPicker = BIControls.create('ColumnPicker', {host: $('drill-column'), field: {label: 'Column'}, id: 'drill-feature', name: 'feature'});
  let drillDraft = [], drillKey = '', drillPage = null;
  const drillSeparator = () => layout.slicer.listSeparator;
  const drillVisual = () => Number(drillPage?.selected ?? 0);
  function renderDrillDraft() {
    $('drill-levels').replaceChildren(...drillDraft.map((name, index) => {
      const item = document.createElement('li');
      const remove = document.createElement('button');
      remove.type = 'button';
      remove.textContent = '×';
      remove.title = 'Remove this level';
      remove.addEventListener('click', () => { drillDraft.splice(index, 1); renderDrillDraft(); });
      item.append(name + ' ', remove);
      return item;
    }));
    $('drill-apply').disabled = drillDraft.length < 2;
    $('drill-add').disabled = drillDraft.length >= layout.drillLevels;
    $('drill-remove').disabled = !drillPage?.levels?.length;
  }
  function syncDrill(page, schema) {
    drillPage = page;
    const key = current.active + ':' + page.selected + ':' + (page.levels || []).join(drillSeparator());
    if (key !== drillKey) { drillKey = key; drillDraft = [...(page.levels || [])]; }
    populate(drillPicker, [...(schema?.columns || []), ...(schema?.linkedText || []), ...(schema?.linkedNumeric || [])].filter(name => !drillDraft.includes(name)), drillPicker.input.value);
    renderDrillDraft();
    const path = currentDrill && currentDrill.visual === Number(page.selected) ? currentDrill.path : [];
    const opens = {tree: 'Opens by', influencers: 'Explains by'}[page.plot];
    $('drill-path').textContent = opens ? `${opens} ${(page.levels?.length ? page.levels : [page.group]).join(' › ')}`
      : !page.levels?.length ? 'Not drilled.'
      : path.length ? `${page.levels.slice(0, path.length).map((level, i) => `${level}: ${path[i]}`).join(' › ')} › by ${page.levels[path.length]}`
      : `By ${page.levels[0]}`;
    $('drill-up').disabled = !path.length;
    $('drill-reset').disabled = !path.length;
  }
  // Hover page: the page shown beside a mark the pointer rests on.
  function syncHover(page) {
    const others = current.pages.filter((other, i) => i !== Number(current.active) && !other.hidden && other.table === page.table);
    $('hover-page').replaceChildren(new Option('None', ''), ...others.map(other => new Option(other.name, other.name)));
    $('hover-page').value = page.tooltip || '';
    $('hover-set').disabled = !page.table;
  }
  $('hover-set').addEventListener('click', () => command('tooltip', {visual: Number(current.pages[current.active].selected), page: $('hover-page').value}));
  const hoverCard = document.createElement('div');
  hoverCard.className = 'hover-card';
  hoverCard.hidden = true;
  document.body.append(hoverCard);
  const hoverCache = new Map();
  let hoverKey = '', hoverTimer = 0;
  async function showHover(target, value, x, y) {
    const key = `${current.active}:${target.visual}:${value}`;
    hoverKey = key;
    let data = hoverCache.get(key);
    if (!data) {
      try { data = await request(`/api/tooltip?index=${current.active}&visual=${target.visual}&value=${encodeURIComponent(value)}`); }
      catch (error) { hoverCard.hidden = true; return; }
      hoverCache.set(key, data);
    }
    if (hoverKey !== key) return;
    const title = document.createElement('strong');
    title.textContent = value;
    hoverCard.replaceChildren(title, ...data.plots.map(plot => {
      const picture = document.createElement('img');
      picture.alt = plot.caption || '';
      picture.src = URL.createObjectURL(new Blob([plot.svg], {type: 'image/svg+xml'}));
      return picture;
    }));
    hoverCard.hidden = false;
    const box = hoverCard.getBoundingClientRect();
    hoverCard.style.left = Math.max(0, Math.min(x + 12, innerWidth - box.width)) + 'px';
    hoverCard.style.top = Math.max(0, Math.min(y + 12, innerHeight - box.height)) + 'px';
  }
  const tiles = BITiles.create({
    edit: true,
    report: () => current,
    stages: {race: raceStage, data: dataStage, frame: frameStage},
    command: (action, params) => command(action, params),
    idle: async () => { while (busy) await new Promise(done => setTimeout(done, 40)); },
    pick: () => currentPick,
    settings: () => reportSettingsNow,
    hover: {
      cancel: () => clearTimeout(hoverTimer),
      hide: () => { hoverCard.hidden = true; hoverKey = ''; },
      later: (target, value, x, y) => { hoverTimer = setTimeout(() => showHover(target, value, x, y), 250); }
    }
  });
  // Bookmarks and parameters.
  const listItem = (text, ...buttons) => {
    const item = document.createElement('li');
    item.append(text + ' ');
    for (const [label, title, run] of buttons) {
      const button = document.createElement('button');
      button.type = 'button';
      button.textContent = label;
      button.title = title;
      button.addEventListener('click', run);
      item.append(button);
    }
    return item;
  };
  const showParameterKind = () => {
    const kind = $('parameter-kind').value;
    $('parameter-add').querySelectorAll('[data-for]').forEach(node => { node.hidden = node.dataset.for !== kind; });
  };
  $('parameter-kind').addEventListener('change', showParameterKind);
  showParameterKind();
  function syncPageLinks(page, pages, columns = []) {
    if (document.activeElement !== $('heading-text')) $('heading-text').value = page.heading || '';
    const target = $('button-target'), kept = target.value;
    target.replaceChildren(...pages.filter(other => other.name !== page.name).map(other => Object.assign(document.createElement('option'), {value: other.name, textContent: other.name})));
    if ([...target.options].some(option => option.value === kept)) target.value = kept;
    const carry = $('button-carry'), held = carry.value;
    carry.replaceChildren(new Option('Nothing', ''), ...columns.map(name => new Option(name, name)));
    carry.value = columns.includes(held) ? held : '';
    const icons = $('button-icon'), chosen = icons.value;
    if (!icons.options.length) icons.replaceChildren(new Option('None', ''), ...(layout.icons || []).map(name => new Option(name[0].toUpperCase() + name.slice(1), name)));
    icons.value = chosen;
    $('button-list').replaceChildren(...(page.links || []).map(link => listItem(`${link.label || 'Tab'} → ${link.target}${link.carry ? ` (carries the picked ${link.carry})` : ''}`,
      ['×', 'Remove this button', () => command('pageLink', {mode: 'remove', label: link.label, target: link.target})])));
  }
  $('heading-form').addEventListener('submit', event => { event.preventDefault(); command('pageHeading', {text: $('heading-text').value}); });
  $('button-add').addEventListener('submit', event => {
    event.preventDefault();
    command('pageLink', {mode: 'add', label: $('button-label').value.trim(), target: $('button-target').value, carry: $('button-carry').value, icon: $('button-icon').value});
    $('button-label').value = '';
  });
  function syncBookmarks(page, parameters, specs = {}) {
    $('bookmark-list').replaceChildren(...(page.bookmarks || []).map(mark => listItem(mark.name,
      ['Open', 'Go back to this view', () => command('bookmark', {mode: 'apply', name: mark.name})],
      ['×', 'Remove this bookmark', () => command('bookmark', {mode: 'remove', name: mark.name})])));
    BIControls.setParameterNames(Object.entries(specs).filter(([, spec]) => spec.kind === 'choice').map(([name]) => name));
    const chosen = page.visuals?.[page.selected]?.bind || {};
    $('parameter-list').replaceChildren(...Object.entries(parameters || {}).map(([name, value]) => {
      const spec = specs[name];
      const buttons = [['Edit', 'Change the value', () => { $('parameter-name').value = name; $('parameter-value').value = value; $('parameter-value').focus(); }],
                       ['×', 'Remove this parameter', () => command('parameter', {mode: 'remove', name})]];
      // A plot with a third column (the layers of a stack, the depth of a grid) offers it too, under the name the plot gives it.
      const visual = page.visuals?.[page.selected];
      const kind = [...families.values()].flatMap(item => item.plots).find(plot => plot.id === visual?.plot);
      const third = visual?.z ? (kind?.bindings?.find(field => field.name === 'z')?.label || 'Depth') : '';
      if (spec?.kind === 'choice') for (const [field, label] of [['group', 'Group'], ['measure', 'Value'], ...(third ? [['z', third]] : [])]) {
        const on = chosen[field] === name;
        buttons.unshift([(on ? '✓ ' : '') + label, on ? `Stop setting the plot's ${label.toLowerCase()} from this parameter` : `Let this parameter set the ${label.toLowerCase()} of the selected plot`,
          () => command('parameter', {mode: 'bind', name: on ? '' : name, field})]);
      }
      const item = listItem(`@${name} = ${value}`, ...buttons);
      if (spec?.kind === 'number') {
        const slider = Object.assign(document.createElement('input'), {type: 'range', min: spec.low, max: spec.high, step: spec.step, value, ariaLabel: name});
        slider.addEventListener('change', () => command('parameter', {mode: 'set', name, value: slider.value}));
        item.prepend(slider);
      } else if (spec?.kind === 'choice') {
        const select = document.createElement('select');
        select.ariaLabel = name;
        for (const option of spec.options) select.append(Object.assign(document.createElement('option'), {value: option, textContent: option, selected: option === value}));
        select.addEventListener('change', () => command('parameter', {mode: 'set', name, value: select.value}));
        item.prepend(select);
      }
      return item;
    }));
  }
  // Report settings, saved themes and column defaults live in Settings, This project, and are saved with it.
  const switches = [['crossFilter', 'A click on a bar filters the other plots'], ['drillClick', 'A click on a bar drills into its next level'],
                    ['hoverPages', 'Resting on a bar shows its hover page'], ['resetOnSlicer', 'Changing a slicer clears the selection and the drill'],
                    ['shareHint', 'A shared report shows the line "Click a bar or slice to filter the other plots."']];
  const months = ['January', 'February', 'March', 'April', 'May', 'June', 'July', 'August', 'September', 'October', 'November', 'December'];
  const switchHost = $('report-switches');
  for (const [key, text] of switches) {
    const label = document.createElement('label');
    label.className = 'check';
    const box = Object.assign(document.createElement('input'), {type: 'checkbox', id: 'report-' + key});
    box.addEventListener('change', () => command('reportSetting', {key, value: String(box.checked)}));
    label.append(box, ' ' + text);
    switchHost.append(label);
  }
  const fiscal = document.createElement('label');
  const fiscalSelect = Object.assign(document.createElement('select'), {id: 'report-fiscalStart'});
  fiscalSelect.append(...months.map(m => new Option(m, m)));
  fiscalSelect.addEventListener('change', () => command('reportSetting', {key: 'fiscalStart', value: fiscalSelect.value}));
  fiscal.append('The fiscal year starts in', fiscalSelect);
  switchHost.append(fiscal);
  // How a shared report is laid out: slicers in a side panel or above the plots, and the colours of its header and panel.
  const choiceSetting = (key, text, options) => {
    const label = document.createElement('label');
    const select = Object.assign(document.createElement('select'), {id: 'report-' + key});
    select.append(...options.map(([value, name]) => new Option(name, value)));
    select.addEventListener('change', () => command('reportSetting', {key, value: select.value}));
    label.append(text, select);
    switchHost.append(label);
    return select;
  };
  const layoutSelect = choiceSetting('layout', 'Structure of a shared report: slicers sit', [['top', 'above the plots'], ['side', 'in a left panel'], ['right', 'in a right panel'], ['sidenav', 'in a left panel with the page list'], ['navbar', 'in a left panel, pages as buttons in the header']]);
  const paddingSelect = choiceSetting('cardPadding', 'Padding of a card (editor and shared report)', [['normal', 'Normal'], ['compact', 'Compact'], ['none', 'None']]);
  const shapeSelect = choiceSetting('canvasShape', 'Shape of a canvas page (width to height)', ['5:4', '4:3', '3:2', '16:10', '16:9', '1:1'].map(n => [n, n]));
  const colourPicker = (key, text) => {
    const label = document.createElement('label');
    const input = Object.assign(document.createElement('input'), {type: 'color', id: 'report-' + key, value: '#2f6fb3'});
    const clear = Object.assign(document.createElement('button'), {type: 'button', textContent: 'Use the theme', id: 'report-' + key + '-clear'});
    input.addEventListener('change', () => command('reportSetting', {key, value: input.value}));
    clear.addEventListener('click', () => command('reportSetting', {key, value: ''}));
    label.append(text, input, clear);
    switchHost.append(label);
    return input;
  };
  const colourInputs = ['headerColour', 'panelColour', 'accentColour'].map(key => [key, colourPicker(key, {headerColour: 'Header colour', panelColour: 'Panel colour', accentColour: 'Accent colour'}[key])]);
  const themeSelect = choiceSetting('theme', 'Colours of a shared report', ['Navy', 'Plum', 'Teal', 'Slate', 'Forest', 'Crimson', 'Amber', 'Violet', 'Graphite'].map(n => [n, n]));
  function syncReportSettings(report, schema) {
    const values = report.settings || {};
    reportSettingsNow = values;
    for (const [key] of switches) $('report-' + key).checked = values[key] !== 'false';
    fiscalSelect.value = values.fiscalStart || 'January';
    layoutSelect.value = values.layout || 'top';
    shapeSelect.value = values.canvasShape || '5:4';
    paddingSelect.value = values.cardPadding || 'normal';
    $('report-visuals')?.setAttribute('data-padding', values.cardPadding || 'normal');
    themeSelect.value = values.theme || 'Navy';
    for (const [key, input] of colourInputs) if (values[key]) input.value = values[key];
    const themes = report.themes || {};
    $('saved-themes').replaceChildren(...Object.entries(themes).map(([name, settings]) => {
      const holder = document.createElement('span');
      const apply = Object.assign(document.createElement('button'), {type: 'button', textContent: name, title: `Use the ${name} theme for every visual in this project`});
      apply.addEventListener('click', () => command('setDefaults', {settings: JSON.stringify(settings)}));
      const remove = Object.assign(document.createElement('button'), {type: 'button', textContent: '×', title: `Remove the ${name} theme`});
      remove.addEventListener('click', () => command('theme', {mode: 'remove', name}));
      holder.append(apply, remove);
      return holder;
    }));
    const columns = schema?.columns || [];
    const chosen = $('cd-column').value;
    $('cd-column').replaceChildren(...columns.map(name => new Option(name, name)));
    if (columns.includes(chosen)) $('cd-column').value = chosen;
    $('column-default-list').replaceChildren(...Object.entries(report.columnDefaults || {}).map(([name, entry]) => listItem(
      `${name}: ${[entry.aggregate, entry.order && entry.order !== 'data' ? 'order ' + entry.order : entry.order].filter(Boolean).join(', ')}`,
      ['×', 'Remove these defaults', () => command('columnDefault', {mode: 'remove', column: name})])));
  }
  $('theme-save').addEventListener('submit', event => {
    event.preventDefault();
    command('theme', {mode: 'save', name: $('theme-name').value.trim(), settings: JSON.stringify(projectDefaults)});
  });
  $('column-default-form').addEventListener('submit', event => {
    event.preventDefault();
    command('columnDefault', {mode: 'set', column: $('cd-column').value, aggregate: $('cd-aggregate').value, order: $('cd-order').value});
  });
  $('bookmark-add').addEventListener('submit', event => {
    event.preventDefault();
    command('bookmark', {mode: 'save', name: $('bookmark-name').value.trim()});
  });
  $('parameter-add').addEventListener('submit', event => {
    event.preventDefault();
    const kind = $('parameter-kind').value, name = $('parameter-name').value.trim(), value = $('parameter-value').value.trim();
    if (kind === 'text') command('parameter', {mode: 'set', name, value});
    else command('parameter', {mode: 'define', name, kind, value, options: $('parameter-options').value, low: $('parameter-low').value.trim(), high: $('parameter-high').value.trim(), step: $('parameter-step').value.trim()});
  });
  $('drill-add').addEventListener('click', () => {
    const name = drillPicker.input.value;
    if (name && !drillDraft.includes(name)) { drillDraft.push(name); syncDrill(drillPage, plotSchema); }
  });
  $('drill-apply').addEventListener('click', () => command('levels', {visual: drillVisual(), levels: drillDraft.join(drillSeparator())}));
  $('drill-remove').addEventListener('click', () => command('levels', {visual: drillVisual(), levels: ''}));
  $('drill-up').addEventListener('click', () => command('drill', {visual: currentDrill.visual, mode: 'up'}));
  $('drill-reset').addEventListener('click', () => command('drill', {visual: currentDrill.visual, mode: 'reset'}));
  $('slicer-add').addEventListener('submit', event => {
    event.preventDefault();
    command('slicer', {op: 'add', feature: slicerColumn.input.value, value: $('slicer-list-values').checked ? 'list' : ''});
  });
  const filterForm = $('page-filter');
  const filterSection = $('page-filter-section');
  const filterColumn = BIControls.create('ColumnPicker', {
    host: $('page-filter-column'), field: {label: 'Column'}, id: 'page-feature', name: 'feature'
  });
  const filterCriteria = BIControls.create('FilterCriteria', {
    host: $('page-filter-value'), column: filterColumn.input, relation: $('page-relation'),
    id: 'page-value', apply: filterForm.querySelector('button[type=submit]')
  });
  $('show-page-filter').addEventListener('click', () => {
    toolSections.focus(filterColumn.trigger, true);
    filterSection.scrollIntoView({block: 'nearest'});
  });
  filterForm.addEventListener('submit', event => {
    event.preventDefault();
    command('filterPage', {feature: filterColumn.input.value, relation: $('page-relation').value, value: filterCriteria.read()});
  });
  $('clear-page-filter').addEventListener('click', () => command('filterPage'));
  const pageTabs = BIControls.create('PageTabs', {
    host: tabs, canvas: $('report-canvas'), run: command
  });
  const search = $('page-search');
  const pageList = BIControls.create('VirtualResults', {
    host: $('page-list'), owner: search, choose: item => command('select', {index: item.index})
  });
  function listPages() {
    if (!current) return;
    const query = search.value.trim().toLowerCase();
    pageList.reset(current.pages.map(({name}, index) => ({
      label: name, index, current: index === Number(current.active)
    })).filter(item => !current.pages[item.index].hidden && item.label.toLowerCase().includes(query)), 'No matching pages');
  }
  search.addEventListener('input', listPages);
  search.addEventListener('keydown', event => pageList.key(event));
  const inspector = $('report-inspector');
  let chartFormat, defaultsFormat, pageFormat, boxFormat, applicationFormat, projectDefaults = {};
  function mountFormat({chartSections, styleSections, defaultColour, seriesSwatches}) {
    if (chartFormat) return;
    const host = $('chart-fields');
    chartFormat = BIControls.create('ChartFormat', {host, sections: chartSections, defaultColour, seriesSwatches,
      separators: {get list() { return layout.slicer.listSeparator; }},
      submit: params => command('formatChart', params)});
    toolSections.mount(host);
    racePlayer = BIControls.create('RacePlayer', {host: $('chart-heading-animation').closest('details')});
    framePlayer = BIControls.create('RacePlayer', {host: $('chart-heading-animate').closest('details')});
    $('chart-reset').addEventListener('click', () => command('formatChart', {settings: '{}', colour: defaultColour}));
    // The project defaults reuse the chart schema; the application settings reuse the same control with their own.
    defaultsFormat = BIControls.create('ChartFormat', {host: $('defaults-fields'), sections: chartSections, shared: true, prefix: 'default',
      separators: {get list() { return layout.slicer.listSeparator; }}, submit: params => command('setDefaults', params)});
    toolSections.mount($('defaults-fields'));
    pageFormat = BIControls.create('ChartFormat', {host: $('page-style-fields'), sections: chartSections, shared: true, prefix: 'pagestyle',
      separators: {get list() { return layout.slicer.listSeparator; }}, submit: params => command('setPageDefaults', params)});
    toolSections.mount($('page-style-fields'));
    // The Style of whatever is in focus on a canvas page (a section, a card or a pocket) is one form, whichever it is.
    boxFormat = BIControls.create('ChartFormat', {host: $('box-style-fields'), sections: styleSections, shared: true, prefix: 'boxstyle',
      separators: {get list() { return layout.slicer.listSeparator; }}, submit: params => canvas.styleFocus(JSON.parse(params.settings))});
    $('box-style-form').addEventListener('change', () => $('box-style-form').requestSubmit());
    $('page-style-reset').addEventListener('click', () => command('setPageDefaults', {settings: '{}'}));
    $('defaults-reset').addEventListener('click', () => command('setDefaults', {settings: '{}'}));
    // A theme is a set of project defaults: background, axis ink and grid lines. A visual that sets its own value keeps it.
    const themes = [
      {name: 'Ice', settings: {background: '#f4f8fc', ink: '#1f2d44', gridColour: '#d5dfec'}},
      {name: 'Paper', settings: {background: '#ffffff', ink: '#222222', gridColour: '#e4e4e4'}},
      {name: 'Slate', settings: {background: '#1c2a40', ink: '#e6eefc', gridColour: '#3a4e6e'}}
    ];
    $('theme-row').replaceChildren(...themes.map(theme => {
      const button = document.createElement('button');
      button.type = 'button';
      button.textContent = theme.name;
      button.title = `Use the ${theme.name} theme for every visual in this project`;
      button.addEventListener('click', () => command('setDefaults', {settings: JSON.stringify(theme.settings)}));
      return button;
    }));
    applicationFormat = BIControls.create('SettingsForm', {sections: applicationSections,
      hosts: {appearance: $('app-appearance'), animation: $('app-animation'), data: $('app-data'), reading: $('app-reading')}, submit: values => appSettings.save(values)});
    applicationFormat.sync(appSettings.overrides());
    wireSettingsDialog();
  }
  const scroll = commandScroller([tabs], $('page-previous'), $('page-next'));
  const field = (name, label) => BIControls.create('ColumnPicker', {
    host: $('page-fields'), field: {label}, name, id: 'page-' + name
  });
  let selectedPlot;
  const pickers = new Map();
  const readBindings = () => Object.fromEntries([...pickers].map(([name, picker]) => [name, picker.input.value]));
  const families = new Map();
  const binding = $('plot-binding');
  const form = $('page-bind');
  const plotting = () => $('ribbon-plot').classList.contains('active') || $('ribbon-insert').classList.contains('active');
  const styleCommand = $('plot-style-command');
  function openStyle() {
    showInspector(false, true);
    $('plot-style').focus();
  }
  styleCommand.addEventListener('click', openStyle);
  for (const link of document.querySelectorAll('[data-open-plot]'))
    link.addEventListener('click', () => showRibbon('plot'));
  const gallery = $('plot-gallery');
  let previews;
  // One tile for every plot kind, grouped by family. The pictures are drawn by the engine from a sample table.
  async function openGallery() {
    showInspector(true);
    for (const item of families.values()) item.host.hidden = true;
    form.hidden = true;
    gallery.hidden = false;
    highlightFamily();
    previews ||= (await request('/api/plots/previews')).previews;
    const grid = $('gallery-grid');
    if (!grid.childElementCount) {
      const groups = new Map();
      for (const item of families.values()) groups.set(item.plots[0].family, item.plots);
      for (const [family, plots] of groups) {
        const section = document.createElement('section');
        const title = document.createElement('h4');
        title.textContent = family;
        const tiles = document.createElement('div');
        tiles.className = 'gallery-tiles';
        for (const plot of plots) {
          const tile = document.createElement('button');
          tile.type = 'button';
          tile.className = 'gallery-tile';
          tile.title = plot.description || plot.label;
          tile.dataset.search = (plot.label + ' ' + family + ' ' + (plot.description || '')).toLowerCase();
          const picture = document.createElement('span');
          picture.className = 'gallery-picture';
          picture.innerHTML = previews[plot.id] || '';
          const name = document.createElement('span');
          name.textContent = plot.label;
          tile.append(picture, name);
          tile.addEventListener('click', () => {
            showInspector(true);
            selectPlot(plot);
            toolSections.reveal(plot.details);
            plot.details.scrollIntoView({block: 'nearest'});
          });
          tiles.append(tile);
        }
        section.append(title, tiles);
        grid.append(section);
      }
    }
    $('gallery-search').focus();
  }
  $('gallery-search').addEventListener('input', event => {
    const words = event.target.value.toLowerCase().split(/\s+/).filter(Boolean);
    for (const tile of document.querySelectorAll('.gallery-tile'))
      tile.hidden = !words.every(word => tile.dataset.search.includes(word));
    for (const section of $('gallery-grid').children)
      section.hidden = ![...section.querySelectorAll('.gallery-tile')].some(tile => !tile.hidden);
  });
  $('plot-gallery-command').addEventListener('click', openGallery);
  const submit = $('page-bind').querySelector('button[type=submit]');
  const plotCommands = $('ribbon-plot-commands');
  function highlightFamily() {
    for (const [name, {button}] of families) {
      const active = selectedPlot?.family === name && $('plot-style').hidden;
      button.setAttribute('aria-pressed', String(active));
      button.classList.toggle('active', active);
    }
  }
  function selectPlot(plot, page) {
    const family = families.get(plot.family);
    const sameFamily = plot.family === selectedPlot?.family;
    const bindingNames = kind => kind.bindings.map(({name, label, numeric}) => name + label + numeric).join();
    const rebuild = !sameFamily || plot.dimensions !== selectedPlot.dimensions || bindingNames(plot) !== bindingNames(selectedPlot);
    const source = page || (sameFamily ? readBindings() : {});
    if (rebuild) {
      $('page-fields').replaceChildren();
      pickers.clear();
      for (const {name, label} of plot.bindings) pickers.set(name, field(name, label));
    }
    if (rebuild || page) {
      const used = new Set();
      for (const {name, numeric} of plot.bindings) {
        const names = numeric ? [...plotSchema.numericColumns, ...(plotSchema.linkedNumeric || []), ...(plotSchema.linkedApart || [])] : [...plotSchema.columns, ...(plotSchema.linkedText || []), ...(plotSchema.linkedNumeric || []), ...(plotSchema.linkedApartText || []), ...(plotSchema.linkedApart || [])];   // any column can be a category
        const picker = pickers.get(name);
        populate(picker, names, source[name] || names.find(column => !used.has(column)));
        used.add(picker.input.value);
      }
    }
    const changed = selectedPlot !== plot;
    const expand = !!selectedPlot || toolSections.initialOpen(plot.details, true);
    selectedPlot = family.selected = plot;
    for (const item of families.values()) item.host.hidden = item !== family;
    gallery.hidden = true;
    if (changed) for (const item of family.plots) item.details.open = item === plot && expand;
    if (pendingCell) toolSections.reveal(plot.details);
    // Only the active plot mounts its column pickers.
    plot.details.append(form);
    form.hidden = false;
    highlightFamily();
    syncPageActions();
  }
  function mountPlots(plots) {
    if (families.size) return;
    for (const plot of plots) {
      const {family, label, id} = plot;
      if (!families.has(family)) {
        const button = document.createElement('button');
        button.type = 'button';
        button.dataset.plotFamily = family;
        button.textContent = family;
        const host = document.createElement('div');
        binding.append(host);
        const item = {button, host, plots: [], selected: plot};
        families.set(family, item);
        button.addEventListener('click', () => {
          showInspector(true);
          selectPlot(item.selected);
          toolSections.reveal(item.selected.details);
          item.selected.details.scrollIntoView({block: 'nearest'});
        });
        if (plot.ribbon === 'Insert') $('ribbon-insert-commands').append(button);
        else plotCommands.insertBefore(button, styleCommand);
      }
      const entry = families.get(family);
      entry.plots.push(plot);
      const section = BIControls.create('ToolSection', {host: entry.host, id: 'plot-heading-' + id, title: label});
      section.dataset.collapsed = '';
      section.dataset.plot = id;
    }
    toolSections.mount(binding);
    for (const plot of plots) {
      plot.details = $('plot-heading-' + plot.id).closest('details');
      plot.details.addEventListener('toggle', () => {
        if (plot.details.open && selectedPlot !== plot && selectedPlot?.family === plot.family)
          selectPlot(plot);
      });
    }
    ribbonScroll.update();
  }
  function syncPageActions() {
    const page = current?.pages[current.active];
    for (const control of document.querySelectorAll('[data-page-action], [data-plot-family], #plot-gallery-command'))
      control.disabled = busy || !current;
    const occupied = page?.table;
    const capacity = page?.columns * page?.rows || layout?.limit;
    const taken = page ? page.visuals.filter(item => !item.card).length + (page.cards || []).length : 0;   // a card is one cell
    const full = page && taken >= capacity;
    $('plot-layout').disabled = $('card-tools').disabled = $('container-tools').disabled = busy || !page || page.locked;
    if (page?.canvas) $('plot-layout').disabled = $('card-tools').disabled = true;   // a canvas page has no grid and no grid cards
    $('canvas-blink').hidden = !page?.canvas;
    const editing = plotting();
    const ready = [...pickers.values()].every(picker => picker.input.value) && (pickers.size > 0 || !!state?.table);
    submit.disabled = busy || !page || page.locked || !ready;
    $('plot-description').textContent = !ready && state?.table
      ? (selectedPlot?.numericX ? 'Choose a table with numeric columns.' : 'Choose a table with text and numeric columns.')
      : selectedPlot?.description || '';
    const otherCards = (page?.visuals || []).filter((visual, i) => i !== Number(page.selected) && visual.plot === 'kpi').length;
    $('card-layout-copy').hidden = !(occupied && !pendingCell && selectedPlot?.id === 'kpi' && otherCards);
    $('card-layout-copy').disabled = busy || !!page?.locked;
    $('plot-add').hidden = !occupied || !!pendingCell;
    $('plot-add').disabled = submit.disabled || full;
    $('plot-add').title = full ? 'The grid is full. Choose a larger layout.' : 'Insert a separate plot on this page';
    submit.textContent = occupied && !pendingCell ? 'Apply' : 'Insert';
    $('page-context').textContent = editing ? 'VISUALS' : 'VIEW';
    $('visual-title').textContent = editing ? selectedPlot?.family || 'Chart data' : 'Page settings';
    $('plot-binding').hidden = !editing;
    $('open-plot').hidden = editing;
    $('open-plot').textContent = occupied ? 'Edit plot' : 'Add plot';
    styleCommand.disabled = busy || !occupied || !!pendingCell;
    const hintText = !occupied ? 'Insert a chart first.' : page.locked ? 'Unlock this page to edit.' : '';
    $('chart-hint').textContent = hintText;
    $('chart-hint').hidden = !hintText;
    $('chart-fields').disabled = $('chart-apply').disabled = $('chart-reset').disabled = busy || !!hintText;
    filterSection.hidden = editing || !occupied;
    $('page-style-section').hidden = editing || !occupied || page.locked;
    askSection.hidden = !editing;
    $('ask-form').querySelector('input').disabled = $('ask-form').querySelector('button').disabled = busy || !page || page.locked;
    $('plot-ask-command').disabled = busy || !page || page.locked;
    slicersSection.hidden = editing || !occupied;
    $('interactions-section').hidden = editing || !occupied;
    $('show-interactions').disabled = busy || !occupied;
    $('slicer-add').querySelector('fieldset').disabled = busy || !occupied || page.locked;
    $('show-slicers').disabled = busy || !occupied || page.locked;
    $('show-slicers').title = !occupied ? 'Add a chart first' : page.locked ? 'Unlock the page first' : 'Slice this page';
    filterForm.querySelector('fieldset').disabled = busy || !occupied || page.locked;
    $('show-page-filter').disabled = busy || !occupied || page.locked;
    $('show-page-filter').title = !occupied ? 'Add a chart first' : page.locked ? 'Unlock the page first' : 'Filter this page';
    $('clear-page-filter').hidden = !page?.filter;
    $('clear-page-filter').disabled = busy || !page || page.locked;
    $('page-table').hidden = !editing;
    const sourceLabel = (occupied || state?.table) ? 'Source · ' + (occupied || state.table) : 'Import a table in Data view.';
    $('page-table').textContent = pendingCell ? (pendingCard ? pendingCard + ' · cell ' : 'Cell ') + pendingCell + ' · ' + sourceLabel : sourceLabel;
  }
  // The Settings dialog: a page list with search on the left, one page on the right.
  function wireSettingsDialog() {
    const dialog = $('settings-dialog');
    const pages = [...dialog.querySelectorAll('[data-page]')];
    const items = [...dialog.querySelectorAll('[data-settings-page]')];
    const open = name => {
      for (const page of pages) page.hidden = page.dataset.page !== name;
      for (const item of items) item.setAttribute('aria-current', String(item.dataset.settingsPage === name));
    };
    for (const item of items) item.addEventListener('click', () => open(item.dataset.settingsPage));
    $('settings-search').addEventListener('input', event => {
      const query = event.target.value.trim().toLowerCase();
      const matching = items.filter(item => {
        const page = pages.find(p => p.dataset.page === item.dataset.settingsPage);
        const found = !query || (item.textContent + ' ' + page.textContent).toLowerCase().includes(query);
        item.hidden = !found;
        return found;
      });
      if (matching.length && !matching.some(item => item.getAttribute('aria-current') === 'true')) open(matching[0].dataset.settingsPage);
    });
    $('settings-close').addEventListener('click', () => dialog.close());
    dialog.addEventListener('click', event => { if (event.target === dialog) dialog.close(); });
  }
  // The plots of the current page in order, with select, move and remove; a fixed layout moves plots by cell instead.
  function renderLayers(page) {
    const list = $('layer-list');
    const labels = new Map([...families.values()].flatMap(item => item.plots).map(plot => [plot.id, plot.label]));
    const flexible = !Number(page.columns);
    list.replaceChildren(...page.visuals.map((visual, index) => {
      const item = document.createElement('li');
      const choose = document.createElement('button');
      choose.type = 'button';
      choose.className = 'layer-name';
      choose.textContent = [labels.get(visual.plot) || visual.plot, [visual.group, visual.measure].filter(Boolean).join(' × ')].filter(Boolean).join(' · ');
      choose.setAttribute('aria-current', String(index === Number(page.selected)));
      choose.addEventListener('click', () => command('selectVisual', {visual: index}));
      item.append(choose);
      const action = (text, label, run, disabled) => {
        const control = document.createElement('button');
        control.type = 'button';
        control.textContent = text;
        control.title = control.ariaLabel = label;
        control.disabled = disabled;
        control.addEventListener('click', run);
        item.append(control);
      };
      if (flexible) {
        action('↑', 'Move earlier', () => command('moveVisual', {visual: index, to: index - 1}), index === 0);
        action('↓', 'Move later', () => command('moveVisual', {visual: index, to: index + 1}), index === page.visuals.length - 1);
      }
      action('×', 'Remove plot', () => command('removeVisual', {visual: index}), page.locked);
      return item;
    }));
    $('layers-hint').textContent = page.visuals.length
      ? (flexible ? 'The plots on this page, in order.' : 'The plots on this page. Move them to a cell in the page layout.')
      : 'This page has no plots yet.';
  }
  function populate(control, names, selected) {
    control.input.replaceChildren(...names.map(name => new Option(name, name)));
    if (names.includes(selected)) control.input.value = selected;
    control.sync();
  }
  let lastResult = null;
  // A canvas geometry command answers with the boxes only; they are put into the last full report so the page is drawn at once.
  function withBoxes(light) {
    const page = lastResult.report.pages[light.index];
    page.panels = light.panels;
    page.visuals.forEach((visual, at) => Object.assign(visual, light.boxes[at]));
    lastResult.canUndo = light.canUndo; lastResult.canRedo = light.canRedo;
    return lastResult;
  }
  function draw({report, plots, summary, error, fields, others, layout: grid, slicerOptions, defaults, pick, drill}, focus, preserveScroll) {
    lastResult = arguments[0];
    mountPlots(plots);
    currentPick = pick || null;
    currentDrill = drill || null;
    syncPick();
    projectDefaults = defaults || {};
    current = report;
    layout = grid;
    plotSchema = fields || state;
    const visible = report.pages.filter(p => !p.hidden);
    $('page-count').textContent = visible.length;
    listPages();
    const index = Number(report.active);
    const page = report.pages[index];
    picker.sync(page, grid);
    cardMenu.sync(page, grid);
    containerMenu.sync(page, grid);
    const autoTitle = page.table ? plotTitle(page) : '';
    if (!page.table && plotting()) showInspector(true);
    const options = [...families.values()].flatMap(item => item.plots);
    const plot = options.find(plot => plot.id === page.plot) || options[0];
    selectPlot(plot, page);
    // Defaults cascade: project, then page; a visual's own style sits on top.
    const fromPage = {...projectDefaults, ...(page.defaults || {})};
    const source = page.table === state.table ? state : fields;
    chartFormat.sync(page, autoTitle, plot, source?.columns, fromPage, source);
    defaultsFormat?.syncDefaults(projectDefaults);
    pageFormat?.syncDefaults(page.defaults || {}, projectDefaults);
    renderLayers(page);
    pageTabs.sync(report, focus, preserveScroll);
    scroll.update();
    $('report-position').textContent = (visible.indexOf(page) + 1) + ' / ' + visible.length;
    $('report-source').textContent = page.table || 'Page';
    $('report-title').textContent = page.name;
    const sameSource = page.table === state.table;
    const schema = sameSource ? state : fields;
    const eligible = schema?.columns.filter(name => BIControls.columnType(schema, name)) || [];
    slicerList.sync(page, slicerOptions || {});
    syncDrill(page, schema);
    syncBookmarks(page, report.parameters, report.parameterSpecs);
    syncPageLinks(page, report.pages || [], schema?.columns || []);
    syncReportSettings(report, schema);
    syncHover(page);
    hoverCache.clear();
    hoverCard.hidden = true;
    const taken = new Set((page.slicers || []).map(item => item.feature));
    populate(slicerColumn, [...(schema?.textColumns || []), ...(schema?.numericColumns || []), ...(schema?.dateColumns || []), ...(schema?.linkedText || []), ...(schema?.linkedNumeric || [])].filter(name => !taken.has(name)),
      slicerColumn.input.value);
    populate(filterColumn, eligible, page.filter?.feature || page.group);
    filterCriteria.sync({...schema, table: page.table}, page.filter || null, false);
    const condition = $('page-relation').selectedOptions[0]?.text.toLowerCase();
    const filterLabel = page.filter ? [page.filter.feature, condition, page.filter.value].join(' ') : '';
    $('show-page-filter').textContent = filterLabel ? 'Page filter · ' + filterLabel : 'Page filter';
    $('show-page-filter').classList.toggle('active', !!filterLabel);
    ribbonScroll.update();
    $('report-message').hidden = !!page.visuals.length || !!Number(page.columns) || !!page.canvas;
    $('report-message').textContent = state.numericColumns.length
      ? 'Open Plot, choose a chart, then select its fields.'
      : 'Select a table with numeric values in Data view.';
    canvas.sync(page, layout, others, {summary, error}, pendingCell, pendingCard, current.active);
    raceStage.keep(new Set(page.visuals.map((_, visual) => index + ':' + visual)));
    frameStage.keep(new Set(page.visuals.map((_, visual) => index + ':' + visual)));
    const selectedKey = index + ':' + page.selected;
    racePlayer?.sync(raceStage.view(selectedKey));
    framePlayer?.sync(frameStage.view(selectedKey));
  }
  // Cross-filtering. A plot is shown as a picture, so the outlines of its marks are read from the SVG the engine sent
  // (each mark carries the number of the row it draws) and a click is matched against them. The picked categories
  // stay at full strength; the other marks of the clicked plot are veiled.
  let currentPick = null, currentDrill = null;
  function syncPick() {
    $('pick-summary').textContent = currentPick ? `${currentPick.feature}: ${currentPick.values.join(', ')}` : 'Nothing selected.';
    $('pick-clear').disabled = !currentPick;
  }
  let commandTurn = 0, refreshing = false;
  async function command(action, params = {}) {
    if (action && !current) return;
    if (busy) {
      // Finishing a rename on blur can coincide with selecting a different
      // tab. These commands leave indices stable, so preserve their order.
      if (['select', 'rename'].includes(pendingAction)) pendingTabs.push({action, params});
      return;
    }
    // A new card made while an empty cell of a card is picked goes into that cell, inside the card.
    if (action === 'addCard' && pendingCard && pendingCell) { params = {...params, name: pendingCard, cell: pendingCell}; action = 'nestCard'; }
    // A container made while an empty item of a container is picked goes into that item: its direction travels as `heights`.
    if (action === 'addContainer' && pendingCard && pendingCell) { params = {heights: params.name, columns: params.columns, name: pendingCard, cell: pendingCell}; action = 'nestCard'; }
    // A refresh only reads the page, so it does not lock the controls; an action started meanwhile makes its reply stale.
    const refresh = !action;
    if (refresh && refreshing) return;   // a refresh already on its way answers this one too
    const turn = ++commandTurn;
    if (refresh) refreshing = true;
    if (!refresh) {
      pendingAction = action;
      busy = true;
      syncPageActions();
    }
    $('report-view').setAttribute('aria-busy', 'true');
    try {
      if (action === 'removeVisual' && !await BIUI.confirm({title: 'Remove plot?', accept: 'Remove',
          destructive: true, message: 'Remove this plot from the page? This can’t be undone.'})) return;
      if (action === 'remove') {
        const page = current.pages[params.index ?? current.active];
        if (!await BIUI.confirm({title: 'Remove page?', accept: 'Remove', destructive: true,
          message: '“' + page.name + '” will be removed from this project. This can’t be undone.'})) return;
      }
      const body = action ? new URLSearchParams({action, index: current.active, ...params}) : undefined;
      const reply = await request('/api/report', body);
      const result = reply.canvasOnly && lastResult ? withBoxes(reply) : reply;
      if (refresh && turn !== commandTurn) return;
      if (action && result.canUndo !== undefined) { $('undo').disabled = !result.canUndo; $('redo').disabled = !result.canRedo; }
      if (action) { pendingCell = 0; pendingCard = ''; }
      const visualEdit = action === 'layout' || action?.endsWith('Visual') || action?.endsWith('Card') || action === 'bind' || action === 'insert';
      const localEdit = visualEdit || ['formatChart', 'setDefaults', 'setPageDefaults', 'filterPage', 'slicer', 'pick', 'drill', 'levels', 'bookmark', 'parameter', 'pageHeading', 'pageLink', 'tooltip', 'reportSetting', 'theme', 'columnDefault', 'rename', 'tabColour', 'lock', 'unlock'].includes(action) ||
        (['remove', 'hide'].includes(action) && Number(params.index ?? current.active) !== Number(current.active));
      draw(result, !!action && !visualEdit && !['colour', 'formatChart', 'slicer', 'pick', 'drill', 'levels', 'bookmark', 'parameter', 'pageHeading', 'pageLink', 'tooltip'].includes(action) && activeView === 'report', localEdit);
      if (visualEdit && action !== 'layout') canvas.focus(action);
      if (action) notice(action === 'remove' ? 'Page removed' : '');
    } catch (error) { notice(error.message, true); }
    finally {
      if (refresh) refreshing = false;
      else {
        busy = false;
        syncPageActions();
      }
      if (!refresh || turn === commandTurn) $('report-view').removeAttribute('aria-busy');
      const next = refresh ? undefined : pendingTabs.shift();
      if (next) command(next.action, next.params);
    }
  }
  for (const control of document.querySelectorAll('[data-page-action]'))
    control.addEventListener('click', () => command(control.dataset.pageAction));
  $('page-bind').addEventListener('submit', event => {
    event.preventDefault();
    const adding = pendingCell || !current.pages[current.active].table || event.submitter === $('plot-add');
    command(adding ? 'insert' : 'bind', {...readBindings(), plot: selectedPlot.id, cell: pendingCell, name: pendingCard});
  });
  // The right rail names what the inspector shows: data tools, a plot's style, the page, its layers, or the settings.
  let mode = '';
  function showInspector(pages, chart = false, extra) {
    if (extra !== undefined) mode = extra;
    else if (chart || !pages) mode = '';
    const special = pages && !chart ? mode : '';
    styleCommand.setAttribute('aria-pressed', String(chart));
    styleCommand.classList.toggle('active', chart);
    inspector.hidden = !pages || !!special;
    $('data-inspector').hidden = pages || chart;
    $('plot-style').hidden = !chart;
    $('layers-inspector').hidden = special !== 'layers';
    highlightFamily();
    const shown = special || (chart ? 'style' : pages ? 'page' : 'data');
    for (const icon of document.querySelectorAll('[data-rail]'))
      icon.toggleAttribute('aria-current', icon.dataset.rail === shown);
  }
  const railModes = {
    data: () => showRibbon('data'),
    style: () => { showRibbon('plot'); openStyle(); },
    page: () => { showRibbon('view'); showInspector(true, false, ''); },
    layers: () => { showRibbon('view'); showInspector(true, false, 'layers'); }
  };
  for (const icon of document.querySelectorAll('[data-rail]'))
    icon.addEventListener('click', () => railModes[icon.dataset.rail]());
  return {separators: {get list() { return state.separators.list; }, get pair() { return state.separators.pair; }}, showInspector, mountFormat, openRail: name => railModes[name](), openSettings: () => $('settings-dialog').showModal(), show(visible) {
    if (!plotting()) pendingCell = 0;
    showInspector(visible);
    const context = visible ? 'pages' : 'grid';
    for (const element of document.querySelectorAll('[data-workspace]'))
      element.hidden = element.dataset.workspace !== context;
    $('project-pages').hidden = !visible;
    $('steps-open').hidden = visible;
    if (visible) $('project-steps').hidePopover?.();
    const projectLink = $('project-link');
    projectLink.href = visible ? '#project-pages' : '#steps';
    projectLink.title = visible ? 'Project pages' : 'Project steps';
    projectLink.setAttribute('aria-label', projectLink.title);
    $('report-view').hidden = !visible;
    document.querySelector('.layout').classList.toggle('report-mode', visible);
    $('undo').disabled = !state?.canUndo;
    $('redo').disabled = !state?.canRedo;
    // On the Pages view the top-bar button shares the dashboard; on a table it exports that table's rows.
    $('export').disabled = !visible && !state?.table;
    const exportLabel = visible ? 'Share dashboard' : 'Export view';
    $('export').title = exportLabel;
    $('export').setAttribute('aria-label', exportLabel);
    if (visible) { syncPageActions(); command(); }
  }};
}

// Application settings belong to this computer and browser, not to a project. One schema drives the form and the defaults.
const applicationSections = [
  {id: 'appearance', fields: [
    {key: 'scale', label: 'Interface size (%)', control: 'Slider', initial: '100', min: 80, max: 130, choices: [], swatches: {}, visibleIf: '', mark: ''}]},
  {id: 'animation', fields: [
    {key: 'autoplay', label: 'Play animations automatically', control: 'Toggle', initial: 'true', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''}]},
  {id: 'data', fields: [
    {key: 'importLimit', label: 'Largest file to open (MB)', control: 'NumberInput', initial: '', min: 1, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'importRows', label: 'Rows to read (first N; blank reads all)', control: 'NumberInput', initial: '', min: 1, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''}]},
  {id: 'reading', fields: [
    {key: 'csvDelimiter', label: 'Delimiter', control: 'Dropdown', initial: 'auto', min: 0, max: 0, choices: ['auto', 'comma', 'semicolon', 'tab', 'bar'], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvDecimal', label: 'Decimal mark', control: 'Dropdown', initial: 'point', min: 0, max: 0, choices: ['point', 'comma'], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvThousands', label: 'Thousands separator', control: 'Dropdown', initial: 'none', min: 0, max: 0, choices: ['none', 'comma', 'point', 'space', 'apostrophe'], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvHeader', label: 'First row holds the column names', control: 'Toggle', initial: 'true', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvDayFirst', label: 'Day comes before month in dates', control: 'Toggle', initial: 'false', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvComment', label: 'Skip lines that start with', control: 'Dropdown', initial: 'none', min: 0, max: 0, choices: ['none', 'hash', 'percent', 'semicolon'], swatches: {}, visibleIf: '', mark: ''},
    {key: 'readDetect', label: 'Detect column types (off keeps every column as text)', control: 'Toggle', initial: 'true', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'excelHeader', label: 'Excel: first row holds the column names', control: 'Toggle', initial: 'true', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'excelHeaderRow', label: 'Excel: header row number', control: 'NumberInput', initial: '1', min: 1, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'excelBlock', label: 'Excel: find the table inside the sheet', control: 'Toggle', initial: 'false', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'excelDates', label: 'Excel: read date-formatted cells as dates', control: 'Toggle', initial: 'false', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvUsualMissing', label: 'Read NA, N/A, None and null text as missing', control: 'Toggle', initial: 'true', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''},
    {key: 'csvMissing', label: 'Also read as missing (separated by commas)', control: 'TextInput', initial: '', min: 0, max: 0, choices: [], swatches: {}, visibleIf: '', mark: ''}]}
];
// The report's settings as last drawn, read where a click or an operation form needs them.
let reportSettingsNow = {};
const appSettings = (() => {
  const storage = 'plussbi.application';
  const initial = Object.fromEntries(applicationSections.flatMap(section => section.fields.map(field => [field.key, field.initial])));
  let overrides = {};
  try { overrides = JSON.parse(localStorage.getItem(storage)) || {}; } catch { overrides = {}; }
  const get = key => overrides[key] ?? initial[key];
  const apply = () => { document.body.style.zoom = String(Number(get('scale')) / 100); };
  return {
    get, apply, overrides: () => overrides,
    save(values) {
      overrides = values;
      localStorage.setItem(storage, JSON.stringify(values));
      apply();
    }
  };
})();
appSettings.apply();

const mebibyte = 1024 * 1024;
// The largest file this editor will take: the Settings value, never above what this computer can hold.
function importLimitBytes() {
  const ceiling = state?.limits?.maxImportBytes;
  if (!Number.isSafeInteger(ceiling) || ceiling <= 0) throw new Error('Editor import limit is unavailable. Reload the workspace.');
  const asked = Number(appSettings.get('importLimit')) * mebibyte;
  return asked > 0 ? Math.min(asked, ceiling) : ceiling;
}
// Only the first rows of a file, when Settings asks for it: a quick look at a large file.
const importRows = () => { const asked = Math.floor(Number(appSettings.get('importRows'))); return asked >= 1 ? asked : 0; };
const hexText = text => [...new TextEncoder().encode(text)].map(byte => byte.toString(16).padStart(2, '0')).join('');
const importHeaders = name => ({'X-PlussBI-Filename': encodeURIComponent(name), 'X-PlussBI-Import-Limit': String(importLimitBytes()),
  ...(importRows() ? {'X-PlussBI-Import-Rows': String(importRows())} : {}),
  'X-PlussBI-Import-Delimiter': appSettings.get('csvDelimiter'), 'X-PlussBI-Import-Decimal': appSettings.get('csvDecimal'),
  'X-PlussBI-Import-Thousands': appSettings.get('csvThousands'), 'X-PlussBI-Import-Comment': appSettings.get('csvComment'),
  'X-PlussBI-Import-Header': appSettings.get('csvHeader'), 'X-PlussBI-Import-Detect': appSettings.get('readDetect'), 'X-PlussBI-Import-ExcelBlock': appSettings.get('excelBlock'), 'X-PlussBI-Import-ExcelDates': appSettings.get('excelDates'), 'X-PlussBI-Import-Dayfirst': appSettings.get('csvDayFirst'), 'X-PlussBI-Import-UsualMissing': appSettings.get('csvUsualMissing'),
  'X-PlussBI-Import-Missing': appSettings.get('csvMissing').split(',').map(item => item.trim()).filter(Boolean).map(hexText).join(',')});
const importedMessage = plural => (plural ? 'Tables imported' : 'Table imported') + (importRows() ? ` (first ${importRows().toLocaleString()} rows)` : '');
const overLimit = (name, size) => `${name} is ${(size / mebibyte).toFixed(1)} MB, over the ${Math.round(importLimitBytes() / mebibyte)} MB limit. Change it under Settings, Data.`;
function describeImportLimit() {
  const ceiling = state?.limits?.maxImportBytes, memory = state?.limits?.memoryBytes;
  if (!ceiling) return;
  const share = memory ? ` This computer has ${(memory / 1024 ** 3).toFixed(0)} GB of memory, so the most it can take is ${Math.round(ceiling / mebibyte)} MB (1/${Math.round(memory / ceiling)} of it).` : '';
  $('import-limit-note').textContent = `Leave blank to allow ${Math.round(ceiling / mebibyte)} MB. A file is read, parsed and copied into the project, so it needs several times its own size in memory.${share}`;
}

const ribbonSections = () => [...document.querySelectorAll('.ribbon-tab[id]:not(.file-tab)')].map(tab => tab.id.slice('ribbon-'.length));

function showRibbon(section) {
  // File is a menu, not a tab: it keeps the tab that was open, except that the view and plot tabs hand over to Data, where its folder browser lives.
  const current = document.querySelector('.ribbon-tab.active:not(.file-tab)')?.id.slice('ribbon-'.length);
  const shown = section === 'file' ? (['view', 'plot', 'insert'].includes(current) ? 'data' : current || 'home') : section;
  for (const name of ribbonSections()) {
    const selected = name === shown;
    $(`ribbon-${name}`).classList.toggle('active', selected);
    $(`ribbon-${name}`).setAttribute('aria-pressed', String(selected));
    $(`ribbon-${name}-commands`).hidden = !selected;
  }
  if (['view', 'plot', 'insert'].includes(shown)) showView('report');
  else if (activeView === 'report' || (activeView === 'relations' && shown !== 'data')) showView('data');
  reportView.showInspector(activeView === 'report', false, '');
  // File replaces the inspector with its own folder browser; every other tab gives the inspector back.
  if (section === 'file') {
    for (const pane of document.querySelectorAll('.inspector-content')) pane.hidden = pane.id !== 'file-inspector';
    $('data-inspector').hidden = true;
  } else $('file-inspector').hidden = true;
  ribbonScroll.update();
}

function syncDensity() {
  document.body.classList.toggle('comfortable', !$('row-density').checked);
  if (gridView) loadGrid(gridView, true);
}

// The kinds of file a table can be read from; a name ending in .gz is the same kind once decompressed. Mirrors EditorPolicy::import_kind.
function importKind(name) {
  const found = /\.(csv|xlsx|sql)(\.gz)?$/i.exec(name);
  return found ? {csv: 'csv', xlsx: 'excel', sql: 'sql'}[found[1].toLowerCase()] : null;
}
// A file that holds several tables lists them to choose from: a workbook has sheets, a SQL dump has tables.
const tableChoices = {
  excel: {endpoint: '/api/excel/sheets', title: 'Excel import', heading: 'Sheets', noun: 'sheet', list: 'sheets', header: true},
  sql: {endpoint: '/api/sql/tables', title: 'SQL dump import', heading: 'Tables', noun: 'table', list: 'tables', header: false},
};
let excelPending = null;
// `source` is {bytes} for a file the browser read, {path} for a file the editor reads from this computer, or {url} for one on the web.
async function openTableChoice(kind, name, source) {
  const choice = tableChoices[kind];
  const where = source.path ? '?path=' + encodeURIComponent(source.path) : source.url ? '?url=' + encodeURIComponent(source.url) : '';
  const listed = await request(choice.endpoint + where, source.bytes ?? '', importHeaders(name));
  excelPending = {name, source, kind};
  const panel = $('excel-panel');
  panel.querySelector(':scope > summary').textContent = choice.title;
  $('section-excel-sheets').textContent = choice.heading;
  $('excel-import').textContent = `Import selected ${choice.list}`;
  $('excel-header-section').hidden = !choice.header;
  $('excel-dates-section').hidden = !choice.header;    // only a workbook has date-formatted cells
  $('excel-dates').checked = appSettings.get('excelDates') === 'true';
  $('excel-file').textContent = name;
  $('excel-header').checked = appSettings.get('excelHeader') === 'true';
  $('excel-header-row').value = appSettings.get('excelHeaderRow') || '1';
  $('excel-header-row').disabled = !$('excel-header').checked;
  const list = $('excel-sheets');
  list.replaceChildren();
  for (const item of listed[choice.list]) {
    const row = document.createElement('label');
    const box = document.createElement('input');
    box.type = 'checkbox';
    box.value = item.name;
    box.checked = true;
    row.append(box, ` ${item.name} (${Number(item.rows).toLocaleString()} rows, ${item.columns} columns)`);
    list.append(row);
  }
  openTool(panel, true);
}
// Opens the choice for a file of a kind that has one; false for a file that is one table.
async function openIfSeveral(name, source) {
  const kind = importKind(name);
  if (kind !== 'excel' && kind !== 'sql') return false;
  await openTableChoice(kind, name, source);
  return true;
}

function openTool(panel, reveal = false, focusId = panel.dataset.focus) {
  if (activeView === 'report') showRibbon('data');
  const label = panel.querySelector(':scope > summary').textContent;
  for (const item of document.querySelectorAll('.inspector .tool-panel')) {
    item.hidden = item !== panel;
  }
  formulaEditor.collapse();
  expressionWorkspace.show(panel);
  toolSections.mount(panel);
  panel.open = true;
  $('tool-menu-trigger').firstChild.textContent = `${label} `;
  $('tool-menu-trigger').setAttribute('aria-expanded', 'false');
  if ($('tool-menu').matches(':popover-open')) $('tool-menu').hidePopover();
  $('inspector-scroll').scrollTop = 0;
  if (matchMedia('(max-width: 1100px)').matches)
    panel.closest('.inspector').scrollIntoView({block: 'nearest'});
  const target = focusId ? $(focusId) :
    panel.querySelector('.tool-body :is(input, select, button):not([hidden])');
  toolSections.focus(target, reveal);
}

function syncNumberFormatControls() {
  const columnScope = !$('format-scope').checked;
  const column = $('format-column').value;
  const inherited = columnScope && !state?.columnFormats?.[column];
  const format = (columnScope && state?.columnFormats?.[column]) || state?.numberFormat ||
    {style: 'general', decimals: 2, grouping: true, negativeParentheses: false, currency: 'CAD', scale: 'none', showUnit: true};
  $('format-column-field').hidden = !columnScope;
  BIControls.syncPickers($('format-column-field'));
  $('format-style').querySelector('option[value="inherit"]').hidden = !columnScope;
  $('format-style').value = inherited ? 'inherit' : format.style;
  $('format-decimals').value = format.decimals;
  $('format-grouping').checked = format.grouping;
  $('format-parentheses').checked = format.negativeParentheses;
  $('format-unit').checked = format.showUnit !== false;
  $('format-currency').value = format.currency;
  $('format-scale').value = format.scale || 'none';
  updateNumberFormatInputs();
}

function updateNumberFormatInputs() {
  const style = $('format-style').value;
  const scaled = $('format-scale').value !== 'none';
  const disabled = (style === 'general' && !scaled) || style === 'inherit';
  $('format-scale').disabled = style === 'percent' || style === 'inherit';
  $('format-decimals').disabled = disabled;
  decimalsControl?.sync();
  $('format-grouping').disabled = disabled;
  $('format-parentheses').disabled = disabled;
  $('format-unit').disabled = !scaled || style === 'inherit' || style === 'percent';
  $('format-currency').disabled = style !== 'currency';
}

function initializeToolMenu() {
  const menu = $('tool-menu');
  for (const panel of document.querySelectorAll('.inspector .tool-panel')) {
    const label = panel.querySelector('summary').textContent;
    const option = document.createElement('button');
    option.type = 'button';
    option.setAttribute('role', 'menuitem');
    option.textContent = label;
    const open = () => openTool(panel);
    option.addEventListener('click', open);
    if (panel.dataset.command) $('toolbar-' + panel.dataset.command).addEventListener('click', open);
    menu.append(option);
  }
  for (const command of document.querySelectorAll('.ribbon-commands [data-panel]'))
    command.addEventListener('click', () => {
      // A tool works on the rows, so a command picked while the diagram or the quality view is open returns to the rows first.
      if (['relations', 'quality'].includes(activeView)) showView('data');
      openTool($(command.dataset.panel), true, command.dataset.focus);
    });
  $('tool-menu-trigger').addEventListener('click', () => {
    if (menu.matches(':popover-open')) { menu.hidePopover(); return; }
    BIUI.showMenu(menu, $('tool-menu-trigger'));
    $('tool-menu-trigger').setAttribute('aria-expanded', 'true');
  });
  menu.addEventListener('toggle', () => {
    $('tool-menu-trigger').setAttribute('aria-expanded', String(menu.matches(':popover-open')));
  });
}

async function loadQuality() {
  const panel = $('quality');
  panel.replaceChildren();
  if (!state?.table) {
    panel.textContent = 'Import a CSV or Excel file to inspect data quality.';
    return;
  }
  // A table of millions of rows takes a while to count; say so rather than show an empty panel.
  panel.textContent = 'Counting missing values, non-finite numbers and duplicate rows in every column…';
  const report = await request('/api/quality');
  panel.replaceChildren();
  const heading = document.createElement('p');
  heading.className = 'quality-summary';
  heading.textContent = `${report.rows} rows · ${report.columns.length} columns · ${report.duplicateRows} duplicate rows`;
  const grid = document.createElement('div');
  grid.className = 'quality-grid';
  const table = document.createElement('table');
  const header = document.createElement('thead');
  const headerRow = document.createElement('tr');
  for (const label of ['Column', 'Kind', 'Null', 'NaN', '+∞', '−∞']) {
    const cell = document.createElement('th');
    cell.scope = 'col';
    cell.textContent = label;
    headerRow.append(cell);
  }
  header.append(headerRow);
  const body = document.createElement('tbody');
  for (const column of report.columns) {
    const row = document.createElement('tr');
    for (const value of [column.name, column.kind, column.null, column.nan,
      column.positiveInf, column.negativeInf]) {
      const cell = document.createElement('td');
      cell.textContent = String(value);
      if (typeof value === 'number') {
        cell.className = value ? 'quality-count has-issues' : 'quality-count';
        const percent = document.createElement('small');
        percent.textContent = ` ${report.rows ? (100 * value / report.rows).toFixed(1) : '0.0'}%`;
        cell.append(percent);
      }
      row.append(cell);
    }
    body.append(row);
  }
  table.append(header, body);
  grid.append(table);
  panel.append(heading, grid);
  const fixes = [];
  for (const item of report.suggestions) fixes.push({where: 'Table', ...item});
  for (const column of report.columns)
    for (const item of column.suggestions) fixes.push({where: column.name, ...item});
  if (fixes.length) {
    const list = document.createElement('div');
    list.className = 'quality-suggestions';
    const title = document.createElement('h3');
    title.textContent = 'Suggestions';
    list.append(title);
    for (const fix of fixes) {
      const row = document.createElement('div');
      const button = document.createElement('button');
      button.type = 'button';
      button.textContent = 'Apply';
      button.addEventListener('click', () => {
        const body = new URLSearchParams({id: fix.operation});
        fix.args.forEach((value, index) => body.set('arg' + index, value));
        act('/api/operation', body, {'Content-Type': 'application/x-www-form-urlencoded'}, 'Suggestion applied');
      });
      row.append(`${fix.where}: ${fix.label} `, button);
      list.append(row);
    }
    panel.append(list);
  }
}

// Whether the project holds changes that are not saved; closing the page then asks first, as a document does.
let unsavedWork = false;
window.addEventListener('beforeunload', event => {
  if (!unsavedWork) return;
  event.preventDefault();
  event.returnValue = '';
});

async function request(path, body, headers = {}) {
  const response = await fetch(path, {method: body === undefined ? 'GET' : 'POST', body,
    headers: {'X-PlussBI-Client': 'editor', ...headers}, cache: 'no-store'});
  const data = await response.json();
  const recovery = response.headers?.get('X-PlussBI-Recovery');
  if (recovery === 'saved' && response.ok) unsavedWork = true;
  if (path === '/api/save' && response.ok) unsavedWork = false;
  if (recovery || path === '/api/save') {
    const failed = !response.ok || recovery === 'failed';
    const status = $('save-status');
    status.classList.toggle('error', failed);
    status.textContent = failed ? 'Changes in memory only. Try Save.' :
      path === '/api/save' ? 'Project saved' : 'Recovery copy saved';
  }
  if (!response.ok) throw Object.assign(new Error(data.error || 'Request failed'), {data});
  return data;
}

// Ribbon shortcuts and the full catalogue use the same field definitions,
// column eligibility, validation metadata and submission path.
function renderOperations() {
  for (const form of document.querySelectorAll('form[data-operations]')) {
    const {operations, category} = form.dataset;
    const entries = state.operations.filter(op =>
      (!operations || op.id === operations) && (!category || op.categoryId === category));
    const select = form.querySelector('[data-operation-select]');
    if (!entries.length) {
      form.querySelector('[role="status"]').textContent = 'No operations available.';
      form.querySelector('button[type="submit"]').disabled = true;
      continue;
    }
    if (select) {
      const previous = select.value;
      select.replaceChildren();
      const groups = new Map();
      for (const op of entries) {
        if (!category && !groups.has(op.category)) {
          const group = document.createElement('optgroup');
          group.label = op.category;
          group.dataset.path = JSON.stringify(op.categoryPath);
          groups.set(op.category, group);
          select.append(group);
        }
        (groups.get(op.category) || select).append(new Option(op.label, op.id));
      }
      if (entries.some(op => op.id === previous)) select.value = previous;
      if (!category)
        BIControls.create('SearchableDropdown', {input: select, title: 'Operation'}).sync();
      select.onchange = () => {
        renderOperationFields(form, entries.find(op => op.id === select.value));
        // Choosing an operation is a request to fill it in, so its parameters must be visible.
        for (let item = form.querySelector('[data-fields]').closest('details'); item; item = item.parentElement?.closest('details'))
          item.open = true;
      };
    }
    renderOperationFields(form, select ? entries.find(op => op.id === select.value) : entries[0]);
  }
}

function renderOperationFields(form, op) {
  const fields = form.querySelector('[data-fields]');
  const submit = form.querySelector('button[type="submit"]');
  const result = form.querySelector('[role="status"]');
  const columns = {column: state.columns, numeric: state.numericColumns, text: state.textColumns, timecolumn: state.dateColumns};
  const previous = fields.dataset.operation === op.id && fields.dataset.table === state.table
    ? new FormData(form) : null;
  fields.dataset.operation = op.id;
  fields.dataset.table = state.table;
  fields.replaceChildren();
  // Optional fields sit under a nested Options section that starts closed; each shows its default.
  let options;
  const controls = op.fields.map((field, i) => {
    const name = 'arg' + i;
    const control = BIControls.resolve(field);
    if (field.optional && !options) {
      options = document.createElement('details');
      options.className = 'operation-options';
      options.dataset.options = '';
      const summary = document.createElement('summary');
      summary.textContent = 'Options';
      const body = document.createElement('div');
      options.append(summary, body);
      fields.append(options);
      options.open = fields.dataset.optionsOpen === 'true';
      options.addEventListener('toggle', () => { fields.dataset.optionsOpen = String(options.open); });
    }
    return BIControls.create(control, {
      field, name, previous: previous?.get(name) ?? (field.optional ? (field.label === 'Year starts in' ? reportSettingsNow.fiscalStart || field.initial : field.initial) : undefined), id: form.id + '-' + name,
      host: field.optional ? options.querySelector('div') : fields,
      separators: reportView.separators, hint: '',
      report: message => { result.textContent = message; }
    });
  });
  const inputs = controls.map(control => control.input);
  op.fields.forEach((field, i) => { if (field.optional) inputs[i].required = false; });   // an option may be left empty
  function updateColumns(start) {
    const selected = new Set();
    let message = '';
    op.fields.forEach((field, i) => {
      const input = inputs[i];
      if (field.type === 'positive' && field.max < field.min) message = 'The table has no rows.';
      if (field.valueFrom !== undefined) {
        const source = inputs[field.valueFrom].value;
        if (!controls[i].update(BIControls.columnType(state, source)))
          message ||= 'Choose a supported column.';
      }
      if (field.type === 'name' && !input.value.trim()) message ||= 'Name the new column to continue.';
      if (field.type === 'columns' || field.type === 'aggregates') {
        controls[i].setOptions(state.columns);
        if (!input.value) message ||= field.type === 'columns' ? 'Choose at least one column.' : 'Add at least one calculation.';
        return;
      }
      if (!columns[field.type]) return;
      if (i >= start) {
        const prior = input.value || previous?.get(input.name);
        input.replaceChildren();
        for (const value of columns[field.type]) {
          if (!field.distinct || !selected.has(value)) input.add(new Option(value, value));
        }
        if (prior && [...input.options].some(option => option.value === prior)) input.value = prior;
      }
      controls[i].sync();
      if (!input.options.length) message ||= 'No matching column for ' + field.label.toLowerCase() + '.';
      if (!input.value) message ||= 'Choose a field for ' + field.label.toLowerCase() + '.';
      selected.add(input.value);
    });
    submit.disabled = !state.table || !!message;
    result.textContent = !state.table ? 'Load a table to begin.' : message ||
      (fields.querySelector('.field-zone')
        ? 'Drag column headers here or choose fields from the menus.'
        : '');
  }
  inputs.forEach((input, i) => {
    if (op.fields[i].type === 'name') input.addEventListener('input', () => updateColumns(inputs.length));
    if (columns[op.fields[i].type] || op.fields[i].type === 'columns' || op.fields[i].type === 'aggregates')
      input.addEventListener('change', () => updateColumns(i + 1));
  });
  updateColumns(0);
  form.onsubmit = event => {
    event.preventDefault();
    // Only the indexed argument fields are the operation's; a radio group that stands in for the operation chooser is not.
    const body = new URLSearchParams([...new FormData(form)].filter(([key]) => /^arg\d+$/.test(key)));
    body.set('id', op.id);
    act('/api/operation', body, {'Content-Type': 'application/x-www-form-urlencoded'}, 'Operation applied');
  };
}

// Append: the other tables of the project.
const tableLabel = table => table?.title || table?.name || '';
const tableNamed = name => (state?.tables || []).find(item => item.name === name);
function setupAppend() {
  const names = (state?.tables || []).map(t => t.name ?? t).filter(name => name !== state?.table);
  const keep = $('append-table').value;
  const option = n => new Option(tableLabel(tableNamed(n)) || n, n);
  $('append-table').replaceChildren(...names.map(option));
  if (names.includes(keep)) $('append-table').value = keep;
  const removable = (state?.tables || []).map(t => t.name ?? t);
  $('remove-table').replaceChildren(...removable.map(option));
  $('remove-table').value = state?.table;
  const picked = $('title-table').value || state?.table;
  $('title-table').replaceChildren(...removable.map(option));
  if (removable.includes(picked)) $('title-table').value = picked;
  $('title-text').value = tableNamed($('title-table').value)?.title || '';
}
function render(next) {
  state = next;
  setupAppend();   // the table lists of the Tables panel follow the workspace
  reportView.mountFormat(next);
  expressionWorkspace?.sync(next);
  decimalsControl ??= BIControls.create('NumericStepper', {
    input: $('format-decimals'), field: {label: 'decimal places', min: $('format-decimals').min,
      max: next.limits.maxFormatDecimals}
  });
  renderOperations();
  const shown = next.tables.find(item => item.name === next.table);
  $('table-name').textContent = tableLabel(shown) || 'Your data view';

  $('top-project-name').textContent = next.file?.split(/[\\/]/).at(-1) || 'Untitled project';
  $('crumb-table').textContent = tableLabel(shown) || 'Untitled';
  $('source-count').textContent = String(next.tables.length);
  describeImportLimit();
  $('sources').replaceChildren();
  for (const table of next.tables) {
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'source-item source-table';
    button.setAttribute('aria-current', String(table.name === next.table));
    const glyph = document.createElement('span');
    glyph.className = 'source-glyph';
    glyph.textContent = '▦';
    const label = document.createElement('span');
    label.className = 'source-label';
    label.textContent = tableLabel(table);
    if (table.title) {   // the data source keeps its own name, always visible under the title
      const alias = document.createElement('small');
      alias.className = 'source-alias';
      alias.textContent = table.name;
      label.append(alias);
    }
    button.title = table.name;
    const count = document.createElement('small');
    count.textContent = String(table.rows);
    button.append(glyph, label, count);
    button.addEventListener('click', () => act('/api/table/select', new URLSearchParams({name: table.name}),
      {'Content-Type': 'application/x-www-form-urlencoded'}, `Showing ${table.name}`));
    $('sources').append(button);
  }
  $('step-count').textContent = String(next.steps.length);
  refreshColumns();
  $('project-path').textContent = `Project: ${next.file}`;
  const count = document.createElement('p');
  count.className = next.table ? 'count' : 'empty';
  count.textContent = next.table
    ? (next.previewStep ? 'Preview after selected step' : 'Final view') +
      ` · ${next.previewCount} rows · ${next.previewFeatures} columns`
    : 'Import a CSV or Excel file to start exploring your data.';
  $('preview').replaceChildren(count);
  if (next.table) {
    const grid = document.createElement('div');
    grid.className = 'data-grid';
    grid.setAttribute('role', 'region');
    grid.setAttribute('aria-label', 'Data grid');
    grid.tabIndex = 0;
    $('preview').append(grid);
  }
  const measures = $('measures');
  measures.replaceChildren();
  measures.hidden = !next.measures?.length;
  for (const measure of next.measures || []) {
    const card = document.createElement('div');
    card.className = 'measure-card';
    const name = document.createElement('strong');
    name.textContent = measure.name;
    const value = document.createElement('span');
    value.textContent = Number(measure.value).toLocaleString();
    card.append(name, value);
    measures.append(card);
  }
  mountGrid();
  const previous = $('column').value;
  $('column').replaceChildren();
  $('keep-columns').replaceChildren();
  for (const name of next.columns) {
    const option = document.createElement('option');
    option.value = name;
    option.textContent = name;
    $('column').append(option);
    const keep = option.cloneNode(true);
    keep.selected = true;
    $('keep-columns').append(keep);
  }
  const previousFormatColumn = formatTableName === next.table ? $('format-column').value : '';
  formatTableName = next.table;
  $('format-column').replaceChildren();
  for (const name of next.numericColumns || [])
    $('format-column').add(new Option(name, name));
  if (next.numericColumns?.includes(previousFormatColumn)) $('format-column').value = previousFormatColumn;
  syncNumberFormatControls();
  if (next.columns.includes(previous)) $('column').value = previous;
  const previousRight = $('join-right').value;
  const previousLeftKey = $('join-left-key').value;
  const previousRightKey = $('join-right-key').value;
  $('join-right').replaceChildren();
  $('join-left-key').replaceChildren();
  for (const name of next.columns) $('join-left-key').add(new Option(name, name));
  if (next.columns.includes(previousLeftKey)) $('join-left-key').value = previousLeftKey;
  for (const table of next.tables) {
    if (table.name !== next.table) $('join-right').add(new Option(table.name, table.name));
  }
  if (next.tables.some(table => table.name === previousRight && table.name !== next.table))
    $('join-right').value = previousRight;
  const right = next.tables.find(table => table.name === $('join-right').value);
  $('join-right-key').replaceChildren();
  for (const name of right?.columns || []) $('join-right-key').add(new Option(name, name));
  if (right?.columns.includes(previousRightKey)) $('join-right-key').value = previousRightKey;
  if (previousRight !== right?.name || !next.columns.includes(previousLeftKey) ||
      !right?.columns.includes(previousRightKey))
    suggestJoinKeys(next.columns, right?.columns || [], right?.name);
  BIControls.syncPickers(document);
  $('join-audit').replaceChildren();
  $('join-tables').disabled = !right || !next.columns.length || !right.columns.length;
  $('inspect-join').disabled = $('join-tables').disabled;
  $('steps').replaceChildren();
  $('steps-list').replaceChildren();
  $('steps-empty').hidden = next.steps.length > 0;
  $('steps-popover-empty').hidden = next.steps.length > 0;
  const stepItem = (step, index) => {
    const item = document.createElement('li');
    const label = document.createElement('span');
    label.textContent = step.kind === 'operation'
      ? [next.operations.find(op => op.id === step.relation).label, ...step.columns].join(' · ')
      : step.kind === 'formula_column'
      ? `Formula column ${step.feature} = ${step.value}`
      : step.kind === 'formula_measure'
        ? `Measure ${step.feature} = ${step.value}`
        : step.kind === 'formula_table'
          ? `Table formula = ${step.value}`
        : step.kind === 'calculate'
      ? `Calculate ${step.columns[0]} from ${step.feature}`
      : step.kind === 'summarize'
        ? `${step.relation} of ${step.feature} by ${step.value}`
        : step.kind === 'filter'
      ? `${step.feature} ${step.relation.replace('_', ' ')} ${step.value}`
      : step.kind === 'fill_null'
        ? `Fill nulls in ${step.feature} with ${step.value}`
        : step.kind === 'drop_null'
          ? `Remove rows with null ${step.feature}`
          : step.kind === 'duplicates'
            ? 'Remove duplicate rows'
            : step.kind === 'sort'
        ? `Sort ${step.feature} ${step.ascending ? 'ascending' : 'descending'}`
        : `Keep ${step.columns.join(', ')}`;
    const description = label.textContent;
    const preview = document.createElement('button');
    preview.type = 'button';
    preview.textContent = 'Preview';
    preview.setAttribute('aria-label', `Preview after ${label.textContent}`);
    preview.setAttribute('aria-pressed', String(next.previewStep === step.id));
    preview.addEventListener('click', () => act('/api/step/preview', new URLSearchParams({id: step.id}),
      {'Content-Type': 'application/x-www-form-urlencoded'}, 'Showing selected step'));
    const remove = document.createElement('button');
    remove.type = 'button';
    remove.textContent = 'Remove';
    remove.setAttribute('aria-label', `Remove step ${label.textContent}`);
    remove.addEventListener('click', async () => {
      await act('/api/step/remove', new URLSearchParams({id: step.id}),
        {'Content-Type': 'application/x-www-form-urlencoded'}, 'Step removed');
      if (editingId === step.id) stopEditing();
    });
    item.append(label, preview);
    if (step.kind === 'filter') {
      const edit = document.createElement('button');
      edit.type = 'button';
      edit.textContent = 'Edit';
      edit.setAttribute('aria-label', `Edit filter ${label.textContent}`);
      edit.addEventListener('click', () => {
        openTool($('filter-panel'), true);
        editingId = step.id;
        $('column').value = step.feature;
        BIControls.syncPickers($('column').closest('details'));
        criteria.sync(state, step);
        $('apply').textContent = 'Update';
        $('cancel-edit').hidden = false;
      });
      item.append(edit);
    }
    // Order matters: a step can only move where the table still evaluates, and the server says when it cannot.
    const move = (text, label, to, disabled) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.textContent = text;
      button.disabled = disabled;
      button.setAttribute('aria-label', `${label}: ${description}`);
      button.addEventListener('click', () => act('/api/step/move', new URLSearchParams({id: step.id, to}),
        {'Content-Type': 'application/x-www-form-urlencoded'}, 'Step moved'));
      return button;
    };
    item.append(move('↑', 'Move earlier', index - 1, index === 0), move('↓', 'Move later', index + 1, index === next.steps.length - 1));
    item.append(remove);
    return item;
  };
  next.steps.forEach((step, index) => {
    $('steps').append(stepItem(step, index));
    $('steps-list').append(stepItem(step, index));
  });
  if (editingId && !next.steps.some(step => step.id === editingId)) stopEditing();
  criteria ??= BIControls.create('FilterCriteria', {
    host: $('filter-value'), column: $('column'), relation: $('relation'), apply: $('apply')
  });
  criteria.sync(next);
  if (!$('join-how').firstChild) BIControls.create('JoinPicker', {
    host: $('join-how'), name: 'join-mode',
    field: {label: 'Keep rows', choices: next.joinModes,
      labels: {inner: 'Matching', left: 'All current', right: 'All other', outer: 'All rows'}}
  });
  $('select-columns').disabled = !next.columns.length;
  $('formula-check').disabled = !next.table;
  $('formula-add').disabled = !next.table;
  $('apply-number-format').disabled = !next.numericColumns?.length;
  $('show-final').disabled = !next.previewStep;
  $('undo').disabled = !next.canUndo;
  $('redo').disabled = !next.canRedo;
  $('export').disabled = !next.table;
  if (activeView === 'report') showView('report');
}

function suggestJoinKeys(leftColumns, rightColumns, rightTable) {
  // A relation between the two tables names the keys; otherwise the columns they share suggest them.
  for (const link of state?.relations || []) {
    const forward = link.left === state.table && link.right === rightTable;
    const backward = link.right === state.table && link.left === rightTable;
    const [leftKey, rightKey] = forward ? [link.leftKey, link.rightKey] : backward ? [link.rightKey, link.leftKey] : [];
    if (leftKey && leftColumns.includes(leftKey) && rightColumns.includes(rightKey)) {
      $('join-left-key').value = leftKey;
      $('join-right-key').value = rightKey;
      return;
    }
  }
  const shared = leftColumns.filter(name => rightColumns.includes(name));
  const suggested = shared.find(name => name.endsWith('_id')) || shared[0];
  if (suggested) {
    $('join-left-key').value = suggested;
    $('join-right-key').value = suggested;
  }
}

function showJoinAudit(report) {
  const panel = $('join-audit');
  panel.replaceChildren();
  const title = document.createElement('strong');
  title.textContent = `${report.cardinality} match`;
  const details = document.createElement('p');
  details.textContent = `${report.leftOrphans} unmatched rows in ${report.left}; ${report.rightOrphans} in ${report.right}. ` +
    `${report.leftMissingKeys + report.rightMissingKeys} rows have empty keys.`;
  panel.append(title, details);
}

function initializeExpressionWorkspace() {
  const workspace = $('expression-workspace');
  const input = $('formula-input');
  const kind = $('formula-kind');
  const modes = BIControls.create('SegmentedControl', {
    host: $('column-modes'), name: 'column-mode',
    field: {label: 'Mode', choices: ['expression', 'conditional', 'examples']}
  }).input;
  formulaEditor = BIControls.create('FormulaEditor', {
    input, expand: $('formula-expand'), columnSection: $('expression-columns'),
    functionSection: $('expression-functions'), popup: $('expression-suggestions')
  });
  let mode = 'expression', draft = '', lastKind = kind.value, calculating = false;
  const generated = (source, expression) => {
    if (mode !== source) return;
    input.value = expression;
    input.dispatchEvent(new Event('input'));
  };
  const assistants = {
    conditional: BIControls.create('ConditionalColumn', {
      host: $('column-conditional'), output: expression => generated('conditional', expression)
    }),
    examples: BIControls.create('ExampleColumn', {
      host: $('column-examples'), output: expression => generated('examples', expression),
      load: body => request('/api/formula/examples', body)
    })
  };
  function activate(next) {
    if (mode === 'expression') draft = input.value;
    const previous = input.value;
    mode = next;
    for (const id of Object.keys(assistants)) $('column-' + id).hidden = mode !== id;
    input.readOnly = $('expression-tools').hidden = mode !== 'expression';
    input.placeholder = input.readOnly ? 'Complete the fields above' : '[Units] × [UnitPrice]';
    if (input.readOnly) {
      input.value = '';
      assistants[mode].sync(state);
    } else {
      input.value = draft || previous;
      input.dispatchEvent(new Event('input'));
    }
  }
  modes.addEventListener('change', event => activate(event.target.value));
  return {
    show(panel) {
      const column = panel === $('calculate-panel');
      if (!column && panel !== $('formula-panel')) return;
      if (!calculating) lastKind = kind.value;
      calculating = column;
      if (workspace.closest('.tool-panel') !== panel) panel.append(workspace);
      $('section-formula-editor').textContent = column ? 'New column' : 'Formula editor';
      $('formula-result').hidden = column;
      $('column-modes').hidden = !column;
      kind.value = column ? 'column' : lastKind;
      kind.dispatchEvent(new Event('change'));
      if (!column && mode !== 'expression') {
        modes.querySelector('[value="expression"]').checked = true;
        activate('expression');
      }
    },
    sync(next) {
      // The columns of tables linked to this one can be read in a formula as table.column.
      formulaEditor.sync({...next, columns: [...next.columns, ...(next.linkedText || []), ...(next.linkedNumeric || [])]});
      if (mode !== 'expression') assistants[mode].sync(next);
    }
  };
}

async function act(path, body, headers, success) {
  try {
    render(await request(path, body, headers));
    if (activeView === 'quality') await loadQuality();
    if (activeView === 'relations') await loadRelations();
    notice(success);
    return true;
  }
  catch (error) {
    notice(error.message, true);
    // A step that failed part way, such as one table of several imported, may still have changed the workspace.
    try { render(await request('/api/state')); } catch { /* the notice above already names the failure */ }
    return false;
  }
}

async function openProject() {
  let startup = await request('/api/start');
  while (startup.status !== 'ready') {
    let decision;
    if (startup.status === 'loading') {   // nothing drawn is kept yet for this project: the data is being read
      notice('Opening the project…');
      await new Promise(done => setTimeout(done, 700));
      startup = await request('/api/start');
      continue;
    }
    if (startup.status === 'failed') throw new Error(startup.error || 'The project could not be opened.');
    if (startup.status === 'recovery') {
      const restore = await BIUI.confirm({title: 'Recover changes?', accept: 'Recover', cancel: 'Discard', dismiss: null,
        message: startup.project + ' has unsaved changes. Discard removes the recovery copy. Escape closes the project.'});
      if (restore === null) throw new Error('Project closed. Recovery copy retained.');
      decision = restore ? 'restore' : 'saved';
      if (restore) unsavedWork = true;
    } else if (startup.status === 'source') {
      const allow = await BIUI.confirm({title: 'Allow external data?', accept: 'Allow once',
        message: 'This project wants to read “' + startup.path + '”. Only allow a source you trust.'});
      if (!allow) throw new Error('Project closed. External data was not loaded.');
      decision = 'allow';
    } else throw new Error('Unknown project status');
    startup = await request('/api/start', new URLSearchParams({decision, path: startup.path}));
  }
  if (startup.loading === 'true') watchLoading();
}

// The project opened from the drawings kept beside it while its data is read; when the data is in, the page is drawn from it.
function watchLoading() {
  notice('Opened from saved views. The data is still loading…');
  const poll = async () => {
    try {
      const now = await request('/api/start');
      if (now.loading === 'true') setTimeout(poll, 1000);
      else location.reload();
    } catch { setTimeout(poll, 1500); }
  };
  setTimeout(poll, 1000);
}

// Persist values and stable control identifiers only. A saved workspace cannot
// supply selectors, event names, HTML, commands or callable expressions.
function workspaceSession() {
  const delayMs = 750;
  const panelKey = element => element?.dataset.command || element?.id;
  const fields = () => document.querySelectorAll(
    '.tool-panel :is(select,input,textarea)[id]:not([type=hidden],[type=file],[type=color]), #workspace-search, #page-search');
  const scrollAreas = () => [$('inspector-scroll'), $('report-inspector').querySelector('.inspector-scroll'),
    $('workspace-home'), $('data-view'), $('page-tabs'), $('page-list'), $('steps'), $('chart-format')];
  const radioKey = field => (field.form?.id || '') + '/' + field.name;
  const radios = () => document.querySelectorAll('.tool-panel input[type=radio]');
  const position = element => element && [element.scrollLeft, element.scrollTop];
  const read = field => field.type === 'checkbox' ? field.checked :
    field.multiple ? [...field.selectedOptions].map(option => option.value) : field.value;
  function snapshot() {
    return JSON.stringify({
      ribbon: document.querySelector('.ribbon-tab.active').id.slice('ribbon-'.length),
      view: activeView, table: state.table, plotStyle: !$('plot-style').hidden,
      panel: panelKey(document.querySelector('.tool-panel:not([hidden])')),
      fields: Object.fromEntries([...fields()].map(field => [field.id, read(field)])),
      choices: Object.fromEntries([...radios()].filter(radio => radio.checked).map(radio => [radioKey(radio), radio.value])),
      sections: toolSections.snapshot(),
      scroll: scrollAreas().map(position),
      grid: gridView && {scroll: gridView.restoreScroll || position(gridView.element),
        widths: [...gridView.widths], selection: [...gridView.selection]}
    });
  }
  function restoreField(field, values) {
    if (!field || !Object.hasOwn(values, field.id)) return;
    const value = values[field.id];
    if (field.type === 'checkbox' && typeof value === 'boolean') field.checked = value;
    else if (field.multiple && Array.isArray(value)) {
      const selected = new Set(value);
      for (const option of field.options) option.selected = selected.has(option.value);
    } else if (typeof value === 'string' && (!field.options || [...field.options].some(option => option.value === value)))
      field.value = value;
    else return;
    field.dispatchEvent(new Event('change', {bubbles: true}));
    if (field.type === 'search') field.dispatchEvent(new Event('input'));
  }
  function restore(saved) {
    if (!saved) return;
    const data = JSON.parse(saved);
    // Restore projects saved before Format moved into Data and Plot.
    if (data.panel === 'settings') data.panel = 'format-panel';
    if (data.ribbon === 'format') {
      data.plotStyle = data.view === 'report';
      data.ribbon = data.plotStyle ? 'plot' : 'data';
      if (!data.plotStyle) data.panel = 'format-panel';
    }
    const panel = [...document.querySelectorAll('.tool-panel')].find(p => panelKey(p) === data.panel);
    if (panel) openTool(panel);
    if (data.table === state.table && data.fields) {
      // Operation menus rebuild their dependent fields. Look up the current
      // element again after each choice, then restore switches and segments.
      for (const field of fields()) {
        if (!field.matches('[data-operation-select]')) continue;
        restoreField(field, data.fields);
      }
      for (const field of fields()) {
        if (field.matches('[data-operation-select]') || field.closest('#column-conditional, #column-examples')) continue;
        if (field.isConnected) restoreField(field, data.fields);
      }
      for (const radio of radios()) {
        if (data.choices?.[radioKey(radio)] !== radio.value || radio.checked) continue;
        radio.checked = true;
        radio.dispatchEvent(new Event('change', {bubbles: true}));
      }
      for (const field of fields()) {
        if (field.closest('#column-conditional, #column-examples')) restoreField(field, data.fields);
      }
      BIControls.syncPickers(document);
      if (gridView && data.grid) {
        if (Array.isArray(data.grid.widths)) for (const pair of data.grid.widths) {
          if (!Array.isArray(pair)) continue;
          const [index, width] = pair;
          if (Number.isInteger(index) && index >= 0 && index < state.columns.length && Number.isFinite(width) && width > 0)
            gridView.widths.set(index, width);
        }
        if (Array.isArray(data.grid.selection)) gridView.selection = new Set(data.grid.selection
          .slice(0, state.limits.maxSelectionCells).filter(key => typeof key === 'string' && /^\d+:\d+$/.test(key)));
        gridView.restoreScroll = data.grid.scroll;
        loadGrid(gridView, true);
        updateSelectionStatus(gridView);
      }
    }
    if (data.view === 'quality') $('view-quality').click();
    if (data.ribbon !== 'file' && ribbonSections().includes(data.ribbon)) showRibbon(data.ribbon);
    if (data.ribbon === 'plot' && data.plotStyle) reportView.showInspector(false, true);
    toolSections.restore(data.sections);
    scrollAreas().forEach((element, i) => restorePosition(element, data.scroll?.[i]));
  }

  let timer, last, writes = Promise.resolve();
  function write(route) {
    clearTimeout(timer);
    timer = null;
    const value = snapshot();
    if (route === 'workspace' && value === last) return writes;
    if (route !== 'convert') last = value;
    writes = writes.then(async () => {
      const result = await request('/api/' + route, value, {'Content-Type': 'application/json'});
      if (route === 'save') notice('Project saved');
      if (route === 'convert') {
        await BIUI.inform({title: 'Copy created', message: result.path});
        if (value !== last) write('workspace');
      }
    }).catch(error => { last = null; notice(error.message, true); });
    return writes;
  }
  function watch() {
    last = snapshot();
    const schedule = event => {
      if (!event.isTrusted || event.target.closest?.('#app-dialog, #notice, #save, #convert')) return;
      clearTimeout(timer);
      timer = setTimeout(() => write('workspace'), delayMs);
    };
    for (const event of ['input', 'change', 'click', 'scroll', 'pointerup', 'keydown'])
      document.addEventListener(event, schedule, true);
    document.addEventListener('visibilitychange', () => {
      if (document.hidden && timer) write('workspace');
    });
  }
  return {restore, watch, write, snapshot};
}

// File: New, Open, Recent and Save as share one folder browser in the inspector; Save, Package and Export reuse the
// title-bar and Home actions, so each action has one implementation.
let fileBrowser;
function initializeFile(workspace) {
  const storage = 'plussbi.recent';
  const limit = 8;
  const recent = () => { try { return JSON.parse(localStorage.getItem(storage)) || []; } catch { return []; } };
  const remember = path => localStorage.setItem(storage, JSON.stringify([path, ...recent().filter(p => p !== path)].slice(0, limit)));
  remember(state.file);
  const name = path => path.split(/[\\/]/).pop();
  const join = (dir, leaf) => dir + (dir.includes('\\') ? '\\' : '/') + leaf;
  const modes = {
    new: {title: 'New project', hint: 'Choose a folder and a name for an empty project.', go: 'Create', name: true},
    open: {title: 'Open project', hint: 'Choose a project in this folder. Unsaved work in the open project stays in its recovery copy.', go: '', name: false},
    saveas: {title: 'Save as', hint: 'Save a copy under a new name and keep working in it. The original keeps what it last saved.', go: 'Save', name: true},
    recent: {title: 'Recent projects', hint: 'Projects you opened or saved on this computer.', go: '', name: false},
    data: {title: 'Add table', hint: 'Choose a CSV or Excel file on this computer. Nothing is uploaded; the editor reads it from disk.', go: '', name: false}
  };
  const dataStorage = 'plussbi.datadir';
  let mode = 'open', dir = '', dataDir = localStorage.getItem(dataStorage) || '';
  const list = $('file-list');
  const row = (label, run, extra = '') => {
    const item = document.createElement('li');
    const button = document.createElement('button');
    button.type = 'button';
    button.className = 'layer-name ' + extra;
    button.textContent = label;
    button.addEventListener('click', run);
    item.append(button);
    return item;
  };
  async function open(path, recovery = false) {
    if (path === state.file) return;
    const ask = recovery
      ? {title: 'Recover ' + name(path) + '?', accept: 'Recover', message: name(path) + ' has unsaved changes from an earlier session. Opening it restores them; Save keeps them.'}
      : {title: 'Open ' + name(path) + '?', accept: 'Open', message: 'The current project keeps its unsaved changes in its recovery copy.'};
    if (!await BIUI.confirm(ask)) return;
    await go('open', path, '', recovery);
  }
  async function go(action, path, body = '', recover = false, approved = []) {
    try {
      await workspace.write('workspace');
      const query = '&path=' + encodeURIComponent(path) + (recover ? '&recover=true' : '') +
        approved.map(file => '&approve=' + encodeURIComponent(file)).join('');
      await request('/api/file?action=' + action + query, body, {'Content-Type': 'application/json'});
      remember(path);
      location.assign(location.pathname);
    } catch (error) {
      // The project reads a file outside its folder: name it, and carry on only if the user allows it.
      const file = error.data?.approve;
      if (file && await BIUI.confirm({title: 'Allow this file?', accept: 'Allow',
          message: name(path) + ' reads ' + file + ', which is outside its folder. Allow it to read that file?'}))
        return go(action, path, body, recover, [...approved, file]);
      if (!file) notice(error.message, true);
    }
  }
  async function browse(target) {
    try {
      const query = [target ? 'dir=' + encodeURIComponent(target) : '', mode === 'data' ? 'kind=data' : ''].filter(Boolean).join('&');
      const listing = await request('/api/files' + (query ? '?' + query : ''));
      dir = listing.dir;
      if (mode === 'data') { dataDir = dir; localStorage.setItem(dataStorage, dir); }
      $('file-dir').textContent = dir;
      $('file-path').value = dir;
      const rows = listing.parent && listing.parent !== dir ? [row('↑  Up one folder', () => browse(listing.parent))] : [];
      for (const entry of listing.entries) {
        const picking = modes[mode].name;
        if (entry.file === 'true' && mode === 'data') {
          const size = Number(entry.size), big = size > importLimitBytes();
          rows.push(row(`${entry.name}  —  ${(size / mebibyte).toFixed(size < 10 * mebibyte ? 2 : 1)} MB${big ? '  (over the limit)' : ''}`,
            () => addFromDisk(join(dir, entry.name), entry.name, size), big ? 'dim' : ''));
        } else if (entry.file === 'true') rows.push(row(entry.name, () => picking ? ($('file-name').value = entry.name) : open(join(dir, entry.name), entry.recovery === 'true'),
          picking ? 'dim' : ''));
        else rows.push(row('▸  ' + entry.name, () => browse(join(dir, entry.name))));
      }
      list.replaceChildren(...rows);
    } catch (error) { notice(error.message, true); }
  }
  // Add table: the editor reads the file itself, so a large table never passes through the browser.
  async function addFromDisk(path, leaf, size) {
    try {
      if (size > importLimitBytes()) throw new Error(overLimit(leaf, size));
      showRibbon('data');
      if (await openIfSeveral(leaf, {path})) return;
      await act('/api/import?path=' + encodeURIComponent(path), '', importHeaders(leaf), importedMessage(false));
      stopEditing();
    } catch (error) { notice(error.message, true); }
  }
  // Add table from a web address: the editor fetches the file itself, then it is read like a file on this computer.
  async function addFromWeb(address) {
    try {
      const leaf = decodeURIComponent(address.split(/[?#]/)[0].split('/').pop());
      showRibbon('data');
      if (await openIfSeveral(leaf, {url: address})) return;
      await act('/api/import?url=' + encodeURIComponent(address), '', importHeaders(leaf), importedMessage(false));
      stopEditing();
    } catch (error) { notice(error.message, true); }
  }
  $('web-add').addEventListener('submit', event => {
    event.preventDefault();
    const address = $('web-address').value.trim();
    if (address) addFromWeb(address);
  });
  // A recent project may hold unsaved changes: ask the folder, as the Open browser does.
  async function openRecent(path) {
    const folder = path.slice(0, Math.max(path.lastIndexOf('/'), path.lastIndexOf('\\')));
    try {
      const listing = await request('/api/files?dir=' + encodeURIComponent(folder));
      open(path, listing.entries.some(entry => entry.name === name(path) && entry.recovery === 'true'));
    } catch (error) { notice(error.message, true); }
  }
  function show(next) {
    mode = next;
    $('web-section').hidden = next !== 'data';
    $('file-upload-section').hidden = next !== 'data';
    const info = modes[next];
    showRibbon('file');
    $('file-title').textContent = info.title;
    $('file-hint').textContent = info.hint;
    $('file-recent-section').hidden = next !== 'recent';
    $('file-folder-section').hidden = next === 'recent';
    $('file-name-section').hidden = !info.name;
    $('file-go').textContent = info.go;
    if (info.name) $('file-name').value = next === 'saveas' ? name(state.file).replace(/(\.[^.]+)$/, '-copy$1') : 'untitled.pbw';
    $('file-recent-list').replaceChildren(...recent().map(path => row(name(path) + '  —  ' + path, () => openRecent(path))));
    if (next !== 'recent') browse(next === 'data' ? dataDir : dir);
  }
  $('file-goto').addEventListener('submit', event => {
    event.preventDefault();
    const target = $('file-path').value.trim();
    if (target) browse(target);
  });
  $('file-form').addEventListener('submit', event => {
    event.preventDefault();
    let leaf = $('file-name').value.trim();
    if (!leaf) return notice('Enter a project name', true);
    if (!/\.(pbw|pbi)$/.test(leaf)) leaf += '.pbw';
    go(mode === 'new' ? 'new' : 'saveas', join(dir, leaf), mode === 'saveas' ? workspace.snapshot() : '');
  });
  for (const [id, next] of [['file-new', 'new'], ['file-open', 'open'], ['file-saveas', 'saveas']])
    $(id).addEventListener('click', () => show(next));
  $('file-save').addEventListener('click', () => $('save').click());
  $('file-export').addEventListener('click', () => $('export').click());
  $('file-share').addEventListener('click', async () => {
    if (await BIUI.confirm({title: 'Share as one file?', accept: 'Share',
      message: 'This writes one HTML file beside your project. Anyone with it can use its slicers and click through its bar, column and pie plots offline, with no server and no sign-in. It holds summarised numbers for the categories those plots and slicers use, not your rows. Other plots are shown as they are now.'}))
      act('/api/share', '', {}, 'Interactive file shared beside your project');
  });
  $('file-refresh').addEventListener('click', async () => {
    if (await BIUI.confirm({title: 'Read the files again?', accept: 'Refresh',
      message: 'Every table that was added from a file path or a web address is read again from where it came from. Your steps, formats, links and pages stay. If the new rows would break a step, nothing changes and you are told why. Save the project to keep the new rows.'}))
      act('/api/refresh', '', {}, 'Tables read again from their files');
  });
  $('file-share-audience').addEventListener('click', async () => {
    const column = await BIUI.prompt({title: 'Share one file for each value', accept: 'Share', label: 'Column', value: '',
      message: 'This writes one HTML file for each value of the column you name, beside your project. Each file holds the rows of its value alone; the rows of the other values are not in it, so each reader sees only their own. Name a text column of the pages\' table, or of a table linked to it as table.column.'});
    if (column && column.trim()) act('/api/share', '', {'X-PlussBI-Audience': column.trim()}, 'One file for each value shared beside your project');
  });
  $('file-export').disabled = $('export').disabled || !$('report-view').hidden;
  // The File menu: items, and submenus that open to the right of their row (Open recent lists the recent projects themselves).
  const menu = $('file-menu'), tab = $('ribbon-file');
  const flyouts = [...menu.querySelectorAll('.menu-flyout')];
  const rowsOf = container => [...container.children].flatMap(child => child.matches('.menu-sub') ? [child.firstElementChild] : child.matches('[role=menuitem]') ? [child] : []).filter(item => !item.disabled);
  const closeFlyouts = () => { for (const flyout of flyouts) { flyout.hidden = true; flyout.previousElementSibling.setAttribute('aria-expanded', 'false'); } };
  function openFlyout(trigger, focusFirst) {
    closeFlyouts();
    const flyout = trigger.nextElementSibling;
    if (trigger.id === 'file-recent') {
      const paths = recent();
      flyout.replaceChildren(...(paths.length ? paths.map(path => {
        const item = document.createElement('button');
        item.type = 'button';
        item.setAttribute('role', 'menuitem');
        item.textContent = name(path);
        item.title = path;
        item.addEventListener('click', () => openRecent(path));
        return item;
      }) : [Object.assign(document.createElement('button'), {type: 'button', disabled: true, textContent: 'No recent projects'})]));
      flyout.firstElementChild.setAttribute('role', 'menuitem');
    }
    flyout.hidden = false;
    trigger.setAttribute('aria-expanded', 'true');
    if (focusFirst) rowsOf(flyout)[0]?.focus();
  }
  function openMenu(focusFirst) {
    $('file-export').disabled = $('export').disabled || !$('report-view').hidden;
    menu.hidden = false;
    tab.setAttribute('aria-expanded', 'true');
    const at = tab.getBoundingClientRect();
    menu.style.left = at.left + 'px';
    menu.style.top = at.bottom + 'px';
    if (focusFirst) rowsOf(menu)[0]?.focus();
  }
  function closeMenu(restoreFocus) {
    closeFlyouts();
    menu.hidden = true;
    tab.setAttribute('aria-expanded', 'false');
    if (restoreFocus) tab.focus();
  }
  tab.addEventListener('click', () => (menu.hidden ? openMenu(false) : closeMenu(false)));
  tab.addEventListener('keydown', event => { if (['ArrowDown', 'Enter', ' '].includes(event.key)) { event.preventDefault(); openMenu(true); } });
  for (const sub of menu.querySelectorAll('.menu-sub')) {
    const trigger = sub.firstElementChild;
    trigger.addEventListener('click', () => openFlyout(trigger, false));
    sub.addEventListener('mouseenter', () => openFlyout(trigger, false));
    sub.addEventListener('mouseleave', () => { sub.lastElementChild.hidden = true; trigger.setAttribute('aria-expanded', 'false'); });
  }
  for (const item of menu.querySelectorAll(':scope > button')) item.addEventListener('mouseenter', closeFlyouts);
  menu.addEventListener('click', event => {
    const item = event.target.closest('[role=menuitem]');
    if (item && !item.hasAttribute('aria-haspopup')) closeMenu(false);
  });
  menu.addEventListener('keydown', event => {
    const inside = event.target.closest('.menu-flyout');
    const container = inside || menu, list = rowsOf(container), at = list.indexOf(event.target);
    const move = step => { event.preventDefault(); list[(at + step + list.length) % list.length]?.focus(); };
    if (event.key === 'ArrowDown') move(1);
    else if (event.key === 'ArrowUp') move(-1);
    else if (event.key === 'Home') { event.preventDefault(); list[0]?.focus(); }
    else if (event.key === 'End') { event.preventDefault(); list[list.length - 1]?.focus(); }
    else if (event.key === 'ArrowRight' && event.target.hasAttribute('aria-haspopup')) { event.preventDefault(); openFlyout(event.target, true); }
    else if (event.key === 'ArrowLeft' && inside) { event.preventDefault(); const trigger = inside.previousElementSibling; closeFlyouts(); trigger.focus(); }
    else if (event.key === 'Escape') { event.preventDefault(); closeMenu(true); }
    else if (event.key === 'Tab') closeMenu(false);
  });
  document.addEventListener('pointerdown', event => { if (!menu.hidden && !menu.contains(event.target) && !tab.contains(event.target)) closeMenu(false); });
  return {show};
}

function restorePosition(element, pair) {
  if (!element || !Array.isArray(pair) || pair.length !== 2 || !pair.every(Number.isFinite)) return;
  [element.scrollLeft, element.scrollTop] = pair;
}

document.addEventListener('DOMContentLoaded', async () => {
  BIControls.adopt(document);
  new MutationObserver(records => {
    for (const record of records)
      for (const node of record.addedNodes) if (node.nodeType === 1) BIControls.adopt(node.parentNode || node);
  }).observe(document.body, {childList: true, subtree: true});
  toolSections = BIControls.create('ToolSections', {host: document.querySelector('.inspector')});
  expressionWorkspace = initializeExpressionWorkspace();
  initializeToolMenu();
  ribbonScroll = commandScroller([...document.querySelectorAll('.ribbon-commands')], $('ribbon-previous'), $('ribbon-next'));
  reportView = initializeReport();
  syncDensity();
  $('row-density').addEventListener('change', syncDensity);
  document.querySelector('a[href="#settings"]').addEventListener('click', event => {
    event.preventDefault();
    reportView.openSettings();
  });
  for (const link of document.querySelectorAll('.rail-icon')) {
    link.addEventListener('click', event => {
      if (link.hash === '#settings') return; // opens the Settings inspector above
      if (link.hash === '#view') { event.preventDefault(); showRibbon('view'); return; }
      if (link.hash === '#steps') { event.preventDefault(); showRibbon('data'); showView('steps'); return; }
      if (link.hash === '#project-pages' || (link.hash === '#workspace-home' && activeView === 'report')) return;
      if (activeView === 'report') showRibbon('data');
      document.querySelector('.rail-icon.active')?.classList.remove('active');
      link.classList.add('active');
    });
  }
  const workspace = workspaceSession();
  try { await openProject(); }
  catch (error) {
    notice(error.message, true);
    document.querySelector('main').inert = document.querySelector('header').inert = true;
    return;
  }
  request('/api/formula/functions').then(entries => formulaEditor.setFunctions(entries))
    .catch(error => formulaEditor.setFunctions([], error.message));
  try { render(await request('/api/state')); }
  catch (error) { notice(error.message, true); return; }
  for (const name of ribbonSections()) {
    $(`ribbon-${name}`).addEventListener('click', () => showRibbon(name));
  }
  describeRibbon();
  $('view-data').addEventListener('click', () => showView('data'));
  $('join-right').addEventListener('change', () => {
    const table = state.tables.find(item => item.name === $('join-right').value);
    $('join-right-key').replaceChildren();
    for (const name of table?.columns || []) $('join-right-key').add(new Option(name, name));
    suggestJoinKeys(state.columns, table?.columns || [], table?.name);
    BIControls.syncPickers($('join-right').closest('details'));
    $('join-audit').replaceChildren();
    $('join-more-keys').replaceChildren();   // the added pairs name columns of the previous table
  });
  for (const id of ['join-left-key', 'join-right-key'])
    $(id).addEventListener('change', () => $('join-audit').replaceChildren());
  // Rows match when every pair of columns agrees. The first pair is fixed in the panel; each added pair is a row of two columns.
  const joinPairs = () => [[$('join-left-key').value, $('join-right-key').value],
    ...[...$('join-more-keys').querySelectorAll('.key-pair')].map(row => [...row.querySelectorAll('select')].map(select => select.value))];
  const joinBody = extra => {
    const body = new URLSearchParams({right: $('join-right').value, ...extra});
    for (const [left, right] of joinPairs()) { body.append('leftKey', left); body.append('rightKey', right); }
    return body;
  };
  $('join-add-key').addEventListener('click', () => {
    const row = document.createElement('div');
    row.className = 'key-pair';
    const choose = (id, names, label) => {
      const select = document.createElement('select');
      select.setAttribute('data-searchable', '');
      select.setAttribute('aria-label', label);
      for (const name of names) select.add(new Option(name, name));
      select.addEventListener('change', () => $('join-audit').replaceChildren());
      return select;
    };
    const remove = Object.assign(document.createElement('button'), {type: 'button', textContent: '×', title: 'Remove this pair'});
    remove.addEventListener('click', () => { row.remove(); $('join-audit').replaceChildren(); });
    const table = state.tables.find(item => item.name === $('join-right').value);
    row.append(choose('left', state.columns, 'Current table key'), choose('right', table?.columns || [], 'Other table key'), remove);
    $('join-more-keys').append(row);
    BIControls.syncPickers($('join-panel'));
  });
  $('inspect-join').addEventListener('click', async () => {
    try {
      showJoinAudit(await request('/api/table/join/inspect', joinBody({}),
        {'Content-Type': 'application/x-www-form-urlencoded'}));
    } catch (error) { notice(error.message, true); }
  });
  $('join-tables').addEventListener('click', async () => {
    const body = joinBody({name: $('join-name').value.trim(), how: $('join-how').querySelector(':checked').value});
    // A join of millions of rows takes a while: say so on the button and in the match box until it ends.
    const button = $('join-tables'), audit = $('join-audit'), label = button.textContent;
    button.disabled = true;
    button.textContent = 'Joining…';
    button.setAttribute('aria-busy', 'true');
    audit.textContent = 'Joining the two tables. Large tables take some time.';
    try { await act('/api/table/join', body, {'Content-Type': 'application/x-www-form-urlencoded'}, 'Joined table created'); }
    finally {
      button.textContent = label;
      button.removeAttribute('aria-busy');
      audit.replaceChildren();
      button.disabled = !$('join-right').value;
    }
  });
  $('format-scope').addEventListener('change', syncNumberFormatControls);
  $('format-column').addEventListener('change', syncNumberFormatControls);
  $('format-style').addEventListener('change', updateNumberFormatInputs);
  $('format-scale').addEventListener('change', updateNumberFormatInputs);
  $('apply-number-format').addEventListener('click', () => {
    const scope = $('format-scope').checked ? 'table' : 'column';
    const style = $('format-style').value;
    const body = new URLSearchParams({
      scope: style === 'inherit' ? 'inherit' : scope,
      column: $('format-column').value,
      style: style === 'inherit' ? 'general' : style,
      decimals: $('format-decimals').value,
      grouping: String($('format-grouping').checked),
      negativeParentheses: String($('format-parentheses').checked),
      showUnit: String($('format-unit').checked),
      currency: $('format-currency').value,
      scale: $('format-scale').value,
    });
    act('/api/format/number', body,
      {'Content-Type': 'application/x-www-form-urlencoded'}, 'Number format applied');
  });
  $('view-relations').addEventListener('click', async () => {
    showView('relations');
    await loadRelations();
  });
  $('view-quality').addEventListener('click', async () => {
    showView('quality');
    try { await loadQuality(); } catch (error) { notice(error.message, true); }
  });
  $('workspace-search').addEventListener('input', searchRows);
  // Add table opens the file browser on this computer's folders; Upload from the browser is its fallback.
  $('csv').addEventListener('click', () => fileBrowser.show('data'));
  $('file-upload').addEventListener('click', async () => {
    try {
      const file = await BIUI.chooseFile({accept: '.csv,text/csv,.xlsx,.xls,.sql,.gz,application/vnd.openxmlformats-officedocument.spreadsheetml.sheet'});
      if (!file) return;
      if (file.size > importLimitBytes()) throw new Error(overLimit(file.name, file.size));
      if (/\.xls$/i.test(file.name)) throw new Error('Save the workbook as .xlsx in Excel first. The older .xls format is not supported.');
      const bytes = await file.arrayBuffer();
      showRibbon('data');
      if (await openIfSeveral(file.name, {bytes})) return;
      await act('/api/import', bytes, importHeaders(file.name), importedMessage(false));
      stopEditing();
    } catch (error) { notice(error.message, true); }
  });
  $('excel-header').addEventListener('change', () => { $('excel-header-row').disabled = !$('excel-header').checked; });
  $('excel-import').addEventListener('click', async () => {
    const pending = excelPending;
    const chosen = [...$('excel-sheets').querySelectorAll('input:checked')].map(box => box.value);
    const choice = tableChoices[pending?.kind ?? 'excel'];
    if (!pending || !chosen.length) { notice(`Choose at least one ${choice.noun}.`, true); return; }
    const query = new URLSearchParams();
    for (const item of chosen) query.append(choice.noun, item);
    if (choice.header) {
      query.set('header', $('excel-header').checked);
      query.set('headerRow', $('excel-header-row').value);
    }
    if (pending?.source.path) query.set('path', pending.source.path);
    if (pending?.source.url) query.set('url', pending.source.url);
    try {
      await act('/api/import?' + query, pending.source.bytes ?? '', {...importHeaders(pending.name), 'X-PlussBI-Import-ExcelDates': String($('excel-dates').checked)}, importedMessage(true));
      excelPending = null;
      $('excel-panel').hidden = true;
      stopEditing();
    } catch (error) { notice(error.message, true); }
  });
  $('apply').addEventListener('click', async () => {
    for (const input of $('filter-value').querySelectorAll('input'))
      if (!input.reportValidity()) return;
    const body = new URLSearchParams({feature: $('column').value, relation: $('relation').value, value: criteria.read()});
    if (editingId) body.set('id', editingId);
    const wasEditing = editingId !== null;
    try {
      render(await request(wasEditing ? '/api/filter/edit' : '/api/filter', body,
        {'Content-Type': 'application/x-www-form-urlencoded'}));
      if (activeView === 'quality') await loadQuality();
      notice(wasEditing ? 'Filter updated' : 'Filter applied');
      stopEditing();
    } catch (error) { notice(error.message, true); }
  });
  $('cancel-edit').addEventListener('click', stopEditing);
  $('select-columns').addEventListener('click', () => {
    const body = new URLSearchParams();
    for (const option of $('keep-columns').selectedOptions) body.append('column', option.value);
    act('/api/columns', body, {'Content-Type': 'application/x-www-form-urlencoded'}, 'Column step added');
  });
  const formulaFeedback = (message, error = false) => {
    $('formula-feedback').textContent = message;
    $('formula-feedback').classList.toggle('error', error);
    $('formula-input').setAttribute('aria-invalid', String(error));
    if (error) {
      const match = /^Formula at character (\d+):/.exec(message);
      if (match) {
        const index = Number(match[1]) - 1;
        $('formula-input').focus();
        $('formula-input').setSelectionRange(index, index + 1);
      }
    }
  };
  const formulaBody = () => new URLSearchParams({
    name: $('formula-name').value.trim(), expression: $('formula-input').value,
    measure: String($('formula-kind').value === 'measure')
  });
  $('formula-input').addEventListener('input', () => formulaFeedback(''));
  $('formula-kind').addEventListener('change', () => {
    const table = $('formula-kind').value === 'table';
    $('formula-add').textContent = table ? 'Apply' : 'Create';
    formulaFeedback('');
    $('formula-name-label').hidden = table;
    $('formula-name').hidden = table;
  });
  $('formula-check').addEventListener('click', async () => {
    try {
      const result = await request('/api/formula/check', formulaBody(),
        {'Content-Type': 'application/x-www-form-urlencoded'});
      const kind = $('formula-kind').value;
      if (kind === 'column' && (result.shape === 'table' || result.shape === 'none'))
        throw new Error('Choose an expression that returns one column or a value.');
      if (kind === 'table' && result.shape !== 'table') throw new Error('Choose a table range.');
      formulaFeedback(result.shape === 'column'
        ? `Valid ${result.kind} column · ${result.rows} rows`
        : result.shape === 'table'
          ? `Valid table · ${result.rows} rows · ${result.columns} columns`
        : `Valid scalar · ${result.value}`);
    } catch (error) { formulaFeedback(error.message, true); }
  });
  $('formula-add').addEventListener('click', async () => {
    try {
      const kind = $('formula-kind').value;
      if (kind !== 'table' && !$('formula-name').value.trim()) {
        $('formula-name').focus();
        throw new Error('Enter a name.');
      }
      render(await request(`/api/formula/${kind}`, formulaBody(),
        {'Content-Type': 'application/x-www-form-urlencoded'}));
      formulaFeedback(`${kind === 'column' ? 'Calculated column' : kind === 'table' ? 'Table view' : 'Measure'} added`);
      notice('Formula saved');
    } catch (error) { formulaFeedback(error.message, true); }
  });
  $('show-final').addEventListener('click', () => act('/api/step/final', '', {}, 'Showing final view'));
  $('undo').addEventListener('click', () => act('/api/undo', '', {}, 'Change undone'));
  $('redo').addEventListener('click', () => act('/api/redo', '', {}, 'Change redone'));
  $('save').addEventListener('click', () => workspace.write('save'));
  // Ctrl or Cmd with Z undoes, with Shift (or Y) redoes, as in a document; a text box keeps its own undo.
  document.addEventListener('keydown', event => {
    if (!(event.metaKey || event.ctrlKey) || event.altKey) return;
    const key = event.key.toLowerCase();
    if (key !== 'z' && key !== 'y') return;
    const target = event.target;
    if (target?.isContentEditable || ['INPUT', 'TEXTAREA'].includes(target?.tagName) && !['checkbox', 'radio', 'range', 'button'].includes(target.type)) return;
    event.preventDefault();
    const redo = key === 'y' || event.shiftKey;
    const button = $(redo ? 'redo' : 'undo');
    if (!button.disabled) button.click();
  });
  const portable = state.file.endsWith('.pbi');
  $('convert').textContent = portable ? 'Unpack' : 'Package';
  $('convert').title = portable ? 'Create an editable .pbw and its data folder' : 'Create a portable .pbi with all tables and history';
  $('convert').addEventListener('click', async () => {
    if (!portable && !await BIUI.confirm({title: 'Package project?', accept: 'Package',
      message: 'The copy includes all source data, including filtered rows, hidden pages, drafts and history.'})) return;
    workspace.write('convert');
  });
  $('export').addEventListener('click', async () => {
    if (!$('report-view').hidden) { $('file-share').click(); return; }
    const columns = state.columns.slice(0, state.limits.previewColumns).join(', ');
    if (await BIUI.confirm({title: 'Export HTML?', accept: 'Export',
      message: `Anyone with the file can read up to ${state.limits.exportRows} rows from “${state.table}”. Included columns — ${columns}.`}))
      act('/api/export', '', {}, 'Read-only HTML exported beside your project');
  });
  fileBrowser = initializeFile(workspace);
  try { workspace.restore(state.workspace); }
  catch (error) { notice('Some workspace settings could not be restored. ' + error.message, true); }
  // A direct tool link follows the same selection path as a ribbon click.
  const linkedSection = location.hash === '#report' ? 'view' : location.hash.slice(1);
  if (ribbonSections().includes(linkedSection)) showRibbon(linkedSection);
  const linkedTool = document.getElementById('toolbar-' + (linkedSection === 'format' ? 'number-format' : linkedSection));
  if (linkedTool?.closest('.ribbon-commands')) {
    showRibbon(linkedTool.closest('.ribbon-commands').id.split('-')[1]);
    linkedTool.click();
  }
  workspace.watch();
});

// The Columns section of the left panel: name, type and missing count of each column in the view on screen.
let columnsRequest = 0;
async function refreshColumns() {
  const section = $('project-columns');
  section.hidden = !state?.table;
  if (section.hidden) return;
  const ticket = ++columnsRequest;
  let report;
  try { report = await request('/api/quality?brief=true'); } catch (error) { $('column-list').replaceChildren(); return; }
  if (ticket !== columnsRequest) return;
  $('column-count').textContent = String(report.columns.length);
  const missing = report.columns.reduce((sum, c) => sum + c.null + c.nan, 0);
  const count = value => value.toLocaleString();
  $('column-summary').textContent = `${count(report.rows)} rows · ${count(missing)} missing values`;
  $('column-list').replaceChildren(...report.columns.map(column => {
    const item = document.createElement('li');
    const name = document.createElement('span');
    name.className = 'column-name';
    name.textContent = column.name;
    name.title = column.name;
    const kind = document.createElement('small');
    kind.textContent = column.kind;
    item.append(name, kind);
    const gaps = column.null + column.nan;
    if (gaps) {
      const badge = document.createElement('em');
      badge.textContent = count(gaps);
      badge.title = `${count(gaps)} of ${count(report.rows)} values are missing in ${column.name}`;
      item.append(badge);
    }
    return item;
  }));
}

// Left-panel sections remember whether they were open, as the inspector's sections do.
(() => {
  const storage = 'plussbi.sidebar';
  let saved = {};
  try { saved = JSON.parse(localStorage.getItem(storage)) || {}; } catch { saved = {}; }
  document.addEventListener('DOMContentLoaded', () => {
    for (const section of document.querySelectorAll('details.side-section[data-section]')) {
      const key = section.dataset.section;
      if (typeof saved[key] === 'boolean') section.open = saved[key];
      section.addEventListener('toggle', () => {
        saved[key] = section.open;
        localStorage.setItem(storage, JSON.stringify(saved));
      });
    }
  });
})();

// Relations view: a card for each table, a line for each link, and the inspector that adds and removes links.
let relationData = null, selectedRelation = -1;
// [head at the first table, head at the second table] for a cardinality such as "many-to-one".
function relationHeads(cardinality) {
  const [first, second] = cardinality.split('-to-');
  return [first === 'one', second === 'one'];
}
function relationArrow(cardinality) {
  if (!cardinality) return '—';   // not counted yet
  const [first, second] = relationHeads(cardinality);
  return first && second ? '↔' : first ? '←' : second ? '→' : '—';
}
$('toolbar-append').addEventListener('click', setupAppend);
$('title-table').addEventListener('change', () => { $('title-text').value = tableNamed($('title-table').value)?.title || ''; });
$('title-table-form').addEventListener('submit', async event => {
  event.preventDefault();
  await act('/api/table/title?' + new URLSearchParams({name: $('title-table').value, title: $('title-text').value}), '', {}, 'Title set');
});
$('relations-tidy').addEventListener('click', () => {
  relationOffsets.clear();
  localStorage.setItem(relationOffsetsKey, '{}');
  renderRelations();
});
// A column list that scrolls moves its anchors, so the lines follow it.
$('relations-cards').addEventListener('scroll', () => drawRelationLines(), true);
$('keep-form').addEventListener('submit', async event => {
  event.preventDefault();
  if (await act('/api/table/keep?' + new URLSearchParams({name: $('keep-name').value}), '', {}, 'Table kept')) $('keep-name').value = '';
});
$('remove-table-form').addEventListener('submit', async event => {
  event.preventDefault();
  await act('/api/table/remove?' + new URLSearchParams({name: $('remove-table').value}), '', {}, 'Table removed');
  setupAppend();
});
$('append-form').addEventListener('submit', async event => {
  event.preventDefault();
  await act('/api/append?' + new URLSearchParams({table: $('append-table').value}), '', {}, 'Rows appended');
});

// The view appears at once with the tables and links; each link is then counted on its own request (a link between big tables
// reads whole columns), and the suggestions come last. A newer load makes an older one stop.
let relationLoad = 0;
async function loadRelations() {
  const load = ++relationLoad;
  try { relationData = await request('/api/relations?counted=0'); }
  catch (error) { notice(error.message, true); return; }
  if (selectedRelation >= relationData.relations.length) selectedRelation = -1;
  renderRelations();
  try {
    for (let index = 0; index < relationData.relations.length; index++) {
      const audit = await request('/api/relations?' + new URLSearchParams({link: index}));
      if (load !== relationLoad) return;
      Object.assign(relationData.relations[index], audit, {pending: false});
      renderRelations();
    }
    const counted = await request('/api/relations');
    if (load !== relationLoad) return;
    relationData = counted;
  } catch (error) { if (load === relationLoad) notice(error.message, true); return; }
  renderRelations();
}

function renderRelations() {
  const data = relationData;
  $('relations-empty').hidden = data.tables.length > 1;
  const linked = new Map();
  data.relations.forEach((link, index) => {
    for (const [table, column] of [[link.left, link.leftKey], [link.right, link.rightKey]])
      linked.set(`${table}\u0000${column}`, [...(linked.get(`${table}\u0000${column}`) || []), index]);
  });
  $('relations-cards').replaceChildren(...data.tables.map(table => {
    const card = document.createElement('section');
    card.className = 'relation-card';
    card.dataset.table = table.name;
    const title = document.createElement('header');
    const name = document.createElement('strong');
    name.textContent = table.title || table.name;
    card.title = table.title ? table.name : '';
    const rows = document.createElement('small');
    rows.textContent = `${table.rows.toLocaleString()} rows`;
    title.append(name, rows);
    const list = document.createElement('ul');
    for (const column of table.columns) {
      const item = document.createElement('li');
      item.dataset.column = column.name;
      const label = document.createElement('span');
      label.textContent = column.name;
      const kind = document.createElement('small');
      kind.textContent = column.kind;
      item.append(label, kind);
      const links = linked.get(`${table.name}\u0000${column.name}`);
      if (links) {
        item.classList.add('linked');
        item.classList.toggle('selected', links.includes(selectedRelation));
      }
      list.append(item);
    }
    card.append(title, list);
    placeRelationCard(card);
    return card;
  }));
  renderRelationInspector();
  layoutRelationCards();
  requestAnimationFrame(drawRelationLines);
}

// Cards move by their header and links are drawn by dragging one column onto another; both are plain pointer drags.
// A card's offset from its grid cell is remembered on this computer, by table name, so the layout survives a reload.
const relationDragStartEm = 0.3;     // pointer travel before a press becomes a drag, in em
const relationOffsetsKey = 'pluss.relationOffsets';
const relationOffsets = new Map(Object.entries(JSON.parse(localStorage.getItem(relationOffsetsKey) || '{}')));
const relationBase = new Map();       // where the automatic layout puts each card, by table name
function placeRelationCard(card) {
  const base = relationBase.get(card.dataset.table) || {x: 0, y: 0}, offset = relationOffsets.get(card.dataset.table) || {x: 0, y: 0};
  card.style.left = (base.x + offset.x) + 'px';
  card.style.top = (base.y + offset.y) + 'px';
}
// Automatic layout: tables that are linked sit in columns by how many links away they are from the most linked table
// of their group (its neighbours alternate left and right), each group below the last; tables with no link form a grid
// at the bottom. Every card has the same width, and a column is centred on its group.
const relationBadgeEm = 1.5, relationCornerEm = 0.8, relationLaneEm = 0.4, relationLanes = 5;
// Beside a card the cardinality badge ends one badge and a half out and the arrow after it takes a badge and a fifth. Every line
// keeps that room, whatever lane it runs in, so a side-by-side link always has space for its arrow.
const relationBadgeClear = 1.5, relationArrowSpan = 1.2;
// Glyphs drawn inside a badge, as shares of the badge: half the length of a one-way arrow, half the length of an asterisk stroke,
// the line between the two heads of a two-way arrow, and how many strokes an asterisk has.
const relationArrowShare = 0.28, relationStarShare = 0.22, relationPairGapShare = 0.12, relationAsteriskStrokes = 3;
const relationArrowRoomEm = relationBadgeEm * (relationBadgeClear + relationArrowSpan) + relationLaneEm * (relationLanes - 1) / 2;
const relationLoopEm = relationArrowRoomEm;
const relationColumnGapEm = 2 * relationArrowRoomEm, relationRowGapEm = 2, relationFreeColumns = 3;
function layoutRelationCards() {
  const cards = [...$('relations-cards').querySelectorAll('.relation-card')];
  const stage = $('relations-stage'), em = parseFloat(getComputedStyle(stage).fontSize);
  const byName = new Map(cards.map(card => [card.dataset.table, card]));
  const adjacent = new Map(cards.map(card => [card.dataset.table, []]));
  for (const link of relationData.relations)
    if (link.left !== link.right && byName.has(link.left) && byName.has(link.right)) {
      adjacent.get(link.left).push(link.right);
      adjacent.get(link.right).push(link.left);
    }
  const seen = new Set(), groups = [];
  for (const root of [...adjacent.keys()].sort((a, b) => adjacent.get(b).length - adjacent.get(a).length)) {
    if (seen.has(root) || !adjacent.get(root).length) continue;
    const column = new Map([[root, 0]]), queue = [root];
    let side = 1;
    seen.add(root);
    while (queue.length) {
      const table = queue.shift();
      for (const next of adjacent.get(table)) {
        if (seen.has(next)) continue;
        seen.add(next);
        column.set(next, table === root ? (side = -side) : column.get(table) + Math.sign(column.get(table)));
        queue.push(next);
      }
    }
    groups.push(column);
  }
  const width = cards[0] ? cards[0].offsetWidth : 0, gapX = relationColumnGapEm * em, gapY = relationRowGapEm * em;
  relationBase.clear();
  let top = 0, right = 0;
  const widest = Math.max(1, ...groups.map(group => Math.max(...group.values()) - Math.min(...group.values()) + 1));
  for (const group of groups) {
    const low = Math.min(...group.values()), columns = new Map();
    for (const [table, value] of group) columns.set(value - low, [...(columns.get(value - low) || []), table]);
    const heights = new Map([...columns].map(([index, tables]) =>
      [index, tables.reduce((sum, table) => sum + byName.get(table).offsetHeight, 0) + gapY * (tables.length - 1)]));
    const block = Math.max(...heights.values());
    for (const [index, tables] of columns) {
      let y = top + (block - heights.get(index)) / 2;
      for (const table of tables) {
        relationBase.set(table, {x: index * (width + gapX), y});
        y += byName.get(table).offsetHeight + gapY;
      }
      right = Math.max(right, index * (width + gapX) + width);
    }
    top += block + gapY * 1.5;
  }
  const free = cards.filter(card => !seen.has(card.dataset.table));
  const perRow = Math.max(widest, relationFreeColumns);
  for (let at = 0; at < free.length; at += perRow) {
    const row = free.slice(at, at + perRow);
    row.forEach((card, index) => relationBase.set(card.dataset.table, {x: index * (width + gapX), y: top}));
    top += Math.max(...row.map(card => card.offsetHeight)) + gapY;
    right = Math.max(right, (row.length - 1) * (width + gapX) + width);
  }
  const area = $('relations-cards');
  area.style.width = right + 'px';
  area.style.height = Math.max(0, top - gapY) + 'px';
  cards.forEach(placeRelationCard);
}
function relationPoint(event) {
  const origin = $('relations-stage').getBoundingClientRect();
  return {x: event.clientX - origin.left, y: event.clientY - origin.top};
}
$('relations-cards').addEventListener('pointerdown', event => {
  if (event.button !== 0) return;
  const header = event.target.closest('.relation-card > header'), row = event.target.closest('.relation-card li');
  if (!header && !row) return;
  event.preventDefault();
  const card = event.target.closest('.relation-card'), table = card.dataset.table;
  const start = {x: event.clientX, y: event.clientY}, base = relationOffsets.get(table) || {x: 0, y: 0};
  const threshold = relationDragStartEm * parseFloat(getComputedStyle($('relations-stage')).fontSize);
  let dragging = false, target = null;
  const over = e => document.elementFromPoint(e.clientX, e.clientY)?.closest('.relation-card li') || null;
  const move = e => {
    if (!dragging && Math.hypot(e.clientX - start.x, e.clientY - start.y) < threshold) return;
    dragging = true;
    if (header) {
      relationOffsets.set(table, {x: base.x + e.clientX - start.x, y: base.y + e.clientY - start.y});
      placeRelationCard(card);
      drawRelationLines();
      return;
    }
    // A column is being dragged: a dashed line follows the pointer, and the column under it lights up as the target.
    target?.classList.remove('target');
    target = over(e);
    if (target && target.closest('.relation-card') === card) target = null;
    target?.classList.add('target');
    drawRelationLines();
    const box = row.getBoundingClientRect(), origin = $('relations-stage').getBoundingClientRect(), to = relationPoint(e);
    const line = document.createElementNS('http://www.w3.org/2000/svg', 'path');
    line.setAttribute('class', 'relation-line pending');
    line.setAttribute('d', `M${box.right - origin.left},${box.top + box.height / 2 - origin.top} L${to.x},${to.y}`);
    $('relations-lines').append(line);
  };
  const finish = async e => {
    window.removeEventListener('pointermove', move);
    window.removeEventListener('pointerup', finish);
    window.removeEventListener('pointercancel', finish);
    target?.classList.remove('target');
    if (!dragging) return;
    if (header) { localStorage.setItem(relationOffsetsKey, JSON.stringify(Object.fromEntries(relationOffsets))); return; }
    const dropped = over(e);
    if (!dropped || dropped.closest('.relation-card') === card) { drawRelationLines(); return; }
    await act('/api/relation?' + new URLSearchParams({action: 'add', left: table, leftKey: row.dataset.column,
      right: dropped.closest('.relation-card').dataset.table, rightKey: dropped.dataset.column}), '', {}, 'Link added');
    drawRelationLines();    // the dashed line goes, whether the link was added or refused
  };
  window.addEventListener('pointermove', move);
  window.addEventListener('pointerup', finish);
  window.addEventListener('pointercancel', finish);
});
// Double-clicking a card's header puts it back in its grid cell.
$('relations-cards').addEventListener('dblclick', event => {
  const header = event.target.closest('.relation-card > header');
  if (!header) return;
  const card = header.parentElement;
  relationOffsets.delete(card.dataset.table);
  localStorage.setItem(relationOffsetsKey, JSON.stringify(Object.fromEntries(relationOffsets)));
  placeRelationCard(card);
  drawRelationLines();
});

// A link is a right-angle line with rounded corners: out of one card's edge, across the gap, along the gap to the
// other card's row, and into its edge. `points` are the corners; each is rounded by up to `radius`.
function roundedPath(points, radius) {
  let d = `M${points[0].x},${points[0].y}`;
  for (let i = 1; i < points.length - 1; i++) {
    const before = points[i - 1], corner = points[i], after = points[i + 1];
    const first = Math.hypot(corner.x - before.x, corner.y - before.y), second = Math.hypot(after.x - corner.x, after.y - corner.y);
    const r = Math.min(radius, first / 2, second / 2);
    if (r < 0.5) { d += ` L${corner.x},${corner.y}`; continue; }
    d += ` L${corner.x + (before.x - corner.x) / first * r},${corner.y + (before.y - corner.y) / first * r}`
      + ` Q${corner.x},${corner.y} ${corner.x + (after.x - corner.x) / second * r},${corner.y + (after.y - corner.y) / second * r}`;
  }
  const last = points[points.length - 1];
  return d + ` L${last.x},${last.y}`;
}

function drawRelationLines() {
  const stage = $('relations-stage'), svg = $('relations-lines');
  svg.replaceChildren();
  if (!relationData || $('relations-view').hidden) return;
  const origin = stage.getBoundingClientRect();
  svg.setAttribute('width', stage.scrollWidth);
  svg.setAttribute('height', stage.scrollHeight);
  const anchor = (table, column) => {
    const item = [...$('relations-cards').querySelectorAll('.relation-card')].find(card => card.dataset.table === table)
      ?.querySelector(`li[data-column="${CSS.escape(column)}"]`);
    if (!item) return null;
    const box = item.getBoundingClientRect(), card = item.closest('.relation-card').getBoundingClientRect(), list = item.closest('ul').getBoundingClientRect();
    // A column scrolled out of its card's list is joined at the edge of the list, where it would come into view.
    const y = Math.min(Math.max(box.top + box.height / 2, list.top + box.height / 2), list.bottom - box.height / 2);
    return {y: y - origin.top, left: card.left - origin.left, right: card.right - origin.left};
  };
  const ns = 'http://www.w3.org/2000/svg';
  const em = parseFloat(getComputedStyle(stage).fontSize);
  const badge = (x, y, kind, content) => {
    const g = document.createElementNS(ns, 'g');
    g.setAttribute('class', 'relation-badge ' + kind);
    const size = relationBadgeEm * em;
    const box = document.createElementNS(ns, 'rect');
    box.setAttribute('x', x - size / 2); box.setAttribute('y', y - size / 2);
    box.setAttribute('width', size); box.setAttribute('height', size); box.setAttribute('rx', size * 0.15);
    g.append(box);
    if (typeof content === 'string' && content !== 'many') {
      const text = document.createElementNS(ns, 'text');
      text.setAttribute('x', x); text.setAttribute('y', y); text.setAttribute('text-anchor', 'middle'); text.setAttribute('dominant-baseline', 'central');
      text.textContent = content;
      g.append(text);
    } else if (content === 'many') {
      // An asterisk: three strokes through the centre, drawn as lines so it is as large as the badge allows.
      const r = size * relationStarShare, path = document.createElementNS(ns, 'path');
      const strokes = Array.from({length: relationAsteriskStrokes}, (_, i) => {
        const angle = Math.PI * i / relationAsteriskStrokes - Math.PI / 2;
        return `M${x - Math.cos(angle) * r},${y - Math.sin(angle) * r} L${x + Math.cos(angle) * r},${y + Math.sin(angle) * r}`;
      });
      path.setAttribute('d', strokes.join(' '));
      path.setAttribute('class', 'relation-stroke');
      g.append(path);
    } else {
      // An arrow: a triangle pointing along (dx, dy), which is a unit step. A two-way link has two such heads, tips out, with a small
      // space between their bases; each head is as wide as the one-way arrow and half as long, so the pair fits the same badge.
      const r = size * relationArrowShare, [dx, dy] = content.along || content;
      const triangle = (tip, base) =>
        `M${x + dx * tip},${y + dy * tip} L${x + dx * base - dy * r},${y + dy * base + dx * r} L${x + dx * base + dy * r},${y + dy * base - dx * r} z`;
      const arrow = document.createElementNS(ns, 'path');
      if (content.along) {
        const gap = size * relationPairGapShare / 2;   // from the centre to each head's base
        arrow.setAttribute('d', triangle(gap + r, gap) + ' ' + triangle(-gap - r, -gap));
        g.append(arrow);
      } else {
        arrow.setAttribute('d', triangle(r, -r));
        g.append(arrow);
      }
    }
    return g;
  };
  // Every line is drawn first and every badge after them, so no line runs across a badge.
  const badges = [];
  relationData.relations.forEach((link, index) => {
    const a = anchor(link.left, link.leftKey), b = anchor(link.right, link.rightKey);
    if (!a || !b) return;
    const selected = index === selectedRelation;
    const lane = ((index % relationLanes) - (relationLanes - 1) / 2) * relationLaneEm * em;
    const apart = a.right <= b.left ? [a.right, b.left] : b.right <= a.left ? [a.left, b.right] : null;
    let x1, x2, leaveA, leaveB, channel;
    if (apart) {
      [x1, x2] = apart;
      leaveA = Math.sign(x2 - x1); leaveB = -leaveA;
      channel = (x1 + x2) / 2 + lane;
    } else {   // two cards in one column are joined round their right edges
      x1 = a.right; x2 = b.right; leaveA = leaveB = 1;
      channel = Math.max(x1, x2) + relationLoopEm * em + Math.abs(lane);
    }
    const corners = [{x: x1, y: a.y}, {x: channel, y: a.y}, {x: channel, y: b.y}, {x: x2, y: b.y}];
    const d = roundedPath(corners, relationCornerEm * em);
    const hit = document.createElementNS(ns, 'path');
    hit.setAttribute('d', d);
    hit.setAttribute('class', 'relation-hit');
    hit.addEventListener('click', () => { selectedRelation = index; renderRelations(); });
    const title = document.createElementNS(ns, 'title');
    title.textContent = `${link.left}.${link.leftKey} to ${link.right}.${link.rightKey} (${link.cardinality})`;
    hit.append(title);
    const line = document.createElementNS(ns, 'path');
    line.setAttribute('d', d);
    line.setAttribute('class', 'relation-line' + (selected ? ' selected' : ''));
    svg.append(hit, line);
    if (link.pending) return;   // nothing is known of the values yet
    // "1" where the column holds each value once, "*" where a value may repeat.
    const [oneA, oneB] = relationHeads(link.cardinality);
    const kind = selected ? 'selected' : 'plain';
    badges.push(badge(x1 + leaveA * relationBadgeEm * em * 0.75, a.y, kind, oneA ? '1' : 'many'),
               badge(x2 + leaveB * relationBadgeEm * em * 0.75, b.y, kind, oneB ? '1' : 'many'));
    // The arrow points at the table the other side looks up; a one-to-one link has an arrow each way.
    const arrowKind = kind + ' arrow';
    if (oneA !== oneB) {
      const towardA = oneA, edge = towardA ? x1 : x2, y = towardA ? a.y : b.y, leave = towardA ? leaveA : leaveB;
      if (apart) {   // the other card is beside this one: the arrow lies on the stretch into the "one" table's edge
        const clear = relationBadgeEm * relationBadgeClear * em;   // the badge ends `clear` from the edge
        badges.push(badge(edge + leave * (clear + relationBadgeEm * relationArrowSpan * em / 2), y, arrowKind, [-leave, 0]));
      } else {       // the other card is above or below: the arrow runs along the link towards the "one" table's row
        const oneY = towardA ? a.y : b.y, manyY = towardA ? b.y : a.y;
        badges.push(badge(channel, (a.y + b.y) / 2, arrowKind, [0, Math.sign(oneY - manyY) || 1]));
      }
    } else if (oneA && oneB)
    {   // a two-way arrow lies on a straight stretch of the line, and points along it
      if (apart) {   // beside a card, on the horizontal stretch that enters it, where a one-way arrow would go
        const clear = relationBadgeEm * relationBadgeClear * em;
        badges.push(badge(x1 + leaveA * (clear + relationBadgeEm * relationArrowSpan * em / 2), a.y, arrowKind, {along: [1, 0]}));
      } else badges.push(badge(channel, (a.y + b.y) / 2, arrowKind, {along: [0, 1]}));   // on the vertical run between stacked cards
    }
  });
  svg.append(...badges);
}
window.addEventListener('resize', () => { if (activeView === 'relations') drawRelationLines(); });

function renderRelationInspector() {
  const data = relationData;
  const row = (link, actions) => {
    const item = document.createElement('li');
    const text = document.createElement('div');
    const name = document.createElement('strong');
    name.textContent = `${link.left}.${link.leftKey} ${relationArrow(link.cardinality)} ${link.right}.${link.rightKey}`;
    const note = document.createElement('small');
    note.textContent = link.pending ? 'Counting…' : link.cardinality + (link.leftOrphans === undefined ? '' :
      ` · ${link.leftOrphans.toLocaleString()} ${link.left} rows with no match, ${link.rightOrphans.toLocaleString()} ${link.right} rows unused`);
    text.append(name, note);
    item.append(text, ...actions);
    return item;
  };
  const make = (label, run) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = label;
    button.addEventListener('click', run);
    return button;
  };
  const query = link => new URLSearchParams({action: 'add', left: link.left, leftKey: link.leftKey, right: link.right, rightKey: link.rightKey});
  $('relation-none').hidden = data.relations.length > 0;
  $('relation-list').replaceChildren(...data.relations.map((link, index) => {
    const item = row(link, [make('Remove', () => act('/api/relation?' + new URLSearchParams({action: 'remove', index}), '', {}, 'Link removed'))]);
    item.classList.toggle('selected', index === selectedRelation);
    item.firstChild.addEventListener('click', () => { selectedRelation = index === selectedRelation ? -1 : index; renderRelations(); });
    return item;
  }));
  $('suggestion-none').hidden = data.suggestions.length > 0;
  $('suggestion-none').textContent = data.counted ? 'No more links suggested.' : 'Looking for more links…';
  $('relation-suggestions').replaceChildren(...data.suggestions.map(link =>
    row(link, [make('Add', () => act('/api/relation?' + query(link), '', {}, 'Link added'))])));
  const fill = (tableId, columnId) => {
    const current = $(columnId).value;
    const table = data.tables.find(item => item.name === $(tableId).value);
    $(columnId).replaceChildren(...(table?.columns || []).map(column => new Option(column.name, column.name)));
    if (current) $(columnId).value = current;
  };
  for (const [tableId, columnId] of [['relation-left', 'relation-left-key'], ['relation-right', 'relation-right-key']]) {
    const chosen = $(tableId).value;
    $(tableId).replaceChildren(...data.tables.map(table => new Option(table.name, table.name)));
    if (chosen) $(tableId).value = chosen;
    fill(tableId, columnId);
  }
  if ($('relation-left').value === $('relation-right').value && data.tables.length > 1)
    $('relation-right').value = data.tables.find(table => table.name !== $('relation-left').value).name;
  fill('relation-right', 'relation-right-key');
}

document.addEventListener('DOMContentLoaded', () => {
  for (const [tableId, columnId] of [['relation-left', 'relation-left-key'], ['relation-right', 'relation-right-key']])
    $(tableId).addEventListener('change', () => {
      const table = relationData.tables.find(item => item.name === $(tableId).value);
      $(columnId).replaceChildren(...table.columns.map(column => new Option(column.name, column.name)));
    });
  $('relation-form').addEventListener('submit', event => {
    event.preventDefault();
    act('/api/relation?' + new URLSearchParams({action: 'add', left: $('relation-left').value, leftKey: $('relation-left-key').value,
      right: $('relation-right').value, rightKey: $('relation-right-key').value}), '', {}, 'Link added');
  });
});

// One place for what each ribbon command does. A hint is shown on hover and read by assistive technology; a button
// that already has its own title keeps it. Commands added later (the plot families) are described as they appear.
const ribbonHints = {
  New: 'Start a new, empty project',
  Open: 'Open a saved project from a folder',
  Recent: 'Reopen a project you worked on lately',
  Save: 'Save the project where it is',
  'Save as': 'Save a copy of the project under a new name',
  Export: 'Save the page you are viewing as a picture, a PDF or a table file',
  Filter: 'Keep only the rows that meet a condition',
  Sort: 'Order the rows by one or more columns',
  Clean: 'Fix missing values, duplicates, spacing and text that should be numbers',
  'New page': 'Add a blank report page',
  'Data view': 'See the rows of the selected table',
  'Data quality': 'Count missing values, non-finite numbers and duplicate rows in each column',
  Relations: 'See and edit how the tables are linked by matching columns',
  Format: 'Change how numbers look, for the table or one column; the values stay the same',
  Assign: 'Add a new column from a formula, from conditions or from examples',
  Summarize: 'Collapse rows into one row per group, with a statistic for each',
  Operations: 'Pick from every data operation: dates, statistics, ranking, reshaping and more',
  Formula: 'Write and check a formula without adding a column',
  Style: 'Change colours, axes, grid, labels and animation of the selected plot',
  Layout: 'Set the columns and rows of the page, and resize and merge its cells',
  Card: 'Make a card that holds several plots in a grid, or change the selected one',
  Container: 'Make a block that holds cards, plots and other containers, side by side or one above the next',
  Section: 'Put a section on the page: a block that holds cards',
  'Page filter': 'Filter every plot on this page at once',
  Share: 'Write one interactive HTML file that works offline, with no server or sign-in',
  Slicers: 'Add a control that filters the plots when you pick a value',
  Interactions: 'Choose how clicking a bar or slice filters the other plots, and set drill-down levels',
  Clear: 'Remove the page filter and reset the slicers',
  Discrete: 'Plots that compare categories: bars, columns and the like',
  Continuous: 'Plots of numbers against numbers: lines, areas and scatter',
  Mixed: 'Plots that combine categories and numbers, such as box plots and heatmaps',
  Distribution: 'Plots of how the values of one column are spread',
  Gallery: 'Choose a plot kind from pictures',
  KPI: 'A headline number, with its change from a period or a target',
  Table: 'Rows and columns, or a statement of lines by period',
  Matrix: 'Values across a row field and a column field',
  Breakdown: 'Open a number into its parts, or find what moves it most',
};
function describeRibbon() {
  const apply = button => {
    const hint = ribbonHints[(button.dataset.plotFamily || button.textContent).trim()];
    if (hint && !button.title) { button.title = hint; button.setAttribute('aria-description', hint); }
  };
  const bar = document.querySelector('nav[aria-label="Workspace ribbon"]');
  for (const button of bar.querySelectorAll('.ribbon-commands button')) apply(button);
  new MutationObserver(records => {
    for (const record of records)
      for (const node of record.addedNodes)
        if (node.nodeType === 1) for (const button of node.matches('button') ? [node] : node.querySelectorAll('button')) apply(button);
  }).observe(bar, {childList: true, subtree: true});
}
