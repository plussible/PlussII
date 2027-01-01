// What one plot of a page shows: its title, summary cards, picture or table, and the marks a click can pick. The editor draws its
// canvas with these functions and a shared page draws the same canvas with them, so the two cannot look different.
const BITiles = (() => {
function foldShape(tile, foldVar) {
  // Cuts the top right corner of a card along a diagonal whose two joins with the card's edges are rounded like its other corners,
  // lays a flap of the fold colour on the cut, and draws the card's border round the whole outline.
  const draw = () => {
    if (!tile.classList.contains('folded')) { tile.style.clipPath = ''; tile.style.removeProperty('--fold-art'); return; }
    const cs = getComputedStyle(tile), box = tile.getBoundingClientRect(), w = box.width, h = box.height;
    if (!w || !h) return;
    const probe = document.createElement('i');
    probe.style.cssText = 'position:absolute;visibility:hidden;width:var(--fold-size)';
    tile.append(probe);
    const s = probe.getBoundingClientRect().width;
    probe.remove();
    const rho = parseFloat(cs.borderBottomLeftRadius) || 0, r = Math.min(rho, s / 2), q = r / Math.SQRT2;
    const d = `M${rho} 0L${w - s - r} 0Q${w - s} 0 ${w - s + q} ${q}L${w - q} ${s - q}Q${w} ${s} ${w} ${s + r}L${w} ${h - rho}` +
      `Q${w} ${h} ${w - rho} ${h}L${rho} ${h}Q0 ${h} 0 ${h - rho}L0 ${rho}Q0 0 ${rho} 0Z`;
    const flap = cs.getPropertyValue(foldVar).trim(), line = cs.borderTopColor;
    const art = `<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">` +
      `<path d="M${w - s} 0L${w - s} ${s}L${w} ${s}Z" fill="${flap}"/><path d="${d}" fill="none" stroke="${line}" stroke-width="${2 * (parseFloat(cs.borderTopWidth) || 1)}"/></svg>`;
    // A blob address, not a data address: the editor's content policy lets a page draw images from itself and from blobs only.
    if (tile.foldArt) URL.revokeObjectURL(tile.foldArt);
    tile.foldArt = URL.createObjectURL(new Blob([art], {type: 'image/svg+xml'}));
    tile.style.setProperty('--fold-art', `url("${tile.foldArt}")`);
    tile.style.setProperty('--fold-inset', `-${cs.borderTopWidth}`);
    tile.style.clipPath = `path('${d}')`;
  };
  draw();
  if (!tile.foldWatch) { tile.foldWatch = new ResizeObserver(draw); tile.foldWatch.observe(tile); }
}

function plotTitle({group, measure, z}) {
  return z ? [group, measure, z].join(' × ') : group && group !== measure ? measure + ' by ' + group : measure;
}

// env: report() the current report, stages {race, data, frame}, command(action, params), pick() the current pick, settings() the
// report settings, and hover {cancel, hide, later(target, key, x, y)}.
function create(env) {
  const cur = () => env.report();
  // Double-click the title of a plot to write it in place: Enter or leaving the title saves it as the plot's title, Escape keeps the old one.
  function titleEdit(tile, page) {
    const caption = tile.querySelector('figcaption');
    if (!env.edit || !caption) return;
    caption.titlePage = page;
    if (caption.titleBound) return;
    caption.titleBound = true;
    caption.addEventListener('dblclick', event => {
      event.stopPropagation();
      const owner = caption.titlePage, was = caption.textContent;
      caption.contentEditable = 'plaintext-only';
      caption.focus();
      getSelection().selectAllChildren(caption);
      let done = false;
      const finish = save => {
        if (done) return;
        done = true;
        caption.contentEditable = 'false';
        const text = caption.textContent.trim();
        if (!save || text === was.trim()) { caption.textContent = was; return; }
        const visual = Number(tile.dataset.visual);
        const change = async () => {
          // A click that began this edit may still be selecting the plot; a command sent meanwhile would be dropped, so wait for it.
          await env.idle();
          if (Number(cur().pages[cur().active].selected) !== visual) await env.command('selectVisual', {visual});
          env.command('formatChart', {colour: owner.colour || '', settings: JSON.stringify({...(owner.settings || {}), title: text, showTitle: 'true'})});
        };
        change();
      };
      caption.addEventListener('blur', () => finish(true), {once: true});
      caption.addEventListener('keydown', key => {
        if (key.key === 'Enter') { key.preventDefault(); finish(true); caption.blur(); }
        else if (key.key === 'Escape') { finish(false); caption.blur(); }
      });
    });
  }
  function renderPlot(tile, page, summary) {
    titleEdit(tile, page);
    // The engine resolves the project, page and visual settings; the tile wears what it resolved, whatever it holds.
    tile.style.setProperty('--tile-background', (page.effective || {}).background || '');
    tile.style.setProperty('--tile-ink', (page.effective || {}).ink || '');
    // A coloured top edge and a folded corner, when the plot's style asks for them.
    const look = page.effective || {};
    tile.style.setProperty('--tile-edge', look.cardEdge === 'true' ? look.cardEdgeColour || '#2f7de1' : '');
    tile.style.setProperty('--tile-fold', look.cardFold === 'true' ? look.cardFoldColour || '#1d3f73' : '');
    tile.classList.toggle('edged', look.cardEdge === 'true');
    for (const side of ['left', 'right', 'bottom']) tile.classList.toggle('edge-' + side, look.cardEdgeSide === side);
    tile.classList.toggle('no-rule', look.cardRule === 'false');
    tile.style.setProperty('--card-margin', look.cardMargin === undefined || look.cardMargin === '' ? '' : look.cardMargin + 'px');
    tile.classList.toggle('folded', look.cardFold === 'true');
    tile.classList.toggle('solo', look.cardSolo === 'true');
    // The card's own border, content alignment, text colour and font: each stands in a variable the card's frame reads.
    const border = look.cardBorder || 'thin';
    tile.style.setProperty('--card-border-style', border === 'none' ? 'none' : border === 'dashed' ? 'dashed' : 'solid');
    tile.style.setProperty('--card-border-width', border === 'bold' ? '.2rem' : '1px');
    if (look.cardBorderColour) tile.style.setProperty('--card-border-colour', look.cardBorderColour); else tile.style.removeProperty('--card-border-colour');   // unset, the stylesheet's colour shows
    tile.style.setProperty('--card-align', {left: 'flex-start', centre: 'center', right: 'flex-end'}[look.cardAlign || 'centre']);
    tile.style.setProperty('--card-text-align', {left: 'left', centre: 'center', right: 'right'}[look.cardAlign || 'centre']);
    tile.style.setProperty('--card-ink', look.cardInk || '');
    tile.style.setProperty('--card-font', {serif: 'Georgia, serif', monospace: 'ui-monospace, monospace', rounded: 'ui-rounded, system-ui, sans-serif'}[look.cardFont] || '');
    foldShape(tile, '--tile-fold');
    if (summary.race) return renderRace(tile, page, summary);
    if (summary.data) return renderData(tile, page, summary);
    // A KPI card names itself from its aggregate and column; a plot names itself from its bindings.
    const autoTitle = summary.caption || plotTitle(page);
    const metric = (label, value, formatted = false) => {
      const card = document.createElement('div');
      const title = document.createElement('span');
      const figure = document.createElement('strong');
      title.textContent = label;
      figure.textContent = formatted ? value : Number(value).toLocaleString();
      card.append(title, figure);
      return card;
    };
    const settings = page.effective || page.settings || {};
    const cards = tile.querySelector('.report-metrics');
    cards.replaceChildren();
    if (settings.showTotal !== 'false' && summary.total !== undefined) cards.append(metric('Total ' + page.measure, summary.total, summary.formatted));
    if (settings.showAverage !== 'false' && summary.average !== undefined) cards.append(metric('Average ' + page.measure, summary.average, summary.formatted));
    if (settings.showRows !== 'false') cards.append(metric('Rows', summary.rows));
    cards.hidden = summary.card || settings.showCards === 'false' || !cards.childElementCount;
    const title = settings.title || autoTitle;
    const subset = summary.shown < summary.categories
      ? [summary.window, summary.shown, 'of', summary.categories, summary.unit].join(' ') : '';
    const caption = tile.querySelector('figcaption');
    caption.dataset.align = settings.titleAlign || 'left';
    caption.style.setProperty('--title-factor', settings.titleSize ? Number(settings.titleSize) / 100 : 1);
    caption.textContent = [settings.showTitle === 'false' ? '' : title, subset].filter(Boolean).join(' · ');
    if (settings.showTitle !== 'false' && settings.subtitle) {
      const subtitle = document.createElement('small');
      subtitle.textContent = settings.subtitle;
      caption.append(subtitle);
    }
    caption.hidden = !caption.textContent;
    const image = tile.querySelector('img');
    image.alt = [title, subset].filter(Boolean).join(' · ');
    image.src = URL.createObjectURL(new Blob([summary.svg], {type: 'image/svg+xml'}));
    if (summary.frames) env.stages.frame.show(image, cur().active + ':' + tile.dataset.visual, summary, settings);
    bindPicks(tile, image, summary, Number(tile.dataset.visual));
    boxHandle(tile, image, summary, page);
    return image.src;
  }
  const svgNamespace = 'http://www.w3.org/2000/svg';
  // The boxes on a number card (its trend and its text boxes) are inline boxes placed anywhere on the card, as four shares of it: drag a box's body to move it (the
  // pointer shows a move cursor), drag its bottom-right corner to resize it (a diagonal resize cursor), double-click a text box to write in it, and double-click an
  // empty place on the card to add a text box there. A box snaps to the card's middle and edges and to the other boxes; hold Alt to place it freely.
  const snapReach = 0.015;      // how close, as a share of the card, a box's edge comes to a line before it catches
  const padStep = 0.01;      // a text box's padding changes by this share of the card height
  const newBoxWidth = 0.5, newBoxHeight = 0.2;   // a text box added by double-clicking, as shares of the card
  function boxHandle(tile, image, summary, page) {
    tile.querySelectorAll('.box-handle').forEach(handle => handle.remove());
    const figure = image.parentElement;
    figure.ondblclick = null;
    const doc = env.edit ? new DOMParser().parseFromString(summary.svg, 'image/svg+xml') : null;
    if (!doc?.querySelector('[data-kpi]')) return;
    const [width, height] = doc.documentElement.getAttribute('viewBox').split(/\s+/).slice(2).map(Number);
    const own = page.settings || {};
    let texts = [];
    try { texts = own.kpiTexts ? JSON.parse(own.kpiTexts) : []; } catch { texts = []; }
    const frameOf = element => ({x: Number(element.getAttribute('x')) / width, y: Number(element.getAttribute('y')) / height,
                                 w: Number(element.getAttribute('width')) / width, h: Number(element.getAttribute('height')) / height});
    const boxes = [...doc.querySelectorAll('[data-trend-box],[data-text-box]')].map(element =>
      ({box: frameOf(element), text: element.hasAttribute('data-text-box') ? Number(element.getAttribute('data-text-box')) : -1, padding: Number(element.getAttribute('data-padding'))}));
    const save = async change => {
      const visual = Number(tile.dataset.visual);
      await env.idle();
      if (Number(cur().pages[cur().active].selected) !== visual) await env.command('selectVisual', {visual});
      env.command('formatChart', {colour: page.colour || '', settings: JSON.stringify({...own, ...change})});
    };
    const saveTexts = () => save({kpiTexts: JSON.stringify(texts)});
    // The picture is fitted inside its element and may leave room above and below (or beside); the handles follow the picture itself.
    const shown = () => {
      const k = Math.min(image.offsetWidth / width, image.offsetHeight / height), w = width * k, h = height * k;
      return {left: image.offsetLeft + (image.offsetWidth - w) / 2, top: image.offsetTop + (image.offsetHeight - h) / 2, w, h};
    };
    const place = (handle, box) => {
      const at = shown();
      handle.style.left = at.left + box.x * at.w + 'px';
      handle.style.top = at.top + box.y * at.h + 'px';
      handle.style.width = box.w * at.w + 'px';
      handle.style.height = box.h * at.h + 'px';
    };
    // The lines a box catches on: the card's edges and middle, and the edges and middles of the other boxes.
    const lines = skip => {
      const across = [0, 0.5, 1], down = [0, 0.5, 1];
      boxes.forEach((other, i) => {
        if (i === skip) return;
        across.push(other.box.x, other.box.x + other.box.w / 2, other.box.x + other.box.w);
        down.push(other.box.y, other.box.y + other.box.h / 2, other.box.y + other.box.h);
      });
      return {across, down};
    };
    const nearest = (parts, candidates) => {
      let best = 0, reach = snapReach;
      for (const part of parts) for (const line of candidates) if (Math.abs(line - part) < reach) { reach = Math.abs(line - part); best = line - part; }
      return best;
    };
    const editText = (handle, index, padding) => {
      const bar = document.createElement('div');
      bar.className = 'box-edit';
      const input = document.createElement('input');
      input.value = texts[index].text || '';
      input.setAttribute('aria-label', 'Text of the box');
      bar.append(input);
      for (const [align, label] of [['left', 'L'], ['centre', 'C'], ['right', 'R']]) {
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = label;
        button.title = 'Align ' + align;
        button.setAttribute('aria-pressed', String((texts[index].align || 'centre') === align));
        button.onmousedown = event => event.preventDefault();
        button.onclick = () => { texts[index].align = align; saveTexts(); };
        bar.append(button);
      }
      for (const [valign, label] of [['top', 'T'], ['middle', 'M'], ['bottom', 'B']]) {
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = label;
        button.title = 'Place the text at the ' + valign + ' of the box';
        button.setAttribute('aria-pressed', String((texts[index].valign || 'middle') === valign));
        button.onmousedown = event => event.preventDefault();
        button.onclick = () => { texts[index].valign = valign; saveTexts(); };
        bar.append(button);
      }
      for (const [change, label] of [[-padStep, '\u2212'], [padStep, '+']]) {
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = 'Pad ' + label;
        button.title = (change < 0 ? 'Less' : 'More') + ' space between the frame and the text';
        button.onmousedown = event => event.preventDefault();
        button.onclick = () => { texts[index].padding = +Math.min(Math.max((texts[index].padding ?? padding) + change, 0), 0.5).toFixed(3); saveTexts(); };
        bar.append(button);
      }
      // The bar floats above the page, so the card's edge never clips its buttons.
      const where = handle.getBoundingClientRect();
      bar.style.left = Math.max(0, Math.min(where.left, innerWidth - 320)) + 'px';
      bar.style.top = Math.max(0, where.top - 34) + 'px';
      document.body.append(bar);
      input.focus();
      input.select();
      let finished = false;
      const finish = commit => {
        if (finished) return;
        finished = true;
        bar.remove();
        if (!commit) return;
        if (input.value.trim()) texts[index].text = input.value; else texts.splice(index, 1);
        saveTexts();
      };
      input.onkeydown = event => { if (event.key === 'Enter') finish(true); else if (event.key === 'Escape') finish(false); };
      input.onblur = () => finish(true);
    };
    boxes.forEach((entry, index) => {
      const handle = document.createElement('div');
      handle.className = 'box-handle' + (entry.text >= 0 ? ' box-text' : ' box-plot');
      handle.title = entry.text >= 0 ? 'Drag to move; drag the corner to resize; double-click to write' : 'Drag to move; drag the corner to resize';
      const grip = document.createElement('span');
      grip.className = 'box-grip';
      handle.append(grip);
      image.after(handle);
      let box = {...entry.box};
      const origin = {...entry.box};
      const content = entry.text >= 0 ? 'text-' + entry.text : 'trend';
      const settle = () => place(handle, box);
      settle();
      new ResizeObserver(settle).observe(image);
      image.addEventListener('load', settle);
      // While a box is dragged its content goes with it: the picture is redrawn with that box's group moved and scaled to the frame.
      const preview = () => {
        const shown = new DOMParser().parseFromString(summary.svg, 'image/svg+xml');
        const group = shown.querySelector('[data-content="' + content + '"]');
        if (!group) return;
        const sx = box.w / origin.w, sy = box.h / origin.h, uniform = entry.text >= 0 ? Math.min(sx, sy) : null;
        const [ox, oy] = [(origin.x + origin.w / 2) * width, (origin.y + origin.h / 2) * height];
        const [nx, ny] = [(box.x + box.w / 2) * width, (box.y + box.h / 2) * height];
        group.setAttribute('transform', 'translate(' + nx + ' ' + ny + ') scale(' + (uniform ?? sx) + ' ' + (uniform ?? sy) + ') translate(' + -ox + ' ' + -oy + ')');
        const old = image.src;
        image.src = URL.createObjectURL(new Blob([new XMLSerializer().serializeToString(shown)], {type: 'image/svg+xml'}));
        if (old.startsWith('blob:')) URL.revokeObjectURL(old);
      };
      handle.onpointerdown = event => {
        event.preventDefault();
        event.stopPropagation();
        const resizing = event.target === grip;
        const start = {x: event.clientX, y: event.clientY, box: {...box}};
        const catches = lines(index);
        let moved = false;
        handle.setPointerCapture(event.pointerId);
        handle.onpointermove = move => {
          moved = true;
          const at = shown(), dx = (move.clientX - start.x) / at.w, dy = (move.clientY - start.y) / at.h;
          const free = move.altKey;
          if (resizing) {
            let w = Math.max(start.box.w + dx, snapReach), h = Math.max(start.box.h + dy, snapReach);
            if (!free) {
              w += nearest([start.box.x + w], catches.across);
              h += nearest([start.box.y + h], catches.down);
            }
            box = {...start.box, w: Math.min(Math.max(w, snapReach), 1 - start.box.x), h: Math.min(Math.max(h, snapReach), 1 - start.box.y)};
          } else {
            let x = start.box.x + dx, y = start.box.y + dy;
            if (!free) {
              x += nearest([x, x + box.w / 2, x + box.w], catches.across);
              y += nearest([y, y + box.h / 2, y + box.h], catches.down);
            }
            box = {...start.box, x: Math.min(Math.max(x, 0), 1 - box.w), y: Math.min(Math.max(y, 0), 1 - box.h)};
          }
          settle();
          preview();
        };
        handle.onpointerup = () => {
          handle.onpointermove = handle.onpointerup = null;
          if (!moved) return;
          boxes[index].box = {...box};
          if (entry.text >= 0) {
            Object.assign(texts[entry.text], {x: +box.x.toFixed(4), y: +box.y.toFixed(4), w: +box.w.toFixed(4), h: +box.h.toFixed(4)});
            saveTexts();
          } else save({kpiTrendBox: [box.x, box.y, box.w, box.h].map(value => value.toFixed(4)).join(',')});
        };
      };
      if (entry.text >= 0) handle.ondblclick = event => { event.stopPropagation(); editText(handle, entry.text, entry.padding); };
    });
    figure.ondblclick = event => {
      if (event.target.closest('.box-handle, .box-edit')) return;
      const at = shown(), seen = image.getBoundingClientRect(), x = Math.min(Math.max((event.clientX - seen.left - (at.left - image.offsetLeft)) / at.w, 0), 1), y = Math.min(Math.max((event.clientY - seen.top - (at.top - image.offsetTop)) / at.h, 0), 1);
      const w = newBoxWidth, h = newBoxHeight;
      texts.push({x: +Math.min(Math.max(x - w / 2, 0), 1 - w).toFixed(4), y: +Math.min(Math.max(y - h / 2, 0), 1 - h).toFixed(4), w, h, text: 'Text', align: 'centre'});
      saveTexts();
    };
  }
  function markShapes(svg) {
    const root = new DOMParser().parseFromString(svg, 'image/svg+xml').documentElement;
    const [, , width, height] = (root.getAttribute('viewBox') || '').split(/\s+/).map(Number);
    const shapes = [...root.querySelectorAll('[data-mark]')].map(element => {
      const numbers = (element.getAttribute('d').match(/-?\d*\.?\d+(?:e[-+]?\d+)?/gi) || []).map(Number);
      const points = [];
      for (let i = 0; i + 1 < numbers.length; i += 2) points.push([numbers[i], numbers[i + 1]]);
      return {mark: Number(element.dataset.mark), points};
    });
    return {width, height, shapes};
  }
  function inside(points, x, y) {
    let hit = false;
    for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
      const [xi, yi] = points[i], [xj, yj] = points[j];
      if ((yi > y) !== (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) hit = !hit;
    }
    return hit;
  }
  function bindPicks(tile, image, summary, visual) {
    let layer = tile.querySelector('.pick-layer');
    if (!summary.keys || !summary.svg.includes('data-mark')) {
      layer?.remove();
      tile.pickable = null;
      image.classList.remove('pickable');
      return;
    }
    const picture = markShapes(summary.svg);
    tile.pickable = {picture, keys: summary.keys, visual, drillDown: summary.drillDown === true, hover: summary.hover === true};
    if (!layer) {
      layer = document.createElementNS(svgNamespace, 'svg');
      layer.setAttribute('class', 'pick-layer');
      layer.setAttribute('aria-hidden', 'true');
      image.after(layer);
    }
    const place = () => {
      layer.style.left = image.offsetLeft + 'px';
      layer.style.top = image.offsetTop + 'px';
      layer.style.width = image.offsetWidth + 'px';
      layer.style.height = image.offsetHeight + 'px';
    };
    place();
    image.addEventListener('load', place, {once: true});
    layer.setAttribute('viewBox', `0 0 ${picture.width} ${picture.height}`);
    layer.replaceChildren();
    const mine = env.pick() && env.pick().visual === visual ? new Set(env.pick().values) : null;
    if (mine)
      for (const shape of picture.shapes) {
        if (mine.has(summary.keys[shape.mark])) continue;
        const veil = document.createElementNS(svgNamespace, 'polygon');
        veil.setAttribute('points', shape.points.map(point => point.join(',')).join(' '));
        veil.setAttribute('class', 'pick-veil');
        layer.append(veil);
      }
    image.classList.add('pickable');
    if (image.pickBound) return;
    image.pickBound = true;
    const hit = event => {
      const target = tile.pickable;
      const box = layer.getBoundingClientRect();
      const scale = Math.min(box.width / target.picture.width, box.height / target.picture.height);
      const x = (event.clientX - box.left - (box.width - scale * target.picture.width) / 2) / scale;
      const y = (event.clientY - box.top - (box.height - scale * target.picture.height) / 2) / scale;
      return [...target.picture.shapes].reverse().find(shape => inside(shape.points, x, y));
    };
    image.addEventListener('pointermove', event => {
      const target = tile.pickable;
      env.hover.cancel();
      const mark = target?.hover && env.settings().hoverPages !== 'false' ? hit(event) : null;
      if (!mark) { env.hover.hide(); return; }
      env.hover.later(target, target.keys[mark.mark], event.clientX, event.clientY);
    });
    image.addEventListener('pointerleave', () => { env.hover.cancel(); env.hover.hide(); });
    image.addEventListener('click', event => {
      const target = tile.pickable;
      if (!target) return;
      const box = layer.getBoundingClientRect();
      const scale = Math.min(box.width / target.picture.width, box.height / target.picture.height);
      const x = (event.clientX - box.left - (box.width - scale * target.picture.width) / 2) / scale;
      const y = (event.clientY - box.top - (box.height - scale * target.picture.height) / 2) / scale;
      const hit = [...target.picture.shapes].reverse().find(shape => inside(shape.points, x, y));
      if (hit && target.drillDown && env.settings().drillClick !== 'false') env.command('drill', {visual: target.visual, value: target.keys[hit.mark], mode: 'down'});
      else if (hit && env.settings().crossFilter !== 'false') env.command('pick', {visual: target.visual, value: target.keys[hit.mark], mode: event.shiftKey || event.metaKey || event.ctrlKey ? 'toggle' : 'set'});
      else if (env.pick()) env.command('pick', {visual: target.visual, mode: 'clear'});
    });
  }
  // A table or matrix is HTML the browser builds from the cells the engine sends; it has no picture and no summary cards.
  function renderData(tile, page, summary) {
    tile.querySelector('.report-metrics').hidden = true;
    const settings = page.settings || {};
    const title = settings.title || summary.caption || cur().pages[cur().active].table;
    const subset = summary.shown < summary.categories
      ? [summary.window, summary.shown, 'of', summary.categories, summary.unit].join(' ') : '';
    const caption = tile.querySelector('figcaption');
    caption.dataset.align = settings.titleAlign || 'left';
    caption.style.setProperty('--title-factor', settings.titleSize ? Number(settings.titleSize) / 100 : 1);
    tile.style.setProperty('--table-factor', settings.tableTextSize ? Number(settings.tableTextSize) / 100 : 1);
    tile.classList.toggle('fill-table', settings.tableFill === 'true');   // the rows share the height of the card
    caption.textContent = [settings.showTitle === 'false' ? '' : title, subset].filter(Boolean).join(' · ');
    if (settings.showTitle !== 'false' && settings.subtitle) {
      const subtitle = document.createElement('small');
      subtitle.textContent = settings.subtitle;
      caption.append(subtitle);
    }
    caption.hidden = !caption.textContent;
    const visual = Number(tile.dataset.visual);
    if (summary.choices) {
      // Choice parameters as groups of options: the cur() one is marked, and a press sets the parameter.
      caption.textContent = settings.showTitle === 'false' || !settings.title ? '' : settings.title;
      caption.hidden = !caption.textContent;
      tile.querySelector('img').hidden = true;
      tile.querySelector('.chart-expand').hidden = true;
      tile.querySelector('.choices-card')?.remove();
      const frame = Object.assign(document.createElement('div'), {className: 'data-visual choices-card'});
      frame.style.fontSize = summary.choices.size + 'px';
      for (const name of summary.choices.names) {
        const spec = cur().parameterSpecs?.[name], group = Object.assign(document.createElement('div'), {className: 'choice-group'});
        group.append(Object.assign(document.createElement('strong'), {textContent: name.replaceAll('_', ' ')}));
        if (spec?.kind !== 'choice') group.append(Object.assign(document.createElement('small'), {textContent: 'Not a choice parameter'}));
        else for (const option of spec.options) {
          const box = Object.assign(document.createElement('button'), {type: 'button', className: 'choice-box', textContent: option});
          box.setAttribute('aria-pressed', String(cur().parameters[name] === option));
          box.addEventListener('click', () => env.command('parameter', {mode: 'set', name, value: option}));
          group.append(box);
        }
        frame.append(group);
      }
      tile.querySelector('img').after(frame);
      return '';
    }
    env.stages.data.show(tile, summary, async (column, descending) => {
      if (Number(cur().pages[cur().active].selected) !== visual) await env.command('selectVisual', {visual});
      env.command('formatChart', {colour: page.colour || '',
        settings: JSON.stringify({...settings, tableSort: column, tableDescending: String(descending)})});
    });
    return '';
  }
  // A race is drawn by the browser from its table of steps, so it has no picture and no summary cards.
  function renderRace(tile, page, summary) {
    tile.querySelector('.report-metrics').hidden = true;
    const settings = page.settings || {};
    const caption = tile.querySelector('figcaption');
    caption.dataset.align = settings.titleAlign || 'left';
    caption.style.setProperty('--title-factor', settings.titleSize ? Number(settings.titleSize) / 100 : 1);
    caption.textContent = settings.showTitle === 'false' ? '' : settings.title || summary.caption;
    caption.hidden = !caption.textContent;
    env.stages.race.show(tile, cur().active + ':' + tile.dataset.visual, summary, settings);
    return '';
  }
  return {renderPlot, foldShape, plotTitle};
}

return {create, foldShape, plotTitle};
})();
