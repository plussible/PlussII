// Optional DOM tests. Run with jsdom on NODE_PATH and an editor state JSON
// fixture containing two text columns, two numeric columns and multiple rows.
const {JSDOM} = require('jsdom');
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const source = file => fs.readFileSync(path.join(__dirname, '../frontend', file), 'utf8');
const initial = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
const dom = new JSDOM(source('html/editor.html'), {url: 'http://localhost/', runScripts: 'outside-only'});
const {window} = dom;
const {document, Event, FormData, KeyboardEvent} = window;
const get = id => document.getElementById(id);
const errors = [];
window.addEventListener('error', event => errors.push(event.error));
window.ResizeObserver = class { observe() {} disconnect() {} };
window.requestAnimationFrame = callback => callback();
window.HTMLElement.prototype.scrollIntoView = function() {};
window.HTMLElement.prototype.showPopover = function() {};
window.HTMLElement.prototype.hidePopover = function() { this.remove(); };
// jsdom has no layout. Supply a measured row and a small viewport.
const rowHeight = 28, visibleRows = 5;
const rect = window.HTMLElement.prototype.getBoundingClientRect;
window.HTMLElement.prototype.getBoundingClientRect = function() {
  return this.classList.contains('suggestion-row') ? {height: rowHeight} : rect.call(this);
};
for (const list of document.querySelectorAll('.suggestions'))
  Object.defineProperty(list, 'clientHeight', {value: rowHeight * visibleRows});
window.matchMedia = () => ({matches: false});
get('tool-menu').matches = selector => selector === ':popover-open' ? false : window.Element.prototype.matches.call(get('tool-menu'), selector);
const editor = source('js/editor.js');
window.HTMLDialogElement.prototype.showModal = function() { this.open = true; };
window.HTMLDialogElement.prototype.close = function(value = '') {
  this.returnValue = value;
  this.open = false;
  this.dispatchEvent(new Event('close'));
};
// The page's own start-up (opening a project) is not under test: ignore its DOMContentLoaded listener.
const addListener = document.addEventListener.bind(document);
document.addEventListener = (type, ...rest) => type === 'DOMContentLoaded' ? undefined : addListener(type, ...rest);
window.eval(source('js/services.js') + '\n' + source('js/controls.js') + '\n' + editor +
  '\ntoolSections = BIControls.create("ToolSections", {host: document.querySelector(".inspector")}); expressionWorkspace = initializeExpressionWorkspace(); initializeToolMenu(); reportView = initializeReport(); ribbonScroll = commandScroller([...document.querySelectorAll(".ribbon-commands")], $("ribbon-previous"), $("ribbon-next")); window.test = {workspaceSession, showRibbon, BIUI, createUIServices, BIControls, render, renderOperationFields, expressionWorkspace, formulaEditor};');
const {BIControls, render, renderOperationFields} = window.test;
render(initial);
render(initial);
// The ribbon: Insert is gone; its commands live with the families they belong to.
assert.deepEqual([...document.querySelectorAll('.ribbon-tab')].map(tab => tab.textContent), ['File', 'Home', 'Data', 'Models', 'Visuals', 'View']);
assert.ok(!get('ribbon-insert') && !document.querySelector('[data-insert-family], [data-insert-gallery]'));
assert.ok(get('ribbon-view-commands').querySelector('[data-page-action=add]'), 'New page is on View');
assert.ok(get('ribbon-home-commands').contains(get('toolbar-append')), 'Tables is on Home');
assert.ok(!get('ribbon-data-commands').contains(get('toolbar-append')), 'Tables is not also on Data');
assert.ok(get('ribbon-plot-commands').contains(get('plot-gallery-command')), 'Gallery is on Visuals');
// A number format has a scale; the picker lists every scale the engine knows.
assert.deepEqual([...get('format-scale').options].map(option => option.value), ['none', 'thousands', 'millions', 'billions']);
assert.equal(get('format-decimals').max, String(initial.limits.maxFormatDecimals));
assert.equal(get('column-trigger').textContent, initial.columns[0]);
assert.equal(document.querySelectorAll('#column-trigger').length, 1);
// A data bar fills each numeric cell to its share of the column's range, from zero.
{
  const tile = document.createElement('div');
  tile.innerHTML = '<img><button class="chart-expand"></button>';
  document.body.append(tile);
  BIControls.create('DataStage', {}).show(tile, {table: {
    columns: [{name: 'Region', numeric: false}, {name: 'Sales', numeric: true}],
    rows: [['East', '40'], ['West', '10']], raw: [['East', 40], ['West', 10]],
    cf: {rule: 'data bar', value: null, colour: '#2e9e6b', column: ''}}}, () => {});
  const cells = [...tile.querySelectorAll('td.numeric')];
  assert.ok(cells[0].style.background.includes('100%') && cells[1].style.background.includes('25%'), cells[1].style.background);
  tile.remove();
}
// A date slicer has date boxes and two sliders; dragging a slider writes its box and runs the slicer, an end stays open.
{
  const host = document.createElement('div');
  document.body.append(host);
  const runs = [];
  const list = BIControls.create('SlicerList', {host, run: (name, body) => runs.push(body), separators: {list: '\x1f', range: '/'}, mount: () => {}});
  list.sync({slicers: [{feature: 'when', relation: 'date_range', value: ''}], locked: false}, {when: {min: '2024-01-01', max: '2024-01-31'}});
  const [from, to] = host.querySelectorAll('input[type=date]');
  const [fromSlide, toSlide] = host.querySelectorAll('input[type=range]');
  assert.ok(from && to && fromSlide.max === toSlide.max && Number(toSlide.max) - Number(fromSlide.min) === 30);
  fromSlide.value = String(Number(fromSlide.min) + 9);
  fromSlide.dispatchEvent(new window.Event('change'));
  assert.equal(from.value, '2024-01-10');
  assert.equal(JSON.stringify(runs.at(-1)), JSON.stringify({op: 'set', feature: 'when', value: '2024-01-10/'}));
  toSlide.value = String(Number(fromSlide.value) - 5);   // a slider cannot pass the other
  toSlide.dispatchEvent(new window.Event('change'));
  assert.equal(to.value, '2024-01-10');
  host.remove();
}
// Every single-choice list becomes the same button-and-list control; setting its value from code shows on the button.
BIControls.adopt(document);
(async () => {
  const style = get('format-style');
  assert.ok(style.hasAttribute('hidden') && get('format-style-trigger'), 'a plain list is adopted');
  style.hidden = true;
  assert.ok(get('format-style-trigger').hidden, 'hiding the list hides its button');
  style.hidden = false;
  assert.ok(!get('format-style-trigger').hidden && style.hasAttribute('hidden'));
  style.value = 'percent';
  assert.equal(get('format-style-trigger').textContent, 'Percent');
  style.add(new window.Option('Extra', 'extra'));
  style.value = 'extra';
  assert.equal(get('format-style-trigger').textContent, 'Extra');
  // Three fixed choices are shown side by side; picking one sets the list and tells the page.
  const kind = get('formula-kind');
  const segments = kind.nextElementSibling.nextElementSibling;
  assert.ok(segments.matches('fieldset.choice-segments') && !segments.hidden && get('formula-kind-trigger').hidden);
  assert.deepEqual([...segments.querySelectorAll('input')].map(radio => radio.value), ['column', 'measure', 'table']);
  let heard = 0;
  kind.addEventListener('change', () => { heard++; });
  const measure = segments.querySelector('[value=measure]');
  measure.checked = true;
  measure.dispatchEvent(new window.Event('change', {bubbles: true}));
  assert.ok(kind.value === 'measure' && heard === 1);
  kind.value = 'column';
  assert.ok(segments.querySelector('[value=column]').checked, 'code that sets the list moves the segments');
  kind.disabled = true;
  assert.ok(segments.querySelector('input').disabled && get('formula-kind-trigger').disabled);
  kind.disabled = false;
  // Past the limit the same list becomes a button, and back again.
  kind.add(new window.Option('extra', 'extra'));
  await Promise.resolve();
  assert.ok(segments.hidden && !get('formula-kind-trigger').hidden);
  kind.remove(kind.options.length - 1);
  await Promise.resolve();
  assert.ok(!segments.hidden && get('formula-kind-trigger').hidden);
  // Only a long list gets a search box: five styles do not, a list of ten does.
  get('format-style-trigger').click();
  assert.ok(document.querySelector('.control-picker input').hidden && document.querySelector('.control-picker [role=option][aria-selected=true]'));
  document.querySelector('.control-picker').remove();
  const long = document.createElement('select');
  long.id = 'long-list';
  for (let n = 0; n < 10; n++) long.add(new window.Option('item ' + n, String(n)));
  document.body.append(long);
  BIControls.adopt(document.body);
  get('long-list-trigger').click();
  assert.ok(!document.querySelector('.control-picker input').hidden);
  document.querySelector('.control-picker').remove();
  assert.ok(!get('keep-columns').hidden, 'a multiple list stays as it is');
  const late = document.createElement('select');
  late.id = 'late-list';
  late.add(new window.Option('One', 'one'));
  document.body.append(late);
  BIControls.adopt(document.body);
  assert.equal(get('late-list-trigger').textContent, 'One');
})().catch(error => { console.error(error); process.exit(1); });
const sections = [...document.querySelectorAll('.tool-section')];
assert.ok(sections.length && sections.every(section => section.matches('details') && section.open === !section.hasAttribute('data-collapsed') && section.querySelector(':scope > summary > :is(h3,h4,h5).section-title')));
{
  const host = document.createElement('aside');
  document.body.append(host);
  const tree = BIControls.create('ToolSections', {host});
  const headings = ['Charts', 'Column', 'Labels'];
  const input = document.createElement('input');
  let parent = host;
  for (const title of headings) {
    parent = BIControls.create('ToolSection', {host: parent, id: 'test-' + title, title});
    parent.dataset.collapsed = '';
  }
  parent.append(input);
  tree.mount(host);
  const levels = [...host.querySelectorAll('details')];
  assert.deepEqual(levels.map(item => item.querySelector('summary').firstChild.localName), ['h3', 'h4', 'h5']);
  tree.focus(input);
  assert.equal(document.activeElement, levels[0].querySelector('summary'));
  tree.focus(input, true);
  assert.ok(levels.every(item => item.open));
  assert.equal(document.activeElement, input);
  levels[0].open = levels[2].open = false;
  const snapshot = tree.snapshot();
  input.dispatchEvent(new Event('invalid'));
  assert.ok(levels.every(item => item.open));
  tree.restore(snapshot);
  assert.deepEqual(levels.map(item => item.open), [false, true, false]);
  host.remove();
}
const cleaning = get('section-missing-values').closest('details');
cleaning.querySelector('summary').click();
assert.ok(!cleaning.open);
assert.ok(get('section-nonfinite').closest('details').open);
render(initial);
assert.ok(!cleaning.open);
for (const tool of document.querySelectorAll('.tool-panel[data-command]')) {
  get('toolbar-' + tool.dataset.command).click();
  assert.equal(document.querySelector('.tool-panel:not([hidden])'), tool);
}
[...get('tool-menu').children].find(item => item.textContent === 'Clean data').click();
assert.ok(!cleaning.closest('.tool-panel').hidden && !cleaning.open);
cleaning.querySelector('summary').click();
const form = get('operation-form');
assert.equal(form.querySelectorAll('#operation-id-trigger').length, 1);
const payload = form => Object.fromEntries(new FormData(form));
const change = input => input.dispatchEvent(new Event('change', {bubbles: true}));
// An operation that makes a new column starts with its name empty; name it, as a person would.
const nameNewColumn = form => {
  for (const input of form.querySelectorAll('input:not([type]), input[type="text"]'))
    if (!input.value) { input.value = 'result'; input.dispatchEvent(new Event('input', {bubbles: true})); }
};
// The fixture has no date column, so an operation that needs one cannot offer it and cannot run; one that asks for columns waits for a choice.
for (const op of initial.operations) {
  renderOperationFields(form, op);
  const needsDates = op.fields.filter(field => field.type === 'timecolumn').length;
  assert.equal(Object.keys(payload(form)).length, op.fields.length - needsDates, op.id);
  nameNewColumn(form);
  const waits = needsDates > 0 || op.fields.some(field => field.type === 'columns');
  assert.equal(form.querySelector('[type="submit"]').disabled, waits, op.id + ': ' + form.querySelector('[role="status"]')?.textContent);
}
const choose = id => {
  get('operation-id').value = id;
  change(get('operation-id'));
};
assert.equal(BIControls.resolve({type: 'choice', choices: ['sum', 'mean'], role: 'aggregation'}), 'SegmentedControl');
assert.equal(BIControls.resolve({type: 'choice', choices: ['a', 'b']}), 'SearchableDropdown');
choose('calculate');
assert.deepEqual([...form.querySelectorAll('.operators label')].map(label => label.textContent), ['+', '−', '×', '÷']);
form.querySelector('[value="multiply"]').click();
assert.equal(payload(form).arg2, 'multiply');
render(initial);
assert.equal(payload(form).arg2, 'multiply');
choose('group_summary');
get('operation-form-arg2-trigger').click();
const statistics = document.querySelector('.control-picker input');
statistics.value = 'median';
statistics.dispatchEvent(new Event('input'));
statistics.dispatchEvent(new KeyboardEvent('keydown', {key: 'Enter', bubbles: true}));
assert.equal(payload(form).arg2, 'median');
assert.equal(get('join-how').querySelectorAll('.join-diagram').length, initial.joinModes.length);
get('join-how').querySelector('.left').click();
assert.equal(get('join-how').querySelector(':checked').value, 'left');
const changeTo = (input, value) => { input.value = value; change(input); };
changeTo(get('column'), initial.numericColumns[0]);
assert.equal(get('value').type, 'number');
assert.ok([...get('relation').options].some(item => item.value === 'gt'));
changeTo(get('column'), initial.textColumns[0]);
assert.equal(get('value').type, 'text');
assert.deepEqual([...get('relation').options].map(item => item.value), ['text_eq', 'text_ne']);
choose('fill_null');
const replacement = () => get('operation-form-arg1');
changeTo(get('operation-form-arg0'), initial.textColumns[0]);
replacement().value = 'unknown';
assert.equal(payload(form).arg1, 'unknown');
changeTo(get('operation-form-arg0'), initial.numericColumns[0]);
assert.equal(replacement().type, 'number');
assert.equal(replacement().value, '');
replacement().value = '-1.5';
assert.equal(payload(form).arg1, '-1.5');
const typed = {...initial, columns: [...initial.columns, 'Available', 'Day', 'Elapsed'],
  booleanColumns: ['Available'], dateColumns: ['Day']};
render(typed);
changeTo(get('operation-form-arg0'), 'Available');
assert.equal(payload(form).arg1, '0');
replacement().click();
assert.equal(payload(form).arg1, '1');
changeTo(get('operation-form-arg0'), 'Day');
assert.equal(replacement().type, 'date');
replacement().value = '2026-01-01';
assert.equal(payload(form).arg1, '2026-01-01');
changeTo(get('operation-form-arg0'), 'Elapsed');
assert.ok(form.querySelector('[type="submit"]').disabled);
changeTo(get('column'), 'Day');
assert.equal(get('relation').value, 'date_range');
assert.equal(get('value-end').type, 'date');
get('value').value = '2026-01-02';
get('value').dispatchEvent(new Event('input'));
get('value-end').value = '2026-01-01';
assert.ok(!get('value-end').checkValidity());
changeTo(get('column'), 'Available');
assert.equal(get('value').getAttribute('role'), 'switch');
render(initial);
choose('sort');
const switches = host => [...host.querySelectorAll('[role="switch"]')];
for (const host of [form, get('sort-form')]) {
  const pair = switches(host);
  assert.deepEqual(pair.map(input => input.closest('label').textContent), ['Ascending', 'Nulls last']);
  assert.ok(pair.every(input => input.checked));
  assert.equal(payload(host).arg1, 'Ascending');
  assert.equal(payload(host).arg2, 'Last');
  pair.forEach(input => input.closest('label').click());
  assert.equal(payload(host).arg1, 'Descending');
  assert.equal(payload(host).arg2, 'First');
  render(initial);
  assert.ok(switches(host).every(input => !input.checked));
  switches(host).forEach(input => input.click());
  assert.equal(payload(host).arg1, 'Ascending');
  assert.equal(payload(host).arg2, 'Last');
}
for (const id of ['rank', 'dense_rank', 'pct_rank']) {
  choose(id);
  assert.equal(payload(form).arg2, 'Highest first');
  switches(form)[0].click();
  assert.equal(payload(form).arg2, 'Lowest first');
}
choose('top');
const count = get('operation-form-arg1');
const [less, more] = form.querySelectorAll('.numeric-stepper button');
assert.ok(less.disabled);
more.click();
assert.equal(+count.value, +count.min + 1);
count.value = count.max;
count.dispatchEvent(new Event('input'));
assert.ok(more.disabled);
less.click();
assert.equal(+count.value, +count.max - 1);
get('operation-id-trigger').click();
const search = document.querySelector('.control-picker input');
search.value = 'pivot';
search.dispatchEvent(new Event('input'));
search.dispatchEvent(new KeyboardEvent('keydown', {key: 'Enter', bubbles: true}));
assert.equal(get('operation-id').value, 'pivot');
const zones = form.querySelectorAll('.field-zone');
assert.equal(zones.length, 3);
form.querySelector('[value="Mean"]').click();
assert.equal(payload(form).arg3, 'Mean');
form.querySelector('[aria-label="Clear Values"]').click();
assert.ok(form.querySelector('[type="submit"]').disabled);
const transfer = new Map();
function drag(value, zone) {
  const header = document.createElement('th');
  BIControls.makeDraggable(header, () => value);
  const dataTransfer = {getData: key => transfer.get(key), setData: (key, v) => transfer.set(key, v)};
  header.dispatchEvent(Object.assign(new Event('dragstart'), {dataTransfer}));
  zone.dispatchEvent(Object.assign(new Event('drop'), {dataTransfer}));
}
const revenue = initial.numericColumns.at(-1);
drag(revenue, zones[2]);
assert.ok(!form.querySelector('[type="submit"]').disabled);
assert.equal(payload(form).arg2, revenue);
drag(initial.textColumns[0], zones[2]);
assert.equal(payload(form).arg2, revenue);
drag(initial.textColumns[1], zones[0]);
assert.notEqual(payload(form).arg0, payload(form).arg1);
const example = document.createElement('form');
document.body.append(example);
const toggle = BIControls.create('Toggle', {
  host: example, field: {label: 'Enabled'}, name: 'enabled', id: 'test-enabled'
});
assert.equal(payload(example).enabled, 'false');
toggle.input.click();
assert.equal(payload(example).enabled, 'true');
render({...initial, numericColumns: []});
choose('rank');
assert.ok(form.querySelector('[type="submit"]').disabled);
render(initial);
nameNewColumn(form);
assert.equal(form.querySelector('[type="submit"]').disabled, false);
const input = get('formula-input');
const expand = get('formula-expand');
const {formulaEditor: formula, expressionWorkspace: workspace} = window.test;
get('calculate-panel').hidden = false;
get('calculate-panel').open = true;
workspace.show(get('calculate-panel'));
assert.equal(input.closest('.tool-panel').id, 'calculate-panel');
assert.ok(get('formula-result').hidden);
const columnList = get('expression-columns');
const functionList = get('expression-functions');
const popup = get('expression-suggestions');
const options = parent => [...parent.querySelectorAll('[role="option"]')];
const key = (element, key) => element.dispatchEvent(new KeyboardEvent('keydown', {key, bubbles: true, cancelable: true}));
function type(text) {
  input.focus();
  input.value = text;
  input.dispatchEvent(new Event('input', {bubbles: true}));
}
function toggleList(list) {
  list.querySelector('summary').click();
  list.dispatchEvent(new Event('toggle'));
}
assert.ok(!columnList.open && !functionList.open);
assert.ok(!get('expression-operators'));
const many = Array.from({length: 10000}, (_, i) => 'Feature' + i);
workspace.sync({...initial, columns: many});
assert.equal(options(columnList).length, 0);
type('[');
assert.equal(options(popup)[0].getAttribute('aria-setsize'), '10000');
assert.ok(options(popup).length <= visibleRows + 1);
key(input, 'ArrowUp');
key(input, 'Tab');
assert.equal(input.value, '[Feature9999]');
toggleList(columnList);
assert.ok(options(columnList).length <= visibleRows + 1);
get('expression-fields').scrollTop = (many.length - visibleRows) * rowHeight;
get('expression-fields').dispatchEvent(new Event('scroll'));
assert.equal(options(columnList).at(-1).textContent, 'Feature9999');
const query = get('expression-search');
query.value = 'Feature9999';
query.dispatchEvent(new Event('input'));
assert.equal(options(columnList).length, 1);
query.value = '';
query.dispatchEvent(new Event('input'));
toggleList(columnList);
assert.equal(options(columnList).length, 0);
workspace.sync(initial);
formula.setFunctions(['SUM', 'SUMSQ'].map(name => ({name, parameters: 'numbers', category: 'Math'})));
type('SU');
key(input, 'ArrowDown');
key(input, 'Enter');
assert.equal(input.value, 'SUMSQ()');
assert.equal(input.selectionStart, 'SUMSQ('.length);
type('SUM(data[Rev');
options(popup)[0].click();
assert.equal(input.value, 'SUM(data[Revenue]');
type('"[Rev');
assert.ok(popup.hidden);
type('[Rev');
key(input, 'Escape');
assert.ok(popup.hidden);
toggleList(functionList);
get('function-search').value = 'sumsq';
get('function-search').dispatchEvent(new Event('input'));
assert.equal(options(functionList).length, 1);
toggleList(functionList);
toggleList(columnList);
const pill = name => options(columnList).find(item => item.textContent === name);
input.value = '';
pill('Units').click();
type('[Units] × ');
drag('Revenue', input);
assert.equal(input.value, '[Units] × [Revenue]');
const chooseMode = name => get('column-modes').querySelector('[value="' + name + '"]').click();
chooseMode('conditional');
changeTo(get('if-source'), 'Units');
changeTo(get('if-test'), 'gt');
changeTo(get('if-value'), '5');
changeTo(get('if-Then'), 'big');
changeTo(get('if-Else'), 'small');
assert.equal(input.value, 'IF([Units] > 5, "big", "small")');
chooseMode('expression');
assert.equal(input.value, '[Units] × [Revenue]');
workspace.show(get('formula-panel'));
assert.equal(input.closest('.tool-panel').id, 'formula-panel');
assert.ok(!get('formula-result').hidden);
assert.equal(input.value, '[Units] × [Revenue]');
workspace.sync({...initial, columns: ['Unit Price', 'a"b']});
input.value = '';
pill('Unit Price').click();
assert.equal(input.value, '["Unit Price"]');
input.value = '';
pill('a"b').click();
assert.equal(input.value, '["a\\"b"]');

input.value = 'data[Revenue]';
input.select();
formula.insert('SUM');
assert.equal(input.value, 'SUM(data[Revenue])');
expand.click();
assert.equal(expand.getAttribute('aria-expanded'), 'true');
input.dispatchEvent(new KeyboardEvent('keydown', {key: 'Escape', bubbles: true}));
assert.equal(expand.getAttribute('aria-expanded'), 'false');
async function verifyExamples() {
  const host = document.createElement('div');
  document.body.append(host);
  let result;
  const control = BIControls.create('ExampleColumn', {
    host, output: value => { result = value; },
    load: async body => {
      const rows = [['East'], ['West'], ['East']];
      if (!body.has('example0')) return {rows};
      assert.equal(body.get('example0'), 'EAST');
      assert.equal(body.get('example2'), 'EAST');
      return {rows, matches: ['UPPER(["Region"])']};
    }
  });
  control.sync({...initial, columns: ['Region']});
  await new Promise(setImmediate);
  const examples = host.querySelectorAll('.example-rows input');
  assert.equal(examples.length, 3);
  for (const i of [0, 2]) {
    examples[i].value = 'EAST';
    examples[i].dispatchEvent(new Event('input', {bubbles: true}));
  }
  [...host.querySelectorAll('button')].find(button => button.textContent === 'Suggest').click();
  await new Promise(setImmediate);
  assert.equal(result, 'UPPER(["Region"])');
  examples[0].dispatchEvent(new Event('input', {bubbles: true}));
  assert.equal(result, '');
}
const askedQuestions = [];
async function verifyReport() {
  const pages = ['Overview', 'Products', 'Costs'].map(name => ({name, table: initial.table, group: 'Region', measure: 'Revenue'}));
  let active = 0, removalRequests = 0;
  window.URL.createObjectURL = () => 'blob:sample';
  window.URL.revokeObjectURL = () => {};
  window.fetch = async (path, {body}) => {
    assert.equal(path, '/api/report');
    const page = pages[active];
    if (body?.get('action') === 'moveVisual') {
      page.selected = Number(body.get('to'));
      page.visuals.splice(page.selected, 0, page.visuals.splice(Number(body.get('visual')), 1)[0]);
      Object.assign(page, page.visuals[page.selected]);
    }
    if (body?.get('action') === 'resizeVisual') {
      page.visuals[page.selected].width = Number(body.get('width'));
    }
    if (body?.get('action') === 'selectVisual') {
      page.selected = Number(body.get('visual'));
      Object.assign(page, page.visuals[page.selected]);
    }
    if (body?.get('action') === 'ask') askedQuestions.push(body.get('question'));
    if (body?.get('action') === 'insert') {
      if (page.table) page.extra = page.visuals[0];
      page.selected = page.extra ? 1 : 0;
      pages[active].plot = body.get('plot');
      pages[active].table = initial.table;
      pages[active].group = body.get('group');
      pages[active].measure = body.get('measure');
      pages[active].z = body.get('z');
    }
    if (body?.get('action') === 'select') active = Number(body.get('index'));
    if (body?.get('action') === 'formatChart') {
      pages[active].colour = body.get('colour');
      pages[active].settings = JSON.parse(body.get('settings'));
    }
    if (body?.get('action') === 'rename') pages[Number(body.get('index'))].name = body.get('name');
    if (body?.get('action') === 'move') {
      active = Number(body.get('to'));
      pages.splice(active, 0, pages.splice(Number(body.get('index')), 1)[0]);
    }
    if (body?.get('action') === 'remove') {
      ++removalRequests;
      const index = Number(body.get('index'));
      pages.splice(index, 1);
      if (active > index) --active;
    }
    if (body?.get('action') === 'add') active = pages.push({name: 'New page'}) - 1;
    return {ok: true, json: async () => ({
      plots: initial.plots.map(plot => ({...plot})),
      layout: {columns: 6, minWidth: 2, minHeight: 10, maxHeight: 60, limit: 24, slicer: {listSeparator: ';', rangeSeparator: '/'}},
      report: {pages: pages.map(p => {
        const item = {group: p.group, measure: p.measure, z: p.z, settings: p.settings, plot: p.plot, width: p.visuals?.[p.selected]?.width || 6, height: 0};
        p.selected ??= 0;
        if (!p.extra) p.visuals = p.table ? [item] : [];
        else p.visuals[p.selected] = item;
        return p;
      }), active: String(active)},
      summary: pages[active].table && {svg: '<svg/>', total: 300, average: 100, rows: 3, shown: 2, window: 'Top', unit: 'categories', categories: pages[active].settings?.showTitle === 'false' ? 3 : 2}
    })};
  };
  const wait = () => new Promise(setImmediate);
  window.test.showRibbon('view');
  await wait();
  assert.equal(get('report-title').textContent, 'Overview');
  assert.equal(get('ribbon-view').textContent, 'View');
  assert.doesNotMatch(get('ribbon-view-commands').textContent, /Rename|Duplicate|Remove/);
  assert.equal(get('canvas-zoom'), null);
  get('show-page-filter').click();
  assert.ok(get('page-filter-section').open);
  assert.notEqual(get('page-value'), get('value'));
  document.querySelector('.chart-expand').click();
  const enlarged = document.querySelector('.chart-overlay');
  assert.ok(enlarged.open);
  assert.equal(enlarged.querySelector('img').src, get('report-plot').src);
  enlarged.querySelector('img').click();
  assert.ok(enlarged.open);
  enlarged.click();
  assert.ok(!enlarged.isConnected);
  assert.ok(get('project-steps').hidden && !get('project-pages').hidden);
  assert.equal(options(get('page-list')).length, pages.length);
  document.querySelector('.chart-format-shortcut').click();
  assert.ok(!get('report-view').hidden && !get('plot-style').hidden);
  assert.ok(get('data-inspector').hidden && get('report-inspector').hidden);
  const axes = get('chart-heading-axes').closest('details');
  const axis = get('chart-xLabel').closest('details');
  const yAxis = get('chart-yLabel').closest('details');
  const zAxis = get('chart-zLabel').closest('details');
  const camera = get('chart-cameraView').closest('details');
  const lighting = get('chart-lightingMode').closest('details');
  const axisLines = get('chart-axisWidth').closest('details');
  assert.deepEqual([...axes.querySelectorAll(':scope > details:not([hidden])')], [axis, yAxis, axisLines]);
  assert.ok(zAxis.hidden && camera.hidden && lighting.hidden && get('chart-zLabel').disabled);
  assert.ok(!axes.open && !axis.open && !yAxis.open);
  await wait();
  const refreshStyle = async () => {
    window.test.showRibbon('plot');
    await wait();
    get('plot-style-command').click();
  };
  pages[active].plot = 'scatter3d';
  Object.assign(pages[active], {group: 'Units', z: 'Revenue'});
  await refreshStyle();
  assert.ok(!zAxis.hidden && !camera.hidden && lighting.hidden && !get('chart-zLabel').disabled);
  assert.equal(get('page-z').value, 'Revenue');
  Object.assign(pages[active], {plot: 'column', group: 'Region', z: undefined});
  await refreshStyle();
  assert.ok(zAxis.hidden && camera.hidden && lighting.hidden);
  assert.equal(get('page-z'), null);
  axes.querySelector('summary').click();
  assert.ok(axes.open);
  assert.ok(get('ribbon-plot').classList.contains('active'));
  assert.equal(get('ribbon-format'), null);
  assert.equal(get('toolbar-number-format').closest('.ribbon-commands').id, 'ribbon-data-commands');
  assert.equal(get('row-density').closest('.tool-panel').id, 'format-panel');
  assert.doesNotMatch(get('ribbon-plot-commands').textContent, /axis/);
  axis.querySelector('summary').click();
  assert.ok(axis.open && !yAxis.open);
  axes.querySelector('summary').click();
  assert.ok(!axes.open && axis.open);
  axes.querySelector('summary').click();
  assert.ok(axes.open && axis.open && !yAxis.open);
  assert.equal(get('chart-heading-series').textContent, 'Bars');
  assert.ok(get('chart-markerSize').closest('.slider-row').hidden);
  assert.ok(!get('chart-barOutline').closest('.slider-row').hidden);
  const position = get('chart-legendPosition').parentElement;
  assert.ok(position.hidden);
  get('chart-showLegend').click();
  assert.ok(!position.hidden);
  get('chart-showLegend').click();
  // A field that depends on a choice, not only on a switch, shows once the choice leaves its starting value.
  const periods = get('chart-tableCompare');
  const benchmarkRow = get('chart-tableBenchmark').closest('.tool-section > div');
  assert.ok(benchmarkRow.hidden);
  periods.value = 'previous';
  periods.dispatchEvent(new Event('change', {bubbles: true}));
  assert.ok(!benchmarkRow.hidden);
  periods.value = 'off';
  periods.dispatchEvent(new Event('change', {bubbles: true}));
  assert.ok(benchmarkRow.hidden);
  const background = get('chart-background');
  const palette = get('chart-background-trigger');
  const choice = name => [...document.querySelectorAll('.colour-menu button')].find(b => b.textContent === name);
  assert.equal(palette.textContent, 'Ice');
  assert.equal(document.querySelector('.colour-menu'), null);
  palette.click();
  assert.equal(choice('Ice').getAttribute('aria-checked'), 'true');
  choice('White').click();
  assert.equal(background.value, '#ffffff');
  assert.equal(palette.textContent, 'White');
  palette.click();
  assert.equal(choice('White').getAttribute('aria-checked'), 'true');
  assert.equal(choice('Custom colour…'), undefined);
  assert.equal(background.hidden, false);
  assert.equal(background.labels[0].textContent, 'Custom colour');
  choice('Sky').click();
  changeTo(background, '#fedcba');
  assert.equal(palette.textContent, '#FEDCBA');
  background.parentElement.querySelector('[aria-label="Reset background"]').click();
  assert.equal(palette.textContent, 'Ice');
  assert.equal(background.value, '#f7fbff');
  const grid = get('chart-heading-grid').closest('details');
  assert.equal(get('chart-xGrid').closest('details'), grid);
  assert.equal(get('chart-yGrid').closest('details'), grid);
  grid.querySelector('summary').click();
  const divisions = get('chart-gridDivisions').closest('.chart-step');
  assert.ok(divisions.hidden);
  get('chart-yGrid').click();
  get('chart-minorGrid').click();
  assert.ok(!divisions.hidden);
  changeTo(get('chart-gridDivisions'), '3');
  changeTo(get('chart-gridOpacity'), '75');
  changeTo(get('chart-xLabel'), 'Region name');
  changeTo(get('chart-xTickAngle'), '-45');
  get('chart-showCards').click();
  get('chart-showTitle').click();
  changeTo(get('plot-colour'), '#409050');
  get('chart-apply').click();
  await wait();
  assert.equal(pages[active].colour, '#409050');
  assert.deepEqual(pages[active].settings, {yGrid: 'true', minorGrid: 'true', gridDivisions: '3', gridOpacity: '75', xLabel: 'Region name', xTickAngle: '-45', showCards: 'false', showTitle: 'false'});
  assert.equal(get('report-caption').textContent, 'Top 2 of 3 categories');
  assert.ok(get('report-metrics').hidden);
  get('chart-reset').click();
  await wait();
  assert.ok(!get('report-metrics').hidden);
  assert.equal(get('chart-xTickAngle').value, '');
  assert.ok(divisions.hidden && !get('chart-yGrid').checked);
  window.test.showRibbon('view');
  await wait();
  assert.ok(!get('report-inspector').hidden);
  assert.equal(get('report-plot').alt, 'Revenue by Region');
  get('page-tabs').children[1].click();
  await wait();
  assert.equal(get('report-title').textContent, 'Products');
  key(get('page-tabs').children[1], 'ArrowRight');
  await wait();
  assert.equal(get('report-title').textContent, 'Costs');
  const tabs = get('page-tabs');
  const tab = i => tabs.querySelector('[data-index="' + i + '"]');
  const edit = () => tabs.querySelector('.tab-name');
  assert.equal(get('page-section'), null);
  tab(2).dispatchEvent(new window.MouseEvent('dblclick', {bubbles: true}));
  edit().value = 'Expenses';
  key(edit(), 'Enter');
  await wait();
  assert.equal(tabs.querySelector('[aria-selected=true]').textContent, 'Expenses');
  key(tab(2), 'F2');
  edit().value = 'Cancel';
  key(edit(), 'Escape');
  assert.equal(tab(2).textContent, 'Expenses');
  const inactive = tab(1);
  inactive.click();
  inactive.dispatchEvent(new window.MouseEvent('dblclick', {bubbles: true}));
  edit().value = 'Inventory';
  key(edit(), 'Enter');
  await wait();
  assert.equal(tab(1).textContent, 'Inventory');
  const dragPage = (i, j) => {
    const dataTransfer = {setData() {}};
    for (const event of ['dragstart', 'dragover', 'drop'])
      tab(event === 'dragstart' ? i : j).dispatchEvent(Object.assign(new Event(event, {bubbles: true, cancelable: true}), {dataTransfer}));
  };
  dragPage(2, 0);
  await wait();
  assert.equal(tab(0).textContent, 'Expenses');
  dragPage(0, 2);
  await wait();
  assert.equal(tab(2).textContent, 'Expenses');
  const menuItem = name => [...document.querySelectorAll('.page-menu button')].find(button => button.textContent === name);
  tab(0).dispatchEvent(new window.MouseEvent('contextmenu', {bubbles: true, cancelable: true}));
  assert.ok(menuItem('Unhide…').disabled);
  assert.ok(menuItem('Duplicate') && !menuItem('Duplicate').disabled);
  menuItem('Rename').click();
  edit().value = 'Sales';
  key(edit(), 'Enter');
  await wait();
  assert.equal(tab(0).textContent, 'Sales');
  assert.equal(tab(2).getAttribute('aria-selected'), 'true');
  assert.equal(get('page-menu'), null);
  tab(2).dispatchEvent(new window.MouseEvent('contextmenu', {bubbles: true, cancelable: true}));
  window.confirm = () => { throw new Error('Unexpected browser confirmation'); };
  menuItem('Remove').click();
  const dialog = get('app-dialog');
  assert.ok(dialog.open);
  assert.match(get('dialog-message').textContent, /Expenses/);
  const cancel = dialog.querySelector('[type=button]');
  assert.equal(document.activeElement, cancel);
  assert.equal(removalRequests, 0);
  cancel.click();
  await wait();
  assert.ok(!dialog.open);
  assert.equal(removalRequests, 0);
  assert.equal(pages.length, 3);
  const strip = document.createElement('div');
  document.body.append(strip);
  const actions = [];
  const many = BIControls.create('PageTabs', {host: strip, canvas: document.createElement('div'),
    run: (action, args) => actions.push([action, args.index, args.to ?? args.name])});
  const hundred = {active: '0', pages: Array.from({length: 100}, (_, i) => ({name: 'Page ' + (i + 1)}))};
  many.sync(hundred);
  const context = () => strip.children[38].dispatchEvent(new window.MouseEvent('contextmenu', {bubbles: true, cancelable: true}));
  assert.equal(context(), false);
  menuItem('Rename').click();
  strip.querySelector('input').value = 'Q3';
  key(strip.querySelector('input'), 'Enter');
  context();
  menuItem('Remove').click();
  context();
  menuItem('Move before…').click();
  const searchPages = document.querySelector('.page-picker input');
  searchPages.value = 'Page 90';
  searchPages.dispatchEvent(new Event('input'));
  key(searchPages, 'Enter');
  assert.deepEqual(actions, [['rename', 38, 'Q3'], ['remove', 38, undefined], ['move', 38, 88]]);
  hundred.pages[1].hidden = true;
  many.sync(hundred);
  assert.ok(strip.children[1].hidden);
  key(strip.children[0], 'ArrowRight');
  assert.equal(actions.at(-1)[1], 2);
  strip.remove();
  assert.ok(!get('ribbon-view').disabled);
  window.test.showRibbon('view');
  await wait();
  assert.ok(get('plot-binding').hidden);
  get('ribbon-view-commands').querySelector('[data-page-action=add]').click();
  await wait();
  assert.equal(get('page-tabs').children.length, 4);
  assert.ok(get('report-visuals').hidden);
  get('open-plot').click();
  await wait();
  const ribbon = get('ribbon-plot-commands');
  assert.deepEqual([...ribbon.children].map(b => b.textContent), ['Gallery', 'Ask', 'Discrete', 'Continuous', 'Mixed', 'Distribution', 'KPI', 'Table', 'Matrix', 'Breakdown', 'Style', 'Layout']);
  // A question typed under Visuals ▸ Ask goes to the engine as written.
  assert.ok(!get('ask-section').hidden);
  get('ask-question').value = 'top 5 Region by Revenue';
  get('ask-form').dispatchEvent(new window.Event('submit', {cancelable: true, bubbles: true}));
  await wait();
  assert.deepEqual(askedQuestions, ['top 5 Region by Revenue']);
  get('plot-layout').click();
  const picker = document.querySelector('.layout-picker');
  const cell = picker.querySelector('[data-column="3"][data-row="2"]');
  cell.focus();
  assert.equal(picker.querySelectorAll('.picked').length, 6);
  assert.equal(picker.querySelector('strong').textContent, '3 × 2 plots');
  get('layout-columns').value = '7';
  get('layout-rows').value = '4';
  get('layout-rows').dispatchEvent(new Event('input', {bubbles: true}));
  assert.ok(picker.querySelector('button[type=submit]').disabled);
  picker.hidePopover();
  const family = name => ribbon.querySelector('[data-plot-family="' + name + '"]').click();
  family('Continuous');
  assert.equal(get('page-group').value, 'Units');
  assert.equal(get('page-measure').value, 'Revenue');
  assert.equal(get('page-bind').closest('details').dataset.plot, 'scatter3d');
  for (const id of ['line3d', 'scatter', 'scatter3d']) {
    const section = get('plot-heading-' + id).closest('details');
    const expanded = new Promise(resolve => section.addEventListener('toggle', resolve, {once: true}));
    section.querySelector('summary').click();
    await expanded;
    assert.equal(get('page-bind').closest('details'), section);
    assert.equal(!!get('page-z'), id !== 'scatter');
    assert.equal(get('page-group').value, 'Units');
    assert.equal(get('page-measure').value, 'Revenue');
  }
  family('Mixed');
  assert.equal(get('page-bind').closest('details').dataset.plot, 'box');
  assert.equal(get('page-group').value, 'Month');
  family('Discrete');
  const charts = get('plot-heading-charts').closest('details');
  const chart = get('plot-heading-line').closest('details');
  assert.equal(get('plot-heading-line').localName, 'h4');
  assert.ok(charts.contains(chart));
  const currentChart = get('page-bind').closest('details');
  charts.querySelector('summary').click();
  assert.ok(!charts.open && currentChart.open);
  family('Discrete');
  assert.ok(charts.open && currentChart.open);
  const opened = new Promise(resolve => chart.addEventListener('toggle', resolve, {once: true}));
  chart.querySelector('summary').click();
  await opened;
  assert.equal(get('page-bind').closest('details'), chart);
  assert.equal(document.querySelectorAll('#page-group').length, 1);
  assert.ok(chart.open);
  assert.equal(get('page-bind').querySelector('[type=submit]').textContent, 'Insert');
  get('page-bind').dispatchEvent(new Event('submit', {cancelable: true}));
  await wait();
  assert.ok(!get('report-visuals').hidden);
  assert.equal(pages[active].plot, 'line');
  get('plot-add').click();
  await wait();
  assert.equal(document.querySelectorAll('.plot-tile').length, 2);
  assert.equal(pages[active].selected, 1);
  document.querySelector('.plot-tile img').click();
  await wait();
  assert.equal(pages[active].selected, 0);
  assert.equal(document.querySelectorAll('#report-plot').length, 1);
  key(document.querySelector('.plot-move'), 'ArrowRight');
  await wait();
  assert.equal(pages[active].selected, 1);
  key(document.querySelector('[aria-current=true] .plot-resize'), 'ArrowLeft');
  await wait();
  assert.equal(pages[active].visuals[1].width, 5);
  assert.equal(get('chart-heading-series').textContent, 'Lines');
  assert.ok(!get('chart-lineWidth').closest('.slider-row').hidden);
  assert.equal(get('page-tabs').children.length, 4);
  tab(0).dispatchEvent(new window.MouseEvent('contextmenu', {bubbles: true, cancelable: true}));
  menuItem('Remove').click();
  assert.match(get('dialog-message').textContent, /Sales/);
  assert.equal(dialog.querySelector('[type=submit]').value, 'accept');
  dialog.close('accept');
  await wait();
  assert.equal(removalRequests, 1);
  assert.equal(pages.length, 3);
  assert.equal(pages[active].name, 'New page');
  assert.match(get('notice').textContent, /Page removed/);
  get('notice').querySelector('button').click();
  assert.ok(get('notice').hidden);
  const ui = window.test.BIUI;
  const fileClick = window.HTMLInputElement.prototype.click;
  try {
    const csv = new window.File(['a,b'], 'sample.csv');
    window.HTMLInputElement.prototype.click = function() {
      assert.equal(this.accept, '.csv,text/csv');
      Object.defineProperty(this, 'files', {value: [csv]});
      this.dispatchEvent(new Event('change'));
    };
    assert.equal(await ui.chooseFile({accept: '.csv,text/csv'}), csv);
    window.HTMLInputElement.prototype.click = function() { this.dispatchEvent(new Event('cancel')); };
    assert.equal(await ui.chooseFile({accept: '.csv,text/csv'}), null);
  } finally { window.HTMLInputElement.prototype.click = fileClick; }
  const answer = ui.prompt({title: 'Name', label: 'Page name', value: 'Initial'});
  const input = dialog.querySelector('input');
  assert.equal(input.value, 'Initial');
  input.value = 'Overview';
  dialog.close('accept');
  assert.equal(await answer, 'Overview');
  const info = ui.inform({title: 'Saved', message: '<b>Saved</b>'});
  assert.equal(get('dialog-message').textContent, '<b>Saved</b>');
  assert.ok(cancel.hidden && input.disabled);
  dialog.close('accept');
  await info;
  const escape = ui.confirm({title: 'Cancel with Escape'});
  dialog.close();
  assert.equal(await escape, false);
  window.test.showRibbon('data');
  assert.ok(get('report-view').hidden);
  assert.ok(get('project-pages').hidden && !get('project-steps').hidden);
}
function verifyWorkspace() {
  const workspace = window.test.workspaceSession();
  window.test.showRibbon('data');
  get('toolbar-formula').click();
  get('formula-name').value = 'Profit';
  get('formula-input').value = '[Revenue] - [Cost]';
  const section = get('section-formula-editor').closest('details');
  section.open = false;
  const snap = workspace.snapshot();
  window.test.showRibbon('home');
  get('toolbar-sort').click();
  get('formula-name').value = '';
  get('formula-input').value = '';
  section.open = true;
  workspace.restore(snap);
  assert.equal(get('ribbon-data').getAttribute('aria-pressed'), 'true');
  assert.ok(!get('formula-panel').hidden);
  assert.equal(get('formula-name').value, 'Profit');
  assert.equal(get('formula-input').value, '[Revenue] - [Cost]');
  assert.equal(section.open, false);
  get('toolbar-operations').click();
  const selector = get('operation-id');
  selector.value = 'sort';
  selector.dispatchEvent(new Event('change'));
  const toggle = get('operation-form-arg1');
  toggle.checked = false;
  const sort = workspace.snapshot();
  selector.value = 'duplicates';
  selector.dispatchEvent(new Event('change'));
  workspace.restore(sort);
  assert.equal(selector.value, 'sort');
  assert.equal(get('operation-form-arg1').checked, false);
}
verifyExamples().then(verifyReport).then(verifyWorkspace).then(() => {
  assert.deepEqual(errors, []);
  console.log('Control tests passed for ' + initial.operations.length + ' operation schemas.');
}).catch(error => {
  console.error(error);
  process.exitCode = 1;
}).finally(() => window.close());
