// Controls own presentation and interaction. The form still submits ordinary
// named inputs and the engine validates the operation again during replay.
const BIControls = (() => {
  const factories = new Map();
  const inputControls = new Map();
  const columnTransfer = 'application/x-plussbi-column';
  const binaryChoices = 2;

  function register(name, factory, types = []) {
    if (factories.has(name)) throw new Error('Duplicate control ' + name);
    factories.set(name, factory);
    for (const type of types) {
      if (inputControls.has(type)) throw new Error('Duplicate input type ' + type);
      inputControls.set(type, name);
    }
  }

  const maxInlineAggregations = 3;
  // A list of a few fixed choices shows them all at once (as an aggregation does); a longer one opens a list, and only a
  // long list gets a search box.
  const maxSegmentChoices = maxInlineAggregations;
  const minSearchChoices = 8;
  const sliderSteps = 1000;   // positions along a range slicer's slider
  const operators = new Map([['add', '+'], ['subtract', '−'], ['multiply', '×'], ['divide', '÷']]);
  const titleCase = value => value.charAt(0).toUpperCase() + value.slice(1);

  function resolve(field) {
    if (field.valueFrom !== undefined) return 'ColumnValue';
    if (field.role === 'dimension' || field.role === 'measure') return 'DropZone';
    if (field.type === 'choice') {
      if (field.role === 'flag' && field.choices.length === binaryChoices) return 'Toggle';
      if (field.role === 'arithmetic' ||
          (field.role === 'aggregation' && field.choices.length <= maxInlineAggregations))
        return 'SegmentedControl';
      return 'SearchableDropdown';
    }
    return inputControls.get(field.type);
  }

  function columnType(state, name) {
    if (state.booleanColumns?.includes(name)) return 'boolean';
    if (state.dateColumns?.includes(name)) return 'date';
    if (state.numericColumns.includes(name)) return 'number';
    if (state.textColumns.includes(name)) return 'literal';
  }

  register('ColourPicker', ({host, field, id, change}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id;
    const input = document.createElement('input');
    input.id = id;
    input.type = 'color';
    host.classList.add('colour-picker');
    input.addEventListener('change', () => change(input.value));
    const swatches = Object.entries(field.swatches || {});
    let trigger;
    if (swatches.length) {
      trigger = button('');
      trigger.className = 'picker-trigger colour-sample';
      trigger.id = id + '-trigger';
      trigger.setAttribute('aria-haspopup', 'menu');
      trigger.setAttribute('aria-expanded', 'false');
      label.textContent = 'Custom colour';
      host.append(trigger);
      trigger.addEventListener('click', () => {
        const menu = BIUI.contextMenu(trigger, {label: field.label, className: 'colour-menu', groups: [
          swatches.map(([text, swatch]) => ({
            text, swatch, checked: input.value === swatch, action: () => change(swatch)
          }))
        ]});
        trigger.setAttribute('aria-expanded', 'true');
        menu.addEventListener('toggle', event => {
          if (event.newState === 'closed') trigger.setAttribute('aria-expanded', 'false');
        });
      });
    }
    const reset = button('Reset', 'Reset ' + field.label.toLowerCase());
    // A colour can be typed as #RRGGBB as well as picked, so a brand colour is exact.
    const hex = document.createElement('input');
    hex.type = 'text';
    hex.className = 'colour-hex';
    hex.maxLength = 7;
    hex.spellcheck = false;
    hex.placeholder = '#RRGGBB';
    hex.setAttribute('aria-label', field.label + ' as #RRGGBB');
    hex.addEventListener('change', () => {
      const typed = hex.value.trim().startsWith('#') ? hex.value.trim() : '#' + hex.value.trim();
      if (/^#[0-9a-fA-F]{6}$/.test(typed)) change(typed.toLowerCase());
      else hex.value = shown();
    });
    host.append(label, input, hex, reset);
    // A reset is a change like any other: the form around the control hears it, so a panel that applies on change applies it.
    reset.addEventListener('click', () => { change(''); host.dispatchEvent(new Event('change', {bubbles: true})); });
    // A colour nobody chose is empty, not the black a colour input shows when it holds nothing.
    let unset = !field.initial;
    const shown = () => unset ? '' : input.value.toUpperCase();
    return {input, read: () => unset ? '' : input.value, set(value) { unset = !value; if (value) input.value = value; this.sync(); }, sync(value, disabled) {
      if (value !== undefined) unset = !value;
      if (value) input.value = value;
      hex.value = shown();
      input.disabled = hex.disabled = reset.disabled = !!disabled;
      if (!trigger) return;
      trigger.disabled = input.disabled;
      const preset = swatches.find(([, colour]) => colour === input.value);
      trigger.textContent = unset ? 'None' : preset?.[0] || input.value.toUpperCase();
      trigger.style.setProperty('--swatch', unset ? 'transparent' : input.value);
      trigger.setAttribute('aria-label', field.label + ', ' + trigger.textContent);
    }};
  }, ['colour']);

  // Section metadata comes from the native chart schema. Mount controls once
  // so page changes preserve the inspector's scroll and disclosure state.
  // One labelled row for one schema field; the chart style, the project defaults and the application settings share it.
  function addField(section, field, id, separators) {
    const row = document.createElement('div');
    section.append(row);
    const control = create(field.control, {host: row, field, name: field.key, id, separators,
      change: value => control.sync(value || field.initial, false)});
    if (field.initial === '') {
      control.input.required = false;
      control.input.placeholder = field.control === 'NumericStepper' ? 'Auto' : 'Optional';
    }
    if (field.control === 'NumericStepper') row.className = 'chart-step';
    return control;
  }

  // Plain settings rows for one dialog page per schema section; `hosts` maps a section id to its page.
  register('SettingsForm', ({hosts, sections, submit}) => {
    const entries = new Map();
    for (const {id, fields} of sections) for (const field of fields)
      entries.set(field.key, {field, control: addField(hosts[id], field, 'app-' + field.key, {})});
    const form = [...new Set(Object.values(hosts))][0].closest('.settings-pages');
    form.addEventListener('change', () => {
      const values = {};
      for (const [key, {field, control}] of entries) {
        const value = control.read ? control.read() : control.input.value;
        if (value !== field.initial) values[key] = value;
      }
      submit(values);
    });
    return {sync(values) {
      for (const [key, {field, control}] of entries) {
        const value = values[key] ?? field.initial;
        if (control.set) control.set(value);
        else { control.input.value = value; control.sync?.(); }
      }
    }};
  });

  // `shared` builds the project defaults: only fields that are not one visual's own, every section, no colour of its own.
  // Otherwise it is one visual's style, which shows what the visual inherits and marks what it overrides.
  register('ChartFormat', ({host, sections, defaultColour, seriesSwatches = {}, submit, separators, shared = false, prefix = 'chart'}) => {
    const entries = new Map();
    let series, inherited = {}, own = {};
    const add = (section, field) => addField(section, field, prefix + '-' + field.key, separators);
    const containers = new Map();
    const headings = new Map();
    // Defaults cover what many visuals share: a section with nothing shared (a visual's own words) is left out, and the
    // animated-bar variant of Animate repeats the one every plot has.
    const unshared = new Set(sections.filter(({fields}) => fields.length && fields.every(field => field.shared === false)).map(({id}) => id));
    for (const {id, title: plain, fields, parent, applies} of sections) {
      // A default says which visuals it reaches when the section is not for every plot.
      const title = shared && applies ? plain + ' (' + applies + ')' : plain;
      if (shared && (unshared.has(id) || id === 'animation')) continue;
      const container = parent ? containers.get(parent) : host;
      if (!container) throw new Error('Unknown chart section ' + parent);
      const section = create('ToolSection', {host: container, id: prefix + '-heading-' + id, title});
      containers.set(id, section);
      headings.set(id, section.getAttribute("aria-labelledby"));
      if (id === 'series' && !shared)
        series = addField(section, {key: 'colour', label: 'Colour', control: 'ColourPicker', initial: defaultColour, swatches: seriesSwatches}, 'plot-colour', separators);
      if (id !== 'chart') section.dataset.collapsed = '';
      for (const field of fields) {
        if (shared && field.shared === false) continue;
        // Defaults see every mark at once, so a field that belongs to one mark says which.
        const shown = shared && field.mark ? {...field, label: field.label + ' (' + field.mark.toLowerCase().replace(',', ' and ') + ')'} : field;
        const control = add(section, shown);
        entries.set(field.key, {field, sectionId: id, control});
      }
    }
    const dependencies = [];
    for (const {field, control} of entries.values()) {
      if (!field.visibleIf) continue;
      if (field.visibleIf === '=') {   // a setting kept for projects that hold it: shown while it holds something, never offered to a project that does not
        const row = control.input.closest('.tool-section > div'), update = () => { row.hidden = control.input.value === field.initial; };
        dependencies.push(update);
        control.input.addEventListener('change', update);
        continue;
      }
      const parent = entries.get(field.visibleIf);
      const toggle = parent.control.input;
      const row = control.input.closest('.tool-section > div');
      // A switch reveals its fields when it is on; any other control (a choice, a number) when it holds something other than its own starting value.
      const on = () => toggle.type === 'checkbox' ? toggle.checked : toggle.value !== parent.field.initial;
      const update = () => {
        row.hidden = !on();
        if (row.hidden && !control.input.validity.valid) {
          control.input.value = field.initial;
          control.sync?.();
        }
      };
      dependencies.push(update);
      toggle.addEventListener('change', update);
    }
    let available = new Set();
    // What a field holds when nothing overrides it here: the project default, else the field's own initial value.
    const baseline = field => inherited[field.key] ?? field.initial;
    host.form.addEventListener('submit', event => {
      event.preventDefault();
      const settings = {};
      for (const [key, {control, field, sectionId}] of entries) {
        if (!shared && !available.has(sectionId)) continue;
        const value = control.read ? control.read() : control.input.value;
        if (value !== baseline(field)) settings[key] = value;
      }
      submit(shared ? {settings: JSON.stringify(settings)} : {colour: series.input.value, settings: JSON.stringify(settings)});
    });
    const put = (control, field, value) => {
      if (control.set) control.set(value);
      else {
        const list = control.input;
        // A saved choice that follows a parameter shows even before the project has reported its parameters.
        if (list.dataset?.parameterChoice !== undefined && String(value).startsWith('@') && ![...list.options].some(option => option.value === value))
          list.add(new Option('Parameter: ' + String(value).slice(1), value));
        list.value = value;
        control.sync?.();
      }
    };
    return {
    // The project defaults: every shared field shows its default.
    syncDefaults(defaults, outer = {}) {
      inherited = outer;   // what this level inherits: nothing for the project, the project's values for a page
      for (const [key, {field, control}] of entries) {
        control.setOptions?.([]);
        put(control, field, defaults[key] ?? baseline(field));
      }
      for (const update of dependencies) update();
    },
    sync(page, caption, {mark, styleSections}, columns = [], defaults = {}, schema = {}) {
      inherited = defaults;
      own = page.settings || {};
      available = new Set(styleSections);
      for (const [id, heading] of headings)
        host.ownerDocument.getElementById(heading).closest('details').hidden = !available.has(id);
      series.sync(page.colour || defaultColour, false);
      series.input.closest('details').querySelector(':scope > summary > .section-title').textContent = mark || 'Series';
      for (const [key, {field, control, sectionId}] of entries) {
        control.input.disabled = !available.has(sectionId);
        if (field.mark) control.input.closest('.tool-section > div').hidden = !field.mark.split(',').includes(mark);
        control.setOptions?.(columns, schema, own);
        put(control, field, own[key] ?? baseline(field));
      }
      for (const update of dependencies) update();
      entries.get('title').control.input.placeholder = caption;
      entries.get('legendName').control.input.placeholder = page.measure || '';
    }};
  });

  register('DatePicker', context => {
    const input = inputField(context);
    input.type = 'date';
    return {input};
  }, ['date']);

  register('DateRange', context => {
    const start = create('DatePicker', {...context, field: {label: 'From'}}).input;
    const end = create('DatePicker', {...context, field: {label: 'Through'}, id: context.id + '-end'}).input;
    start.removeAttribute('name');
    end.removeAttribute('name');
    // Either end may be left open: "on or before" and "on or after" are ranges too, as the engine already reads them.
    start.required = end.required = false;
    function sync() {
      end.min = start.value;
      start.max = end.value;
    }
    for (const input of [start, end]) input.addEventListener('input', sync);
    return {input: start, read: () => start.value + '/' + end.value, set(value) {
      [start.value, end.value] = value.split('/');
      sync();
    }};
  }, ['dateRange']);

  // Bind a literal to the source column. Discard stale values when its type changes.
  register('ColumnValue', context => {
    const host = document.createElement('div');
    context.host.append(host);
    let current, control;
    function update(type) {
      if (current === type) return control;
      current = type;
      host.replaceChildren();
      const field = {type, label: context.field.label};
      if (type === 'boolean') {
        field.choices = ['1', '0'];
        field.label += ' is true';
      }
      control = type && create(resolve(field), {...context, field, host, previous: undefined});
      return control;
    }
    return {input: host, update};
  });

  const conditions = {
    literal: [['text_eq', 'Equals'], ['text_ne', 'Does not equal']],
    number: [['number_eq', 'Equals'], ['number_ne', 'Does not equal'], ['gt', 'Greater than'],
      ['ge', 'At least'], ['lt', 'Less than'], ['le', 'At most']],
    boolean: [['number_eq', 'Equals']],
    date: [['date_range', 'Between']]
  };
  register('FilterCriteria', ({host, column, relation, apply, id = 'value'}) => {
    const value = create('ColumnValue', {host, field: {label: 'Value'}, id, name: 'value'});
    let control, state;
    function sync(next, step, focus = true) {
      state = next;
      const type = column.value ? columnType(state, column.value) : undefined;
      const options = conditions[type] || [];
      const previous = step?.relation ?? relation.value;
      relation.replaceChildren(...options.map(([key, label]) => new Option(label, key)));
      if (options.some(([key]) => key === previous)) relation.value = previous;
      relation.hidden = relation.labels[0].hidden = options.length <= 1;
      if (step === null) value.update(undefined);
      control = value.update(type === 'date' ? 'dateRange' : type);
      apply.disabled = !state.table || !control;
      if (control && step) {
        if (control.set) control.set(step.value);
        else control.input.value = step.value;
        if (focus) control.input.focus();
      }
    }
    column.addEventListener('change', () => sync(state));
    return {sync, read: () => control.read ? control.read() : control.input.value};
  });

  register('JoinPicker', ({host, field, name}) => {
    const group = create('SegmentedControl', {host, field, name}).input;
    group.classList.add('join-modes');
    for (const label of group.querySelectorAll('label')) {
      const diagram = document.createElement('span');
      diagram.className = 'join-diagram ' + label.querySelector('input').value;
      diagram.setAttribute('aria-hidden', 'true');
      label.prepend(diagram);
    }
    return {input: group};
  });
  function create(name, context) {
    const factory = factories.get(name);
    if (!factory) throw new Error('Unsupported control ' + name);
    return factory(context);
  }

  function button(text, label) {
    const el = document.createElement('button');
    el.type = 'button';
    el.textContent = text;
    if (label) el.setAttribute('aria-label', label);
    return el;
  }

  function inputField({field, id, name, host}, input = document.createElement('input')) {
    const label = document.createElement('label');
    label.htmlFor = input.id = id;
    label.textContent = field.label;
    input.name = name;
    input.required = true;
    host.append(label, input);
    return input;
  }

  function stepper(input, label) {
    const wrap = document.createElement('div');
    wrap.className = 'numeric-stepper';
    const less = button('−', 'Decrease ' + label);
    const more = button('+', 'Increase ' + label);
    input.replaceWith(wrap);
    wrap.append(less, input, more);
    function sync() {
      const empty = input.min !== '' && input.max !== '' && Number(input.max) < Number(input.min);
      less.disabled = input.disabled || empty || (input.min !== '' && input.valueAsNumber <= Number(input.min));
      more.disabled = input.disabled || empty || (input.max !== '' && input.valueAsNumber >= Number(input.max));
    }
    for (const control of [less, more]) {
      control.addEventListener('click', () => {
        if (control === more) input.stepUp();
        else input.stepDown();
        input.dispatchEvent(new Event('input', {bubbles: true}));
        input.dispatchEvent(new Event('change', {bubbles: true}));
      });
    }
    input.addEventListener('input', sync);
    sync();
    return sync;
  }

  // Only the open picker builds a result list, including on very wide tables.
  function openPicker(trigger, select, title, pageAction = false) {
    const panel = document.createElement('div');
    panel.className = 'control-picker';
    panel.popover = 'auto';
    panel.setAttribute('role', 'dialog');
    panel.setAttribute('aria-label', title);
    const search = document.createElement('input');
    search.type = 'search';
    search.placeholder = 'Search ' + title.toLowerCase();
    search.setAttribute('aria-label', search.placeholder);
    const list = document.createElement('div');
    list.className = 'picker-results';
    panel.append(search, list);
    search.hidden = select.options.length < minSearchChoices && !select.querySelector('optgroup');
    // A modal dialog makes everything outside it inert, so a list opened from a dialog sits inside that dialog.
    (trigger.closest('dialog[open]') || document.body).append(panel);
    const rect = trigger.getBoundingClientRect();
    if (pageAction) {
      panel.classList.add('page-picker');
      const caption = document.createElement('strong');
      caption.textContent = title;
      panel.prepend(caption);
      search.placeholder = 'Search pages';
    } else panel.style.width = rect.width + 'px';
    const below = innerHeight - rect.bottom;
    const above = rect.top;
    panel.style.left = rect.left + 'px';
    if (below >= above) panel.style.top = rect.bottom + 'px';
    else panel.style.bottom = (innerHeight - rect.top) + 'px';
    panel.style.maxHeight = Math.max(below, above) + 'px';
    // Grouped lists cascade. An optgroup names its place in the menu by data-path (a JSON array) or
    // by its label; each part is one nested level. Searching flattens the tree.
    const cascading = !pageAction && !!select.querySelector('optgroup');
    const tree = {children: new Map(), options: []};
    if (cascading) {
      for (const group of select.querySelectorAll('optgroup')) {
        const path = group.dataset.path ? JSON.parse(group.dataset.path) : [group.label];
        let node = tree;
        for (const part of path) {
          if (!node.children.has(part)) node.children.set(part, {name: part, children: new Map(), options: []});
          node = node.children.get(part);
        }
        node.options.push(...group.children);
      }
    }
    const flyouts = [];
    function closeFlyouts(depth = 0) {
      while (flyouts.length > depth) flyouts.pop().element.remove();
    }
    function cascadeItems(node, container, depth) {
      for (const child of node.children.values()) {
        const row = button(child.name);
        row.className = 'cascade-row';
        row.setAttribute('aria-haspopup', 'true');
        row.setAttribute('aria-expanded', 'false');
        row.dataset.depth = depth;
        row.cascade = child;
        container.append(row);
      }
      for (const option of node.options) {
        const item = button(option.text);
        item.dataset.value = option.value;
        if (option.selected) item.setAttribute('aria-current', 'true');
        container.append(item);
      }
    }
    function openFlyout(row, focus = false) {
      const depth = Number(row.dataset.depth);
      closeFlyouts(depth);
      for (const other of row.parentElement.querySelectorAll('[aria-expanded]')) other.setAttribute('aria-expanded', String(other === row));
      const host = depth ? flyouts[depth - 1].element : panel;
      const element = document.createElement('div');
      element.className = 'picker-flyout';
      element.setAttribute('role', 'group');
      element.setAttribute('aria-label', row.cascade.name);
      cascadeItems(row.cascade, element, depth + 1);
      host.append(element);
      flyouts.push({element, row});
      const box = host.getBoundingClientRect();
      const width = element.getBoundingClientRect().width;
      if (innerWidth - box.right >= width) element.style.left = '100%';
      else if (box.left >= width) element.style.right = '100%';
      else element.style.right = '.45rem';
      const rowTop = row.getBoundingClientRect().top - box.top;
      const spill = innerHeight - box.top - rowTop - element.getBoundingClientRect().height;
      element.style.top = (rowTop + Math.min(0, spill)) + 'px';
      if (focus) element.querySelector('button')?.focus();
    }
    function render() {
      const query = search.value.trim().toLowerCase();
      closeFlyouts();
      if (cascading && !query) {
        const rows = document.createDocumentFragment();
        cascadeItems(tree, rows, 0);
        list.replaceChildren(rows);
        list.scrollTop = 0;
        return;
      }
      const items = document.createDocumentFragment();
      let lastGroup;
      for (const option of select.options) {
        const group = option.parentElement.label || '';
        if (option.disabled || option.hidden || !(group + ' ' + option.text).toLowerCase().includes(query)) continue;
        if (group && group !== lastGroup) {
          const heading = document.createElement('strong');
          heading.textContent = group;
          items.append(heading);
        }
        lastGroup = group;
        const item = button(option.text);
        item.dataset.value = option.value;
        item.setAttribute('role', 'option');
        item.setAttribute('aria-selected', String(option.selected));
        if (option.selected) item.setAttribute('aria-current', 'true');
        items.append(item);
      }
      if (!items.childElementCount) items.append('No matches');
      list.replaceChildren(items);
      list.scrollTop = 0;
    }
    function choose(item) {
      if (!item || item.dataset.value === undefined) return;
      select.value = item.dataset.value;
      panel.hidePopover();
      select.dispatchEvent(new Event('change', {bubbles: true}));
      trigger.focus({preventScroll: true});
    }
    panel.addEventListener('click', event => {
      const item = event.target.closest('button');
      if (item?.cascade) return openFlyout(item);
      if (item?.dataset.value !== undefined) choose(item);
    });
    panel.addEventListener('mouseover', event => {
      const row = event.target.closest('.cascade-row');
      if (row && row.getAttribute('aria-expanded') !== 'true') openFlyout(row);
    });
    search.addEventListener('input', render);
    panel.addEventListener('keydown', event => {
      const level = event.target.closest?.('.picker-flyout');
      const scope = level || list;
      const items = [...scope.children].filter(item => item.matches('button'));
      if (event.key === 'Enter' && event.target === search) {
        event.preventDefault();
        choose([...list.querySelectorAll('button')].find(item => item.dataset.value !== undefined));
      }
      if (event.key === 'ArrowRight' && event.target.cascade) {
        event.preventDefault();
        openFlyout(event.target, true);
      }
      if (event.key === 'ArrowLeft' && level) {
        event.preventDefault();
        const depth = flyouts.findIndex(entry => entry.element === level);
        const row = flyouts[depth].row;
        closeFlyouts(depth + 1);
        closeFlyouts(depth);
        row.focus();
        return;
      }
      if (event.key !== 'ArrowDown' && event.key !== 'ArrowUp') return;
      event.preventDefault();
      const next = items.indexOf(event.target) + (event.key === 'ArrowDown' ? 1 : -1);
      (next < 0 ? (level ? flyouts.find(entry => entry.element === level).row : search) : items[next])?.focus();
    });
    const close = () => panel.hidePopover();
    const scroll = trigger.closest('.inspector-scroll');
    scroll?.addEventListener('scroll', close);
    window.addEventListener('resize', close);
    panel.addEventListener('toggle', () => {
      if (panel.matches(':popover-open')) return;
      scroll?.removeEventListener('scroll', close);
      window.removeEventListener('resize', close);
      trigger.setAttribute('aria-expanded', 'false');
      panel.remove();
    });
    list.setAttribute('role', cascading ? 'menu' : 'listbox');
    render();
    panel.showPopover({source: trigger});
    if (pageAction) panel.style.left = Math.max(0, Math.min(rect.left, innerWidth - panel.offsetWidth)) + 'px';
    trigger.setAttribute('aria-expanded', 'true');
    (search.hidden ? list.querySelector('[aria-current]') || list.querySelector('button') : search)?.focus({preventScroll: true});
    list.querySelector('[aria-current]')?.scrollIntoView({block: 'nearest'});
  }

  // Keep the native select as the single source of the submitted value. Its control is a button that opens the
  // list, or, when `segments` is allowed and the choices are few, every choice side by side. The control is chosen
  // again whenever the options change.
  const pickers = new WeakMap();
  function picker(select, title, pill = false, segments = false) {
    if (pickers.has(select)) return pickers.get(select);
    title ||= select.labels[0]?.textContent || select.getAttribute('aria-label') || select.id;
    const trigger = button('');
    trigger.id = select.id + '-trigger';
    trigger.className = 'picker-trigger';
    trigger.setAttribute('aria-haspopup', 'listbox');
    if (select.hasAttribute('aria-describedby'))
      trigger.setAttribute('aria-describedby', select.getAttribute('aria-describedby'));
    trigger.setAttribute('aria-expanded', 'false');
    // The labels now point at the button; the list keeps answering with the labels it had.
    const labels = [...select.labels];
    for (const label of labels) label.htmlFor = trigger.id;
    Object.defineProperty(select, 'labels', {configurable: true, get: () => labels});
    const value = document.createElement('span');
    trigger.append(value);
    if (pill) create('FieldPill', {element: value, read: () => select.value});
    const group = document.createElement('fieldset');
    group.className = 'choice-segments';
    group.setAttribute('role', 'radiogroup');
    group.setAttribute('aria-label', title);
    let hiddenByCode = select.hidden, shown = '';
    const fewChoices = () => segments && select.options.length > 1 && select.options.length <= maxSegmentChoices &&
                             !select.querySelector('optgroup');
    function sync() {
      const few = fewChoices();
      const signature = few ? [...select.options].map(option => option.value + '\x1f' + option.text).join('\x1e') : '';
      if (signature !== shown) {
        shown = signature;
        group.replaceChildren(...[...select.options].filter(() => few).map(option => {
          const label = document.createElement('label');
          const radio = document.createElement('input');
          radio.type = 'radio';
          radio.name = select.id;
          radio.value = option.value;
          radio.setAttribute('aria-label', option.text);
          label.title = option.text;
          label.append(radio, option.text);
          return label;
        }));
      }
      for (const radio of group.querySelectorAll('input')) {
        radio.checked = radio.value === select.value;
        radio.disabled = select.disabled;
      }
      value.textContent = select.selectedOptions[0]?.text || (select.options.length ? 'Choose a field' : 'No options');
      if (pill) value.classList.toggle('field-pill', !!select.value);
      trigger.disabled = select.disabled || !select.options.length;
      trigger.setAttribute('aria-label', title + ', ' + value.textContent);
      trigger.hidden = hiddenByCode || few;
      group.hidden = hiddenByCode || !few;
    }
    group.addEventListener('change', event => {
      select.value = event.target.value;
      select.dispatchEvent(new Event('change', {bubbles: true}));
    });
    // Showing or hiding the list now shows or hides its control; the list itself stays out of sight for good.
    select.setAttribute('hidden', '');
    Object.defineProperty(select, 'hidden', {configurable: true, get: () => hiddenByCode,
                                             set(hide) { hiddenByCode = !!hide; sync(); }});
    select.after(trigger, group);
    select.addEventListener('change', sync);
    // Code that sets the choice or the options directly must show on the control too.
    for (const property of ['value', 'selectedIndex', 'disabled']) {
      const native = Object.getOwnPropertyDescriptor(HTMLSelectElement.prototype, property);
      Object.defineProperty(select, property, {configurable: true, get() { return native.get.call(this); },
                                               set(next) { native.set.call(this, next); sync(); }});
    }
    new MutationObserver(sync).observe(select, {childList: true, subtree: true, attributes: true, attributeFilter: ['disabled']});
    trigger.addEventListener('click', () => openPicker(trigger, select, title));
    const control = {input: select, trigger, sync};
    pickers.set(select, control);
    sync();
    return control;
  }

  // A text field starts with the value it had, or the default the schema gives it (a separator that is a space).
  register('TextInput', context => {
    const input = inputField(context);
    if (typeof context.previous === 'string') input.value = context.previous;
    return {input};
  }, ['name', 'literal']);
  // Several lines of text: a statement's lines, one on each row.
  register('TextBox', context => {
    const input = inputField(context, document.createElement('textarea'));
    input.rows = 6;
    input.spellcheck = false;
    return {input};
  });
  // A picture or an animated image: its bytes are read in the browser and kept in the setting as a data address, so the picture
  // travels with the project. The engine checks that the bytes are a picture of a kind it can show, and how large they may be.
  register('PictureFile', context => {
    const input = inputField(context);
    input.type = 'text';
    input.required = false;
    input.readOnly = true;
    input.hidden = true;
    if (typeof context.previous === 'string') input.value = context.previous;
    const file = document.createElement('input');
    file.type = 'file';
    file.accept = 'image/png,image/gif,image/jpeg,image/webp';
    file.id = input.id + '-file';
    file.setAttribute('aria-label', context.field.label);
    const chosen = document.createElement('span');
    chosen.className = 'picture-name';
    const show = () => { chosen.textContent = input.value ? 'A picture is set' : 'No picture chosen'; };
    file.addEventListener('change', () => {
      const [picked] = file.files;
      if (!picked) return;
      const reader = new FileReader();
      reader.addEventListener('load', () => {
        input.value = String(reader.result);
        chosen.textContent = picked.name;
        input.dispatchEvent(new Event('input', {bubbles: true}));
        input.dispatchEvent(new Event('change', {bubbles: true}));
      });
      reader.readAsDataURL(picked);
    });
    input.addEventListener('input', show);
    input.after(file, chosen);
    show();
    return {input, sync: show};
  });
  register('NumberInput', context => {
    const input = inputField(context);
    input.type = 'number';
    input.step = 'any';
    return {input};
  }, ['number']);
  register('Slider', context => {
    const {field, host} = context;
    const input = inputField(context);
    input.type = 'range';
    input.min = field.min;
    input.max = field.max;
    input.value = field.initial;
    const value = document.createElement('output');
    value.htmlFor = input.id;
    host.classList.add('slider-row');
    host.append(value);
    const sync = () => { value.value = input.value; };
    input.addEventListener('input', sync);
    sync();
    return {input, sync};
  });
  register('NumericStepper', context => {
    const input = context.input || inputField(context);
    input.type = 'number';
    input.min = context.field.min;
    input.max = context.field.max;
    if (!input.value) input.value = input.min;
    return {input, sync: stepper(input, context.field.label)};
  }, ['positive']);
  register('Dropdown', context => {
    const input = inputField(context, document.createElement('select'));
    for (const value of context.field.choices)
      input.add(new Option(titleCase(value), value));
    // A choice parameter of the project can pick the value, so one switch moves several plots.
    input.dataset.parameterChoice = '';
    // What the plot saved is kept, so a parameter that arrives later still shows as the choice.
    input.dataset.wanted = String(context.previous ?? '');
    input.addEventListener('change', () => { input.dataset.wanted = input.value; });
    followParameters(input);
    if (context.field.choices.includes(context.previous) || String(context.previous).startsWith('@')) input.value = context.previous;
    return {input};
  }, ['choice']);
  register('SegmentedControl', ({field, name, host, previous}) => {
    const group = document.createElement('fieldset');
    group.className = 'choice-segments';
    const legend = document.createElement('legend');
    legend.textContent = field.label;
    group.append(legend);
    const selected = field.choices.includes(previous) ? previous : field.choices[0];
    group.classList.toggle('operators', field.role === 'arithmetic');
    for (const choice of field.choices) {
      const label = document.createElement('label');
      const radio = document.createElement('input');
      radio.type = 'radio';
      radio.name = name;
      radio.value = choice;
      radio.checked = choice === selected;
      const text = field.labels?.[choice] || titleCase(choice);
      label.title = text;
      radio.setAttribute('aria-label', text);
      label.append(radio, field.role === 'arithmetic' ? operators.get(choice) ?? text : text);
      group.append(label);
    }
    host.append(group);
    return {input: group};
  });
  // A settings row of a few short choices as buttons side by side: one tap, every choice in view. It keeps its value in a hidden input,
  // so the settings form reads, sets and shows it as it does a dropdown.
  register('Segmented', ({host, field, name, id}) => {
    const group = document.createElement('fieldset');
    group.className = 'choice-segments';
    const legend = document.createElement('legend');
    legend.textContent = field.label;
    group.append(legend);
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    input.name = name;
    input.value = field.initial;
    const radios = field.choices.map(choice => {
      const label = document.createElement('label');
      const radio = document.createElement('input');
      radio.type = 'radio';
      radio.name = (id || name) + '-choice';
      radio.value = choice;
      radio.setAttribute('aria-label', titleCase(choice));
      radio.addEventListener('change', () => { input.value = choice; input.dispatchEvent(new Event('change', {bubbles: true})); });
      label.title = titleCase(choice);
      label.append(radio, titleCase(choice));
      group.append(label);
      return radio;
    });
    const sync = () => { for (const radio of radios) radio.checked = radio.value === input.value; };
    sync();
    host.append(group, input);
    return {input, sync, read: () => input.value, set(value) { input.value = field.choices.includes(value) ? value : field.initial; sync(); }};
  });
  // For a pair of choices the first value is the on state and the default.
  // Always submit the original engine value, even when the switch is off.
  register('Toggle', ({host, field, id, name, previous}) => {
    const [on, off] = field.choices?.length ? field.choices : ['true', 'false'];
    const label = document.createElement('label');
    label.className = 'switch-row';
    label.textContent = field.label;
    const input = document.createElement('input');
    input.id = id;
    input.type = 'checkbox';
    input.setAttribute('role', 'switch');
    const submitted = document.createElement('input');
    submitted.type = 'hidden';
    submitted.name = name;
    const initial = previous ?? field.default;
    input.checked = initial === undefined ? field.type === 'choice' : String(initial) === on;
    const sync = () => { submitted.value = input.checked ? on : off; };
    input.addEventListener('change', sync);
    sync();
    label.append(input);
    host.append(label, submitted);
    return {input, sync, read: () => submitted.value, set(value) {
      input.checked = String(value) === on;
      sync();
    }};
  }, ['boolean']);
  register('SearchableDropdown', context => {
    const input = context.input || create('Dropdown', context).input;
    return picker(input, context.title || context.field?.label);
  });
  register('ColumnPicker', context => {
    const select = inputField(context, document.createElement('select'));
    return picker(select, context.field.label, context.pill);
  }, ['column', 'numeric', 'text', 'timecolumn']);
  register('FieldPill', ({element, read}) => {
    element.classList.add('field-pill');
    makeDraggable(element, read);
    return element;
  });
  function makeDraggable(element, read) {
    element.draggable = true;
    element.addEventListener('dragstart', event => {
      event.dataTransfer.effectAllowed = 'copy';
      event.dataTransfer.setData(columnTransfer, read());
    });
  }
  register('DropZone', context => {
    const control = create('ColumnPicker', {...context, pill: true});
    const {input, trigger} = control;
    const row = document.createElement('div');
    row.className = 'zone-row';
    const clear = button('×', 'Clear ' + context.field.label);
    trigger.replaceWith(row);
    row.append(trigger, clear);
    clear.addEventListener('click', () => {
      input.selectedIndex = -1;
      input.dispatchEvent(new Event('change', {bubbles: true}));
      trigger.focus();
    });
    const sync = control.sync;
    control.sync = () => {
      sync();
      clear.hidden = !input.value;
    };
    trigger.classList.add('field-zone');
    trigger.title = 'Drag a column here or click to choose';
    trigger.addEventListener('dragover', event => {
      if (!event.dataTransfer.types.includes(columnTransfer)) return;
      event.preventDefault();
      trigger.classList.add('drag-over');
    });
    trigger.addEventListener('dragleave', () => trigger.classList.remove('drag-over'));
    trigger.addEventListener('drop', event => {
      event.preventDefault();
      trigger.classList.remove('drag-over');
      const value = event.dataTransfer.getData(columnTransfer);
      if (![...input.options].some(option => option.value === value)) {
        context.report('Choose an available ' + context.field.label.toLowerCase() + ' column.');
        return;
      }
      input.value = value;
      input.dispatchEvent(new Event('change', {bubbles: true}));
    });
    return control;
  });
  function quoted(value) {
    return '"' + value.replaceAll('\\', '\\\\').replaceAll('"', '\\"')
      .replaceAll('\n', '\\n').replaceAll('\t', '\\t') + '"';
  }
  function reference(column) {
    return '[' + (/^[a-zA-Z_]\w*(\.[a-zA-Z_]\w*)*$/.test(column) ? column : quoted(column)) + ']';   // table.column of a linked table stays bare
  }

  // The relative sizes of a page's columns or rows as stored: a list of n positive numbers, or null while they stay equal.
  function trackShares(text, n) {
    const list = String(text || '').split(',').map(Number);
    return list.length === n && list.every(value => value > 0) ? list : null;
  }

  // The heights of a page's rows as stored, in rem: a list of n numbers where 0 is a row that fits its content, or null while none is set.
  function rowHeights(text, n) {
    const list = String(text || '').split(',').map(Number);
    return list.length === n && list.every(value => value >= 0) && list.some(value => value > 0) ? list : null;
  }
  const rowTrack = height => height > 0 ? height + 'rem' : 'auto';

  // Which cells of a grid of columns x rows are one: each block {position, across, down} (position counted from 0, row by row) covers
  // a rectangle of cells, every other cell stands alone. edges(axis, i) says, for each track across the boundary after track i of
  // 'columns' or 'rows', whether that stretch of the boundary is a real edge between two cells (true) or runs through a block (false).
  function blockEdges(columns, rows, blocks) {
    const owner = Array.from({length: columns * rows}, (_, cell) => cell);
    for (const {position, across, down} of blocks)
      for (let y = 0; y < down; ++y) for (let x = 0; x < across; ++x)
        if (position + y * columns + x < columns * rows && (position % columns) + x < columns) owner[position + y * columns + x] = position;
    return (axis, i) => axis === 'columns'
      ? Array.from({length: rows}, (_, row) => owner[row * columns + i] !== owner[row * columns + i + 1])
      : Array.from({length: columns}, (_, column) => owner[i * columns + column] !== owner[(i + 1) * columns + column]);
  }

  // Drag handles on the boundaries between the columns or the rows of a grid, drawn over the grid itself, only along the stretches
  // that are real edges between cells: pull one to give a track more room and its neighbour less; arrows move a focused handle, a
  // double click makes the tracks equal again. While the pointer moves the grid shows the new sizes; commit(list) gets the sizes
  // the grid really took (a track never gets smaller than its content) once the pointer lets go, or null to start again.
  // Columns, and rows that share a height, trade room with their neighbour and commit shares (null: equal). Rows given `current`
  // (their heights in rem, 0 for a row that fits its content) trade height with their neighbour in the same way, so the grid keeps
  // its height; every row then keeps the height it has, and commit gets the list of heights (null: every row fits its content).
  // edges(axis, i) is as blockEdges gives it.
  function trackDividers(grid, {axis, count, commit, edges, current}) {
    if (count < 2) return;
    const columns = axis === 'columns';
    const heights = !columns && !!current;
    const rem = () => parseFloat(getComputedStyle(document.documentElement).fontSize);
    const own = columns ? 'gridTemplateColumns' : 'gridTemplateRows', cross = columns ? 'gridTemplateRows' : 'gridTemplateColumns';
    const along = columns ? 'left' : 'top', acrossSide = columns ? 'top' : 'left', across = columns ? 'height' : 'width';
    const crossGap = columns ? 'rowGap' : 'columnGap', ownGap = columns ? 'columnGap' : 'rowGap';
    const parts = [];   // {handle, boundary, from, to}: a piece of the boundary after track `boundary`, over cross tracks from..to
    const sizes = name => getComputedStyle(grid)[name].split(' ').map(parseFloat);
    const gap = name => parseFloat(getComputedStyle(grid)[name]) || 0;
    const template = list => list.map(w => columns ? 'minmax(0,' + w + 'fr)' : 'minmax(auto,' + w + 'fr)').join(' ');
    const shares = px => { const total = px.reduce((a, b) => a + b, 0); return px.map(size => Math.round(size / total * count * 100) / 100); };
    const show = list => { grid.style[own] = template(list); place(); };
    function place() {
      const px = sizes(own), tracks = sizes(cross), between = gap(ownGap), over = gap(crossGap);
      if (px.length !== count) return;
      const edge = [];
      let at = 0;
      px.forEach((size, i) => { at += size; edge.push(at + between / 2); at += between; });
      const start = [];
      at = 0;
      tracks.forEach(size => { start.push(at); at += size + over; });
      for (const {handle, boundary, from, to} of parts) {
        handle.style[along] = edge[boundary] + 'px';
        handle.style[acrossSide] = start[from] + 'px';
        handle.style[across] = (start[to] + tracks[to] - start[from]) + 'px';
      }
    }
    // Move the boundary after track i by `by` pixels, keeping each of the two tracks a quarter of an even share at least.
    function moved(px, i, by) {
      const total = px.reduce((a, b) => a + b, 0), least = total / count / 4;
      const shift = Math.max(least - px[i], Math.min(px[i + 1] - least, by));
      const next = px.slice();
      next[i] += shift;
      next[i + 1] -= shift;
      return next;
    }
    // Show the new sizes, then read what the grid took: a track cannot be smaller than what it holds.
    function settle(px, i, by) {
      if (heights) {
        grid.style.gridTemplateRows = moved(px, i, by).map(size => size + 'px').join(' ');
        place();
        const taken = sizes(own);
        return {list: taken.map(size => Math.round(size / rem() * 10) / 10), shift: taken[i] - px[i]};
      }
      show(shares(moved(px, i, by)));
      const taken = sizes(own);
      return {list: shares(taken), shift: taken[i] - px[i]};
    }
    const restore = px => { if (heights) { grid.style.gridTemplateRows = current().map(rowTrack).join(' '); place(); } else show(shares(px)); };
    function attach(handle, i) {
      handle.type = 'button';
      handle.className = 'track-divider ' + (columns ? 'across' : 'down');
      handle.setAttribute('role', 'separator');
      handle.setAttribute('aria-orientation', columns ? 'vertical' : 'horizontal');
      handle.setAttribute('aria-label', 'Resize ' + axis + ' ' + (i + 1) + ' and ' + (i + 2));
      handle.title = heights ? 'Drag to set the row height; double-click to fit every row to its content' : 'Drag to resize; double-click for equal sizes';
      handle.onpointerdown = start => {
        if (start.button !== 0 || !start.isPrimary) return;
        start.preventDefault();
        start.stopPropagation();
        handle.setPointerCapture(start.pointerId);
        const px = sizes(own), origin = columns ? start.clientX : start.clientY;
        let result = {shift: 0};
        for (const {handle: piece, boundary} of parts) if (boundary === i) piece.classList.add('dragging');
        handle.onpointermove = event => { result = settle(px, i, (columns ? event.clientX : event.clientY) - origin); };
        handle.onpointerup = () => {
          handle.onpointermove = handle.onpointerup = null;
          for (const {handle: piece} of parts) piece.classList.remove('dragging');
          if (Math.abs(result.shift) > 0.5) commit(result.list);
          else restore(px);
        };
      };
      handle.onclick = event => event.stopPropagation();
      handle.ondblclick = () => commit(null);
      handle.onkeydown = event => {
        const keys = columns ? ['ArrowLeft', 'ArrowRight'] : ['ArrowUp', 'ArrowDown'];
        if (!keys.includes(event.key)) return;
        event.preventDefault();
        event.stopPropagation();
        const px = sizes(own), step = heights ? 2 * rem() : px.reduce((a, b) => a + b, 0) * 0.05;
        const {list, shift} = settle(px, i, event.key === keys[0] ? -step : step);
        if (Math.abs(shift) > 0.5) commit(list);
        else restore(px);
      };
    }
    for (let i = 0; i < count - 1; ++i) {
      const real = edges(axis, i);
      for (let from = 0; from < real.length; ++from) {
        if (!real[from]) continue;
        let to = from;
        while (to + 1 < real.length && real[to + 1]) ++to;
        const handle = document.createElement('button');
        attach(handle, i);
        parts.push({handle, boundary: i, from, to});
        from = to;
      }
    }
    grid.append(...parts.map(({handle}) => handle));
    new ResizeObserver(place).observe(grid);
  }

  // The one resize policy of every grid, the page's and each card's: columns and rows both get drag handles, along the stretches that are
  // real edges between cells (a merged block hides the boundary inside it), and a drag trades size between the two tracks beside the
  // boundary. A stretch below or above a block is dragged on its own handle and moves the same track, so the block stretches or shrinks
  // with it. `columns` and `rows` say how many tracks there are, `blocks` the merged cells, and `commit(axis, list)` is the one place a
  // grid stores new sizes; rows may give `heights`, their sizes now in rem, when they are fixed heights rather than shares.
  function gridDividers(node, {columns, rows, blocks, commit, heights}) {
    const edges = blockEdges(columns, rows, blocks);
    const send = axis => list => commit(axis, list ? list.join(',') : '');
    trackDividers(node, {axis: 'columns', count: columns, edges, commit: send('columns')});
    trackDividers(node, {axis: 'rows', count: rows, edges, commit: send('rows'), current: heights});
  }

  // The tools of a card: a frame that takes one cell of the page and has a grid of its own. The same picker makes a card and reshapes one.
  // Returns the parts as entries of a cascading menu; the plot that is selected decides which of them apply.
  function cardEntries(page, grid, run, close) {
      const cardPicker = (heading, current, pick, limit) => {
        const section = document.createElement('div');
        section.className = 'layout-cards';
        const name = document.createElement('strong');
        const across = limit ? limit.columns : Math.ceil(Math.sqrt(grid.cardCells)), down = limit ? limit.rows : Math.ceil(grid.cardCells / across);
        const cells = document.createElement('div');
        cells.className = 'layout-preview';
        cells.style.setProperty('--across', across);
        const show = (x, y) => {
          name.textContent = heading + (x && y ? ' · ' + x + ' × ' + y : '');
          for (const cell of cells.children) cell.classList.toggle('picked', cell.dataset.column <= x && cell.dataset.row <= y);
        };
        for (let y = 1; y <= down; ++y) for (let x = 1; x <= across; ++x) {
          const cell = button('', x + ' columns by ' + y + ' rows');
          cell.dataset.column = x;
          cell.dataset.row = y;
          cell.disabled = (!limit && x * y > grid.cardCells) || !!page.locked;
          cell.onpointerenter = cell.onfocus = () => show(x, y);
          cell.onclick = () => { close(); pick(x, y); };
          cells.append(cell);
        }
        cells.onpointerleave = () => show(current?.columns, current?.rows);
        show(current?.columns, current?.rows);
        section.append(name, cells);
        return section;
      };
      const chosenCard = (page.cards || []).find(({name}) => name === page.visuals[Number(page.selected)]?.card);
      const cards = document.createElement('div');
      cards.className = 'layout-card-tools';
      cards.append(cardPicker('New card', undefined, (columns, rows) => run('addCard', {columns, rows})));
      if (chosenCard) {
        cards.append(cardPicker('Reshape ' + chosenCard.name, chosenCard,
          (columns, rows) => run('resizeCard', {name: chosenCard.name, columns, rows})));
        const inside = page.visuals[Number(page.selected)];
        cards.append(cardPicker('Cover of this plot', {columns: Number(inside.across || 1), rows: Number(inside.down || 1)},
          (columns, rows) => run('spanVisual', {visual: Number(page.selected), width: columns, height: rows}),
          {columns: Number(chosenCard.columns), rows: Number(chosenCard.rows)}));
        const heights = document.createElement('label');
        heights.className = 'layout-heights';
        heights.textContent = 'Row heights of ' + chosenCard.name;
        const typed = document.createElement('input');
        typed.type = 'text';
        typed.placeholder = Array(Number(chosenCard.rows)).fill('1').join(',');
        typed.value = chosenCard.heights || '';
        typed.title = 'One number for each row, relative to the others: 1,3,3 makes the first row a third as tall as the others. Empty makes them equal.';
        typed.disabled = !!page.locked;
        typed.onkeydown = event => { if (event.key === 'Enter') { event.preventDefault(); close(); run('heightCard', {name: chosenCard.name, heights: typed.value.trim()}); } };
        heights.append(typed);
        cards.append(heights);
        const space = document.createElement('label');
        space.className = 'layout-heights';
        space.textContent = 'Padding and gap of ' + chosenCard.name + ' (rem)';
        const room = document.createElement('input');
        room.type = 'text';
        room.placeholder = '0.5,0.5';
        room.value = chosenCard.space || '';
        room.title = 'Two numbers: the margin between the card\'s edge and its cells, then between its cells. Empty restores the defaults.';
        room.disabled = !!page.locked;
        room.onkeydown = event => { if (event.key === 'Enter') { event.preventDefault(); close(); run('spaceCard', {name: chosenCard.name, heights: room.value.trim()}); } };
        space.append(room);
        cards.append(space);
        const remove = button('Free the plots of ' + chosenCard.name);
        remove.title = 'Show the plots of this card on their own again';
        remove.onclick = () => { close(); run('removeCard', {name: chosenCard.name}); };
        cards.append(remove);
      }
    return [...cards.children].map(part => ({
      label: (part.querySelector('strong')?.textContent || part.textContent || 'Card').split(' · ')[0].trim(),
      content: part
    }));
  }

  // A list of entries that each open a further menu beside them, level with the entry. An entry is
  // {label, content}: content is a node to show, or a list of entries that opens another menu the same way,
  // so menus nest as deep as they are given. The host must sit inside a positioned element.
  register('CascadeMenu', ({host, entries}) => {
    function menu(label, content) {
      const box = document.createElement('div');
      box.className = 'cascade-menu';
      box.hidden = true;
      const heading = document.createElement('strong');
      heading.textContent = label;
      const body = document.createElement('div');
      body.className = 'cascade-body';
      box.append(heading, body);
      if (Array.isArray(content)) list(body, content);
      else body.append(content);
      return box;
    }
    function list(into, items) {
      const shown = [];
      for (const {label, content} of items) {
        const opener = document.createElement('button');
        opener.type = 'button';
        opener.className = 'cascade-item';
        opener.textContent = label;
        opener.setAttribute('aria-haspopup', 'true');
        opener.setAttribute('aria-expanded', 'false');
        const arrow = document.createElement('span');
        arrow.textContent = '›';
        arrow.setAttribute('aria-hidden', 'true');
        opener.append(arrow);
        const box = menu(label, content);
        shown.push({opener, box});
        opener.onclick = () => {
          const opening = box.hidden;
          for (const other of shown) { other.box.hidden = true; other.opener.setAttribute('aria-expanded', 'false'); }
          if (!opening) return;
          box.hidden = false;
          opener.setAttribute('aria-expanded', 'true');
          box.style.top = opener.offsetTop + 'px';
        };
        into.append(opener, box);
      }
    }
    list(host, entries);
    return {};
  });

  // The Card button of the View ribbon: make a card, or change the one that is selected.
  register('CardMenu', ({trigger, run}) => {
    let page, grid;
    trigger.addEventListener('click', () => {
      if (!page || page.locked) return;
      const panel = document.createElement('div');
      panel.popover = 'auto';
      panel.className = 'layout-picker';
      panel.setAttribute('role', 'dialog');
      panel.setAttribute('aria-label', 'Card');
      const host = document.createElement('div');
      host.className = 'cascade-host';
      host.style.border = '0';
      host.style.marginTop = '0';
      host.style.paddingTop = '0';
      const close = () => panel.hidePopover();
      // The picker for a new card comes first, as in the layout menu; the rest act on the selected card.
      const [fresh, ...rest] = cardEntries(page, grid, run, close);
      fresh.content.querySelector('strong')?.setAttribute('aria-live', 'polite');
      // Typed columns and rows for a new card, for a size the picker is too small to show.
      const custom = document.createElement('div');
      const sizes = document.createElement('div');
      sizes.className = 'layout-dimensions';
      const field = (label, value) => {
        const cell = document.createElement('div');
        sizes.append(cell);
        const id = 'card-' + label.toLowerCase();
        const control = create('NumericStepper', {host: cell, id, name: id, field: {label, min: 1, max: grid.cardCells}});
        control.input.value = value;
        control.sync();
        return control.input;
      };
      const across = field('Columns', 2), down = field('Rows', 2);
      const footer = document.createElement('div');
      footer.className = 'layout-footer';
      const make = button('Create');
      make.type = 'button';
      const fits = () => {
        const x = across.valueAsNumber, y = down.valueAsNumber;
        make.disabled = !(Number.isInteger(x) && Number.isInteger(y) && x > 0 && y > 0 && x * y <= grid.cardCells);
        make.title = make.disabled ? 'A card holds at most ' + grid.cardCells + ' cells' : '';
      };
      sizes.oninput = sizes.onchange = fits;
      fits();
      make.onclick = () => { close(); run('addCard', {columns: across.valueAsNumber, rows: down.valueAsNumber}); };
      footer.append(make);
      custom.append(sizes, footer);
      const heading = document.createElement('div');
      heading.append(fresh.content);
      const list = document.createElement('div');
      host.append(heading, list);
      create('CascadeMenu', {host: list, entries: [{label: 'Custom', content: custom}, ...rest]});
      panel.append(host);
      document.body.append(panel);
      trigger.setAttribute('aria-expanded', 'true');
      panel.addEventListener('toggle', event => {
        if (event.newState === 'closed') { trigger.setAttribute('aria-expanded', 'false'); panel.remove(); }
      });
      BIUI.showMenu(panel, trigger);
    });
    return {sync(next, layout) { page = next; grid = layout; }};
  });

  // The Container button of the Insert ribbon: a block that holds cards, plots and other containers in a line, side by side or one above the next.
  register('ContainerMenu', ({trigger, run}) => {
    let page, grid;
    trigger.addEventListener('click', () => {
      if (!page || page.locked) return;
      const panel = document.createElement('div');
      panel.popover = 'auto';
      panel.className = 'layout-picker';
      panel.setAttribute('role', 'dialog');
      panel.setAttribute('aria-label', 'Container');
      const close = () => panel.hidePopover();
      const body = document.createElement('div');
      body.className = 'layout-footer';
      const items = create('NumericStepper', {host: body, id: 'container-items', name: 'container-items', field: {label: 'Items', min: 1, max: grid.cardCells}});
      items.input.value = 2;
      items.sync();
      for (const [label, direction, hint] of [['Horizontal', 'horizontal', 'Its items stand side by side'], ['Vertical', 'vertical', 'Its items stand one above the next']]) {
        const make = button(label);
        make.type = 'button';
        make.title = hint;
        make.onclick = () => {
          const count = items.input.valueAsNumber;
          if (!Number.isInteger(count) || count < 1 || count > grid.cardCells) return;
          close();
          run('addContainer', {name: direction, columns: count});
        };
        body.append(make);
      }
      panel.append(body);
      document.body.append(panel);
      trigger.setAttribute('aria-expanded', 'true');
      panel.addEventListener('toggle', event => {
        if (event.newState === 'closed') { trigger.setAttribute('aria-expanded', 'false'); panel.remove(); }
      });
      BIUI.showMenu(panel, trigger);
    });
    return {sync(next, layout) { page = next; grid = layout; }};
  });

  register('LayoutPicker', ({trigger, run}) => {
    let page, grid;
    trigger.addEventListener('click', () => {
      if (!page || page.locked) return;
      const panel = document.createElement('form');
      panel.popover = 'auto';
      panel.className = 'layout-picker';
      panel.setAttribute('role', 'dialog');
      panel.setAttribute('aria-label', 'Page layout');
      const title = document.createElement('strong');
      title.setAttribute('aria-live', 'polite');
      const preview = document.createElement('div');
      preview.className = 'layout-preview';
      preview.style.setProperty('--across', grid.columns);
      const custom = document.createElement('div');
      custom.className = 'layout-dimensions';
      const dimension = (label, value) => {
        const host = document.createElement('div');
        custom.append(host);
        const id = 'layout-' + label.toLowerCase();
        const control = create('NumericStepper', {host, id, name: id, field: {label, min: 1, max: grid.limit}});
        control.input.required = true;
        control.input.value = value;
        control.sync();
        return control.input;
      };
      // A card takes one cell of the page grid however many plots it holds: count the cells taken, as the engine does.
      const count = page.visuals.filter(item => !item.card).length + (page.cards || []).filter(card => !card.parent).length;
      const initialColumns = Number(page.columns) || Math.ceil(Math.sqrt(count || 1));
      const columns = dimension('Columns', initialColumns);
      const rows = dimension('Rows', Number(page.rows) || Math.ceil((count || 1) / initialColumns));
      const flexible = button('Flexible');
      flexible.title = 'Arrange plots with individual sizes';
      flexible.disabled = !Number(page.columns);
      const apply = button('Apply');
      apply.type = 'submit';
      const footer = document.createElement('div');
      footer.className = 'layout-footer';
      footer.append(flexible, apply);
      const valid = (x, y) => Number.isInteger(x) && Number.isInteger(y) && x > 0 && y > 0 &&
        x * y >= count && x * y <= grid.limit;
      function draw(x, y) {
        // Rows × columns, the way a table is named.
        title.textContent = x * y < count ? 'Keep space for ' + count + ' items' : y + ' × ' + x;
        for (const cell of preview.children)
          cell.classList.toggle('picked', cell.dataset.column <= x && cell.dataset.row <= y);
      }
      function customPreview() {
        const x = columns.valueAsNumber, y = rows.valueAsNumber;
        draw(x, y);
        apply.disabled = !valid(x, y);
      }
      function choose(x, y) {
        panel.hidePopover();
        trigger.focus();
        run('layout', {columns: x, rows: y});
      }
      const shownRows = Math.max(8, Math.ceil(grid.limit / grid.columns));
      for (let i = 0; i < grid.columns * shownRows; ++i) {
        const x = i % grid.columns + 1, y = Math.floor(i / grid.columns) + 1;
        const cell = button('', x + ' columns by ' + y + ' rows');
        cell.dataset.column = x;
        cell.dataset.row = y;
        cell.disabled = !valid(x, y);
        if (cell.disabled) cell.title = x * y < count ? 'Too few cells for ' + count + ' plots' : y + ' × ' + x;
        cell.onpointerenter = cell.onfocus = () => draw(x, y);
        cell.onclick = () => choose(x, y);
        cell.onkeydown = event => {
          const jump = {ArrowRight: 1, ArrowLeft: -1, ArrowUp: -grid.columns, ArrowDown: grid.columns}[event.key];
          if (!jump) return;
          event.preventDefault();
          preview.children[i + jump]?.focus();
        };
        preview.append(cell);
      }
      flexible.onclick = () => choose(0, 0);
      panel.onsubmit = event => {
        event.preventDefault();
        if (!apply.disabled) choose(columns.valueAsNumber, rows.valueAsNumber);
      };
      preview.onpointerleave = custom.onfocusin = custom.oninput = customPreview;
      customPreview();
      const gridTools = document.createElement('div');
      gridTools.className = 'layout-card-tools';
      // Merge and split: drag over the cells of the page to select a block, then merge it into what stands in its first cell.
      if (Number(page.columns)) {
        const across = Number(page.columns), down = Number(page.rows);
        const things = [];   // what stands on the grid: plots on their own and cards, each with the cell it starts in and the block it covers
        page.visuals.forEach((item, visual) => { if (!item.card) things.push({cell: Number(item.cell), across: Number(item.mergeAcross || 1), down: Number(item.mergeDown || 1), name: item.settings?.title || item.caption || item.plot, visual}); });
        for (const definition of (page.cards || []).filter(card => !card.parent)) things.push({cell: Number(definition.cell), across: Number(definition.mergeAcross || 1), down: Number(definition.mergeDown || 1), name: definition.name, card: definition.name});
        const holder = (x, y) => things.find(t => { const left = (t.cell - 1) % across, top = Math.floor((t.cell - 1) / across);
          return x >= left && x < left + t.across && y >= top && y < top + t.down; });
        const section = document.createElement('section');
        section.className = 'merge-tools';
        const heading = document.createElement('strong');
        const map = document.createElement('div');
        map.className = 'merge-map';
        map.style.setProperty('--across', across);
        const wide = trackShares(page.weightColumns, across);
        map.style.gridTemplateColumns = (wide || Array(across).fill(1)).map(w => w + 'fr').join(' ');
        map.style.gridTemplateRows = 'repeat(' + down + ', 1fr)';
        const merge = button('Merge'), split = button('Split');
        merge.type = split.type = 'button';
        let anchor, extent, pressing = false;
        const block = () => anchor && extent ? {left: Math.min(anchor.x, extent.x), top: Math.min(anchor.y, extent.y),
          right: Math.max(anchor.x, extent.x), bottom: Math.max(anchor.y, extent.y)} : null;
        const show = () => {
          const b = block();
          for (const cell of map.querySelectorAll('.merge-cell')) {
            const x = Number(cell.dataset.x), y = Number(cell.dataset.y), spanX = Number(cell.dataset.across), spanY = Number(cell.dataset.down);
            cell.classList.toggle('picked', !!b && x + spanX - 1 >= b.left && x <= b.right && y + spanY - 1 >= b.top && y <= b.bottom);
          }
          const first = b && holder(b.left, b.top);
          const many = b && (b.right > b.left || b.bottom > b.top);
          heading.textContent = b ? 'Selected ' + (b.bottom - b.top + 1) + ' × ' + (b.right - b.left + 1) : 'Drag over the cells to join';
          merge.disabled = !many || !first || first.cell !== b.top * across + b.left + 1;
          merge.title = !many ? 'Drag over two or more cells first' : !first || first.cell !== b.top * across + b.left + 1 ? 'Start the selection on the first cell of a plot or card' : 'Make the first cell\'s plot or card cover the selected cells';
          split.disabled = !first || (first.across === 1 && first.down === 1);
          split.title = split.disabled ? 'The selected cell is not merged' : 'Set the merged cell back to one cell';
        };
        const send = (thing, columns, rows) => {
          panel.hidePopover();
          if (thing.card) run('mergeCard', {name: thing.card, columns, rows});
          else run('spanVisual', {visual: thing.visual, width: columns, height: rows});
        };
        merge.onclick = () => { const b = block(), first = holder(b.left, b.top); send(first, b.right - b.left + 1, b.bottom - b.top + 1); };
        split.onclick = () => { const b = block(), first = holder(b.left, b.top); send(first, 1, 1); };
        for (let y = 0; y < down; ++y) for (let x = 0; x < across; ++x) {
          // A merged block is drawn as one cell; the cells it covers are not drawn.
          const own = holder(x, y);
          const cell = button('', 'Cell ' + (y * across + x + 1) + (own && (own.across > 1 || own.down > 1) ? ', merged with its block' : ''));
          cell.className = 'merge-cell' + (own && (own.across > 1 || own.down > 1) ? ' merged' : '');
          if (own && (own.across > 1 || own.down > 1)) cell.style.setProperty('--hue', String((own.cell * 67) % 360));
          cell.type = 'button';
          cell.dataset.x = x;
          cell.dataset.y = y;
          cell.dataset.across = 1;
          cell.dataset.down = 1;
          cell.style.gridColumn = x + 1;
          cell.style.gridRow = y + 1;
          cell.onpointerdown = event => { pressing = true; anchor = extent = event.shiftKey && anchor ? anchor : {x, y}; if (event.shiftKey) extent = {x, y}; show(); event.preventDefault(); };
          cell.onpointerenter = () => { if (pressing) { extent = {x, y}; show(); } };
          // From the keyboard: Enter or Space picks a cell; with Shift held it extends the block from the last cell picked.
          cell.onkeydown = event => {
            if (event.key !== 'Enter' && event.key !== ' ') return;
            event.preventDefault();
            anchor = event.shiftKey && anchor ? anchor : {x, y};
            extent = {x, y};
            show();
          };
          map.append(cell);
        }
        panel.addEventListener('pointerup', () => { pressing = false; });
        const actions = document.createElement('div');
        actions.className = 'merge-actions';
        actions.append(merge, split);
        section.append(heading, map, actions);
        gridTools.prepend(section);
        show();
      }
      // Simple on the surface: the picker, then a short list of items that each open their own part below.
      const merging = gridTools.querySelector('.merge-tools');
      const other = document.createElement('div');
      other.append(custom, footer);
      const items = document.createElement('div');
      items.className = 'cascade-host';
      const main = document.createElement('div');
      main.className = 'layout-main';
      main.append(title, preview, items);
      const entries = [];
      const add = (label, content) => { if (content && !(Array.isArray(content) && !content.length)) entries.push({label, content}); };
      add('Custom', other);
      add('Merge cells', merging);
      create('CascadeMenu', {host: items, entries});
      panel.append(main);
      document.body.append(panel);
      trigger.setAttribute('aria-expanded', 'true');
      panel.addEventListener('toggle', event => {
        if (event.newState === 'closed') {
          trigger.setAttribute('aria-expanded', 'false');
          panel.remove();
        }
      });
      BIUI.showMenu(panel, trigger);
      // Keyboard focus starts on the cell of the layout the page has now, and the title keeps naming that layout.
      (preview.querySelector(`button[data-column="${columns.valueAsNumber}"][data-row="${rows.valueAsNumber}"]:enabled`) || preview.querySelector('button:enabled'))?.focus({preventScroll: true});
      customPreview();
    });
    return {sync(next, layout) {
      page = next;
      grid = layout;
      trigger.title = Number(page.columns) ? 'Layout ' + page.columns + ' × ' + page.rows : 'Flexible layout';
    }};
  });

  // The page owns selection and order. CSS grid places tiles in that order,
  // so a resize never covers another plot or needs absolute screen coordinates.
  register('VisualCanvas', ({host, template, run, select, render, insert, plotTitle, card}) => {
    const urls = [];
    let dragging, selected;
    const directions = new Map([['ArrowLeft', -1], ['ArrowRight', 1], ['ArrowUp', -1], ['ArrowDown', 1]]);
    function dropTarget(tile, target, reorder) {
      tile.addEventListener('dragover', event => {
        if (dragging === undefined || dragging === target) return;
        event.preventDefault();
        tile.classList.add('drop-target');
      });
      tile.addEventListener('dragleave', event => {
        if (!tile.contains(event.relatedTarget)) tile.classList.remove('drop-target');
      });
      tile.addEventListener('drop', event => {
        if (dragging === undefined) return;
        event.preventDefault();
        tile.classList.remove('drop-target');
        reorder(dragging, target);
        dragging = undefined;
      });
    }
    // On a layout of rows and columns, what stands in one cell trades places with what stands in another: a plot, or a whole card.
    const place = (from, to) => {
      const source = host.children[from];
      if (source.dataset.card) run('placeCard', {name: source.dataset.card, cell: to + 1});
      else run('placeVisual', {visual: Number(source.dataset.visual), to: to + 1});
    };
    function arrange(tile, item, visual, count, grid, fixed) {
      const move = tile.querySelector('.plot-move');
      const resize = tile.querySelector('.plot-resize');
      if (fixed && item.card) { move.hidden = resize.hidden = true; return; }   // the card moves, not its plots
      const position = fixed ? Number(item.cell) - 1 : visual;
      move.hidden = count < 2;
      const reorder = (from, to) => {
        if (from === to || to < 0 || to >= count) return;
        if (fixed) run('placeVisual', {visual: Number(tile.dataset.visual), to: to + 1});   // the cell index, not the place among the page's children (a merged cell has fewer)
        else run('moveVisual', {visual: from, to});
      };
      move.addEventListener('keydown', event => {
        if (!directions.has(event.key)) return;
        event.preventDefault();
        const vertical = event.key === 'ArrowUp' || event.key === 'ArrowDown';
        reorder(position, position + directions.get(event.key) * (fixed && vertical ? fixed : 1));
      });
      move.addEventListener('dragstart', event => {
        dragging = position;
        event.dataTransfer.setData('text/plain', tile.getAttribute('aria-label'));
        event.dataTransfer.effectAllowed = 'move';
      });
      move.addEventListener('dragend', () => {
        dragging = undefined;
        for (const target of host.querySelectorAll('.drop-target')) target.classList.remove('drop-target');
      });
      dropTarget(tile, position, reorder);
      if (fixed) { resize.hidden = true; return; }
      const rem = () => parseFloat(getComputedStyle(document.documentElement).fontSize);
      const validWidth = n => n >= grid.minWidth && n <= grid.columns;
      const validHeight = n => n >= grid.minHeight && n <= grid.maxHeight;
      const save = (width, height) => run('resizeVisual', {visual, width, height});
      const reset = () => save(count === 1 ? grid.columns : grid.columns / 2, 0);
      resize.addEventListener('dblclick', reset);
      resize.addEventListener('keydown', event => {
        if (event.key === 'Enter') { event.preventDefault(); reset(); return; }
        if (!directions.has(event.key)) return;
        event.preventDefault();
        const delta = directions.get(event.key);
        if (event.key === 'ArrowLeft' || event.key === 'ArrowRight') {
          const width = Number(item.width) + delta;
          if (validWidth(width)) save(width, item.height);
        } else {
          const height = Math.round(tile.offsetHeight / rem()) + delta;
          if (validHeight(height)) save(item.width, height);
        }
      });
      resize.addEventListener('pointerdown', start => {
        if (start.button !== 0 || !start.isPrimary) return;
        const gap = parseFloat(getComputedStyle(host).columnGap);
        const step = (host.clientWidth + gap) / grid.columns;
        const initialHeight = tile.offsetHeight;
        const initialWidth = Number(item.width);
        let width = initialWidth, height = Number(item.height);
        resize.setPointerCapture(start.pointerId);
        resize.onpointermove = event => {
          const columns = initialWidth + Math.round((event.clientX - start.clientX) / step);
          const rows = Math.round((initialHeight + event.clientY - start.clientY) / rem());
          if (validWidth(columns)) width = columns;
          if (rows === Math.round(initialHeight / rem())) height = Number(item.height);
          else if (validHeight(rows)) height = rows;
          size(tile, width, height);
        };
        resize.onlostpointercapture = () => {
          resize.onpointermove = null;
          size(tile, item.width, item.height);
        };
        resize.onpointerup = () => {
          if (width !== initialWidth || height !== Number(item.height)) save(width, height);
        };
      });
    }
    const built = [];
    // A card is a frame holding a grid of cells: each plot sits in its cell (and may cover several), and each empty cell offers to take one.
    function buildCard(definition, page, grid, pending, pendingCard, fixed) {
      const members = built.filter(({item}) => item.card === definition.name);
      const inside = (page.cards || []).filter(card => card.parent === definition.name);   // the cards that sit in cells of this one
      const group = document.createElement('div');
      group.className = 'plot-card' + (definition.direction ? ' plot-container ' + definition.direction : '');   // a container is a plain block, with no frame of its own
      group.dataset.card = definition.name;
      group.style.setProperty('--cells', definition.columns);
      group.style.setProperty('--rows', definition.rows);
      // Rows of unequal height: each row takes its share of the card's height.
      const weights = String(definition.heights || '').split(',').map(Number);
      if (weights.length === Number(definition.rows) && weights.every(w => w > 0)) group.style.gridTemplateRows = weights.map(w => w + 'fr').join(' ');
      // The room inside the card: padding at its edge and a gap between its cells, in rem.
      const room = String(definition.space || '').split(',').map(Number);
      if (room.length === 2 && room.every(Number.isFinite)) { group.style.padding = room[0] + 'rem'; group.style.gap = room[1] + 'rem'; }
      // Columns of unequal width likewise.
      const widths = String(definition.weights || '').split(',').map(Number);
      if (widths.length === Number(definition.columns) && widths.every(w => w > 0)) group.style.gridTemplateColumns = widths.map(w => 'minmax(0,' + w + 'fr)').join(' ');
      if (!fixed) group.style.gridColumn = 'span ' + (definition.columns > 1 ? grid.columns : Math.max(1, Math.floor(grid.columns / 2)));
      const covered = new Set();
      for (const {item} of members) {
        const first = Number(item.slot) - 1;
        for (let y = 0; y < Number(item.down || 1); ++y) for (let x = 0; x < Number(item.across || 1); ++x)
          covered.add(first + y * definition.columns + x);
      }
      const cells = definition.columns * definition.rows;
      for (let cell = 1; cell <= cells; ++cell) {
        const row = Math.floor((cell - 1) / definition.columns) + 1, column = (cell - 1) % definition.columns + 1;
        const member = members.find(({item}) => Number(item.slot) === cell);
        if (!member && covered.has(cell - 1)) continue;
        const nested = inside.find(card => Number(card.slot) === cell);
        if (nested) {   // a card in this cell: built the same way, whole, inside the cell
          const child = buildCard(nested, page, grid, pending, pendingCard, true);
          child.classList.add('in-card');
          child.style.gridColumn = String(column);
          child.style.gridRow = String(row);
          group.append(child);
          continue;
        }
        let node = member?.tile;
        if (member) {
          node.classList.add('in-card');
          node.style.height = '';
          node.classList.remove('sized');
          node.style.gridColumn = column + ' / span ' + Number(member.item.across || 1);
          node.style.gridRow = row + ' / span ' + Number(member.item.down || 1);
        } else {
          node = button(page.locked ? '' : '+ Add plot', 'Add plot to cell ' + cell + ' of ' + definition.name);
          node.className = 'plot-empty card-cell';
          node.disabled = !!page.locked;
          node.setAttribute('aria-pressed', String(pendingCard === definition.name && cell === pending));
          node.onclick = () => insert(cell, definition.name);
          node.style.gridColumn = String(column);
          node.style.gridRow = String(row);
          // The plot selected on the page, if it stands on its own, can move into this cell instead of a new plot being made.
          const standing = page.visuals[Number(page.selected)];
          if (standing && !standing.card && !page.locked) {
            const take = button('Move selected plot here', 'Move the selected plot into cell ' + cell + ' of ' + definition.name);
            take.className = 'card-take';
            take.onclick = () => run('takePlot', {name: definition.name, cell, visual: Number(page.selected)});
            take.style.gridColumn = String(column);
            take.style.gridRow = String(row);
            group.append(node, take);
            continue;
          }
        }
        group.append(node);
      }
      if (!page.locked) {
        const bar = document.createElement('div');
        bar.className = 'card-bar';
        let level = 0;   // how many containers hold this one: each bar stands one bar-width further left, so none covers another
        for (let up = definition; up?.parent; up = (page.cards || []).find(({name}) => name === up.parent)) ++level;
        bar.style.setProperty('--card-level', String(level));
        if (fixed && !definition.parent) {   // a card inside another moves with it
          const grip = button('⠿', 'Move ' + definition.name + ' to another cell of the layout');
          grip.className = 'card-move';
          grip.draggable = true;
          grip.title = 'Drag to another cell, or use the arrow keys';
          const position = Number(definition.cell) - 1;
          grip.addEventListener('dragstart', event => {
            dragging = position;
            event.dataTransfer.setData('text/plain', definition.name);
            event.dataTransfer.effectAllowed = 'move';
          });
          grip.addEventListener('dragend', () => {
            dragging = undefined;
            for (const target of host.querySelectorAll('.drop-target')) target.classList.remove('drop-target');
          });
          grip.addEventListener('keydown', event => {
            if (!directions.has(event.key)) return;
            event.preventDefault();
            event.stopPropagation();   // the arrow keys move this card only, not the plot handler of a tile around it
            const vertical = event.key === 'ArrowUp' || event.key === 'ArrowDown';
            const to = position + directions.get(event.key) * (vertical ? Number(page.columns) : 1);
            if (to >= 0 && to < Number(page.columns) * Number(page.rows)) run('placeCard', {name: definition.name, cell: to + 1});
          });
          bar.append(grip);
        }
        const remove = button('×', 'Remove ' + definition.name + ' (its plots stay on the page)');
        remove.className = 'card-remove';
        remove.title = 'Remove this card; its plots stay on the page on their own';
        remove.onclick = () => run('removeCard', {name: definition.name});
        bar.append(remove);
        group.append(bar);
      }
      card?.(group, members.length ? members[0].tile : group, members.map(({tile}) => tile));
      if (!page.locked) {
        const blocks = members.map(({item}) => ({position: Number(item.slot) - 1, across: Number(item.across || 1), down: Number(item.down || 1)}));
        gridDividers(group, {columns: Number(definition.columns), rows: Number(definition.rows), blocks,
          commit: (axis, heights) => run(axis === 'columns' ? 'weightCard' : 'heightCard', {name: definition.name, heights})});
      }
      return group;
    }
    // On a flowing page each card sits where its first plot was; on a layout it sits in its own cell.
    function gather(page, grid, pending, pendingCard) {
      for (const definition of (page.cards || []).filter(card => !card.parent)) {
        const first = built.find(({item}) => item.card === definition.name);
        const anchor = first ? first.tile : host.querySelector('[data-visual="' + definition.at + '"]');
        const marker = document.createComment('card');   // holds the place while the plots move into the card
        if (anchor) anchor.before(marker); else host.append(marker);
        marker.replaceWith(buildCard(definition, page, grid, pending, pendingCard, false));
      }
    }
    // A flowing page packs its cards: a row is a small unit, a card spans as many as its height needs, and a later card fills the hole
    // beside a taller one, so no space is left empty. A page of rows and columns keeps the cells it was given.
    function span(tile) {
      const style = getComputedStyle(host), unit = parseFloat(style.gridAutoRows), gap = parseFloat(style.columnGap);
      if (unit > 0 && !host.classList.contains('fixed-layout')) tile.style.gridRowEnd = 'span ' + Math.max(1, Math.ceil((tile.getBoundingClientRect().height + gap) / unit));
    }
    const packer = new ResizeObserver(entries => entries.forEach(entry => span(entry.target)));
    function size(tile, width, height) {
      tile.style.gridColumn = 'span ' + width;
      tile.classList.toggle('sized', !!Number(height));
      tile.style.height = Number(height) ? height + 'rem' : '';
    }
    // ---- A canvas page: containers laid out by their boxes (thousandths of the stage), each holding cards by their boxes (thousandths of the
    // container). The rules of where an item may land are the server's; this draws the boxes, carries an item, and sends the drop or the edge.
    const blinkMs = 4000;   // how long the borders of the containers blink when asked to show them
    let carrying = null, stageIndex = 0, markerNode = null, carryNode = null, previewing = false, lastPoint = null;
    const thousandths = (value, size) => Math.round(value / size * 1000);
    const canvasLeast = 40;   // the smallest side of a box, in thousandths of its frame: the same as the policy the server keeps
    const percent = value => Number(value) / 10 + '%';
    const placeBox = (node, x, y, w, h) => { node.style.left = percent(x); node.style.top = percent(y); node.style.width = percent(w); node.style.height = percent(h); };
    function cancelCarry() {
      carrying = null;
      carryNode?.remove(); markerNode?.remove();
      carryNode = markerNode = null;
      document.removeEventListener('pointermove', carryMove, true);
      document.removeEventListener('keydown', carryKey, true);
      host.classList.remove('carrying');
      for (const node of host.querySelectorAll('.carried')) node.classList.remove('carried');
    }
    function carryKey(event) { if (event.key === 'Escape') cancelCarry(); }
    // The point under the pointer, in thousandths of the stage, or of the container (and which one) when a card is carried.
    function pointOf(event) {
      if (carrying.kind === 'card') {
        const inner = document.elementFromPoint(event.clientX, event.clientY)?.closest('.canvas-panel')?.querySelector('.canvas-inner');
        if (!inner) return null;
        const rect = inner.getBoundingClientRect();
        return {panel: inner.parentElement.dataset.panel, x: thousandths(event.clientX - rect.left, rect.width), y: thousandths(event.clientY - rect.top, rect.height), frame: inner};
      }
      const rect = host.getBoundingClientRect();
      return {panel: '', x: thousandths(event.clientX - rect.left, rect.width), y: thousandths(event.clientY - rect.top, rect.height), frame: host};
    }
    async function carryMove(event) {
      if (carryNode) { carryNode.style.left = event.clientX + 'px'; carryNode.style.top = event.clientY + 'px'; }
      lastPoint = event;
      if (previewing) return;
      previewing = true;
      try {
        while (lastPoint && carrying) {
          const at = lastPoint;
          lastPoint = null;
          const point = pointOf(at);
          markerNode?.remove();
          markerNode = null;
          if (!point) continue;
          const query = new URLSearchParams({index: stageIndex, name: carrying.name || '', x: point.x, y: point.y, panel: point.panel, visual: carrying.visual ?? 0});
          const response = await fetch('/api/canvas/drop?' + query, {headers: {'X-PlussBI-Client': 'editor'}, cache: 'no-store'});
          const landed = carrying ? await response.json() : null;
          if (!carrying) break;
          markerNode = document.createElement('div');
          markerNode.className = 'canvas-marker' + (landed ? '' : ' refused');
          if (landed) placeBox(markerNode, landed.x, landed.y, landed.w, landed.h);
          else placeBox(markerNode, Math.max(0, point.x - 10), Math.max(0, point.y - 10), 20, 20);
          point.frame.append(markerNode);
        }
      } finally { previewing = false; }
    }
    function startCarry(kind, detail, release) {
      cancelCarry();
      carrying = {kind, ...detail};
      carryNode = document.createElement('div');
      carryNode.className = 'canvas-carry';
      carryNode.textContent = kind === 'card' ? '▭' : '▣';
      document.body.append(carryNode);
      host.classList.add('carrying');
      const source = kind === 'panel' ? host.querySelector('.canvas-panel[data-name="' + CSS.escape(detail.name) + '"]') : kind === 'card' ? host.querySelector('.canvas-card[data-visual="' + detail.visual + '"]') : null;
      source?.classList.add('carried');   // what is picked up stays visible, dimmed, until it is put down
      document.addEventListener('pointermove', carryMove, true);
      document.addEventListener('keydown', carryKey, true);
      // The next click drops it, once the click that picked it up has finished; a carry begun by pressing and moving drops where the button is let go.
      if (release) document.addEventListener('pointerup', drop, {once: true, capture: true});
      else setTimeout(() => host.addEventListener('click', drop, {once: true, capture: true}));
    }
    function drop(event) {
      if (!carrying) return;
      event.preventDefault();
      event.stopPropagation();
      const point = pointOf(event), item = carrying;
      cancelCarry();
      if (!point) return;
      if (item.kind === 'new') run('addPanel', {x: point.x, y: point.y});
      else if (item.kind === 'panel') run('movePanel', {name: item.name, x: point.x, y: point.y});
      else run('putCard', {name: point.panel, visual: item.visual, x: point.x, y: point.y});
    }
    // A handle on an edge or the corner: dragging it shows the new outline; letting go sends the edge's new place.
    function handle(node, edge, frame, send) {
      const grip = document.createElement('span');
      grip.className = 'canvas-handle ' + edge;
      grip.title = {left: 'Drag to change the width', right: 'Drag to change the width', top: 'Drag to change the height', bottom: 'Drag to change the height', corner: 'Drag to change the width and height'}[edge];
      grip.addEventListener('pointerdown', event => {
        event.preventDefault();
        event.stopPropagation();
        cancelCarry();   // grabbing a handle never also drops what was carried
        const parent = node.parentElement, box = parent.getBoundingClientRect(), least = canvasLeast * box.width / 1000;
        const own = node.getBoundingClientRect();
        const others = [...parent.children].filter(n => n !== node && /\bcanvas-(panel|card|pocket)\b/.test(n.className)).map(n => n.getBoundingClientRect());
        // The box itself follows the pointer; it stops at the stage, at a neighbour, and at the smallest size, so what is shown is what is kept.
        let l = own.left, t = own.top, r = own.right, b = own.bottom;
        const apart = (a, c) => a.left < r && a.right > l && a.top < b && a.bottom > t;
        const move = e => {
          let nl = l, nt = t, nr = r, nb = b;
          const wantsX = e.clientX, wantsY = e.clientY;
          if (edge === 'left') nl = Math.min(wantsX, own.right - least);
          if (edge === 'right' || edge === 'corner') nr = Math.max(wantsX, own.left + least);
          if (edge === 'top') nt = Math.min(wantsY, own.bottom - least);
          if (edge === 'bottom' || edge === 'corner') nb = Math.max(wantsY, own.top + least);
          nl = Math.max(nl, box.left); nt = Math.max(nt, box.top); nr = Math.min(nr, box.right); nb = Math.min(nb, box.bottom);
          for (const o of others) {   // a neighbour in the way stops the edge against it
            const sideways = o.top < nb && o.bottom > nt, upright = o.left < nr && o.right > nl;
            if (edge === 'left' && sideways && o.right <= own.left) nl = Math.max(nl, o.right);
            if ((edge === 'right' || edge === 'corner') && sideways && o.left >= own.right) nr = Math.min(nr, o.left);
            if (edge === 'top' && upright && o.bottom <= own.top) nt = Math.max(nt, o.bottom);
            if ((edge === 'bottom' || edge === 'corner') && upright && o.top >= own.bottom) nb = Math.min(nb, o.top);
          }
          if (edge === 'corner') {   // both at once: keep the one the box can still reach without crossing a neighbour
            for (const o of others) if (o.left < nr && o.right > own.left && o.top < nb && o.bottom > own.top) {
              if (o.left >= own.right) nr = Math.min(nr, o.left); else if (o.top >= own.bottom) nb = Math.min(nb, o.top);
            }
          }
          l = nl; t = nt; r = nr; b = nb;
          node.style.left = (l - box.left) / box.width * 100 + '%'; node.style.top = (t - box.top) / box.height * 100 + '%';
          node.style.width = (r - l) / box.width * 100 + '%'; node.style.height = (b - t) / box.height * 100 + '%';
        };
        const finish = e => {
          document.removeEventListener('pointermove', move);
          document.removeEventListener('pointerup', finish);
          node.classList.remove('resizing');
          if (Math.abs(e.clientX - event.clientX) + Math.abs(e.clientY - event.clientY) < 3) return;
          const at = {};
          at.x = thousandths((edge === 'left' ? l : r) - box.left, box.width);
          at.y = thousandths((edge === 'top' ? t : b) - box.top, box.height);
          send(edge, at);
        };
        node.classList.add('resizing');
        document.addEventListener('pointermove', move);
        document.addEventListener('pointerup', finish);
      });
      node.append(grip);
    }
    // What is in focus on the stage: a section, a card or a pocket. The editor shows the Style of whatever it is, and the stage outlines it.
    let focus = null;
    const sameFocus = (a, b) => a && b && a.kind === b.kind && a.name === b.name && a.visual === b.visual && a.pocket === b.pocket;
    function setFocus(next) {
      focus = next;
      for (const node of host.querySelectorAll('.focused')) node.classList.remove('focused');
      if (focus) {
        const node = focus.kind === 'section' ? host.querySelector('.canvas-panel[data-name="' + CSS.escape(focus.name) + '"]')
          : focus.kind === 'card' ? host.querySelector('.canvas-card[data-visual="' + focus.visual + '"]')
          : host.querySelector('.canvas-card[data-visual="' + focus.visual + '"] .canvas-pocket[data-pocket="' + CSS.escape(focus.pocket) + '"]');
        node?.classList.add('focused');
      }
      host.dispatchEvent(new CustomEvent('canvasfocus', {detail: focus}));
    }
    // The grip of a section or a card: a click focuses it; pressing and moving carries it, and it lands where the button is let go.
    const grip = (label, kind, detail, focusing) => {
      const control = button('⠿', label);
      control.type = 'button';
      control.onpointerdown = down => {
        if (down.button !== 0) return;
        down.stopPropagation();
        const x0 = down.clientX, y0 = down.clientY;
        const stop = () => { document.removeEventListener('pointermove', move, true); document.removeEventListener('pointerup', up, true); };
        const move = e => {
          if (Math.hypot(e.clientX - x0, e.clientY - y0) < 4) return;
          stop();
          startCarry(kind, detail, true);
        };
        const up = () => { stop(); setFocus(focusing); };
        document.addEventListener('pointermove', move, true);
        document.addEventListener('pointerup', up, true);
      };
      control.onclick = event => event.stopPropagation();
      return control;
    };
    const stageButton = (text, label, onclick) => {
      const control = button(text, label);
      control.type = 'button';
      control.onclick = event => { event.stopPropagation(); onclick(); };
      return control;
    };
    // ---- Style: a section, a card and a pocket each wear one set of settings (Style.h); text settings pass down to what a box holds.
    const inheritedKeys = ['align', 'ink', 'font', 'size'];
    const resolveStyle = (outer = {}, own = {}) => {
      const merged = {};
      for (const key of inheritedKeys) if (outer[key] !== undefined) merged[key] = outer[key];
      return Object.assign(merged, own);
    };
    const fonts = {serif: 'Georgia, serif', monospace: 'ui-monospace, monospace', rounded: 'ui-rounded, system-ui, sans-serif'};
    const alignments = {left: 'left', centre: 'center', right: 'right'};
    function wearStyle(node, look) {
      const edge = look.border && look.border !== 'none' ? (look.border === 'bold' ? '.2rem' : '1px') + ' ' + (look.border === 'dashed' ? 'dashed' : 'solid') + ' ' + (look.borderColour || '#c9d6e4') : '';
      node.style.border = edge;
      node.style.background = look.background || '';
      node.style.color = look.ink || '';
      node.style.fontFamily = fonts[look.font] || '';
      node.style.fontSize = look.size && look.size !== '100' ? Number(look.size) / 100 + 'rem' : '';   // in rem, so nested boxes do not multiply it
      node.style.textAlign = alignments[look.align || 'left'];
      node.style.setProperty('--card-text-align', alignments[look.align || 'left']);
      node.style.setProperty('--card-align', {left: 'flex-start', centre: 'center', right: 'flex-end'}[look.align || 'left']);
    }
    // A pocket of a card: a box in the card's layer; returns the body that holds its content, inset by the pocket's margin.
    function pocketNode(layer, entry, outer, visual, free) {
      const node = document.createElement('div');
      node.className = 'canvas-pocket ' + (entry.kind === 'main' ? 'main' : 'text');
      node.dataset.pocket = entry.id;
      placeBox(node, entry.box.x, entry.box.y, entry.box.w, entry.box.h);
      const look = resolveStyle(outer, entry.style);
      const body = document.createElement('div');
      body.className = 'canvas-pocket-body';
      body.style.inset = Number(look.margin || 0) / 10 + '%';
      wearStyle(body, look);
      node.append(body);
      layer.append(node);
      if (entry.kind !== 'main') {
        body.textContent = entry.text;
        if (free) {
          // Double-click edits the words where they sit; Enter or leaving the pocket keeps them, Escape puts the old ones back.
          body.addEventListener('dblclick', event => {
            event.stopPropagation();
            body.contentEditable = 'plaintext-only';
            body.focus();
            const finish = keep => {
              body.removeEventListener('blur', onBlur);
              body.removeEventListener('keydown', onKey);
              body.contentEditable = 'false';
              const text = body.textContent.trim();
              if (keep && text !== entry.text) run('textPocket', {visual, name: entry.id, extra: text});
              else body.textContent = entry.text;
            };
            const onBlur = () => finish(true);
            const onKey = e => {
              e.stopPropagation();
              if (e.key === 'Enter') { e.preventDefault(); finish(true); }
              else if (e.key === 'Escape') { e.preventDefault(); finish(false); }
            };
            body.addEventListener('blur', onBlur);
            body.addEventListener('keydown', onKey);
          });
          const bar = document.createElement('div');
          bar.className = 'canvas-bar pocket-bar';
          bar.append(stageButton('×', 'Remove ' + entry.id, () => run('removePocket', {visual, name: entry.id})));
          node.append(bar);
        }
      }
      if (free) {
        const send = (edge, at) => run('dragPocketEdge', {visual, name: entry.id, extra: edge, x: at.x, y: at.y});
        for (const edge of ['left', 'right', 'top', 'bottom']) handle(node, edge, () => layer, send);
      }
      return body;
    }
    function buildStage(page, build, index, pendingCard) {
      stageIndex = index ?? 0;
      host.hidden = false;
      host.classList.remove('fixed-layout');
      host.classList.add('canvas-stage');
      host.style.aspectRatio = String(page.stageAspect);   // the stage has one fixed shape, so every card knows its own
      host.style.gridTemplateColumns = host.style.gridTemplateRows = '';
      const free = !page.locked;
      for (const panel of page.panels || []) {
        const frame = document.createElement('section');
        frame.className = 'canvas-panel';
        frame.dataset.name = panel.name;
        frame.dataset.panel = panel.name;
        frame.setAttribute('aria-label', panel.name);
        placeBox(frame, panel.x, panel.y, panel.w, panel.h);
        wearStyle(frame, panel.style || {});
        const inner = document.createElement('div');
        inner.className = 'canvas-inner';
        const cards = page.visuals.map((item, visual) => ({item, visual})).filter(({item}) => item.panel === panel.name);
        const sectionLook = panel.style || {};
        for (const {item, visual} of cards) {
          const content = build(item, visual);
          content.classList.add('canvas-content');
          const tile = document.createElement('div');
          tile.className = 'canvas-card';
          tile.dataset.visual = String(visual);
          placeBox(tile, item.bx, item.by, item.bw, item.bh);
          const look = resolveStyle(sectionLook, item.cardStyle);
          wearStyle(tile, look);
          // The pockets sit in a layer as large as the card less its padding: the main one holds the plot or number, the others hold text.
          const layer = document.createElement('div');
          layer.className = 'canvas-layer';
          layer.style.inset = Number(look.padding || 0) / 10 + '%';
          const main = pocketNode(layer, {id: 'main', kind: 'main', box: item.main || {x: 0, y: 0, w: 1000, h: 1000}, style: item.mainStyle}, look, visual, free);
          main.append(content);
          for (const entry of item.pockets || []) pocketNode(layer, entry, look, visual, free);
          tile.append(layer);
          if (free) {
            const bar = document.createElement('div');
            bar.className = 'canvas-bar';
            bar.append(
              stageButton('¶', 'Add a text pocket to this card', () => run('addPocket', {visual, extra: 'Text'})),
              stageButton('▦', 'Give the pockets of this card equal sizes', () => { const size = tile.getBoundingClientRect(); run('evenPocket', {visual, w: Math.round(size.width), h: Math.round(size.height)}); }),
              grip('Click to focus this card, press and move to carry it', 'card', {visual}, {kind: 'card', visual}));
            tile.append(bar);
            const send = (edge, at) => run('dragCardEdge', {visual, edge, x: at.x, y: at.y});
            for (const edge of ['left', 'right', 'top', 'bottom', 'corner']) handle(tile, edge, () => inner, send);
            // Double-clicking the bare part of a card (not a pocket) adds a text pocket.
            tile.addEventListener('dblclick', event => { if (event.target === tile || event.target === layer) run('addPocket', {visual, extra: 'Text'}); });
          }
          inner.append(tile);
        }
        frame.append(inner);
        if (free) {
          const bar = document.createElement('div');
          bar.className = 'canvas-bar panel-bar';
          const label = document.createElement('span');
          label.textContent = panel.name;
          label.title = 'Double-click to name this section';
          // Double-click the name to type another; Enter keeps it, Escape puts the old one back.
          label.addEventListener('dblclick', event => {
            event.stopPropagation();
            label.contentEditable = 'plaintext-only';
            label.focus();
            getSelection().selectAllChildren(label);
            const finish = keep => {
              label.removeEventListener('blur', onBlur);
              label.removeEventListener('keydown', onKey);
              label.contentEditable = 'false';
              const text = label.textContent.trim();
              if (keep && text !== panel.name) run('renameSection', {name: panel.name, extra: text});
              else label.textContent = panel.name;
            };
            const onBlur = () => finish(true);
            const onKey = e => {
              e.stopPropagation();
              if (e.key === 'Enter') { e.preventDefault(); finish(true); }
              else if (e.key === 'Escape') { e.preventDefault(); finish(false); }
            };
            label.addEventListener('blur', onBlur);
            label.addEventListener('keydown', onKey);
          });
          const adding = stageButton('+', 'Add a card to ' + panel.name, () => insert(1, panel.name));
          adding.setAttribute('aria-pressed', String(pendingCard === panel.name));
          bar.append(label, adding,
            stageButton('▦', 'Give the cards of ' + panel.name + ' equal sizes', () => { const size = frame.getBoundingClientRect(); run('evenPanel', {name: panel.name, w: Math.round(size.width), h: Math.round(size.height)}); }),
            grip('Click to focus ' + panel.name + ', press and move to carry it', 'panel', {name: panel.name}, {kind: 'section', name: panel.name}),
            stageButton('×', 'Remove ' + panel.name, () => run('removePanel', {name: panel.name})));
          frame.append(bar);
          const send = (edge, at) => run('dragEdge', {name: panel.name, edge, x: at.x, y: at.y});
          for (const edge of ['left', 'right', 'top', 'bottom', 'corner']) handle(frame, edge, () => host, send);
        }
        host.append(frame);
      }
      if (!(page.panels || []).length) {
        const hint = document.createElement('p');
        hint.className = 'canvas-hint';
        hint.textContent = free ? 'Choose Insert, Section, then click the page to put a section there.' : '';
        host.append(hint);
      }
      restoreFocus(page);
    }
    // After a redraw the same section, card or pocket is still in focus, unless it is gone.
    function restoreFocus(page) {
      const there = focus && (focus.kind === 'section' ? page.panels?.some(p => p.name === focus.name)
        : focus.kind === 'card' ? page.visuals[focus.visual]?.panel
        : page.visuals[focus.visual]?.panel && (focus.pocket === 'main' || page.visuals[focus.visual].pockets?.some(p => p.id === focus.pocket)));
      if (!there) { if (focus) setFocus(null); return; }
      const keep = focus;
      focus = null;
      setFocus(keep);
    }
    // A press on a pocket focuses it; a press on the bare stage clears the focus, and so does Escape.
    host.addEventListener('pointerdown', event => {
      if (!host.classList.contains('canvas-stage') || event.target.closest('.canvas-bar') || event.target.closest('.canvas-handle')) return;
      const pocket = event.target.closest('.canvas-pocket'), card = event.target.closest('.canvas-card');
      if (pocket && card) setFocus({kind: 'pocket', visual: Number(card.dataset.visual), pocket: pocket.dataset.pocket});
      else if (card) setFocus({kind: 'card', visual: Number(card.dataset.visual)});
      else if (focus) setFocus(null);
    }, true);
    document.addEventListener('keydown', event => {
      if (event.key === 'Escape' && focus && !event.target.isContentEditable) setFocus(null);
    });
    return {
      sync(page, grid, others, primary, pending, pendingCard, index) {
        for (const url of urls.splice(0)) URL.revokeObjectURL(url);
        selected = dragging = undefined;
        cancelCarry();
        host.replaceChildren();
        host.classList.remove('canvas-stage');
        host.style.aspectRatio = '';
        built.length = 0;
        const fixed = page.canvas ? 0 : Number(page.columns);
        const count = page.canvas ? 1 : fixed ? fixed * Number(page.rows) : page.visuals.length + (page.cards || []).filter(card => !card.parent).length;
        host.hidden = !count;
        host.classList.toggle('fixed-layout', !!fixed);
        if (!count) return;
        host.style.setProperty('--plot-columns', fixed || grid.columns);
        // Columns and rows of unequal size: each takes its share, as typed in the layout's sizes.
        const wide = fixed && trackShares(page.weightColumns, fixed), tall = fixed && rowHeights(page.rowHeights, Number(page.rows));
        host.style.gridTemplateColumns = wide ? wide.map(w => 'minmax(0,' + w + 'fr)').join(' ') : '';
        host.style.gridTemplateRows = tall ? tall.map(rowTrack).join(' ') : '';
        host.classList.toggle('sized-rows', !!tall);   // a row the user made taller lets its cells grow with it
        const slots = Array.from({length: fixed ? count : page.visuals.length}, () => null);
        page.visuals.forEach((item, visual) => {
          if (fixed && item.card) return;   // the plots of a card are placed by their card
          slots[fixed ? Number(item.cell) - 1 : visual] = {item, visual};
        });
        if (fixed) for (const definition of (page.cards || []).filter(card => !card.parent)) slots[Number(definition.cell) - 1] = {definition};
        // A merged plot or card covers a block of cells: the cells under it hold nothing of their own.
        const covered = new Set(), blockOf = slot => ({across: Number((slot.definition || slot.item).mergeAcross || 1), down: Number((slot.definition || slot.item).mergeDown || 1)});
        if (fixed) slots.forEach((slot, position) => {
          if (!slot) return;
          const {across, down} = blockOf(slot);
          for (let y = 0; y < down; ++y) for (let x = 0; x < across; ++x)
            if (x || y) covered.add(position + y * fixed + x);
        });
        const merged = (node, slot) => {
          const {across, down} = blockOf(slot);
          if (across > 1) node.style.gridColumn = 'span ' + across;
          if (down > 1) node.style.gridRow = 'span ' + down;
          node.style.setProperty('--down', down);
          return node;
        };
        const build = (item, visual) => {
          const tile = template.content.firstElementChild.cloneNode(true);
          tile.dataset.visual = visual;
          const active = visual === Number(page.selected);
          const {summary, error} = active ? primary : others?.[visual] || primary;
          const image = tile.querySelector('img');
          tile.setAttribute('aria-label', item.settings?.title || plotTitle(item));
          tile.setAttribute('aria-current', String(active && !pending));
          if (!fixed && !page.canvas) size(tile, item.width, item.height);
          if (active) {
            selected = tile;
            image.id = 'report-plot';
            tile.querySelector('figcaption').id = 'report-caption';
            tile.querySelector('.report-metrics').id = 'report-metrics';
          }
          if (summary) urls.push(render(tile, item, summary));
          else {
            image.hidden = true;
            tile.querySelector('.chart-expand').hidden = true;
            tile.querySelector('figcaption').textContent = error;
          }
          tile.addEventListener('click', event => {
            if (!event.target.closest('button')) select(visual);
          });
          tile.addEventListener('keydown', event => {
            if (event.target === tile && ['Enter', ' '].includes(event.key)) {
              event.preventDefault();
              select(visual);
            }
          });
          tile.querySelector('.chart-expand').onclick = () => BIUI.enlargeChart(image);
          tile.querySelector('.chart-format-shortcut').onclick = () => select(visual, true);
          if (page.locked) {
            for (const button of tile.querySelectorAll('.plot-move,.plot-remove,.plot-resize')) button.hidden = true;
          } else {
            tile.querySelector('.plot-remove').onclick = () => run('removeVisual', {visual});
            if (page.canvas) for (const handle of tile.querySelectorAll('.plot-move,.plot-resize')) handle.hidden = true;
            else arrange(tile, item, visual, fixed ? count : page.visuals.length, grid, fixed);
          }
          built.push({tile, item});
          return tile;
        };
        if (page.canvas) { buildStage(page, build, index, pendingCard); return; }
        if (fixed) page.visuals.forEach((item, visual) => { if (item.card) build(item, visual); });
        slots.forEach((slot, position) => {
          const cell = position + 1;
          if (covered.has(position)) return;
          if (slot?.definition) {
            const group = merged(buildCard(slot.definition, page, grid, pending, pendingCard, true), slot);
            if (!page.locked) dropTarget(group, position, from => place(from, position));
            host.append(group);
            return;
          }
          if (!slot) {
            const empty = button(page.locked ? '' : '+ Add plot', 'Add plot to cell ' + cell);
            empty.className = 'plot-empty';
            empty.disabled = !!page.locked;
            empty.setAttribute('aria-pressed', String(cell === pending));
            empty.onclick = () => insert(cell);
            if (!page.locked) dropTarget(empty, position, from => place(from, position));
            host.append(empty);
            return;
          }
          host.append(merged(build(slot.item, slot.visual), slot));
        });
        if (fixed && !page.locked) {
          const blocks = [];
          slots.forEach((slot, position) => { if (slot) blocks.push({position, ...blockOf(slot)}); });
          gridDividers(host, {columns: fixed, rows: Number(page.rows), blocks,
            commit: (axis, heights) => run(axis === 'columns' ? 'weightColumns' : 'heightRows', {heights}),
            heights: () => rowHeights(page.rowHeights, Number(page.rows)) || Array(Number(page.rows)).fill(0)});
        }
        if (!fixed) gather(page, grid, pending, pendingCard);
        packer.disconnect();
        if (!fixed) for (const tile of host.children) { packer.observe(tile); span(tile); }
      },
      blink() { for (const node of host.querySelectorAll('.canvas-panel')) node.classList.add('blinking'); setTimeout(() => { for (const node of host.querySelectorAll('.blinking')) node.classList.remove('blinking'); }, blinkMs); },
      carry(kind, detail) { startCarry(kind, detail); },
      // The Style of what is in focus, from the right-hand panel.
      styleFocus(settings) {
        if (!focus) return;
        const extra = JSON.stringify(settings);
        if (focus.kind === 'section') run('styleSection', {name: focus.name, extra});
        else if (focus.kind === 'card') run('styleCard', {visual: focus.visual, extra});
        else run('stylePocket', {visual: focus.visual, name: focus.pocket, extra});
      },
      focus(action) {
        if (!selected) return;
        const handle = {moveVisual: '.plot-move', resizeVisual: '.plot-resize'}[action];
        (handle ? selected.querySelector(handle) : selected).focus({preventScroll: true});
        selected.scrollIntoView({block: 'nearest'});
      }
    };
  });

  register('PageTabs', ({host, canvas, run}) => {
    let pages = [], visible = [], active = 0, editing, dragging, marker;
    const tabAt = i => host.querySelector('[data-index="' + i + '"]');
    const transfer = 'application/x-plussbi-page';
    const indexOf = tab => Number(tab.dataset.index);

    function rename(index) {
      if (editing || pages[index].locked) return;
      const tab = tabAt(index);
      const input = document.createElement('input');
      input.className = 'tab-name';
      input.setAttribute('aria-label', 'Page name');
      input.value = pages[index].name;
      input.style.minWidth = tab.offsetWidth + 'px';
      editing = input;
      tab.hidden = true;
      tab.after(input);
      function finish(commit, focus) {
        if (editing !== input) return;
        const name = input.value.trim();
        editing = null;
        tab.hidden = false;
        input.remove();
        if (focus) tab.focus();
        if (commit && name && name !== pages[index].name) run('rename', {index, name});
      }
      input.addEventListener('keydown', event => {
        event.stopPropagation();
        if (!event.isComposing && ['Enter', 'Escape'].includes(event.key)) {
          event.preventDefault();
          finish(event.key === 'Enter', true);
        }
      });
      input.addEventListener('blur', () => finish(true, false));
      input.focus();
      input.select();
    }

    function menuFor(index, anchor) {
      const page = pages[index];
      const only = visible.length === 1;
      function destination(action, title) {
        const select = document.createElement('select');
        const restoring = action === 'unhide';
        pages.forEach(({name, hidden}, i) => {
          if (!!hidden === restoring && (action !== 'move' || i !== index))
            select.add(new Option(name, i));
        });
        if (!restoring) select.add(new Option('At end', pages.length));
        select.selectedIndex = -1;
        select.addEventListener('change', () => {
          const target = Number(select.value);
          if (restoring) run(action, {index: target});
          else run(action, {index, to: action === 'move' && target > index ? target - 1 : target});
        });
        openPicker(anchor, select, title, true);
      }
      function chooseColour() {
        const panel = document.createElement('div');
        panel.className = 'tool-menu tab-colour';
        panel.popover = 'auto';
        const picker = create('ColourPicker', {
          host: panel, field: {label: 'Tab colour'}, id: 'tab-colour',
          change(colour) { panel.hidePopover(); run('tabColour', {index, colour}); }
        });
        picker.sync(page.tabColour || page.colour, false);
        panel.addEventListener('toggle', e => { if (e.newState === 'closed') panel.remove(); });
        document.body.append(panel);
        BIUI.showMenu(panel, anchor);
        picker.input.focus({preventScroll: true});
      }
      BIUI.contextMenu(anchor, {label: page.name, className: 'page-menu', groups: [
        [
          {text: 'Insert page', action: () => run('insertPage', {index})},
          {text: 'Rename', action: () => rename(index), disabled: page.locked},
          {text: 'Duplicate', action: () => run('copy', {index, to: index + 1})}
        ], [
          {text: 'Move before…', action: () => destination('move', 'Move before'), disabled: only},
          {text: 'Copy before…', action: () => destination('copy', 'Copy before')}
        ], [
          {text: 'Tab colour…', action: chooseColour},
          {text: page.locked ? 'Unlock page' : 'Lock page', action: () => run(page.locked ? 'unlock' : 'lock', {index})}
        ], [
          {text: 'Hide', action: () => run('hide', {index}), disabled: only},
          {text: 'Unhide…', action: () => destination('unhide', 'Unhide page'), disabled: visible.length === pages.length}
        ], [
          {text: 'Remove', action: () => run('remove', {index}), disabled: only || page.locked, destructive: true}
        ]
      ]});
    }
    host.addEventListener('contextmenu', event => {
      const tab = event.target.closest('[role=tab]');
      if (!tab) return;
      event.preventDefault();
      menuFor(indexOf(tab), tab);
    });
    host.addEventListener('dblclick', event => {
      const tab = event.target.closest('[role=tab]');
      if (tab) rename(indexOf(tab));
    });
    host.addEventListener('keydown', event => {
      const target = indexOf(event.target);
      const count = visible.length;
      const position = visible.indexOf(target);
      const index = visible[{ArrowRight: (position + 1) % count, ArrowLeft: (position + count - 1) % count,
        Home: 0, End: count - 1}[event.key]];
      if (typeof index === 'number') run('select', {index});
      else if (event.key === 'F2') rename(target);
      else if (event.key === 'ContextMenu' || (event.shiftKey && event.key === 'F10')) menuFor(target, tabAt(target));
      else return;
      event.preventDefault();
    });
    function clearDrag() {
      marker?.removeAttribute('data-drop');
      dragging?.classList.remove('dragging');
      marker = dragging = null;
    }
    host.addEventListener('dragstart', event => {
      dragging = event.target.closest('[role=tab]');
      if (!dragging) return;
      event.dataTransfer.effectAllowed = 'move';
      event.dataTransfer.setData(transfer, dragging.dataset.index);
      dragging.classList.add('dragging');
    });
    host.addEventListener('dragover', event => {
      if (!dragging) return;
      event.preventDefault();
      event.dataTransfer.dropEffect = 'move';
      marker?.removeAttribute('data-drop');
      marker = event.target.closest('[role=tab]');
      if (marker && marker !== dragging)
        marker.dataset.drop = indexOf(marker) < indexOf(dragging) ? 'before' : 'after';
      const rect = host.getBoundingClientRect();
      const edge = host.clientHeight;
      if (event.clientX < rect.left + edge) host.scrollLeft -= edge;
      else if (event.clientX > rect.right - edge) host.scrollLeft += edge;
    });
    host.addEventListener('dragend', clearDrag);
    host.addEventListener('drop', event => {
      if (!dragging) return;
      event.preventDefault();
      const tab = event.target.closest('[role=tab]');
      const index = indexOf(dragging);
      clearDrag();
      if (tab && index !== indexOf(tab)) run('move', {index, to: indexOf(tab)});
    });
    return {sync(report, focus, preserveScroll) {
      pages = report.pages;
      visible = pages.flatMap((page, i) => page.hidden ? [] : [i]);
      active = Number(report.active);
      // Preserve the click target across a selection response so a second
      // click can still start inline editing on a previously inactive tab.
      const existing = host.querySelectorAll('[role=tab]');
      pages.forEach(({name}, i) => {
        let tab = existing[i];
        if (!tab) {
          tab = button('');
          tab.id = 'report-tab-' + i;
          tab.dataset.index = i;
          tab.draggable = true;
          tab.setAttribute('role', 'tab');
          tab.setAttribute('aria-haspopup', 'menu');
          tab.setAttribute('aria-controls', canvas.id);
          tab.addEventListener('click', () => { if (i !== active) run('select', {index: i}); });
          host.append(tab);
        }
        if (!editing || editing.previousElementSibling !== tab) tab.hidden = !!pages[i].hidden;
        tab.style.setProperty('--tab-colour', pages[i].tabColour || '');
        tab.classList.toggle('locked', !!pages[i].locked);
        tab.setAttribute('aria-selected', String(i === active));
        tab.tabIndex = i === active ? 0 : -1;
        tab.textContent = name;
        tab.title = name + (pages[i].locked ? ' (locked)' : '') + ' · Right-click for page actions';
      });
      for (let i = pages.length; i < existing.length; i++) existing[i].remove();
      const tab = tabAt(active);
      canvas.setAttribute('aria-labelledby', tab.id);
      if (!editing && !preserveScroll) {
        tab.scrollIntoView({block: 'nearest', inline: 'nearest'});
        if (focus) tab.focus({preventScroll: true});
      }
    }};
  });

  register('ToolSection', ({host, id, title}) => {
    const section = document.createElement('section');
    section.className = 'tool-section';
    const heading = document.createElement('h3');
    heading.id = id;
    heading.textContent = title;
    section.setAttribute('aria-labelledby', heading.id);
    section.append(heading);
    host.append(section);
    return section;
  });

  // Static markup and registry-built controls share one disclosure hierarchy.
  register('ToolSections', ({host}) => {
    const levels = ['h3', 'h4', 'h5'];
    const selector = 'details.tool-section';
    const key = section => section.getAttribute('aria-labelledby');
    const saved = new Map();
    function path(target) {
      const ancestors = [];
      for (let item = target?.closest(selector); item; item = item.parentElement?.closest(selector))
        ancestors.unshift(item);
      return ancestors;
    }
    function restoreSection(section) {
      const open = saved.get(key(section));
      if (typeof open === 'boolean') section.open = open;
    }
    function mount(root) {
      // Document order mounts each parent before its children, even across wrappers.
      for (const section of root.querySelectorAll('section.tool-section')) {
        const tag = levels[path(section).length];
        if (!tag) throw new Error('Inspector sections support three levels');
        let heading = section.querySelector(':scope > :is(h3,h4,h5)');
        if (!heading?.textContent.trim()) throw new Error('Tool sections require a heading');
        if (heading.localName !== tag) {
          const replacement = document.createElement(tag);
          for (const attr of heading.attributes) replacement.setAttribute(attr.name, attr.value);
          replacement.append(...heading.childNodes);
          heading.replaceWith(replacement);
          heading = replacement;
        }
        heading.classList.add('section-title');
        const details = document.createElement('details');
        for (const attr of section.attributes) details.setAttribute(attr.name, attr.value);
        details.open = !section.hasAttribute('data-collapsed');
        restoreSection(details);
        const summary = document.createElement('summary');
        summary.append(heading);
        details.append(summary, ...section.childNodes);
        section.replaceWith(details);
      }
    }
    function reveal(target) {
      for (const section of path(target)) section.open = true;
    }
    mount(host);
    host.addEventListener('invalid', event => reveal(event.target), true);
    return {mount, reveal,
      initialOpen: (section, fallback) => saved.get(key(section)) ?? fallback,
      restore(values) {
        saved.clear();
        for (const [id, open] of Object.entries(values || {}))
          if (typeof open === 'boolean') saved.set(id, open);
        host.querySelectorAll(selector).forEach(restoreSection);
      },
      snapshot() {
        const result = new Map(saved);
        for (const section of host.querySelectorAll(selector))
          if (key(section)) result.set(key(section), section.open);
        return Object.fromEntries(result);
      },
      focus(target, expand = false) {
        if (expand) reveal(target);
        else {
          const closed = path(target).find(section => !section.open);
          if (closed) target = closed.querySelector(':scope > summary');
        }
        target?.focus({preventScroll: true});
      }
    };
  });

  // Search data independently of the DOM. The scroll track represents every
  // match, while the mounted options cover the viewport and one adjacent row.
  register('VirtualResults', ({host, owner, choose}) => {
    const track = document.createElement('div');
    const overscan = 1;
    let matches = [], active = -1, rowHeight = 0;
    host.replaceChildren(track);
    owner.setAttribute('aria-controls', host.id);
    owner.setAttribute('aria-autocomplete', 'list');
    function render() {
      owner.removeAttribute('aria-activedescendant');
      if (!matches.length) return;
      if (!rowHeight) {
        const probe = document.createElement('div');
        probe.className = 'suggestion-row';
        track.replaceChildren(probe);
        rowHeight = probe.getBoundingClientRect().height;
        if (!rowHeight) return;
      }
      track.style.height = matches.length * rowHeight + 'px';
      const first = Math.max(0, Math.floor(host.scrollTop / rowHeight) - overscan);
      const end = Math.min(matches.length, Math.ceil((host.scrollTop + host.clientHeight) / rowHeight) + overscan);
      const fragment = document.createDocumentFragment();
      for (let index = first; index < end; ++index) {
        const item = matches[index];
        const row = document.createElement('div');
        row.className = 'suggestion-row';
        row.id = host.id + '-' + index;
        row.style.top = index * rowHeight + 'px';
        row.setAttribute('role', 'option');
        row.setAttribute('aria-posinset', index + 1);
        row.setAttribute('aria-setsize', matches.length);
        row.setAttribute('aria-selected', index === active);
        if (index === active) owner.setAttribute('aria-activedescendant', row.id);
        if (item.current) row.setAttribute('aria-current', 'page');
        row.textContent = row.title = item.label;
        if (item.column) makeDraggable(row, () => item.name);
        row.addEventListener('click', () => choose(item));
        fragment.append(row);
      }
      track.replaceChildren(fragment);
    }
    function reset(items, empty = 'No matches') {
      matches = items;
      const selected = items.findIndex(item => item.current);
      active = selected >= 0 ? selected : items.length ? 0 : -1;
      host.scrollTop = 0;
      track.style.height = '';
      track.textContent = items.length ? '' : empty;
      rowHeight = 0;
      render();
      if (selected > 0 && rowHeight && (selected + 1) * rowHeight > host.clientHeight) {
        host.scrollTop = (selected + 1) * rowHeight - host.clientHeight;
        render();
      }
    }
    host.addEventListener('scroll', render);
    new ResizeObserver(() => {
      if (host.clientWidth) { rowHeight = 0; render(); }
    }).observe(host);
    return {reset, key(event, inline = false) {
      if (active < 0 || event.isComposing || event.shiftKey || event.ctrlKey || event.metaKey || event.altKey) return;
      if (event.key === 'Enter' || (inline && event.key === 'Tab')) {
        event.preventDefault();
        choose(matches[active]);
      } else if (event.key === 'ArrowDown' || event.key === 'ArrowUp') {
        event.preventDefault();
        const direction = event.key === 'ArrowDown' ? 1 : -1;
        active = (active + direction + matches.length) % matches.length;
        const top = active * rowHeight;
        if (top < host.scrollTop) host.scrollTop = top;
        else if (top + rowHeight > host.scrollTop + host.clientHeight)
          host.scrollTop = top + rowHeight - host.clientHeight;
        render();
      }
    }};
  });

  function searchItems(items, text, prefixOnly = false) {
    const query = text.trim().toLowerCase();
    if (!query) return items;
    const prefix = [], rest = [];
    for (const item of items) {
      if (item.key.startsWith(query)) prefix.push(item);
      else if (!prefixOnly && item.key.includes(query)) rest.push(item);
    }
    return prefix.concat(rest);
  }

  function catalogue(section, choose) {
    const search = section.querySelector('input');
    const results = create('VirtualResults', {owner: search, host: section.querySelector('[role=listbox]'), choose});
    let items = [], empty;
    function refresh() {
      results.reset(section.open ? searchItems(items, search.value) : [], section.open ? empty : '');
    }
    search.addEventListener('input', refresh);
    search.addEventListener('keydown', event => results.key(event));
    section.addEventListener('toggle', refresh);
    return {get items() { return items; }, set(values, message) {
      items = values;
      empty = message;
      section.querySelector('summary span').textContent = items.length.toLocaleString();
      refresh();
    }};
  }

  // Complete only a token at the caret, never the contents of a string.
  function completionAt(text, caret) {
    const before = text.slice(0, caret);
    let quote = '', bracket = -1;
    for (let i = 0; i < before.length; i++) {
      const c = before[i];
      if (quote) {
        if (c === '\\') ++i;
        else if (c === quote) quote = '';
      } else if (c === '"' || c === "'") quote = c;
      else if (c === '[') bracket = i;
      else if (c === ']') bracket = -1;
    }
    if (quote) return;
    if (bracket >= 0) {
      const query = before.slice(bracket + 1);
      if (!/[:,\[\]"']/.test(query)) {
        const suffix = text.slice(caret).match(/^[\w ]*\]/)?.[0] || '';
        return {column: true, query, start: bracket, end: caret + suffix.length};
      }
    }
    const query = before.match(/\b[A-Za-z_]\w*$/)?.[0];
    if (query) {
      const suffix = text.slice(caret).match(/^\w*/)[0];
      return {column: false, query, start: caret - query.length, end: caret + suffix.length};
    }
  }

  register('FormulaEditor', ({input, expand, columnSection, functionSection, popup}) => {
    const panel = () => input.closest('.tool-panel');
    const workspace = input.closest('.tool-body');
    function setExpanded(active) {
      panel().classList.toggle('formula-expanded', active);
      expand.textContent = active ? 'Collapse' : 'Expand';
      expand.setAttribute('aria-expanded', String(active));
    }
    expand.addEventListener('click', () => {
      setExpanded(!panel().classList.contains('formula-expanded'));
      input.focus();
    });
    workspace.addEventListener('keydown', event => {
      if (event.key === 'Escape' && panel().classList.contains('formula-expanded')) {
        setExpanded(false);
        expand.focus();
      }
    });
    function write(text, offset = 0) {
      const start = input.selectionStart;
      input.setRangeText(text, start, input.selectionEnd, 'end');
      const caret = start + text.length - offset;
      input.setSelectionRange(caret, caret);
      input.dispatchEvent(new Event('input', {bubbles: true}));
      input.focus();
      input.scrollIntoView({block: 'nearest'});
    }
    let pending;
    function close() {
      pending = undefined;
      popup.hidden = true;
      results.reset([], '');
    }
    function insert(name) {
      const selected = input.value.slice(input.selectionStart, input.selectionEnd);
      write(name + '(' + selected + ')', selected ? 0 : 1);
    }
    function choose(item) {
      if (item.column) write(reference(item.name));
      else insert(item.name);
    }
    const columns = catalogue(columnSection, choose);
    const functions = catalogue(functionSection, choose);
    const results = create('VirtualResults', {host: popup, owner: input, choose(item) {
      if (!pending) return;
      const {start, end} = pending;
      close();
      input.setSelectionRange(start, end);
      if (item.column) write(reference(item.name));
      else if (input.value[end] === '(') write(item.name);
      else write(item.name + '()', 1);
    }});
    popup.addEventListener('mousedown', event => event.preventDefault());
    function suggest(event) {
      close();
      if (input.readOnly || event.isComposing || input.selectionStart !== input.selectionEnd ||
          document.activeElement !== input) return;
      const token = completionAt(input.value, input.selectionStart);
      if (!token) return;
      const items = searchItems(token.column ? columns.items : functions.items, token.query, !token.column);
      if (!items.length) return;
      pending = token;
      popup.hidden = false;
      results.reset(items);
      popup.scrollIntoView({block: 'nearest'});
    }
    input.addEventListener('input', suggest);
    input.addEventListener('blur', close);
    input.addEventListener('click', close);
    input.addEventListener('keydown', event => {
      if (!pending || event.isComposing) return;
      if (event.key === 'Escape') {
        event.preventDefault();
        event.stopPropagation();
        close();
      } else {
        results.key(event, true);
        if (!event.defaultPrevented) close();
      }
    });
    input.addEventListener('dragover', event => {
      if (!input.readOnly && event.dataTransfer.types.includes(columnTransfer)) event.preventDefault();
    });
    input.addEventListener('drop', event => {
      const name = event.dataTransfer.getData(columnTransfer);
      if (!name) return;
      event.preventDefault();
      if (!input.readOnly && columns.items.some(item => item.name === name)) write(reference(name));
    });
    return {
      sync(next) {
        close();
        columns.set(next.columns.map(name => ({name, column: true, label: name, key: name.toLowerCase()})));
      },
      setFunctions(entries, message) {
        functions.set(entries.map(({name, parameters, category}) => ({
          name, label: name + '(' + parameters + ')', key: (name + ' ' + category).toLowerCase()
        })), message);
      },
      collapse() { close(); setExpanded(false); },
      insert
    };
  });

  register('ConditionalColumn', ({host, output}) => {
    const source = create('ColumnPicker', {host, field: {label: 'If'}, name: 'source', id: 'if-source'});
    const relation = inputField({host, field: {label: 'Condition'}, name: 'relation', id: 'if-test'}, document.createElement('select'));
    const value = create('ColumnValue', {host, field: {label: 'Value'}, name: 'value', id: 'if-value'});
    const result = create('SegmentedControl', {host, field: {label: 'Return', choices: ['text', 'number', 'column']}, name: 'if-result'});
    const branches = document.createElement('div');
    host.append(branches);
    const signs = {text_eq: '==', text_ne: '!=', number_eq: '==', number_ne: '!=', gt: '>', ge: '>=', lt: '<', le: '<='};
    let state, test, yes, no, type;
    const resultKind = () => result.input.querySelector(':checked').value;
    function build() {
      const kind = resultKind();
      const literal = (kind, text) => kind === 'column' ? reference(text) : kind === 'number' ? text : quoted(text);
      const target = test?.read ? test.read() : test?.input.value;
      const complete = source.input.value && target && yes.value && no.value;
      output(complete ? 'IF(' + reference(source.input.value) + ' ' + signs[relation.value] + ' ' +
        (type === 'literal' ? quoted(target) : target) + ', ' + literal(kind, yes.value) + ', ' + literal(kind, no.value) + ')' : '');
    }
    function setupTest() {
      type = columnType(state, source.input.value);
      relation.replaceChildren(...(conditions[type] || []).map(([key, label]) => new Option(label, key)));
      test = value.update(type);
    }
    function setupBranches() {
      branches.replaceChildren();
      const kind = resultKind();
      const branch = label => {
        const context = {host: branches, field: {label}, id: 'if-' + label, name: label};
        if (kind !== 'column') return create(kind === 'text' ? 'TextInput' : 'NumberInput', context).input;
        const picker = create('ColumnPicker', context);
        for (const name of state.columns) picker.input.add(new Option(name, name));
        picker.sync();
        return picker.input;
      };
      yes = branch('Then');
      no = branch('Else');
    }
    source.input.addEventListener('change', setupTest);
    result.input.addEventListener('change', setupBranches);
    host.addEventListener('change', build);
    host.addEventListener('input', event => {
      if (event.target.type === 'text' || event.target.type === 'number') build();
    });
    return {sync(next) {
      state = next;
      const names = state.columns.filter(name => ['literal', 'boolean', 'number'].includes(columnType(state, name)));
      const prior = source.input.value;
      source.input.replaceChildren(...names.map(name => new Option(name, name)));
      if (names.includes(prior)) source.input.value = prior;
      source.sync();
      setupTest();
      setupBranches();
      build();
    }};
  });
  register('ExampleColumn', ({host, output, load}) => {
    const field = (label, id) => create('ColumnPicker', {host, field: {label}, name: id, id});
    const source = field('Column', 'example-source');
    const second = document.createElement('div');
    host.append(second);
    const other = create('ColumnPicker', {host: second, field: {label: 'Combine with'}, id: 'example-other', name: 'other'});
    const rows = document.createElement('div');
    rows.className = 'example-rows';
    const find = button('Suggest');
    const note = document.createElement('p');
    note.setAttribute('role', 'status');
    const matches = document.createElement('select');
    matches.setAttribute('aria-label', 'Matching expressions');
    host.append(rows, find, note, matches);
    let state, revision = 0;
    function reset() {
      ++revision;
      matches.hidden = true;
      note.textContent = '';
      output('');
      find.disabled = ![...rows.querySelectorAll('input')].some(input => input.value);
    }
    async function refresh(suggest = false) {
      if (!suggest) rows.replaceChildren();
      reset();
      const version = revision;
      const name = source.input.value;
      if (!name) { note.textContent = 'Choose a table with text or numbers.'; return; }
      const body = new URLSearchParams({source: name, other: other.input.value});
      if (suggest) rows.querySelectorAll('input').forEach((input, i) => body.set('example' + i, input.value));
      try {
        const result = await load(body);
        if (version !== revision) return;
        if (!suggest) {
          result.rows.forEach((values, i) => {
            const label = document.createElement('label');
            label.textContent = values.map(v => v || '∅').join(' · ');
            const example = document.createElement('input');
            example.placeholder = 'Result';
            example.setAttribute('aria-label', 'Result for row ' + (i + 1));
            label.append(example);
            rows.append(label);
          });
          note.textContent = other.input.value ? 'Try arithmetic with both columns.' :
            state.textColumns.includes(name) ? 'Try case, trimming or length.' : 'Try rounding, absolute value or running totals.';
          return;
        }
        if (!result.matches.length) { note.textContent = 'No match. Try another example or use Expression.'; return; }
        matches.replaceChildren(...result.matches.map(value => new Option(value, value)));
        matches.hidden = result.matches.length === 1;
        if (!matches.hidden) note.textContent = 'Several matches. Choose one or add another example.';
        output(matches.value);
      } catch (error) { if (version === revision) note.textContent = error.message; }
    }
    function selectSource() {
      const name = source.input.value;
      second.hidden = !state.numericColumns.includes(name);
      other.input.replaceChildren(new Option('None', ''));
      if (!second.hidden) for (const value of state.numericColumns)
        if (value !== name) other.input.add(new Option(value, value));
      other.sync();
      refresh();
    }
    source.input.addEventListener('change', selectSource);
    other.input.addEventListener('change', () => refresh());
    rows.addEventListener('input', reset);
    matches.addEventListener('change', () => output(matches.value));
    find.addEventListener('click', () => refresh(true));
    return {sync(next) {
      state = next;
      const prior = source.input.value;
      const names = state.columns.filter(name => ['number', 'literal'].includes(columnType(state, name)));
      source.input.replaceChildren(...names.map(name => new Option(name, name)));
      if (names.includes(prior)) source.input.value = prior;
      source.sync();
      selectSource();
    }};
  });
  // Slicers narrow every plot on a page. The server owns each selection and the choices; this control draws one
  // subsection per slicer in the inspector and edits the selection. An empty selection keeps every row, so a fresh
  // slicer starts with nothing ticked.
  register('SlicerList', ({host, run, separators, mount}) => {
    let signature = '';
    const updates = new Map();   // feature -> refresh the selection shown by an existing subsection
    const subsection = (slicer, choices, locked, index) => {
      const el = document.createElement('section');
      el.className = 'tool-section';
      el.id = 'slicer-' + index;
      el.setAttribute('aria-labelledby', 'slicer-title-' + index);
      const title = document.createElement('h4');
      title.id = 'slicer-title-' + index;
      title.textContent = slicer.feature;
      const actions = document.createElement('div');
      actions.className = 'tool-actions';
      const clear = button('All', 'Show every value of ' + slicer.feature);
      const remove = button('Remove', 'Remove slicer ' + slicer.feature);
      for (const control of [clear, remove]) control.classList.add('tool-action');
      actions.append(clear, remove);
      el.append(title, actions);
      const set = value => run('slicer', {op: 'set', feature: slicer.feature, value});
      remove.addEventListener('click', () => run('slicer', {op: 'remove', feature: slicer.feature}));
      if (slicer.relation === 'range' || slicer.relation === 'date_range') {
        // A number range and a date range are one control: two boxes for exact bounds and two sliders for dragging them.
        // Only the way a bound is read and written differs; sliders move in whole steps along the column's span.
        const dates = slicer.relation === 'date_range';
        const day = 86400000;
        const read = text => dates ? Date.parse(text + 'T00:00:00Z') / day : Number(text);
        const write = position => dates ? new Date(position * day).toISOString().slice(0, 10) : String(position);
        const first = read(choices.min), last = read(choices.max);
        const step = dates ? 1 : (last - first) / sliderSteps || 1;
        const make = (label, bound, at) => {
          const field = document.createElement('label');
          field.textContent = label;
          const input = document.createElement('input');
          input.type = dates ? 'date' : 'number';
          if (!dates) input.step = 'any';
          input.placeholder = bound;
          if (dates) { input.min = choices.min; input.max = choices.max; }
          const slide = Object.assign(document.createElement('input'), {type: 'range', min: first, max: last, step, value: at});
          slide.setAttribute('aria-label', label + ' ' + slicer.feature);
          field.append(input);
          el.append(field, slide);
          return [input, slide];
        };
        const [[low, lowSlide], [high, highSlide]] = [make('From', choices.min, first), make('To', choices.max, last)];
        const show = ({value}) => {
          [low.value = '', high.value = ''] = value.split(separators.range);
          lowSlide.value = low.value ? read(low.value) : first;
          highSlide.value = high.value ? read(high.value) : last;
        };
        show(slicer);
        updates.set(slicer.feature, show);
        const commit = () => set(low.value || high.value ? low.value + separators.range + high.value : '');
        low.addEventListener('change', commit);
        high.addEventListener('change', commit);
        // A slider moves its box; the two never cross, and a slider at the end of the span leaves that end open.
        const follow = (slide, input, open, other, side) => slide.addEventListener('change', () => {
          const position = Math.min(Math.max(Number(slide.value), side < 0 ? first : Number(other.value)), side < 0 ? Number(other.value) : last);
          slide.value = position;
          input.value = position === open ? '' : write(position);
          commit();
        });
        follow(lowSlide, low, first, highSlide, -1);
        follow(highSlide, high, last, lowSlide, 1);
        clear.addEventListener('click', () => { low.value = high.value = ''; lowSlide.value = first; highSlide.value = last; commit(); });
        for (const input of [low, high, lowSlide, highSlide]) input.disabled = locked;
      } else {
        const list = document.createElement('div');
        list.className = 'slicer-list';
        const boxes = choices.values.map(value => {
          const row = document.createElement('label');
          const box = document.createElement('input');
          box.type = 'checkbox';
          box.dataset.value = value;
          box.disabled = locked;
          box.addEventListener('change', () =>
            set(boxes.filter(item => item.checked).map(item => item.dataset.value).join(separators.list)));
          row.append(box, document.createTextNode(' ' + value));
          list.append(row);
          return box;
        });
        const show = ({value}) => {
          const now = new Set(value ? value.split(separators.list) : []);
          for (const box of boxes) box.checked = now.has(box.dataset.value);
        };
        show(slicer);
        updates.set(slicer.feature, show);
        el.append(list);
        clear.addEventListener('click', () => set(''));
      }
      clear.disabled = remove.disabled = locked;
      return el;
    };
    return {
      // Rebuild only when the slicers or their choices change; a new selection just updates the controls in place,
      // so typing and keyboard focus survive.
      sync(page, options) {
        const slicers = page.slicers || [];
        const next = JSON.stringify([slicers.map(({feature, relation}) => [feature, relation]), options, page.locked]);
        if (next === signature) {
          for (const slicer of slicers) updates.get(slicer.feature)?.(slicer);
          return;
        }
        signature = next;
        updates.clear();
        host.replaceChildren(...slicers.map((slicer, index) => subsection(slicer, options[slicer.feature], page.locked, index)));
        mount(host);
      }
    };
  });


  // A list of the table's columns to tick; the stored value is the ticked names in column order, joined by the list
  // separator. Nothing ticked means every column, so the empty value is the default.
  register('ColumnChecklist', ({host, field, id, name, separators, hint: hintText = 'None chosen shows every column.'}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id + '-add';
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    // The chosen columns are chips; a menu that narrows as you type adds one, so a table of any width stays two small controls.
    const chips = document.createElement('div');
    chips.className = 'column-chips';
    const adder = document.createElement('select');
    adder.id = id + '-add';
    adder.setAttribute('aria-label', 'Add to ' + field.label.toLowerCase());
    const hint = document.createElement('small');
    hint.textContent = hintText;
    host.append(label, input, chips, adder);
    if (hintText) host.append(hint);
    picker(adder, 'Add a column');
    let names = [], chosen = [];
    const write = () => {
      input.value = chosen.join(separators.list);
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const render = () => {
      chips.replaceChildren(...chosen.map(column => {
        const chip = document.createElement('span');
        chip.className = 'column-chip';
        chip.append(document.createTextNode(column));
        const drop = button('×', 'Remove ' + column);
        drop.addEventListener('click', event => {
          event.preventDefault();
          chosen = chosen.filter(each => each !== column);
          render();
          write();
        });
        chip.append(drop);
        return chip;
      }));
      chips.hidden = !chosen.length;
      adder.replaceChildren(new Option('Add a column', ''),
        ...names.filter(column => !chosen.includes(column)).map(column => new Option(column, column)));
      adder.value = '';
      adder.dispatchEvent(new Event('options', {bubbles: false}));
    };
    adder.addEventListener('change', () => {
      if (!adder.value) return;
      chosen.push(adder.value);
      render();
      write();
    });
    return {input, read: () => input.value,
      setOptions(next) { if (JSON.stringify(next) !== JSON.stringify(names)) { names = next; render(); } },
      set(value) {
        input.value = value;
        chosen = value ? value.split(separators.list) : [];
        render();
      }};
  }, ['columns']);

  // The calculated columns of a table: one row for each, a name and a formula over the totals of the columns it reads, as
  // data[sales] / data[units]; SUM(data[sales]) is that total over every group, so data[sales] / SUM(data[sales]) is a share. A column
  // is chosen from a list that narrows as you type and goes into the formula where the cursor is. The stored value is one
  // "name = formula" line for each column, with ": percent" after a formula that reads as a percent.
  register('CalculatedColumns', ({host, field, id, name}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id + '-add';
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    const list = document.createElement('div');
    list.className = 'calc-list';
    const adder = document.createElement('select');
    adder.id = id + '-add';
    adder.setAttribute('aria-label', 'Insert a column into the formula');
    const add = button('Add a calculated column', 'Add a calculated column');
    add.className = 'calc-add';
    const hint = document.createElement('small');
    hint.textContent = 'Write each formula over column totals, as data[sales] / data[units]. SUM(data[sales]) is that total over every group.';
    host.append(label, input, list, adder, add, hint);
    picker(adder, 'Insert a column');
    let names = [], last = null;
    const write = () => {
      input.value = [...list.children].map(row => {
        const [title, formula, percent] = [row.querySelector('.calc-name').value.trim(), row.querySelector('.calc-formula').value.trim(), row.querySelector('.calc-percent').checked];
        return title && formula ? title + ' = ' + formula + (percent ? ' : percent' : '') : '';
      }).filter(Boolean).join('\n');
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const row = (title = '', formula = '', percent = false) => {
      const line = document.createElement('div');
      line.className = 'calc-row';
      const nameBox = Object.assign(document.createElement('input'), {type: 'text', className: 'calc-name', placeholder: 'Name', value: title});
      const formulaBox = Object.assign(document.createElement('textarea'), {className: 'calc-formula', rows: 2, placeholder: 'data[sales] / data[units]', value: formula, spellcheck: false});
      const percentBox = Object.assign(document.createElement('input'), {type: 'checkbox', className: 'calc-percent', checked: percent});
      const percentLabel = document.createElement('label');
      percentLabel.className = 'calc-percent-label';
      percentLabel.append(percentBox, document.createTextNode(' Show as a percent'));
      const drop = button('×', 'Remove ' + (title || 'this column'));
      nameBox.setAttribute('aria-label', 'Name of the calculated column');
      formulaBox.setAttribute('aria-label', 'Formula of the calculated column');
      for (const box of [nameBox, formulaBox]) box.addEventListener('input', write);
      percentBox.addEventListener('change', write);
      formulaBox.addEventListener('focus', () => { last = formulaBox; });
      drop.addEventListener('click', event => { event.preventDefault(); line.remove(); write(); });
      line.append(nameBox, drop, formulaBox, percentLabel);
      list.append(line);
      return line;
    };
    add.addEventListener('click', event => { event.preventDefault(); const line = row(); last = line.querySelector('.calc-formula'); line.querySelector('.calc-name').focus(); });
    adder.addEventListener('change', () => {
      if (!adder.value) return;
      const target = last && last.isConnected ? last : list.querySelector('.calc-row:last-child .calc-formula') || row().querySelector('.calc-formula');
      const text = 'data[' + adder.value + ']', at = target.selectionStart ?? target.value.length;
      target.value = target.value.slice(0, at) + text + target.value.slice(target.selectionEnd ?? at);
      target.focus();
      target.setSelectionRange(at + text.length, at + text.length);
      adder.value = '';
      adder.dispatchEvent(new Event('options', {bubbles: false}));
      write();
    });
    return {input, read: () => input.value,
      setOptions(next) {
        if (JSON.stringify(next) === JSON.stringify(names)) return;
        names = next;
        adder.replaceChildren(new Option('Insert a column', ''), ...names.map(column => new Option(column, column)));
        adder.dispatchEvent(new Event('options', {bubbles: false}));
      },
      set(value) {
        input.value = value;
        list.replaceChildren();
        for (const text of value ? value.split('\n') : []) {
          const at = text.indexOf('=');
          if (at < 1) continue;
          let formula = text.slice(at + 1).trim(), percent = false;
          if (/:\s*percent$/.test(formula)) { percent = true; formula = formula.replace(/:\s*percent$/, '').trim(); }
          row(text.slice(0, at).trim(), formula, percent);
        }
      }};
  });

  // A formula over the totals of the columns, as SUM(data[sales]) / SUM(data[units]) * 100: a number card's value or benchmark. A column is chosen
  // from a list and goes into the formula where the cursor is.
  register('FormulaText', ({host, field, id, name}) => {
    const label = document.createElement('label');
    label.htmlFor = id;
    label.textContent = field.label;
    const input = Object.assign(document.createElement('textarea'), {id, rows: 2, spellcheck: false, placeholder: 'SUM(data[sales]) / SUM(data[units])'});
    input.name = name;
    const adder = document.createElement('select');
    adder.setAttribute('aria-label', 'Insert a column into the formula');
    adder.replaceChildren(new Option('Insert a column', ''));
    host.append(label, input, adder);
    adder.addEventListener('change', () => {
      if (!adder.value) return;
      const text = 'SUM(data[' + adder.value + '])', at = input.selectionStart ?? input.value.length;
      input.value = input.value.slice(0, at) + text + input.value.slice(input.selectionEnd ?? at);
      input.focus();
      input.setSelectionRange(at + text.length, at + text.length);
      adder.value = '';
      input.dispatchEvent(new Event('input', {bubbles: true}));
      input.dispatchEvent(new Event('change', {bubbles: true}));
    });
    let names = null;
    return {input,
      setOptions(_, schema) {
        const next = schema?.numericColumns || [];
        if (JSON.stringify(next) === JSON.stringify(names)) return;
        names = next;
        adder.replaceChildren(new Option('Insert a column', ''), ...next.map(column => new Option(column, column)));
      },
      set(value) { input.value = value; }};
  });

  // The reference lines of a plot: one row for each, a kind (horizontal, vertical or inclined), where it lies and its label. The stored
  // value is one "kind = numbers : label" line for each; an inclined line's numbers are its slope and its intercept.
  register('ReferenceLines', ({host, field, id, name}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id + '-add';
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    const list = document.createElement('div');
    list.className = 'rule-list';
    const add = button('Add a reference line', 'Add a reference line');
    add.id = id + '-add';
    add.className = 'calc-add';
    host.append(label, input, list, add);
    const write = () => {
      input.value = [...list.children].map(row => {
        const kind = row.querySelector('.rule-kind').value, first = row.querySelector('.rule-at').value.trim(), second = row.querySelector('.rule-then').value.trim();
        const text = row.querySelector('.rule-label').value.trim();
        if (!first && !(kind === 'inclined' && second)) return '';
        return kind + ' = ' + (kind === 'inclined' ? (first || '0') + ', ' + (second || '0') : first) + (text ? ' : ' + text : '');
      }).filter(Boolean).join('\n');
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const row = (kind = 'horizontal', first = '', second = '', text = '') => {
      const line = document.createElement('div');
      line.className = 'rule-row';
      const choose = document.createElement('select');
      choose.className = 'rule-kind';
      choose.setAttribute('aria-label', 'Kind of line');
      choose.replaceChildren(new Option('Horizontal line at', 'horizontal'), new Option('Vertical line at', 'vertical'), new Option('Inclined line', 'inclined'));
      choose.value = kind;
      const at = Object.assign(document.createElement('input'), {type: 'text', className: 'rule-at', value: first});
      const then = Object.assign(document.createElement('input'), {type: 'text', className: 'rule-then', value: second, placeholder: 'Intercept'});
      const caption = Object.assign(document.createElement('input'), {type: 'text', className: 'rule-label', placeholder: 'Label', value: text});
      const drop = button('×', 'Remove this line');
      const shape = () => { const slope = choose.value === 'inclined'; then.hidden = !slope; at.placeholder = slope ? 'Slope' : 'Value'; at.setAttribute('aria-label', slope ? 'Slope' : 'Where the line lies'); then.setAttribute('aria-label', 'Intercept'); caption.setAttribute('aria-label', 'Label of the line'); };
      shape();
      choose.addEventListener('change', () => { shape(); write(); });
      for (const box of [at, then, caption]) box.addEventListener('input', write);
      drop.addEventListener('click', event => { event.preventDefault(); line.remove(); write(); });
      line.append(choose, drop, at, then, caption);
      list.append(line);
      return line;
    };
    add.addEventListener('click', event => { event.preventDefault(); row().querySelector('.rule-at').focus(); });
    return {input, read: () => input.value,
      set(value) {
        input.value = value;
        list.replaceChildren();
        for (const text of value ? value.split('\n') : []) {
          const at = text.indexOf('=');
          if (at < 1) continue;
          let rest = text.slice(at + 1), caption = '';
          const colon = rest.indexOf(':');
          if (colon >= 0) { caption = rest.slice(colon + 1).trim(); rest = rest.slice(0, colon); }
          const [first, second = ''] = rest.split(',').map(part => part.trim());
          row(text.slice(0, at).trim(), first, second, caption);
        }
      }};
  });

  // Calculations: each row is one column and one statistic; the stored value joins the rows by the list separator and
  // each row's column and statistic by the pair separator (both come from the engine with the form's settings).
  register('CalculationList', ({host, field, id, name, separators}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id;
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    const list = document.createElement('div');
    list.className = 'calculation-list';
    const add = document.createElement('button');
    add.type = 'button';
    add.className = 'subtle';
    add.textContent = 'Add calculation';
    host.append(label, input, list, add);
    let names = [];
    const rows = () => [...list.children];
    const sync = () => {
      input.value = rows().map(row => row.querySelector('.calculation-column').value + separators.pair +
        row.querySelector('.calculation-statistic').value).join(separators.list);
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const choose = (values, className, label, selected) => {
      const select = document.createElement('select');
      select.className = className;
      select.setAttribute('aria-label', label);
      select.replaceChildren(...values.map(value => new Option(value, value)));
      if (selected !== undefined && values.includes(selected)) select.value = selected;
      select.addEventListener('change', sync);
      return select;
    };
    const addRow = (column, statistic) => {
      const row = document.createElement('div');
      row.className = 'calculation-row';
      const remove = document.createElement('button');
      remove.type = 'button';
      remove.className = 'subtle';
      remove.textContent = '×';
      remove.setAttribute('aria-label', 'Remove calculation');
      remove.addEventListener('click', () => { row.remove(); remove.disabled = false; refresh(); sync(); });
      row.append(choose(names, 'calculation-column', 'Column', column),
                 choose(field.choices, 'calculation-statistic', 'Statistic', statistic), remove);
      list.append(row);
    };
    const refresh = () => { for (const row of rows()) row.querySelector('button').disabled = rows().length === 1; };
    add.addEventListener('click', () => { addRow(names[0], field.choices[0]); refresh(); sync(); });
    return {input, read: () => input.value,
      setOptions(next) {
        if (JSON.stringify(next) === JSON.stringify(names)) return;
        const kept = rows().map(row => [row.querySelector('.calculation-column').value, row.querySelector('.calculation-statistic').value]);
        names = next;
        list.replaceChildren();
        for (const [column, statistic] of kept) addRow(column, statistic);
        if (!kept.length && names.length) addRow(names[0], field.choices[0]);
        refresh();
        sync();
      },
      set(value) {
        list.replaceChildren();
        for (const entry of value ? value.split(separators.list) : []) {
          const [column, statistic] = entry.split(separators.pair);
          addRow(column, statistic);
        }
        refresh();
        sync();
      }};
  }, ['aggregates']);

  // The names a table shows over its columns: one text box for each column, left empty to keep the column's own name. The stored
  // value is one "column = name" line for each column that is renamed.
  register('ColumnNames', ({host, field, id, name}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id;
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    // A column is chosen from a list that narrows as you type, so a table of any width stays one control; only the columns that
    // have a name of their own are listed below it.
    const adder = document.createElement('select');
    adder.id = id + '-add';
    adder.setAttribute('aria-label', 'Name a column');
    const adderLabel = document.createElement('label');
    adderLabel.htmlFor = adder.id;
    adderLabel.className = 'column-name-add';
    adderLabel.textContent = 'Name a column';
    const list = document.createElement('div');
    list.className = 'column-names';
    const hint = document.createElement('small');
    hint.textContent = 'Choose a column, then type the name to show. The data keeps its own names.';
    host.append(label, input, adderLabel, adder, list, hint);
    const chooser = picker(adder, 'Name a column');
    let given = new Map(), listed = [], all = [], fixed = false;
    const write = () => {
      input.value = listed.filter(column => given.get(column)).map(column => column + ' = ' + given.get(column)).join('\n');
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const render = (focus) => {
      list.replaceChildren(...listed.map(column => {
        const row = document.createElement('label');
        row.className = 'column-name-row';
        const was = document.createElement('span');
        was.textContent = column;
        const box = document.createElement('input');
        box.type = 'text';
        box.placeholder = column;
        box.value = given.get(column) || '';
        box.setAttribute('aria-label', 'Name shown for ' + column);
        box.addEventListener('input', () => { given.set(column, box.value.trim()); write(); });
        const drop = button('×', 'Show ' + column + ' under its own name');
        drop.addEventListener('click', event => {
          event.preventDefault();
          given.delete(column);
          listed = listed.filter(each => each !== column);
          render();
          write();
        });
        row.append(was, box, drop);
        if (column === focus) queueMicrotask(() => box.focus());
        return row;
      }));
    };
    // The columns to choose from: the ticked ones when some are ticked, else all; those already named are not offered again.
    const offer = () => {
      const live = host.closest('form')?.elements?.namedItem('tableColumns');
      const ticks = live && 'value' in live ? live.value : '';
      const chosen = ticks ? ticks.split('\u001f') : [];
      const columns = fixed ? ['Line', 'Change', 'Change %'] : chosen.length ? all.filter(column => chosen.includes(column)) : all;
      adder.replaceChildren(new Option('Choose a column', ''), ...columns.filter(column => !listed.includes(column)).map(column => new Option(column, column)));
      adder.value = '';
      adder.dispatchEvent(new Event('options', {bubbles: false}));
    };
    adder.addEventListener('change', () => {
      const column = adder.value;
      if (!column) return;
      if (!listed.includes(column)) listed.push(column);
      render(column);
      offer();
    });
    let watching = false;
    return {input, read: () => input.value,
      setOptions(next, _, own = {}) {
        all = next;
        fixed = !!own.tableLines;
        offer();
        if (!watching) {   // a column ticked and not yet applied is offered at once
          watching = true;
          host.closest('form')?.addEventListener('change', event => { if (event.target?.name === 'tableColumns') offer(); });
        }
      },
      set(value) {
        input.value = value;
        given = new Map();
        for (const line of value ? value.split('\n') : []) {
          const at = line.indexOf('=');
          if (at > 0) given.set(line.slice(0, at).trim(), line.slice(at + 1).trim());
        }
        listed = [...given.keys()];
        render();
        offer();
      }};
  });

  // The lines of a statement: each row names a line, the column it totals, optionally the column it is divided by, and how it reads.
  // The stored value is one "label = data[column]" line for each row, as the engine reads it; a line this list cannot show is kept as it is.
  register('StatementLines', ({host, field, id, name}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id;
    const input = document.createElement('input');
    input.type = 'hidden';
    input.id = id;
    if (name) input.name = name;
    const list = document.createElement('div');
    list.className = 'statement-lines';
    const add = document.createElement('button');
    add.type = 'button';
    add.className = 'subtle';
    add.textContent = 'Add line';
    host.append(label, input, list, add);
    let names = [];
    const shows = ['Number', 'Percent', 'Rate'];
    const rows = () => [...list.children];
    const sync = () => {
      input.value = rows().map(row => {
        if (row.dataset.kept) return row.dataset.kept;
        const text = row.querySelector('.statement-label').value.trim();
        const total = row.querySelector('.statement-total').value, by = row.querySelector('.statement-by').value;
        const how = row.querySelector('.statement-show').value, plus = row.querySelector('.statement-plus').value;
        const negative = row.querySelector('.statement-sign').value === 'Subtract';
        if (!text || !total) return '';
        // The formula the engine reads: the total, plus another total, divided by a third, and counted as a cost when it subtracts.
        const inner = (plus ? '(data[' + total + '] + data[' + plus + '])' : 'data[' + total + ']') + (by ? ' / data[' + by + ']' : '');
        return text + ' = ' + (negative ? '0 - (' + inner + ')' : inner) + (how === 'Percent' ? ' : percent' : how === 'Rate' ? ' : rate' : '');
      }).filter(Boolean).join('\n');
      input.dispatchEvent(new Event('change', {bubbles: true}));
    };
    const choose = (values, className, aria, selected, none) => {
      const select = document.createElement('select');
      select.className = className;
      select.setAttribute('aria-label', aria);
      select.replaceChildren(...(none ? [new Option('Nothing', '')] : []), ...values.map(value => new Option(value, value)));
      if (selected !== undefined && (values.includes(selected) || (none && selected === ''))) select.value = selected;
      select.addEventListener('change', sync);
      return select;
    };
    const remove = row => {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'subtle';
      button.textContent = '×';
      button.setAttribute('aria-label', 'Remove line');
      button.addEventListener('click', () => { row.remove(); sync(); });
      return button;
    };
    // A new line goes right below the row it is asked from, so a statement can grow in the middle without retyping what follows.
    const below = row => {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'subtle statement-below';
      button.textContent = '+';
      button.setAttribute('aria-label', 'Add a line below');
      button.addEventListener('click', () => { if (!names.length) return; addRow(); row.after(list.lastElementChild); sync(); });
      return button;
    };
    const addRow = (text = '', total = names[0], by = '', how = 'Number', kept = '', plus = '', negative = false) => {
      const row = document.createElement('div');
      row.className = 'statement-row';
      if (kept) {
        row.dataset.kept = kept;
        const shown = document.createElement('span');
        shown.className = 'statement-kept';
        shown.textContent = kept;
        row.append(shown, remove(row));
      } else {
        const words = document.createElement('input');
        words.type = 'text';
        words.className = 'statement-label';
        words.placeholder = 'Name of the line';
        words.setAttribute('aria-label', 'Name of the line');
        words.value = text;
        words.addEventListener('input', sync);
        const captioned = (caption, select) => {
          const wrap = document.createElement('label');
          wrap.className = 'statement-field';
          const text = document.createElement('span');
          text.textContent = caption;
          wrap.append(text, select);
          return wrap;
        };
        row.append(words, captioned('Total of', choose(names, 'statement-total', 'Total of', total)),
                   captioned('Plus', choose(names, 'statement-plus', 'Plus', plus, true)),
                   captioned('Divided by', choose(names, 'statement-by', 'Divided by', by, true)),
                   captioned('Counts as', choose(['Add', 'Subtract'], 'statement-sign', 'Counts as', negative ? 'Subtract' : 'Add')),
                   captioned('Shown as', choose(shows, 'statement-show', 'Shown as', how)), remove(row), below(row));
      }
      list.append(row);
    };
    const parse = line => {
      const outer = /^(.+?)\s*=\s*(.+?)\s*(?::\s*(percent|rate))?\s*$/.exec(line);
      if (!outer) return null;
      const subtract = /^0 - \((.*)\)$/.exec(outer[2]), body = subtract ? subtract[1] : outer[2];
      const found = /^(\()?data\[([^\]]+)\](?:\s*\+\s*data\[([^\]]+)\])?(?:\))?(?:\s*\/\s*data\[([^\]]+)\])?$/.exec(body);
      if (!found || (found[1] !== undefined) !== (found[3] !== undefined)) return null;
      return [outer[1], found[2], found[4] || '', outer[3] === 'percent' ? 'Percent' : outer[3] === 'rate' ? 'Rate' : 'Number', '', found[3] || '', !!subtract];
    };
    add.addEventListener('click', () => { if (names.length) { addRow(); sync(); } });
    return {input, read: () => input.value,
      setOptions(next) {
        if (JSON.stringify(next) === JSON.stringify(names)) return;
        names = next;
        const current = input.value;
        list.replaceChildren();
        for (const line of current ? current.split('\n') : []) { const parts = parse(line); if (parts && names.includes(parts[1]) && (!parts[5] || names.includes(parts[5]))) addRow(...parts); else addRow(undefined, undefined, undefined, undefined, line); }
      },
      set(value) {
        input.value = value;
        list.replaceChildren();
        if (!names.length) return;
        for (const line of value ? value.split('\n') : []) { const parts = parse(line); if (parts && names.includes(parts[1]) && (!parts[5] || names.includes(parts[5]))) addRow(...parts); else addRow(undefined, undefined, undefined, undefined, line); }
      }};
  });

  // One column to choose, or none.
  register('ColumnChoice', ({host, field, id}) => {
    const label = document.createElement('label');
    label.textContent = field.label;
    label.htmlFor = id;
    const input = document.createElement('select');
    input.id = id;
    // A choice parameter of the project that offers columns can pick the column, so one button regroups several plots.
    input.dataset.parameterChoice = '';
    input.dataset.wanted = '';
    input.addEventListener('change', () => { input.dataset.wanted = input.value; });
    host.append(label, input);
    let names = null;
    return {input,
      setOptions(next) {
        if (JSON.stringify(next) === JSON.stringify(names)) return;
        const keep = input.value;
        names = next;
        input.replaceChildren(new Option('None', ''), ...next.map(name => new Option(name, name)));
        input.value = keep;
        followParameters(input);
      },
      set(value) {
        input.dataset.wanted = value;
        if (String(value).startsWith('@') && ![...input.options].some(option => option.value === value))
          input.add(new Option('Parameter: ' + String(value).slice(1), value));
        input.value = value;
      }};
  });

  // A column of the table, or of the summary the table shows: the group, the totals, the ratios and the changes of the ratios.
  register('ShownColumnChoice', context => {
    const base = create('ColumnChoice', context);
    return {...base, setOptions(next, _, own = {}) {
      const group = own.tableGroup;
      if (!group) return base.setOptions(next);
      const separator = '\u001f';
      const shown = [group, ...(own.tableColumns ? own.tableColumns.split(separator).filter(name => name !== group) : [])];
      const ratios = (own.tableCalcs || '').split('\n').map(line => line.split('=')[0].trim()).filter(Boolean);
      shown.push(...ratios);
      if (own.tableDelta === 'true') shown.push(...ratios.map(name => '\u0394 ' + name));
      if (own.tablePercent === 'true') {
        const values = shown.slice(1).filter(name => !name.startsWith('\u0394 '));
        shown.push(...values.map(name => values.length === 1 ? 'Chg %' : name + ' Chg %'));
      }
      base.setOptions(shown);
    }};
  });

  // A numeric column of this table or of a table linked to it (named table.column), for a value that is divided by another table's total.
  register('LinkedNumberChoice', context => {
    const base = create('ColumnChoice', context);
    return {...base, setOptions(_, schema) { base.setOptions([...(schema?.numericColumns || []), ...(schema?.linkedNumeric || []), ...(schema?.linkedApart || [])]); }};
  });

  // A text column of this table or of a table linked to it (named table.column): the card names whichever value leads.
  register('LinkedColumnChoice', context => {
    const base = create('ColumnChoice', context);
    return {...base, setOptions(_, schema) { base.setOptions([...(schema?.columns || []), ...(schema?.linkedText || [])]); }};
  });

  // Table and matrix visuals: the engine sends the cells, this builds the HTML. A header click asks for a new sort.
  register('DataStage', () => {
    const cell = (tag, text, className) => {
      const node = document.createElement(tag);
      node.textContent = text;
      if (className) node.className = className;
      return node;
    };
    const row = (...cells) => {
      const tr = document.createElement('tr');
      tr.append(...cells);
      return tr;
    };
    let missingText = '—';   // what a missing value shows: the plot's setting
    const missing = () => cell('td', missingText, 'null-cell');
    // Conditional formatting: the colour a cell earns from a rule {rule, value, colour, column} and the range of its numbers.
    const tint = (hex, t) => {
      const [r, g, b] = [1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16));
      const mix = (c, mixed) => Math.round(255 + (c - 255) * mixed);
      return {background: `rgb(${mix(r, t)} ${mix(g, t)} ${mix(b, t)})`, dark: t > 0.55};
    };
    function paint(node, rule, number, low, high) {
      if (!rule || !Number.isFinite(number)) return;
      let t = 0;
      if (rule.rule === 'data bar') {
        // A bar as wide as the cell's share of its column's range, measured from zero when the column is all positive.
        const floor = Math.min(0, low), share = high > floor ? Math.max(0, (number - floor) / (high - floor)) : 0;
        node.style.background = `linear-gradient(90deg, ${rule.colour} ${share * 100}%, transparent ${share * 100}%)`;
        return;
      }
      if (rule.rule === 'bar beside value') {
        // The number keeps the left of the cell and the bar stands to its right, as wide as the cell's share of its column's range.
        const floor = Math.min(0, low), share = high > floor ? Math.max(0, (number - floor) / (high - floor)) : 0;
        node.classList.add('bar-beside');
        node.classList.toggle('from-right', rule.side === 'right');
        node.style.setProperty('--bar-share', (share * 100) + '%');
        node.style.setProperty('--bar-unit', share);
        node.style.setProperty('--bar-colour', rule.colour);
        return;
      }
      if (rule.rule === 'up and down arrows') {
        // A green arrow up for a rise and a red arrow down for a fall, before the number the cell shows.
        if (number === 0 || node.querySelector('.change-arrow')) return;
        const mark = document.createElement('span');
        mark.className = number > 0 ? 'rise' : 'fall';
        mark.textContent = number > 0 ? '\u25B2 ' : '\u25BC ';
        node.prepend(mark);
        return;
      }
      if (rule.rule === 'colour scale') t = high > low ? 0.08 + 0.92 * (number - low) / (high - low) : 0.5;
      else if (rule.rule === 'greater than') t = number > rule.value ? 0.45 : 0;
      else if (rule.rule === 'less than') t = number < rule.value ? 0.45 : 0;
      if (!t) return;
      const {background, dark} = tint(rule.colour, t);
      node.style.background = background;
      if (dark) node.style.color = '#fff';
    }
    // A table shows this many rows and scrolls the rest; zero shows them all, and its card grows to fit.
    // The table sits in a frame that scrolls, so the table itself keeps the full width of its card.
    const windowed = (node, rows) => {
      if (!(Number(rows) > 0)) return node;
      const frame = Object.assign(document.createElement('div'), {className: 'windowed-frame'});
      frame.style.setProperty('--table-rows', rows);
      node.classList.add('windowed');
      frame.append(node);
      return frame;
    };
    const changeColumns = new Set(['Change', 'Change %']);   // the columns a statement adds beside its periods
    const changeUpArrow = '▲', changeDownArrow = '▼', changeUpColour = '#1f8a4c', changeDownColour = '#c0392b';   // as a KPI card shows its change
    function table({columns, rows, children, raw, cf, cf2, cf3, cf4, totals, totalLabel, sort, descending, missing: shownAs}, ask) {
      missingText = shownAs ?? '—';
      const bounds = columns.map((column, c) => {
        const numbers = (raw || []).map(row => Number(row[c])).filter(Number.isFinite);
        return numbers.length ? [Math.min(...numbers), Math.max(...numbers)] : [0, 0];
      });
      const head = columns.map(({name, label, numeric}) => {
        const th = document.createElement('th');
        th.scope = 'col';
        if (numeric) th.className = 'numeric';
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = (label || name) + (sort === name ? (descending ? ' ▼' : ' ▲') : '');
        button.title = 'Sort by ' + (label || name);
        button.addEventListener('click', () => ask(name, sort === name && !descending));
        th.append(button);
        return th;
      });
      const body = rows.map((values, r) => row(...values.map((value, c) => {
        if (value === null) return missing();
        const td = cell('td', value, columns[c].numeric ? 'numeric' : '');
        // A change column leads with an arrow and the colour of the direction: up is green, down is red.
        if (changeColumns.has(columns[c].name) && raw?.[r]?.[c] !== null && raw?.[r]?.[c] !== undefined && Number(raw[r][c]) !== 0 && Number.isFinite(Number(raw[r][c]))) {
          const up = Number(raw[r][c]) > 0;
          const arrow = document.createElement('span');   // only the arrow carries the colour; the number keeps the table's own ink
          arrow.className = 'change-arrow';   // the Cells arrow rule leaves a cell that already has one
          arrow.textContent = (up ? changeUpArrow : changeDownArrow) + ' ';
          arrow.style.color = up ? changeUpColour : changeDownColour;
          td.prepend(arrow);
        }
        for (const rule of [cf, cf2, cf3, cf4])
          if (rule && (!rule.column || rule.column === columns[c].name) && raw[r][c] !== null) paint(td, rule, Number(raw[r][c]), ...bounds[c]);
        return td;
      })));
      const out = document.createElement('table');
      out.className = 'data-table';
      const thead = out.createTHead();
      thead.append(row(...head));
      out.createTBody().append(...body);
      // A row with detail rows carries a + that opens them under it, and a − that closes them again.
      (children || []).forEach((detail, r) => {
        if (!detail?.length || !body[r]?.firstChild) return;
        const toggle = document.createElement('button');
        let shown = [];
        const set = open => { toggle.textContent = open ? '\u2212' : '+'; toggle.setAttribute('aria-expanded', String(open)); };
        toggle.type = 'button';
        toggle.className = 'row-toggle';
        toggle.setAttribute('aria-label', 'Show the rows of ' + body[r].firstChild.textContent);
        set(false);
        toggle.addEventListener('click', () => {
          if (shown.length) { shown.forEach(line => line.remove()); shown = []; set(false); return; }
          shown = detail.map(values => {
            const line = row(...values.map((value, c) => value === null ? missing() : cell('td', value, columns[c].numeric ? 'numeric' : '')));
            line.className = 'detail-row';
            return line;
          });
          body[r].after(...shown);
          set(true);
        });
        body[r].firstChild.prepend(toggle);
      });
      if (totals) out.createTFoot().append(row(...totals.map((value, c) =>
        c === 0 && value === null ? cell('th', totalLabel[0].toUpperCase() + totalLabel.slice(1), 'total-label')
          : value === null ? cell('td', '') : cell('td', value, 'numeric'))));
      return out;
    }
    function matrix(data) {
      const {rows, columns, cells, values, low, high, rowTotals, columnTotals, grand, scale, cf} = data;
      missingText = data.missing ?? '—';
      const out = document.createElement('table');
      out.className = 'data-table matrix';
      const head = [cell('th', '', 'corner'), ...columns.map(name => cell('th', name, 'numeric'))];
      if (rowTotals) head.push(cell('th', 'Total', 'numeric total'));
      out.createTHead().append(row(...head));
      const span = high - low || 1;
      const body = rows.map((name, r) => {
        const tds = cells[r].map((text, c) => {
          if (text === null) return missing();
          const td = cell('td', text, 'numeric');
          if (cf) paint(td, cf, values[r][c], low, high);
          else if (scale) {
            const t = (values[r][c] - low) / span;
            td.style.background = `hsl(210 75% ${96 - 46 * t}%)`;
            if (t > 0.55) td.style.color = '#fff';
          }
          return td;
        });
        if (rowTotals) tds.push(cell('td', rowTotals[r] ?? '', 'numeric total'));
        return row(cell('th', name), ...tds);
      });
      out.createTBody().append(...body);
      if (columnTotals) {
        const tds = columnTotals.map(text => cell('td', text ?? '', 'numeric total'));
        if (rowTotals) tds.push(cell('td', grand ?? '', 'numeric total'));
        out.createTFoot().append(row(cell('th', 'Total'), ...tds));
      }
      return out;
    }
    // The Decomposition tree: each part opens into its parts by the next level. The engine sends the whole tree; opening is the browser's.
    function tree(data) {
      const {measure, statistic, levels, root} = data;
      const out = document.createElement('div');
      out.className = 'breakdown-tree';
      const head = document.createElement('p');
      head.className = 'tree-head';
      head.textContent = `${statistic[0].toUpperCase()}${statistic.slice(1)} of ${measure}: ${root.text}`;
      const rowOf = (node, tag) => {
        const line = document.createElement(tag);
        line.className = 'tree-row';
        const label = document.createElement('span');
        label.className = 'tree-label';
        label.textContent = node.label;
        const bar = document.createElement('span');
        bar.className = 'tree-bar';
        const fill = document.createElement('i');
        fill.style.width = `${Math.min(100, node.share * 100)}%`;
        bar.append(fill);
        const value = document.createElement('span');
        value.className = 'tree-value';
        value.textContent = node.text ?? '';
        const share = document.createElement('span');
        share.className = 'tree-share';
        share.textContent = `${Math.round(node.share * 100)}%`;
        line.append(label, bar, value, share);
        return line;
      };
      const branch = (nodes, hidden, depth) => {
        const list = document.createElement('ul');
        list.className = 'tree-level';
        if (levels[depth]) list.dataset.level = `by ${levels[depth]}`;
        for (const node of nodes) {
          const item = document.createElement('li');
          if (node.children.length) {
            const part = document.createElement('details');
            part.open = depth === 0;
            const summary = document.createElement('summary');
            summary.append(rowOf(node, 'span'));
            part.append(summary, branch(node.children, node.hidden, depth + 1));
            item.append(part);
          } else item.append(rowOf(node, 'span'));
          list.append(item);
        }
        if (hidden) {
          const more = document.createElement('li');
          more.className = 'tree-more';
          more.textContent = `${hidden} smaller ${hidden === 1 ? 'part is' : 'parts are'} not shown`;
          list.append(more);
        }
        return list;
      };
      out.append(head, branch(root.children, root.hidden, 0));
      return out;
    }
    // Key influencers: the column values that raise or lower the number the most, strongest first.
    function influencers(data) {
      const {measure, items} = data;
      const out = document.createElement('div');
      out.className = 'breakdown-influencers';
      if (!items.length) {
        const none = document.createElement('p');
        none.textContent = `No column value moves ${measure} enough to be ranked. A value needs enough rows, and a column with very many different values is read as a label.`;
        out.append(none);
        return out;
      }
      for (const item of items) {
        const card = document.createElement('article');
        card.className = 'influencer';
        card.dataset.direction = item.higher ? 'higher' : 'lower';
        const title = document.createElement('h4');
        title.textContent = `When ${item.column} is ${item.value}`;
        const body = document.createElement('p');
        const change = item.change === null ? '' : `${Math.abs(item.change).toFixed(1)}% ${item.higher ? 'higher' : 'lower'} than the ${item.others} of the other rows`;
        body.textContent = `${measure} averages ${item.average}${change ? ', ' + change : ''} (${item.rows} rows).`;
        const bar = document.createElement('span');
        bar.className = 'influence-bar';
        const fill = document.createElement('i');
        fill.style.width = `${Math.max(2, item.share * 100)}%`;
        bar.append(fill);
        bar.title = `Strength ${item.strength.toFixed(1)}`;
        card.append(title, body, bar);
        out.append(card);
      }
      return out;
    }
    return {
      show(tile, summary, ask) {
        const image = tile.querySelector('img');
        image.hidden = true;
        tile.querySelector('.chart-expand').hidden = true;
        const frame = document.createElement('div');
        frame.className = 'data-visual';
        frame.tabIndex = 0;
        frame.append(summary.table ? windowed(table(summary.table, ask), summary.visible) : summary.tree ? tree(summary.tree) : summary.influencers ? influencers(summary.influencers) : matrix(summary.matrix));
        image.after(frame);
      }
    };
  });

  // The bar chart race. The engine sends a table of steps (time) by categories; this draws it, ranks the categories at every
  // step and eases bar length and rank between steps. Playback state lives here, not in the tile, so redrawing the page
  // (a style change, a slicer) keeps the position and keeps playing.
  register('RaceStage', ({autoplay = () => true}) => {
    const NS = 'http://www.w3.org/2000/svg';
    const frame = {width: 960, height: 540};
    const unit = frame.height / 36;                  // one text size; every margin below is a multiple of it
    const margin = {top: 2 * unit, left: 11 * unit, right: 6 * unit};
    // The bottom is two bands: the axis (ticks, numbers, label), sized from the settings, and under it a band reserved
    // for the clock, so nothing the data or the settings do can reach it.
    const clockSize = 2.6 * unit, clockBand = 1.25 * clockSize, tickGap = 1.1, labelGap = 1.6, slantGap = 1.2, descent = 0.4;
    const rowFill = 0.78;                            // share of a row the bar fills; the rest is the gap
    const hueStep = 137.508;                         // golden angle: neighbouring names never share a colour
    const views = new Map();
    const make = (name, attrs, parent) => {
      const node = document.createElementNS(NS, name);
      for (const [key, value] of Object.entries(attrs || {})) node.setAttribute(key, value);
      parent?.append(node);
      return node;
    };
    const ease = t => t * t * (3 - 2 * t);
    const lerp = (a, b, t) => a + (b - a) * t;
    // Mirrors number_scales in NumberFormat.h: the divisor and the letter for each scale.
    const numberScales = {none: [1, ''], thousands: [1e3, 'K'], millions: [1e6, 'M'], billions: [1e9, 'B']};
    function formatter({style, decimals, grouping, currency, scale = 'none', showUnit = true}) {
      const [divisor, suffix] = style === 'percent' ? numberScales.none : numberScales[scale] || numberScales.none;
      if (divisor !== 1) {
        const scaled = formatter({style, decimals: style === 'general' ? 1 : decimals, grouping, currency, scale: 'none'});
        return value => scaled(value / divisor) + (showUnit === false ? '' : suffix);
      }
      const options = {useGrouping: grouping};
      if (style === 'general') options.maximumFractionDigits = 3;
      else {
        options.minimumFractionDigits = options.maximumFractionDigits = decimals;
        if (style === 'percent') options.style = 'percent';
        if (style === 'currency') Object.assign(options, {style: 'currency', currency});
      }
      return new Intl.NumberFormat(undefined, options).format;
    }
    const axisLine = unit / 12, gridLine = unit / 16, tickBase = 0.3, outlineBase = 0.1;   // widths and lengths, in text units, at 100%
    const minorDefault = 5;                           // minor divisions when the grid asks for them and gives no count
    const tickText = (kind, base) => {                // how the value-axis numbers read; 'auto' follows the column's own format
      const plain = (value, digits) => new Intl.NumberFormat(undefined, {useGrouping: false, maximumFractionDigits: digits}).format(value);
      if (kind === 'integer') return value => Math.round(value).toLocaleString();
      if (kind === 'plain') return value => plain(value, 6);
      if (kind === 'percent') return value => plain(value * 100, 3) + '%';
      if (kind === 'scientific') return value => value.toExponential(2);
      if (kind === 'grouped') return value => new Intl.NumberFormat('en-US', {maximumFractionDigits: 6}).format(value);
      if (kind === 'compact') return value => new Intl.NumberFormat('en-US', {notation: 'compact', maximumFractionDigits: 1}).format(value);
      if (kind === 'engineering') return value => {
        const power = value ? Math.floor(Math.log10(Math.abs(value)) / 3) * 3 : 0;
        return plain(value / 10 ** power, 3) + (power ? 'e' + power : '');
      };
      return base;
    };
    const maxTicks = 8, tickTarget = 4;               // value-axis lines: aim for this many, never more than the pool
    const niceStep = raw => {                          // 1, 2 or 5 times a power of ten, at or above raw
      const power = 10 ** Math.floor(Math.log10(raw));
      return power * ([1, 2, 5, 10].find(m => m * power >= raw) || 10);
    };
    const flag = (settings, key, fallback) => settings[key] === undefined ? fallback : settings[key] === 'true';
    const scaled = (settings, key) => (Number(settings[key]) || 100) / 100;
    const timeText = value => String(Math.round(value * 1000) / 1000);

    function create(key) {
      const listeners = new Set();
      const view = {key, signature: '', pos: 0, playing: false, settings: {}, steps: 0, svg: null};
      let data, rows = [], ranks, maxima, clock, text, tick = 0, format, axis;
      const notify = () => { for (const listener of listeners) listener(view); };
      const top = () => Math.min(Number(view.settings.raceTop) || 10, data.names.length);
      const stepMs = () => view.stepMs / ((Number(view.settings.raceSpeed) || 100) / 100);

      function build(summary) {
        data = summary.race;
        view.steps = data.times.length;
        format = formatter(summary.format);
        view.stepMs = summary.stepMs;
        const {names, values} = data;
        // The order of the categories at every step, largest first; a missing value ranks last.
        ranks = values.map(row => {
          const order = names.map((_, n) => n).sort((a, b) => (row[b] ?? -Infinity) - (row[a] ?? -Infinity) || a - b);
          const rank = new Array(names.length);
          order.forEach((n, position) => { rank[n] = row[n] == null ? names.length : position; });
          return rank;
        });
        maxima = values.map(row => Math.max(...row.map(v => v ?? 0), Number.MIN_VALUE));
        const svg = view.svg || make('svg', {class: 'race-stage', role: 'img', preserveAspectRatio: 'xMidYMid meet'});
        svg.setAttribute('viewBox', `0 0 ${frame.width} ${frame.height}`);
        svg.replaceChildren();
        // Everything behind the bars lives in one group drawn first, so grid lines and the clock never cross a bar.
        const back = make('g', {class: 'race-back'}, svg);
        clock = make('text', {x: frame.width - margin.right, y: frame.height - clockSize * 0.25,
          'text-anchor': 'end', 'font-size': clockSize, 'font-weight': 700, class: 'race-clock'}, back);
        axis = {
          back,
          lines: Array.from({length: maxTicks}, () => make('line', {}, back)),
          figures: Array.from({length: maxTicks}, () => make('text', {'text-anchor': 'middle'}, back)),
          line: [make('line', {}, back), make('line', {}, back)],      // the left and bottom axis lines
          ticks: [], minor: [], rows: [],                              // tick marks, minor grid and horizontal grid, grown on demand
          x: make('text', {'text-anchor': 'middle'}, back),
          y: make('text', {'text-anchor': 'middle'}, back)
        };
        rows = names.map((name, n) => {
          const group = make('g', {}, svg);
          const bar = make('rect', {x: margin.left, height: 1, rx: unit / 4, fill: `hsl(${(n * hueStep) % 360} 58% 52%)`}, group);
          const label = make('text', {x: margin.left - unit / 2, 'text-anchor': 'end', 'font-size': unit}, group);
          const figure = make('text', {'font-size': unit * 0.9}, group);
          label.textContent = name;
          return {group, bar, label, figure};
        });
        text = make('text', {x: margin.left, y: unit * 1.2, 'font-size': unit * 1.1, 'font-weight': 600, class: 'race-title'}, svg);
        svg.setAttribute('aria-label', summary.caption + ', ' + data.times.length + ' steps');
        view.svg = svg;
        svg.addEventListener('click', () => view.toggle());
        return svg;
      }

      function draw() {
        if (!data) return;
        const last = view.steps - 1;
        const i = Math.min(Math.floor(view.pos), last), j = Math.min(i + 1, last), f = ease(view.pos - i);
        const shown = top();
        const set = view.settings;
        const tickScale = scaled(set, 'tickSize'), labelScale = scaled(set, 'labelSize');
        const axisSpace = unit * (tickBase * scaled(set, 'tickLength') + (tickGap + labelGap) * tickScale +
                                   descent * labelScale + (Number(set.xTickAngle) ? slantGap : 0));
        const plotBottom = frame.height - clockBand - axisSpace;
        const row = (plotBottom - margin.top) / shown;
        const room = frame.width - margin.left - margin.right;
        const scale = lerp(maxima[i], maxima[j], f);
        const opacity = set.seriesOpacity === undefined ? 1 : Number(set.seriesOpacity) / 100;
        const ink = set.ink || '#5b6b7b', gridInk = set.gridColour || '#d5dde6';
        const tick = tickText(set.numbers, format);
        const step = niceStep(scale / tickTarget), tickSize = unit * 0.8 * scaled(set, 'tickSize'), labelSize = unit * scaled(set, 'labelSize');
        const inkOf = scaled(set, 'axisWidth');
        const pooled = (list, n, parent, name = 'line') => {
          while (list.length < n) list.push(make(name, {}, parent));
          list.forEach((node, k) => node.setAttribute('display', k < n ? '' : 'none'));
          return list.slice(0, n);                 // only the lines in use; the rest stay hidden
        };
        const drawn = flag(set, 'axes', true);
        const left = margin.left, bottom = plotBottom, ceiling = margin.top, right = frame.width - margin.right;
        [[left, ceiling, left, bottom], [left, bottom, right, bottom]].forEach(([x1, y1, x2, y2], k) => {
          const line = axis.line[k];
          line.setAttribute('display', drawn ? '' : 'none');
          for (const [name, value] of Object.entries({x1, y1, x2, y2, stroke: ink, 'stroke-width': axisLine * inkOf})) line.setAttribute(name, value);
        });
        const gridStroke = {stroke: gridInk, 'stroke-width': gridLine * scaled(set, 'gridWidth'),
          'stroke-opacity': set.gridOpacity === undefined ? 1 : Number(set.gridOpacity) / 100};
        const gridAt = (node, x1, y1, x2, y2, extra = {}) => {
          for (const [name, value] of Object.entries({x1, y1, x2, y2, ...gridStroke, ...extra})) node.setAttribute(name, value);
        };
        const stops = [];
        for (let k = 0; k * step <= scale && k < maxTicks; ++k) stops.push(k * step);
        const verticalGrid = flag(set, 'xGrid', false), horizontalGrid = flag(set, 'yGrid', false);
        pooled(axis.lines, verticalGrid ? stops.length : 0, axis.back).forEach((line, k) => {
          const x = left + stops[k] / scale * room;
          gridAt(line, x, ceiling, x, bottom);
        });
        const divisions = flag(set, 'minorGrid', false) ? Number(set.gridDivisions) || minorDefault : 1;
        const minorStops = [];
        if (divisions > 1) for (const stop of stops) for (let d = 1; d < divisions; ++d) {
          const at = stop + step * d / divisions;
          if (at <= scale) minorStops.push(at);
        }
        pooled(axis.minor, minorStops.length, axis.back).forEach((line, k) =>
          gridAt(line, left + minorStops[k] / scale * room, ceiling, left + minorStops[k] / scale * room, bottom,
                 {stroke: set.minorColour || gridInk, 'stroke-dasharray': `${unit / 6} ${unit / 6}`}));
        pooled(axis.rows, horizontalGrid ? shown + 1 : 0, axis.back).forEach((line, k) => {
          const y = ceiling + k * row;
          gridAt(line, left, y, right, y);
        });
        const tickLong = unit * tickBase * scaled(set, 'tickLength');
        const showTicks = flag(set, 'xTicks', true);
        pooled(axis.ticks, drawn && showTicks ? stops.length : 0, axis.back).forEach((line, k) => {
          const x = left + stops[k] / scale * room;
          for (const [name, value] of Object.entries({x1: x, y1: bottom, x2: x, y2: bottom + tickLong, stroke: ink,
                                                      'stroke-width': axisLine * inkOf})) line.setAttribute(name, value);
        });
        const tickAngle = Number(set.xTickAngle) || 0;
        const textGap = tickLong + tickGap * unit * tickScale;
        axis.figures.forEach((figure, k) => {
          const visible = showTicks && k < stops.length;
          figure.setAttribute('display', visible ? '' : 'none');
          if (!visible) return;
          const x = left + stops[k] / scale * room, y = bottom + textGap;
          figure.setAttribute('x', x); figure.setAttribute('y', y);
          figure.setAttribute('font-size', tickSize); figure.setAttribute('fill', ink);
          figure.setAttribute('text-anchor', tickAngle ? (tickAngle < 0 ? 'end' : 'start') : 'middle');
          figure.setAttribute('transform', tickAngle ? `rotate(${tickAngle} ${x} ${y - tickSize * 0.35})` : '');
          figure.textContent = tick(stops[k]);
        });
        const labelY = bottom + textGap + labelGap * unit * tickScale + (tickAngle ? slantGap * unit : 0);
        const labelAngle = Number(set.xLabelAngle) || 0, centre = left + room / 2;
        axis.x.setAttribute('x', centre); axis.x.setAttribute('y', labelY);
        axis.x.setAttribute('transform', labelAngle ? `rotate(${labelAngle} ${centre} ${labelY})` : '');
        axis.x.textContent = set.xLabel || ''; axis.x.setAttribute('font-size', labelSize); axis.x.setAttribute('fill', ink);
        const sideAngle = -90 + (Number(set.yLabelAngle) || 0), middle = ceiling + (bottom - ceiling) / 2;
        axis.y.setAttribute('transform', `translate(${unit} ${middle}) rotate(${sideAngle})`);
        axis.y.textContent = set.yLabel || ''; axis.y.setAttribute('font-size', labelSize); axis.y.setAttribute('fill', ink);
        data.names.forEach((_, n) => {
          const {group, bar, label, figure} = rows[n];
          const a = data.values[i][n], b = data.values[j][n];
          const rank = lerp(ranks[i][n], ranks[j][n], f);
          if ((a == null && b == null) || rank >= shown) { group.setAttribute('display', 'none'); return; }
          const value = lerp(a ?? 0, b ?? 0, f);
          const y = margin.top + rank * row;
          const width = Math.max(value / scale * room, 0);
          group.removeAttribute('display');
          group.setAttribute('opacity', Math.min(1, shown - rank) * opacity);
          bar.setAttribute('y', y + row * (1 - rowFill) / 2);
          bar.setAttribute('height', row * rowFill);
          bar.setAttribute('width', width);
          label.setAttribute('y', y + row / 2 + unit * 0.35);
          label.setAttribute('display', flag(set, 'yTicks', true) ? '' : 'none');
          label.setAttribute('font-size', tickSize);
          label.setAttribute('fill', ink);
          const nameAngle = Number(set.yTickAngle) || 0, nameX = margin.left - unit / 2, nameY = y + row / 2 + unit * 0.35;
          label.setAttribute('transform', nameAngle ? `rotate(${nameAngle} ${nameX} ${nameY})` : '');
          bar.setAttribute('stroke', set.barOutline === undefined ? 'none' : ink);
          bar.setAttribute('stroke-width', unit * outlineBase * scaled(set, 'barOutline'));
          figure.setAttribute('x', margin.left + width + unit / 2);
          figure.setAttribute('y', y + row / 2 + unit * 0.32);
          figure.textContent = format(value);
        });
        clock.textContent = timeText(data.times[Math.round(view.pos)]);
        text.textContent = '';
      }

      function frameLoop(stamp) {
        if (!view.playing) return;
        if (!view.svg?.isConnected) { requestAnimationFrame(frameLoop); return; }  // the page is redrawing; wait for the tile
        const elapsed = tick ? Math.min(stamp - tick, 100) : 0;
        tick = stamp;
        view.pos += elapsed / stepMs();
        const last = view.steps - 1;
        if (view.pos >= last) {
          if (view.settings.raceLoop === 'true') view.pos = 0;
          else { view.pos = last; view.playing = false; }
        }
        draw();
        notify();
        if (view.playing) requestAnimationFrame(frameLoop);
      }

      Object.assign(view, {
        load(summary, settings) {
          view.settings = settings || {};
          const signature = [summary.race.times.length, summary.race.names.length, summary.race.times[0],
            summary.race.times.at(-1), summary.race.values.reduce((sum, r) => sum + r.reduce((s, v) => s + (v ?? 0), 0), 0)].join('|');
          if (signature !== view.signature) {
            view.signature = signature;
            view.pos = 0;
            view.playing = false;
            build(summary);
            draw();
            if (autoplay()) setTimeout(() => view.play());   // a new race plays once by itself, unless the application settings say not to
            return view.svg;
          }
          draw();
          return view.svg;
        },
        play() {
          if (view.steps < 2) return;
          if (view.pos >= view.steps - 1) view.pos = 0;
          view.playing = true;
          tick = 0;
          requestAnimationFrame(frameLoop);
          notify();
        },
        pause() { view.playing = false; notify(); },
        toggle() { view.playing ? view.pause() : view.play(); },
        seek(position) { view.pos = Math.max(0, Math.min(position, view.steps - 1)); draw(); notify(); },
        timeAt: position => data ? timeText(data.times[Math.round(position)]) : '',
        listen(listener) { listeners.add(listener); return () => listeners.delete(listener); }
      });
      return view;
    }

    return {
      // Draw one race into a tile, in place of the picture, reusing the playing view of the same visual.
      show(tile, key, summary, settings) {
        let view = views.get(key);
        if (!view) views.set(key, view = create(key));
        const svg = view.load(summary, settings);
        const image = tile.querySelector('img');
        image.hidden = true;
        tile.querySelector('.chart-expand').hidden = true;
        image.after(svg);
        return view;
      },
      view: key => views.get(key),
      // A view whose visual left the page stops playing.
      keep(keys) {
        for (const [key, view] of views) if (!keys.has(key)) { view.pause(); views.delete(key); }
      }
    };
  });

  // Any still chart can animate: the engine sends one picture per value of the chosen column, and this steps through them
  // in the chart's own tile. A view offers what the player below needs: play, pause, seek, steps, position and listeners.
  register('FrameStage', ({autoplay = () => true}) => {
    const views = new Map();
    function create(key) {
      const listeners = new Set();
      const view = {key, signature: '', pos: 0, playing: false, settings: {}, steps: 0, image: null, urls: []};
      let data, timer = 0;
      const notify = () => { for (const listener of listeners) listener(view); };
      const stepMs = () => view.stepMs / ((Number(view.settings.animateSpeed) || 100) / 100);
      const paint = () => {
        if (!data || !view.image?.isConnected) return;
        const i = Math.round(view.pos);
        view.urls[i] ??= URL.createObjectURL(new Blob([data.frames[i]], {type: 'image/svg+xml'}));
        view.image.src = view.urls[i];
      };
      const loop = () => {
        clearTimeout(timer);
        if (!view.playing) return;
        timer = setTimeout(() => {
          view.pos += 1;
          if (view.pos >= view.steps) {
            if (view.settings.animateLoop === 'true') view.pos = 0;
            else { view.pos = view.steps - 1; view.playing = false; }
          }
          paint();
          notify();
          loop();
        }, stepMs());
      };
      Object.assign(view, {
        load(summary, settings, image) {
          view.settings = settings || {};
          view.image = image;
          const signature = [summary.frames.length, summary.times[0], summary.times.at(-1),
            summary.frames.reduce((sum, frame) => sum + frame.length, 0)].join('|');
          const fresh = signature !== view.signature;
          if (fresh) {
            for (const url of view.urls) if (url) URL.revokeObjectURL(url);
            Object.assign(view, {signature, urls: [], pos: 0, playing: false, steps: summary.frames.length, stepMs: summary.stepMs});
            data = summary;
          }
          paint();
          if (fresh && autoplay()) setTimeout(() => view.play());   // a new animation plays once by itself, unless the application settings say not to
        },
        play() {
          if (view.steps < 2) return;
          if (view.pos >= view.steps - 1) view.pos = 0;
          view.playing = true;
          loop();
          notify();
        },
        pause() { view.playing = false; clearTimeout(timer); notify(); },
        toggle() { view.playing ? view.pause() : view.play(); },
        seek(position) { view.pos = Math.max(0, Math.min(Math.round(position), view.steps - 1)); paint(); notify(); },
        timeAt: position => data ? data.times[Math.round(position)] : '',
        listen(listener) { listeners.add(listener); return () => listeners.delete(listener); }
      });
      return view;
    }
    return {
      show(image, key, summary, settings) {
        let view = views.get(key);
        if (!view) views.set(key, view = create(key));
        view.load(summary, settings, image);
        return view;
      },
      view: key => views.get(key),
      keep(keys) { for (const [key, view] of views) if (!keys.has(key)) { view.pause(); views.delete(key); } }
    };
  });

  // Play, restart and a position slider for the selected race, in the inspector's Race section.
  register('RacePlayer', ({host}) => {
    const play = button('Play', 'Play or pause the animation');
    const restart = button('Restart', 'Back to the first step');
    const slider = document.createElement('input');
    slider.type = 'range';
    slider.min = 0;
    slider.step = 'any';
    slider.setAttribute('aria-label', 'Position in the animation');
    const readout = document.createElement('output');
    const row = document.createElement('div');
    row.className = 'race-player';
    const buttons = document.createElement('div');
    buttons.className = 'race-player-buttons';
    buttons.append(play, restart);
    row.append(buttons, slider, readout);
    (host.querySelector(':scope > summary') || host.firstChild).after(row);
    let view, stop;
    const paint = () => {
      play.textContent = view.playing ? 'Pause' : 'Play';
      slider.max = view.steps - 1;
      slider.value = view.pos;
      readout.textContent = view.timeAt(view.pos);
    };
    play.addEventListener('click', () => view?.toggle());
    restart.addEventListener('click', () => { view?.seek(0); });
    slider.addEventListener('input', () => { view?.pause(); view?.seek(Number(slider.value)); });
    return {
      sync(next) {
        if (next === view) { if (view) paint(); return; }
        stop?.();
        view = next;
        row.hidden = !view;
        if (!view) return;
        stop = view.listen(paint);
        paint();
      }
    };
  });
  // Every single-choice list in the editor is one control: a button that opens the searchable list, so a choice is
  // made the same way everywhere and never depends on a browser's own popup. A list that must stay native says so.
  function adopt(root) {
    for (const select of root.querySelectorAll('select:not([multiple]):not([data-native])'))
      picker(select, undefined, false, !select.hasAttribute('data-searchable'));
  }
  function syncPickers(container) {
    for (const input of container.querySelectorAll('select[data-searchable]'))
      create('SearchableDropdown', {input}).sync();
  }
  // The choice parameters of the project, which a choice setting can follow; the editor refreshes them with each report.
  let choiceParameters = [];
  // Gives a choice list one option for each choice parameter, keeping what was picked. The lists are built before the
  // project reports its parameters, and again whenever it adds or removes one, so every list follows the current names.
  function followParameters(select) {
    const picked = select.value;
    for (const option of [...select.options]) if (option.value.startsWith('@')) option.remove();
    for (const name of choiceParameters) select.add(new Option('Parameter: ' + name, '@' + name));
    const wanted = select.dataset.wanted;
    if (wanted?.startsWith('@') && [...select.options].some(option => option.value === wanted)) select.value = wanted;
    else if ([...select.options].some(option => option.value === picked)) select.value = picked;
  }
  function setParameterNames(names) {
    choiceParameters = names;
    for (const select of document.querySelectorAll('select[data-parameter-choice]')) followParameters(select);
  }
  return {create, resolve, columnType, makeDraggable, register, syncPickers, adopt,
          parameterNames: () => choiceParameters, setParameterNames};
})();
