#pragma once
// The page of a shared dashboard: one self-contained HTML file. The data is the project's own summarised numbers (one
// row per combination of the categories the plots and slicers use), so slicers and clicks recompute the totals in the
// browser with no server and no sign-in. Plots that cannot be recomputed there are shown as they were when shared.

namespace pluss::bi::editor {

inline constexpr const char* share_head = R"SHARE(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>@TITLE@</title>
<style>
:root{--card-aspect:2.5;/* the editor's card: report_width / report_height in EditorPolicy */--ink:#12213a;--muted:#5b6f8a;--line:#d6e0ec;--panel:#ffffff;--bg:#f2f6fb;--accent:#2f6fb3}
*{box-sizing:border-box}html,body{height:100%}body{display:flex;flex-direction:column;margin:0;font:15px/1.4 system-ui,sans-serif;color:var(--ink);background:var(--bg)}
header{flex:none;padding:.9rem 1.4rem;background:var(--head,#0f2442);color:var(--headink,#fff)}header h1{margin:0;font-size:1.1rem}
nav{flex:none;display:flex;gap:.25rem;padding:.5rem 1.4rem 0;border-bottom:1px solid var(--line);background:#fff;flex-wrap:wrap}
nav button{border:0;background:none;padding:.6rem 1rem;font:inherit;color:var(--muted);cursor:pointer;border-bottom:3px solid transparent}
nav button[aria-selected=true]{color:var(--ink);border-bottom-color:var(--accent);font-weight:600}

.tile{position:relative;--fold-size:1.7rem}.tile.folded::after{content:'';position:absolute;inset:var(--fold-inset,0);background:var(--fold-art) no-repeat;pointer-events:none;z-index:1}.rise{color:#1f8a4c}.fall{color:#c0392b}.expand{position:absolute;top:.5rem;right:.5rem;width:1.9rem;height:1.9rem;border:1px solid var(--line);border-radius:.4rem;background:#fff;color:var(--muted);font-size:1rem;line-height:1;cursor:pointer;opacity:0;transition:opacity .12s}
.tile.folded>.expand{right:calc(var(--fold-size) + .5rem)}.tile:hover>.expand,.expand:focus-visible,#focus .expand{opacity:1}@media (hover:none){.expand{opacity:1}}.expand:hover{color:var(--ink);border-color:var(--accent)}
.land{fill:var(--land);stroke:var(--land);fill-opacity:var(--alpha);stroke-linejoin:round}.land.chosen{fill:var(--chosen);stroke:var(--chosen)}.land.dim{opacity:.45}.bubble{fill-opacity:.7;stroke:#fff}.bubble.dim{fill-opacity:.25}
.chip{font:inherit;font-size:.8rem;margin:0 0 .5rem;padding:.2rem .6rem;border:1px solid var(--accent);color:var(--accent);background:#fff;border-radius:1rem;cursor:pointer}#focus{position:fixed;inset:0;z-index:10;background:rgba(10,20,40,.6);display:flex;align-items:center;justify-content:center;padding:2rem}
#focus .big{width:min(1100px,94vw);max-height:92vh;overflow:auto;cursor:default;box-shadow:0 20px 60px rgba(0,0,0,.4)}
#focus .big:has(>.kpi){display:flex;flex-direction:column}#focus .big>.kpi{flex:none;aspect-ratio:var(--card-aspect)}
.player{display:flex;gap:.4rem;align-items:center;margin-top:.4rem}.player button:disabled{opacity:.4;cursor:default}.player button{font:inherit;min-width:2rem;padding:.15rem .5rem;border:1px solid var(--line);background:#fff;border-radius:.4rem;cursor:pointer}.player .clock{color:var(--muted);font-size:.85rem;margin-left:.4rem}
.kpi{container-type:inline-size;text-align:center;padding:1.6rem 0;background:#f7fbff;border-radius:.5rem}.tile.styled .kpi{background:transparent}.kpi .value{font-size:min(2.6rem,10cqw);font-weight:700;white-space:nowrap}.kpi .delta{font-size:.9rem;font-weight:500;margin-top:.3rem}
.tile:has(>.kpi){display:flex;flex-direction:column}.tile>.kpi{flex:1;display:flex;flex-direction:column;justify-content:center}.kpi{overflow:hidden}.kpi>.trend{flex:var(--trend-share) 1 0;height:0;width:100%;min-height:0;pointer-events:none}.kpi{--trend-share:.62}.kpi:has(>.trend)>.value{margin-top:auto}.kpi:has(>.trend)>.delta{margin-bottom:auto}
.kpi[data-verdict=good] .delta{color:#1f8a4c}.kpi[data-verdict=bad] .delta{color:#c0392b}.kpi[data-verdict=neutral] .delta{color:#5b6f8a}.kpi.gauge svg{max-width:20rem;margin:0 auto}
.pagehead{display:flex;align-items:center;gap:1rem;flex-wrap:wrap;margin:1rem 0 .2rem}.pagehead:empty{display:none}.pagehead h2{margin:0;font-size:1.25rem;flex:1}.pagehead button{font:inherit;padding:.35rem .9rem;border:1px solid var(--accent);color:var(--accent);background:#fff;border-radius:.5rem;cursor:pointer}.pagehead button:hover{background:var(--accent);color:#fff}.pagehead button.icon{display:grid;place-items:center;padding:.4rem}.pagehead button.icon svg{width:1.4rem;height:1.4rem;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.choices-card{display:grid;gap:1.1em;align-content:start}.choice-group{display:grid;gap:.35em}.choice-group>strong{font-weight:700}.choice-box{display:flex;align-items:center;gap:.5em;border:0;background:none;padding:.1em 0;font:inherit;text-align:left;cursor:pointer}.choice-box::before{content:'\25A1';color:var(--accent,#b4408c)}.choice-box[aria-pressed=true]::before{content:'\25A0'}
.params{display:contents}.params label input[type=range]{vertical-align:middle;width:9rem}.params output{margin-left:.4rem;color:var(--muted)}
main{flex:1;min-height:0;overflow:auto;padding:1.2rem 1.4rem 2rem}
.shell{flex:1;min-height:0;display:flex;flex-direction:column}#panel{flex:none;padding:0 1.4rem}
.reset{font:inherit;font-weight:600;padding:.35rem 1rem;border:1px solid var(--accent);color:var(--accent);background:#fff;border-radius:1.4rem;cursor:pointer;margin-top:1rem}
body.panelled .shell{flex-direction:row}body.panelled #panel{width:16rem;padding:1.1rem;background:var(--panelbg);color:var(--panelink,#fff);overflow:auto}
body.panelled #panel .reset{display:block;width:100%;margin:0 0 1rem;background:var(--accent);color:#fff;border-color:transparent}
body.panelled .slicers{flex-direction:column;gap:.8rem;padding:0}body.panelled .slicers label{color:var(--panelink,#fff);font-weight:600;font-size:.75rem;text-transform:uppercase}
body.panelled .slicers select{width:100%;background:var(--accent);color:#fff;border-color:transparent}body.panelled .slicers input{background:#fff}
.right.panelled .shell{flex-direction:row-reverse}
body.sidenav nav{flex-direction:column;padding:0;margin-bottom:1rem;background:none;border:0}body.sidenav nav button{color:var(--panelink,#fff);text-align:left;border:0;border-radius:.5rem}body.sidenav nav button[aria-selected=true]{background:var(--accent);color:#fff}
.navbar header{display:flex;align-items:center;gap:1.4rem}.navbar header h1{background:var(--accent);color:#fff;padding:.5rem 1.2rem;border-radius:.6rem}.navbar nav{padding:0;border:0;background:none;flex-wrap:nowrap;overflow-x:auto;min-width:0}.navbar nav button{flex:none;color:var(--headink,#fff);border:0;border-radius:2rem;padding:.4rem 1rem;background:rgba(127,127,127,.18)}.navbar nav button[aria-selected=true]{background:var(--accent);color:#fff;font-weight:600}
.choices{display:flex;flex-wrap:wrap;gap:.35rem;margin-top:.2rem}.choices button{font:inherit;font-size:.8rem;text-transform:none;padding:.25rem .7rem;border:0;border-radius:1rem;background:#fff;color:var(--ink);cursor:pointer}.choices button[aria-pressed=true]{background:var(--head);color:#fff}
.slicers{display:flex;gap:1rem;flex-wrap:wrap;padding:1rem 0 .6rem;margin-bottom:.4rem}.slicers label{display:flex;flex-direction:column;font-size:.8rem;color:var(--muted)}
.slicers select{font:inherit;padding:.35rem .5rem;border:1px solid var(--line);border-radius:.4rem;min-width:10rem}
#reset[hidden],#panel[hidden],.status[hidden]{display:none!important}
.status{color:var(--muted);margin:.2rem 0 1rem;display:flex;gap:.8rem;align-items:center}.status button{font:inherit;padding:.2rem .7rem;border:1px solid var(--line);background:#fff;border-radius:.4rem;cursor:pointer}
.stage{position:relative;width:100%}.stage .panel{position:absolute;box-sizing:border-box}.stage .panel>.inner{position:absolute;inset:0}.stage .card{position:absolute;box-sizing:border-box;overflow:hidden}.stage .layer{position:absolute}.stage .pocket{position:absolute;box-sizing:border-box}.stage .pocket-body{position:absolute;box-sizing:border-box;overflow:hidden;white-space:pre-wrap;overflow-wrap:anywhere}.stage .pocket-body>.tile{position:absolute;inset:0;box-sizing:border-box;margin:0;overflow:hidden;border:0;color:var(--card-ink,inherit);font-family:var(--card-font,inherit);text-align:var(--card-text-align,center)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(22rem,100%),1fr));gap:1rem}.tile.incard.solo{border:1px solid var(--line,#dce5ee);border-radius:.5rem;margin:.35rem}.cardgroup{display:grid;grid-template-columns:repeat(var(--cells,1),minmax(0,1fr));padding:0;overflow:visible}@media(max-width:48rem){.grid{grid-template-columns:minmax(0,1fr)!important}.grid>*{grid-column:1/-1!important}.cardgroup{grid-template-columns:minmax(0,1fr)}.cardgroup>.tile.incard{grid-column:auto!important}}.tile.incard{border:0;border-radius:0;background:transparent;box-shadow:none}
.tile{min-width:0;overflow-x:auto;background:var(--panel);border:1px solid var(--line);border-radius:.7rem;padding:.8rem}.tile h2{margin:.1rem 0 .5rem;font-size:.95rem}
.cards{display:flex;gap:.6rem;margin-bottom:.5rem;flex-wrap:wrap}.card{background:#eef4fb;color:#1e293b;border-radius:.5rem;padding:.4rem .7rem}.card small{display:block;color:var(--muted);font-size:.7rem}.card b{font-size:1.05rem;font-variant-numeric:tabular-nums}
svg{width:100%;height:auto;display:block}.tile:has(>.fill-holder){display:flex;flex-direction:column}.fill-holder{flex:1 1 0;min-height:0;overflow:auto}.fill-holder>table{width:100%;height:100%}.fill-holder thead th{position:sticky;top:0;z-index:1;background:var(--tile-bg,#fff)}.tile[style*=height]:has(>svg){display:flex;flex-direction:column}.tile[style*=height]>svg{flex:1 1 0;height:0;min-height:0}svg text{fill:currentColor}.mark{cursor:pointer}.mark:hover{filter:brightness(1.08)}
.hover{position:fixed;z-index:9;width:22rem;background:#fff;border:1px solid var(--line);border-radius:.6rem;padding:.6rem;box-shadow:0 .4rem 1.4rem #0003;pointer-events:none}.hover h2{margin:.4rem 0 0;font-size:.8rem}
.slicers input{font:inherit;padding:.35rem .5rem;border:1px solid var(--line);border-radius:.4rem;width:7rem;margin-top:.15rem}
.note{color:var(--muted);font-size:.8rem;margin-top:.4rem}
button.row-toggle{width:1.1em;height:1.1em;margin:0 .45em 0 0;padding:0;line-height:1;font-size:.9em;border:1px solid currentColor;border-radius:.15em;background:transparent;color:#a02b7d;cursor:pointer}.detail-row td:first-child{padding-left:2em}.detail-row{background:#fbf2f8}td.bar-beside{--bar-lane:4.5em;position:relative;min-width:0;padding-right:calc(var(--bar-lane) + .6em)!important}td.bar-beside::after{content:'';position:absolute;right:.3em;top:27%;height:46%;width:var(--bar-lane);background:linear-gradient(90deg,var(--bar-colour) calc(var(--bar-unit) * 100%),transparent 0)}td.bar-beside.from-right::after{background:linear-gradient(270deg,var(--bar-colour) calc(var(--bar-unit) * 100%),transparent 0)}table{border-collapse:collapse;font-size:.85rem;width:100%}table.windowed{--row:calc(1lh + .6rem + 1px);display:block;overflow:auto;max-height:calc((var(--table-rows) + 1) * var(--row) + 1px)}table.windowed thead th{position:sticky;top:0;z-index:1;background:var(--tile-bg,#fff)}th,td{border-bottom:1px solid var(--line);padding:.3rem .5rem;text-align:left}td.n,th.n{text-align:right;font-variant-numeric:tabular-nums}
</style>
<header><h1>@TITLE@</h1></header><nav id="tabs" role="tablist"></nav><div class="shell"><aside id="panel"><button type="button" class="reset" id="reset">Reset filters</button><div class="slicers" id="slicers"></div></aside><main><div class="pagehead" id="pagehead"></div><div class="status" id="status"></div><div class="grid" id="grid"></div></main></div>
<script type="application/json" id="data">)SHARE";

inline constexpr const char* share_tail = R"SHARE(</script>
<script>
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

const D = JSON.parse(document.getElementById('data').textContent);
const NS = 'http://www.w3.org/2000/svg';
const $ = id => document.getElementById(id);
// The colours of the header, the side panel and the accent, by theme name; the layout puts the slicers above the plots or in the panel.
const palettes = {Navy: ['#0f2442', '#1d3f73', '#2f6fb3'], Plum: ['#8e2a6b', '#c25a9d', '#a3326f'], Teal: ['#0b4f5c', '#1c8c94', '#127a85'], Slate: ['#1f2937', '#475569', '#334155'], Forest: ['#14452f', '#2f8f5b', '#1f7a45'], Crimson: ['#7f1d1d', '#c0392b', '#a52a2a'], Amber: ['#7c4a03', '#d98a1c', '#b86e00'], Violet: ['#3b1f7a', '#7c5cc4', '#5b3fb0'], Graphite: ['#111111', '#3a3a3a', '#555555']};
const [themeHead, themePanel, themeAccent] = palettes[D.theme] || palettes.Navy;
const paletteHead = D.colours?.head || themeHead, palettePanel = D.colours?.panel || themePanel, paletteAccent = D.colours?.accent || themeAccent;   // a chosen colour replaces the theme's
// Text on a colour is dark when the colour is light, so a light header or panel stays readable.
const inkOn = hex => { const [r, g, b] = [1, 3, 5].map(at => parseInt(hex.slice(at, at + 2), 16)); return (0.299 * r + 0.587 * g + 0.114 * b) / 255 > 0.6 ? '#12213a' : '#ffffff'; };
document.documentElement.style.cssText += `--head:${paletteHead};--panelbg:${palettePanel};--accent:${paletteAccent};--headink:${inkOn(paletteHead)};--panelink:${inkOn(palettePanel)}`;
const panelled = ['side', 'right', 'sidenav', 'navbar'].includes(D.layout);
document.body.classList.toggle('panelled', panelled);
document.body.classList.toggle('right', D.layout === 'right');
document.body.classList.toggle('sidenav', D.layout === 'sidenav');
if (D.layout === 'sidenav') $('panel').prepend($('tabs'));
if (D.layout === 'navbar') { document.body.classList.add('navbar'); document.querySelector('header').append($('tabs')); }   // the pages are buttons in the header   // the pages are listed in the panel, above the filters
const changeUpColour = '#1f8a4c', changeDownColour = '#c0392b';   // the colours of a rise and a fall, as a KPI card shows them
const packUnit = 0.5;   // rem: the height of one row of a flowing page; a card spans as many rows as its height needs
function span(tile) {
  const grid = tile.parentElement, style = grid && getComputedStyle(grid), unit = grid && parseFloat(style.gridAutoRows), gap = grid && parseFloat(style.columnGap);
  if (unit > 0) tile.style.gridRowEnd = 'span ' + Math.max(1, Math.ceil((tile.getBoundingClientRect().height + gap) / unit));
}
const packer = new ResizeObserver(entries => entries.forEach(entry => span(entry.target)));
const flowColumns = 12;   // the columns a flowing page is divided into: a plot's width is a number of them, as in the editor
const buttonLimit = 6;   // in the side panel a slicer with this many values or fewer is a row of buttons, a longer one a list
const nf = new Intl.NumberFormat(undefined, {maximumFractionDigits: 2});
// A number written as the editor writes it: the same symbols, decimals and grouping.
const symbols = {EUR: '€', GBP: '£', USD: 'US$', CAD: 'CA$'};
// Mirrors number_scales in NumberFormat.h: the divisor and the letter for each scale; a percent is never scaled.
const numberScales = {none: [1, ''], thousands: [1e3, 'K'], millions: [1e6, 'M'], billions: [1e9, 'B']};
function numberFormat(f) {
  const general = f.style === 'general', [divisor, suffix] = f.style === 'percent' ? numberScales.none : numberScales[f.scale] || numberScales.none;
  const digits = general && divisor !== 1 ? 1 : f.decimals;   // a scaled general number keeps one decimal, as in the editor
  const plain = new Intl.NumberFormat('en-US', {style: f.style === 'percent' ? 'percent' : 'decimal', minimumFractionDigits: general && divisor === 1 ? 0 : digits, maximumFractionDigits: general && divisor === 1 ? 3 : digits, useGrouping: f.grouping});
  return value => {
    const shown = value / divisor, sign = f.style === 'currency' ? (value < 0 ? '-' : '') + (symbols[f.currency] || '') : '';
    return sign + plain.format(f.style === 'currency' ? Math.abs(shown) : shown) + (divisor !== 1 && f.showUnit !== false ? suffix : '');
  };
}
// A slicer value as saved: text for a list, "low/high" for a range or a date range, either end left blank to stay open.
function setSlicer(ps, column, relation, value) {
  if (relation === 'text_in') { ps.slicers[column] = value; return; }
  const [low, high] = value.split('/'), date = relation === 'date_range';
  const bound = text => text === undefined || text === '' ? null : date ? text : Number(text);
  ps.ranges[column] = {min: bound(low), max: bound(high)};
}
// What the reader has chosen on a page, without the choices left open: the canvas of the file is drawn for the choices the page was saved with.
const choices = ps => JSON.stringify({slicers: Object.fromEntries(Object.entries(ps.slicers).filter(([, v]) => v !== '' && v !== undefined)),
  ranges: Object.fromEntries(Object.entries(ps.ranges).filter(([, r]) => r && (r.min !== null || r.max !== null))), params: ps.params});
const state = D.pages.map(page => {
  const ps = {slicers: {}, ranges: {}, pins: {}, pick: null, drill: null, params: Object.fromEntries((page.params || []).map(p => [p.name, p.value]))};
  for (const slicer of page.slicers) if (slicer.start) setSlicer(ps, slicer.column, slicer.range ? (slicer.date ? 'date_range' : 'range') : 'text_in', slicer.start);
  ps.saved = choices(ps);   // what the reader sees until they change something
  return ps;
});
let current = Math.max(0, D.pages.findIndex(page => !page.hoverOnly));
const make = (tag, attrs = {}, ...kids) => {
  const node = document.createElementNS(tag === 'svg' || svgTags.has(tag) ? NS : 'http://www.w3.org/1999/xhtml', tag);
  for (const [k, v] of Object.entries(attrs)) node.setAttribute(k, v);
  node.append(...kids);
  return node;
};
const svgTags = new Set(['svg', 'rect', 'path', 'text', 'g', 'line', 'circle', 'title']);
// The summarised rows of a page that pass its slicers, the drill path and a click made on another plot.
function passes(page, ps, row, index, skip) {
  const at = name => page.cube.keys.indexOf(name);
  for (const [name, value] of Object.entries(ps.pins || {})) if (row[at(name)] !== value) return false;
  for (const slicer of page.slicers) {
    if (slicer.column === skip) continue;
    const value = row[at(slicer.column)];
    if (slicer.range) {
      const range = ps.ranges[slicer.column];
      const shown = slicer.date ? (value === null ? null : String(value).slice(0, 10)) : (value === null ? null : Number(value));   // a date is compared as year-month-day text
      if (range && ((range.min !== null && (shown === null || shown < range.min)) || (range.max !== null && (shown === null || shown > range.max)))) return false;
    } else if ((ps.slicers[slicer.column] ?? '') !== '' && String(value) !== ps.slicers[slicer.column]) return false;   // a number column picked from a list holds numbers, the button holds text
  }
  if (ps.drill) {
    const levels = page.visuals[ps.drill.visual].levels;
    for (let i = 0; i < ps.drill.path.length; ++i) if (row[at(levels[i])] !== ps.drill.path[i]) return false;
  }
  return !(ps.pick && ps.pick.visual !== index && !ps.pick.values.includes(row[at(ps.pick.column)]));
}
const rowsFor = (page, ps, index, skip) => page.cube.rows.filter(row => passes(page, ps, row, index, skip));
// What one measure's statistic needs from the file: its totals, how many rows had a value, the smallest and largest values kept beside the
// totals, and, in a file that keeps its rows one by one, every value (for the middle one).
function tally(cube, name, individual) {
  const n = cube.keys.length + cube.measures.length, m = cube.keys.length + cube.measures.indexOf(name);
  const found = kind => { const i = cube.extras.findIndex(e => e.kind === kind && e.column === name); return i < 0 ? -1 : n + 1 + i; };
  const present = found('present'), low = found('min'), high = found('max');
  return {
    cell: () => ({sum: 0, present: 0, low: Infinity, high: -Infinity, values: [], seen: 0}),
    add(cell, row, zeroed) {
      const raw = zeroed ? 0 : row[m];   // a row outside the frame still counts, as a zero
      if (raw === null || raw === undefined) return;
      cell.sum += raw; ++cell.seen;
      cell.present += present >= 0 && !zeroed ? row[present] : 1;
      if (individual) { cell.values.push(raw); if (raw < cell.low) cell.low = raw; if (raw > cell.high) cell.high = raw; return; }
      if (low >= 0 && row[low] !== null && row[low] < cell.low) cell.low = row[low];
      if (high >= 0 && row[high] !== null && row[high] > cell.high) cell.high = row[high];
    },
    result(cell, stat) {
      if (!cell.seen) return stat === 'count' ? 0 : null;
      if (stat === 'mean') return cell.present ? cell.sum / cell.present : null;
      if (stat === 'count') return cell.present;
      if (stat === 'min') return cell.low === Infinity ? null : cell.low;
      if (stat === 'max') return cell.high === -Infinity ? null : cell.high;
      if (stat === 'median') {
        const v = cell.values.sort((a, b) => a - b), mid = v.length >> 1;
        return v.length % 2 ? v[mid] : (v[mid - 1] + v[mid]) / 2;
      }
      return cell.sum;
    },
  };
}
// The categories of a plot with the statistic of its measure for each. A row outside the frame of an animated plot counts as a zero.
function sums(page, rows, group, measure, order, limit, distinct, divide, scale, stat = 'sum', zeroed = null) {
  const cube = page.cube, g = cube.keys.indexOf(group), m = distinct ? 0 : cube.keys.length + cube.measures.indexOf(measure), n = cube.keys.length + cube.measures.length, dk = distinct ? cube.keys.indexOf(measure) : -1;
  const individual = cube.keys.includes(D.rowKey);
  const first = distinct ? null : tally(cube, measure, individual), second = !distinct && divide ? tally(cube, divide, individual) : null;
  const seen = new Map(), by = new Map(), firsts = new Map(), seconds = new Map();
  let total = 0, count = 0;
  for (const row of rows) {
    const zero = zeroed ? zeroed(row) : false;
    if (!distinct) total += zero ? 0 : row[m];
    count += row[n];   // the cards count every row, as the editor's do
    const label = row[g];
    if (label === null) continue;
    const cell = by.get(label) || [0, 0, 0, 0];
    cell[1] += row[n];
    if (distinct) { const set = seen.get(label) || seen.set(label, new Set()).get(label); if (row[dk] !== null) set.add(row[dk]); cell[0] = set.size; }
    else {
      if (!firsts.has(label)) firsts.set(label, first.cell());
      first.add(firsts.get(label), row, zero);
      if (second) { if (!seconds.has(label)) seconds.set(label, second.cell()); second.add(seconds.get(label), row, zero); }
    }
    by.set(label, cell);
  }
  // A category whose rows all lack the value has no statistic: it stays empty, not zero. A ratio is the statistic of one column over the
  // statistic of the other, then the factor.
  if (!distinct) for (const [label, cell] of by) {
    cell[0] = first.result(firsts.get(label), stat);
    cell[3] = firsts.get(label).seen;
    if (second) { const other = second.result(seconds.get(label), stat); cell[2] = other; if (cell[0] !== null) cell[0] = other ? cell[0] / other : 0; }
  }
  if (scale !== 1) { for (const cell of by.values()) if (cell[0] !== null) cell[0] *= scale; total *= scale; }
  const labels = [...by.keys()];   // the order the data gives them
  if (order === 'largest') labels.sort((a, b) => by.get(b)[0] - by.get(a)[0]);
  else if (order === 'smallest') labels.sort((a, b) => by.get(a)[0] - by.get(b)[0]);
  // As the editor draws a plot in data order: up to the limit the categories keep the order the data gives them; past it only the largest are drawn.
  if (limit > 0 && order === 'data' && labels.length > limit) labels.sort((a, b) => by.get(b)[0] - by.get(a)[0]);
  if (limit > 0) labels.length = Math.min(labels.length, limit);   // only the first categories, in that order
  return {labels, by, total, count};
}
const tidy = l => typeof l === 'string' ? l.replace(/T00:00:00(\.0+)?(\+00:00|Z)?$/, '') : l;
const shade = (base, i, n) => {
  const [r, g, b] = [1, 3, 5].map(k => parseInt(base.slice(k, k + 2), 16) / 255);
  const max = Math.max(r, g, b), min = Math.min(r, g, b), d = max - min;
  let h = d === 0 ? 0 : max === r ? ((g - b) / d) % 6 : max === g ? (b - r) / d + 2 : (r - g) / d + 4;
  h = ((h * 60) + 360) % 360;
  return `hsl(${Math.round((h + 360 * i / Math.max(n, 1)) % 360)} 55% 48%)`;
};
function marks(mark, label, click, hover) {
  mark.append(make('title', {}, ''));
  mark.addEventListener('click', event => click(label, event.shiftKey || event.metaKey || event.ctrlKey));
  if (hover) { mark.addEventListener('pointerenter', event => hover(label, event)); mark.addEventListener('pointerleave', () => hover(null)); }
}
// A KPI card: the number is rebuilt from the rows that pass the slicers and clicks.
function kpiValue(page, rows, visual, num, chosen = '', out = null) {
  const cube = page.cube, f = visual.format, k = visual.kpi, n = cube.keys.length + cube.measures.length, fmt = numberFormat(f);
  const col = name => cube.keys.length + cube.measures.indexOf(name);
  const scale = num(visual.scale) ?? 1;
  const total = (rs, name) => { const at = col(name); let t = 0; for (const row of rs) t += row[at]; return t; };
  // The statistic of a column over some rows, rebuilt from what the file keeps for each combination of categories.
  const extra = (kind, name) => n + 1 + cube.extras.findIndex(e => e.kind === kind && e.column === name);
  const stat = (rs, name) => {
    if (k.mode === 'mean') { const at = extra('present', name); let c = 0; for (const row of rs) c += row[at]; return c ? total(rs, name) / c : 0; }
    if (k.mode === 'min' || k.mode === 'max') {
      const at = extra(k.mode, name), seen = rs.map(row => row[at]).filter(v => v !== null);
      return seen.length ? (k.mode === 'min' ? Math.min(...seen) : Math.max(...seen)) : 0;
    }
    return total(rs, name);
  };
  // A formula over the totals of the columns it reads, over the rows given; empty (0) when it is not a number.
  const formulaOf = (text, rs) => {
    const parsed = parseFormula(text), totals = {};
    for (const name of parsed.inputs) totals[name] = total(rs, name);
    const result = parsed.run(totals, totals);
    return Number.isFinite(result) ? result : 0;
  };
  const agg = rs => {
    let value;
    if (k.mode === 'distinct') { const at = cube.keys.indexOf(visual.measure); value = new Set(rs.map(row => row[at]).filter(v => v !== null)).size; }
    else if (k.mode === 'count') { value = 0; for (const row of rs) value += row[n]; }
    else if (k.formula) value = formulaOf(k.formula, rs);
    else value = stat(rs, visual.measure);
    if (visual.divide && !k.formula) { const d = stat(rs, visual.divide); value = d ? value / d : 0; }
    return value * scale;
  };
  if (k.leader) {
    // The card names the value of a column whose rows give the largest statistic of the measure.
    const at = cube.keys.indexOf(k.leader), groups = new Map();
    for (const row of rows) { if (row[at] === null) continue; if (!groups.has(row[at])) groups.set(row[at], []); groups.get(row[at]).push(row); }
    let best = null, top = -Infinity;
    for (const [name, rs] of groups) { const v = agg(rs); if (v > top) { top = v; best = name; } }
    const card = document.createElement('div');
    card.className = 'kpi';
    card.append(Object.assign(document.createElement('div'), {className: 'value', textContent: best === null ? '' : String(best)}));
    return card;
  }
  let value, target = num(k.target), reference = '';
  if (k.compare === 'previous' && k.period) {
    // The latest period in the rows against the one before it.
    const at = cube.keys.indexOf(k.period);
    const every = [...new Set(rows.map(row => row[at]).filter(v => v !== null))].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
    const periods = chosen === '' ? every : every.filter(p => p <= chosen);   // the period the slicer picks, else the latest
    if (periods.length >= 2) {
      const [latest, before] = [periods[periods.length - 1], periods[periods.length - 2]];
      value = agg(rows.filter(row => row[at] === latest)); target = agg(rows.filter(row => row[at] === before)); reference = ' in ' + before;
    } else value = agg(chosen === '' || !periods.length ? rows : rows.filter(row => row[at] === periods[periods.length - 1]));
  } else {
    value = agg(rows);
    if (k.compare === 'column' && k.benchmarkFormula) target = formulaOf(k.benchmarkFormula, rows) * scale;
    else if (k.compare === 'column' && k.benchmark) {   // another column's statistic over the same rows, divided by a second column's when one is named
      target = stat(rows, k.benchmark);
      if (k.benchmarkOver) { const d = stat(rows, k.benchmarkOver); target = d ? target / d : 0; }
      target *= scale;
    }
  }
  // The value of every period, for the line behind the headline.
  let series = [];
  if (k.trend && k.period && k.display !== 'gauge') {
    const at = cube.keys.indexOf(k.period), periods = [...new Set(rows.map(row => row[at]).filter(v => v !== null))].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
    const kept = chosen === '' || k.compare !== 'previous' ? periods : periods.filter(p => p <= chosen);
    series = kept.map(p => agg(rows.filter(row => row[at] === p))).filter(Number.isFinite);
  }
  if (out) { Object.assign(out, {value, target, reference, series}); return null; }   // the numbers only: the canvas draws the card itself
  const card = document.createElement('div');
  card.className = 'kpi';
  let note = '';
  if (target !== null) {
    const delta = value - target, good = (delta > 0) === (k.better !== 'lower');
    note = `${delta === 0 ? '▬' : delta > 0 ? '▲' : '▼'} ${delta > 0 ? '+' : ''}${fmt(delta)}${target ? ` (${delta > 0 ? '+' : ''}${(100 * delta / Math.abs(target)).toFixed(1)}%)` : ''} vs ${fmt(target)}${reference}`;
    card.dataset.verdict = delta === 0 ? 'neutral' : good ? 'good' : 'bad';
  }
  if (k.display === 'gauge') {
    const low = num(k.gaugeMin) ?? 0, high = num(k.gaugeMax) ?? Math.max(value, target ?? value) * 1.25, span = high - low;
    const share = span > 0 ? Math.min(Math.max((value - low) / span, 0), 1) : 0;
    const cx = 100, cy = 92, r = 80, w = 16, point = (at, radius) => `${cx + radius * Math.cos(Math.PI * (1 - at))} ${cy - radius * Math.sin(Math.PI * (1 - at))}`;
    const svg = make('svg', {viewBox: '0 0 200 118', role: 'img', 'aria-label': visual.caption});
    svg.append(make('path', {d: `M ${point(0, r)} A ${r} ${r} 0 0 1 ${point(1, r)}`, fill: 'none', stroke: '#d9e2ef', 'stroke-width': w}));
    if (share > 0) svg.append(make('path', {d: `M ${point(0, r)} A ${r} ${r} 0 0 1 ${point(share, r)}`, fill: 'none', stroke: visual.colour, 'stroke-width': w}));
    if (target !== null && span > 0) {
      const at = Math.min(Math.max((target - low) / span, 0), 1), [x1, y1] = point(at, r - w).split(' '), [x2, y2] = point(at, r + w).split(' ');
      svg.append(make('line', {x1, y1, x2, y2, stroke: '#233248', 'stroke-width': 3}));
    }
    const label = fmt(value), text = make('text', {x: cx, y: cy - 14, 'text-anchor': 'middle', 'font-size': Math.min(22, 2 * (r - w) / (label.length * 0.62)), 'font-weight': 600, fill: '#233248'}); text.textContent = label;
    const ends = make('text', {x: cx, y: cy + 14, 'text-anchor': 'middle', 'font-size': 9, fill: '#5b6f8a'}); ends.textContent = `${fmt(low)} – ${fmt(high)}`;
    svg.append(text, ends);
    card.classList.add('gauge'); card.append(svg);
  } else card.append(Object.assign(document.createElement('div'), {className: 'value', textContent: fmt(value)}));
  if (note) card.append(Object.assign(document.createElement('div'), {className: 'delta', textContent: note}));
  if (k.trend && k.period && k.display !== 'gauge') {
    // The value of every period, as a faint line over an area along the bottom of the card.
    if (series.length >= 2) {
      const w = 100, h = 100, low = Math.min(...series), span = Math.max(...series) - low, pad = 4, band = h - 2 * pad;
      const line = series.map((v, i) => `${i ? 'L' : 'M'} ${(w * i / (series.length - 1)).toFixed(1)} ${(h - pad - band * (span > 0 ? (v - low) / span : 0.5)).toFixed(1)}`).join(' ');
      const svg = make('svg', {viewBox: `0 0 ${w} ${h}`, preserveAspectRatio: 'none', class: 'trend', 'aria-hidden': 'true'});
      svg.append(make('path', {d: `${line} L ${w} ${h} L 0 ${h} Z`, fill: visual.colour, 'fill-opacity': 0.22}), make('path', {d: line, fill: 'none', stroke: visual.colour, 'stroke-width': 1.5, 'vector-effect': 'non-scaling-stroke'}));
      card.append(svg);
    }
  }
  return card;
}
// A formula over column totals, as data[column], SUM(data[column]) (that total over every group), numbers and + - * / ( ): the lines of a
// statement and the calculated columns of a table. A division by zero is empty.
function parseFormula(text) {
  const tokens = text.match(/SUM\(data\[[^\]]*\]\)|data\[[^\]]*\]|\d+\.?\d*|\.\d+|[()+\-*/]/g) || [], inputs = [];
  let at = 0;
  const peek = () => tokens[at], take = () => tokens[at++];
  const atom = () => {
    const token = take();
    if (token === '(') { const inner = sum(); take(); return inner; }
    if (token === '-') { const inner = atom(); return (totals, whole) => -inner(totals, whole); }
    if (token && token.startsWith('SUM(')) { const name = token.slice(9, -2); inputs.push(name); return (totals, whole) => whole ? whole[name] ?? 0 : NaN; }
    if (token && token.startsWith('data[')) { const name = token.slice(5, -1); inputs.push(name); return totals => totals[name] ?? 0; }
    const number = Number(token);
    return () => number;
  };
  const product = () => {
    let left = atom();
    while (peek() === '*' || peek() === '/') {
      const times = take() === '*', right = atom(), before = left;
      left = times ? (totals, whole) => before(totals, whole) * right(totals, whole) : (totals, whole) => { const by = right(totals, whole); return by === 0 ? NaN : before(totals, whole) / by; };
    }
    return left;
  };
  const sum = () => {
    let left = product();
    while (peek() === '+' || peek() === '-') {
      const plus = take() === '+', right = product(), before = left;
      left = plus ? (totals, whole) => before(totals, whole) + right(totals, whole) : (totals, whole) => before(totals, whole) - right(totals, whole);
    }
    return left;
  };
  return {run: sum(), inputs: [...new Set(inputs)]};
}
// A calculated column of a table: its formula on the totals one group holds, with `whole` the totals of every group; empty when it is not a number.
function calculated(entry, column, whole) {
  const parsed = column.parsed || (column.parsed = parseFormula(column.formula)), own = {};
  for (const name of parsed.inputs) own[name] = entry.sums['\0' + name] ?? 0;
  const value = parsed.run(own, whole);
  return Number.isFinite(value) ? value : null;
}
// The total of each column a table's calculated columns read, over every group of `groups` (entries) or one entry's own sums.
function wholeOf(entries) {
  const whole = {};
  for (const entry of entries) for (const [key, value] of Object.entries(entry.sums)) if (key[0] === '\0') whole[key.slice(1)] = (whole[key.slice(1)] || 0) + value;
  return whole;
}
// A statement: each line a row, each value of the group a column, and the change of the last two beside them.
function statementTable(page, rows, visual) {
  const cube = page.cube, spec = visual.table, key = name => cube.keys.indexOf(name), measure = name => cube.keys.length + cube.measures.indexOf(name);
  const groupAt = key(spec.columns[0].name), lines = spec.lines.map(line => Object.assign({}, line, parseFormula(line.formula)));
  const inputs = [...new Set(lines.flatMap(line => line.inputs))], groups = new Map();
  for (const row of rows) {
    let totals = groups.get(row[groupAt]);
    if (!totals) groups.set(row[groupAt], totals = {});
    for (const name of inputs) totals[name] = (totals[name] || 0) + row[measure(name)];
  }
  const ascending = [...groups.keys()].sort((a, b) => a === null ? 1 : b === null ? -1 : typeof a === 'number' && typeof b === 'number' ? a - b : String(a).localeCompare(String(b), undefined, {numeric: true}));
  // Comparing with the previous period shows the latest period, then the one before it, with the change between them, as the editor does.
  const within = label => typeof label === 'number' && Number.isFinite(Number(chosen)) ? label <= Number(chosen) : label !== null && String(label) <= String(chosen);
  const upTo = chosen === '' || chosen === undefined ? ascending : ascending.filter(within);
  const order = spec.previous ? upTo.slice(-2).reverse() : upTo;
  const change = (spec.change || spec.previous) && order.length >= 2, percent = numberFormat({style: 'percent', decimals: 1, grouping: false, currency: 'USD'});
  const t = document.createElement('table'), head = t.createTHead().insertRow();
  const heads = ['Line', ...order.map((label, i) => spec.previous && i === 1 ? spec.benchmark : label === null ? '—' : String(label)), ...(change ? [spec.heads[1], spec.heads[2]] : [])];
  heads[0] = spec.heads[0];
  head.append(...heads.map((text, i) => Object.assign(document.createElement('th'), {textContent: text, className: i ? 'n' : ''})));
  const body = t.createTBody(), numbers = [];
  for (const line of lines) {
    const amount = !line.percent && !line.rate, decimal = numberFormat({style: 'decimal', decimals: spec.places, grouping: true, currency: 'USD'});
    const show = value => amount && spec.unit !== 1 ? decimal(value / spec.unit) : line.rate && spec.unit !== 1 ? decimal(value) : line.percent && spec.plain ? decimal(value * 100) : numberFormat(line.format)(value), values = order.map(label => line.run(groups.get(label))), tr = body.insertRow(), cells = [];
    const put = (text, numeric, number, direction) => {
      const td = tr.insertCell();
      td.textContent = text;
      if (numeric) td.className = 'n';
      if (direction && Number.isFinite(number) && number !== 0 && text !== '—') {   // a change leads with an arrow in the colour of its direction
        const arrow = document.createElement('span');   // only the arrow carries the colour; the number keeps the table's own ink
        arrow.className = 'change-arrow';   // the Cells arrow rule leaves a cell that already has one
        arrow.textContent = number > 0 ? '▲ ' : '▼ ';
        arrow.style.color = number > 0 ? changeUpColour : changeDownColour;
        td.prepend(arrow);
      }
      cells.push({td, number});
    };
    put(line.label, false);
    for (const value of values) put(Number.isFinite(value) ? show(value) : '—', true, value);
    if (change) {
      const last = values[spec.previous ? 0 : values.length - 1], before = values[spec.previous ? 1 : values.length - 2], difference = last - before;
      put(Number.isFinite(difference) ? show(difference) : '—', true, difference, true);
      const share = !line.percent && before && Number.isFinite(difference) ? difference / Math.abs(before) : NaN;
      put(Number.isFinite(share) ? (spec.plain ? decimal(share * 100) : percent(share)) : '—', true, share, true);
    }
    numbers.push(cells);
  }
  // The table's cell rules colour the statement as they colour a table of rows: each column against its own range.
  for (const rule of [spec.cf, spec.cf2, spec.cf3, spec.cf4]) {
    if (!rule) continue;
    for (let c = 1; c < heads.length; c++) {
      if (rule.column && rule.column !== heads[c]) continue;
      const column = numbers.map(cells => cells[c].number).filter(Number.isFinite);
      if (!column.length) continue;
      const low = Math.min(...column), high = Math.max(...column);
      for (const cells of numbers) paintCell(cells[c].td, rule, cells[c].number, low, high);
    }
  }
  const box = document.createElement('div');
  box.append(t, Object.assign(document.createElement('p'), {className: 'note', textContent: `${lines.length} lines.`}));
  return box;
}
// A conditional format on a cell: a bar as wide as the cell's share of its column, a scale of colour, a threshold, or an arrow for a rise or a fall.
function paintCell(td, rule, number, low, high) {
  if (!Number.isFinite(number)) return;
  if (rule.rule === 'bar beside value') {
    // The number keeps the left of the cell and the bar stands to its right, as wide as the cell's share of its column's range.
    const floor = Math.min(0, low), share = high > floor ? Math.max(0, (number - floor) / (high - floor)) : 0;
    td.classList.add('bar-beside');
    td.classList.toggle('from-right', rule.side === 'right');
    td.style.setProperty('--bar-share', (share * 100) + '%');
    td.style.setProperty('--bar-unit', share);
    td.style.setProperty('--bar-colour', rule.colour);
    return;
  }
  if (rule.rule === 'up and down arrows') {
    if (number === 0 || td.querySelector('.change-arrow')) return;
    td.prepend(Object.assign(document.createElement('span'), {className: number > 0 ? 'rise' : 'fall', textContent: number > 0 ? '\u25B2 ' : '\u25BC '}));
    return;
  }
  const [r, g, b] = [1, 3, 5].map(at => parseInt(rule.colour.slice(at, at + 2), 16)), mix = (c, t) => Math.round(255 + (c - 255) * t);
  if (rule.rule === 'data bar') {
    const floor = Math.min(0, low), share = high > floor ? Math.max(0, (number - floor) / (high - floor)) : 0;
    td.style.background = `linear-gradient(90deg, ${rule.colour} ${share * 100}%, transparent ${share * 100}%)`;
    return;
  }
  let t = 0;
  if (rule.rule === 'colour scale') t = high > low ? 0.08 + 0.92 * (number - low) / (high - low) : 0.5;
  else if (rule.rule === 'greater than') t = number > rule.value ? 0.45 : 0;
  else if (rule.rule === 'less than') t = number < rule.value ? 0.45 : 0;
  if (!t) return;
  td.style.background = `rgb(${mix(r, t)} ${mix(g, t)} ${mix(b, t)})`;
  if (t > 0.55) td.style.color = '#fff';
}
// A table with one row for each value of its group: totals of number columns, distinct values of text columns, and the ratio
// of two totals, all rebuilt from the rows the filters leave.
// A table shows this many rows and scrolls the rest; zero shows them all, and its card grows to fit.
function windowed(node, rows, fill) {
  const t = node.matches && node.matches('table') ? node : node.querySelector && node.querySelector('table');
  if (t && fill) {   // the rows share the height of the card and the table scrolls inside it
    const holder = Object.assign(document.createElement('div'), {className: 'fill-holder'});
    t.replaceWith(holder);
    holder.append(t);
    return node === t ? holder : node;
  }
  if (t && Number(rows) > 0) { t.classList.add('windowed'); t.style.setProperty('--table-rows', rows); }
  return node;
}
function summaryTable(page, rows, visual) {
  if (visual.table.lines && visual.table.lines.length) return statementTable(page, rows, visual);
  const cube = page.cube, spec = visual.table, key = name => cube.keys.indexOf(name), measure = name => cube.keys.length + cube.measures.indexOf(name);
  const group = spec.columns[0].name, groupAt = key(group), groups = new Map();
  const add = (entry, row) => {
    for (const column of spec.columns) {
      if (column.kind === 'sum') entry.sums[column.name] = (entry.sums[column.name] || 0) + row[measure(column.name)];
      else if (column.kind === 'distinct') (entry.sets[column.name] ||= new Set()).add(row[key(column.name)]);
    }
    for (const column of spec.columns) if (column.kind === 'ratio') {
      column.parsed ||= parseFormula(column.formula);
      for (const name of column.parsed.inputs) entry.sums['\0' + name] = (entry.sums['\0' + name] || 0) + row[measure(name)];
    }
  };
  const childAt = spec.child ? key(spec.child) : -1;
  for (const row of rows) {
    const label = row[groupAt] === null ? '—' : row[groupAt];
    let entry = groups.get(label);
    if (!entry) groups.set(label, entry = {label, sums: {}, sets: {}, kids: new Map()});
    add(entry, row);
    if (childAt >= 0) {   // the detail rows: the same columns, one row for each value of the second column
      const name = row[childAt] === null ? '—' : row[childAt];
      let kid = entry.kids.get(name);
      if (!kid) entry.kids.set(name, kid = {label: name, sums: {}, sets: {}});
      add(kid, row);
    }
  }
  const whole = wholeOf(groups.values());
  const cell = (entry, column) => column.kind === 'group' ? entry.label : column.kind === 'sum' ? entry.sums[column.name] ?? 0 : column.kind === 'distinct' ? (entry.sets[column.name]?.size ?? 0)
    : calculated(entry, column, whole);
  let list = [...groups.values()];
  const by = spec.columns.find(column => column.name === spec.sort);
  if (by) list.sort((a, b) => { const x = cell(a, by), y = cell(b, by); return (spec.descending ? -1 : 1) * (x < y ? -1 : x > y ? 1 : 0); });
  const shown = list.slice(0, spec.limit);
  const t = document.createElement('table');
  t.createTHead().insertRow().append(...spec.columns.map(column => Object.assign(document.createElement('th'), {textContent: column.label || column.name, className: column.kind === 'group' ? '' : 'n'})));
  const body = t.createTBody(), formats = spec.columns.map(column => numberFormat(column.format));
  // The range of each number column, for the bars and the scale of a conditional format.
  const ranges = spec.columns.map(column => { const v = column.kind === 'group' ? [] : shown.map(entry => cell(entry, column)).filter(Number.isFinite); return v.length ? [Math.min(...v), Math.max(...v)] : [0, 0]; });
  const fill = (tr, entry, plain) => spec.columns.forEach((column, i) => {
    const v = cell(entry, column), td = tr.insertCell(); td.textContent = v === null ? '—' : column.kind === 'group' ? v : formats[i](v); if (column.kind !== 'group') td.className = 'n';
    if (!plain) for (const rule of [spec.cf, spec.cf2, spec.cf3, spec.cf4]) if (rule && column.kind !== 'group' && (!rule.column || rule.column === column.name)) paintCell(td, rule, v, ...ranges[i]);
  });
  for (const entry of shown) {
    const tr = body.insertRow();
    fill(tr, entry, false);
    if (!entry.kids || !entry.kids.size) continue;
    // A row with detail rows carries a + that opens them under it, and a − that closes them again.
    const toggle = Object.assign(document.createElement('button'), {type: 'button', className: 'row-toggle', textContent: '+'});
    toggle.setAttribute('aria-expanded', 'false');
    toggle.setAttribute('aria-label', 'Show the rows of ' + entry.label);
    let open = [];
    toggle.addEventListener('click', () => {
      if (open.length) { open.forEach(line => line.remove()); open = []; toggle.textContent = '+'; toggle.setAttribute('aria-expanded', 'false'); return; }
      open = [...entry.kids.values()].map(kid => { const line = document.createElement('tr'); line.className = 'detail-row'; fill(line, kid, true); return line; });
      tr.after(...open);
      toggle.textContent = '\u2212'; toggle.setAttribute('aria-expanded', 'true');
    });
    tr.cells[0].prepend(toggle);
  }
  const box = document.createElement('div');
  box.append(t, Object.assign(document.createElement('p'), {className: 'note', textContent: list.length > shown.length ? `Showing ${shown.length} of ${list.length} rows.` : `${list.length} rows.`}));
  return box;
}
// The plot engine: the editor's own drawing code, compiled to WebAssembly and carried in this file. A plot redrawn after a slicer or a
// click is drawn by the code that drew it in the editor, from the rows that pass, so the two pictures cannot differ.
let engine = null, engineProblem = '';
(async () => {
  const carried = document.getElementById('engine-wasm');
  if (!carried) return;   // a file with no redrawn plot carries no engine
  try {
    const packed = Uint8Array.from(atob(carried.textContent), c => c.charCodeAt(0));
    const unpacked = await new Response(new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
    engine = await PlussPlotEngine({wasmBinary: new Uint8Array(unpacked)});
  } catch (error) { engineProblem = String(error && error.message || error); }
  render();
})();
// The picture for one request, or the reason the plot cannot be drawn.
function enginePicture(request) {
  const text = JSON.stringify(request), size = engine.lengthBytesUTF8(text) + 1, at = engine._malloc(size);
  engine.stringToUTF8(text, at, size);
  const answer = engine.UTF8ToString(engine._pluss_draw(at));
  engine._free(at);
  return answer.charCodeAt(0) === 1 ? {problem: answer.slice(1)} : {svg: answer};
}
// The editor writes a date category in its natural form: the day, or the month when every date is a first of the month.
function tidyLabels(labels) {
  const midnight = /T00:00:00(\.0+)?(\+00:00|Z)?$/;
  const days = labels.map(l => typeof l === 'string' ? l.replace(midnight, '') : String(l));
  const dates = days.length && days.every(d => /^\d{4}-\d{2}-\d{2}$/.test(d));
  return dates && days.every(d => d.endsWith('-01')) ? days.map(d => d.slice(0, 7)) : days;
}
// A picture of the editor's, its marks made clickable: each mark carries the number of the category it draws.
function wirePicture(host, svg, keys, visual, ps, click, hover) {
  const holder = document.createElement('div');
  holder.innerHTML = svg;
  for (const mark of holder.querySelectorAll('[data-mark]')) {
    const label = keys[Number(mark.dataset.mark)];
    if (label === undefined) continue;
    mark.classList.add('mark');
    marks(mark, label, click, hover);
    if (ps.pick && ps.pick.visual === visual.index && !ps.pick.values.includes(label)) mark.setAttribute('opacity', '0.3');
  }
  host.append(holder);
}
function drawPlot(host, visual, data, ps, click, hover, group = visual.group) {
  // The engine loads after the page opens; the page is drawn again when it is ready.
  if (!engine) { host.append(Object.assign(document.createElement('p'), {className: 'note', textContent: engineProblem ? 'This browser cannot draw the plot: ' + engineProblem : 'Drawing…'})); return; }
  const request = {
    kind: visual.plot, colour: visual.colour, group, measure: visual.measure, z: '', settings: visual.settings || {},
    labels: tidyLabels(data.labels), y: data.labels.map(l => data.by.get(l)[0]), format: visual.format,
  };
  if (data.overlay) Object.assign(request, data.overlay);
  if (data.fixed) Object.assign(request, data.fixed);
  const drawn = enginePicture(request);
  if (drawn.problem) { host.append(Object.assign(document.createElement('p'), {className: 'note', textContent: drawn.problem})); return; }
  wirePicture(host, drawn.svg, data.labels, visual, ps, click, hover);
}
// A line's second column and the band around it: each is the same statistic of its column, for the categories the line shows.
function overlayOf(page, rows, visual, column, labels) {
  const spec = visual.overlays;
  if (!spec) return null;
  const out = {};
  const valuesOf = name => {
    const other = sums(page, rows, column, name, 'data', 0, false, null, 1, visual.stat).by;
    return labels.map(label => other.has(label) ? other.get(label)[0] : null);
  };
  for (const [field, name] of [['compare', spec.compare], ['low', spec.low], ['high', spec.high]]) {
    if (name) out[field] = valuesOf(name);
  }
  // More measures over the same categories, each a line of its own.
  const more = (spec.more || []).filter(name => name && name !== visual.measure);
  if (more.length) out.lines = more.map(name => ({name, values: valuesOf(name)}));
  // Every line read as a percentage of another column's total in the same category.
  if (spec.by) {
    const totals = valuesOf(spec.by);
    const share = values => values.map((v, i) => v === null || totals[i] === null || totals[i] === 0 ? null : v / totals[i]);
    out.y = share(valuesOf(visual.measure));
    if (out.compare) out.compare = share(out.compare);
    if (out.lines) for (const line of out.lines) line.values = share(line.values);
  }
  return out.y || out.lines || out.compare || out.low || out.high ? out : null;
}
// A plot of individual rows: the file keeps every row of its table, numbered in table order, so the rows that pass the filters are
// gathered as the editor gathers them (sorted by X when the plot reads in that order, and only as many as the editor draws) and handed
// to the engine.
function rowPlot(host, page, ps, index, visual) {
  const plan = visual.rowPlot, cube = page.cube;
  if (visual.rest && visual.rest.svg && atRest(page, ps, index)) { wirePicture(host, visual.rest.svg, [], visual, ps, () => {}, null); return; }
  if (!engine) { drawPlot(host, visual, null, ps, null, null); return; }
  const column = name => { const key = cube.keys.indexOf(name); return key >= 0 ? key : cube.keys.length + cube.measures.indexOf(name); };
  let rows = rowsFor(page, ps, index);
  if (plan.sort) {
    const x = column(visual.group);
    rows = rows.map((row, at) => [row, at]).sort((a, b) => (a[0][x] === null) - (b[0][x] === null) || (a[0][x] - b[0][x]) || a[1] - b[1]).map(pair => pair[0]);
  }
  if (plan.limit > 0 && rows.length > plan.limit) rows = rows.slice(0, plan.limit);
  if (!rows.length) { host.append(Object.assign(document.createElement('p'), {className: 'note', textContent: 'No rows match.'})); return; }
  const numbers = name => rows.map(row => row[column(name)]), words = name => rows.map(row => row[column(name)] === null ? '' : String(row[column(name)]));
  const request = {kind: visual.plot, colour: visual.colour, group: visual.group, measure: visual.measure, z: visual.z, settings: visual.settings || {}, format: visual.format, y: numbers(visual.measure)};
  if (plan.shape === 'xy' || plan.shape === 'xyz') request.x = numbers(visual.group);
  if (plan.shape === 'xyz') request.third = numbers(visual.z);
  if (plan.shape === 'cat' || plan.shape === 'grid') request.labels = words(visual.group);
  if (plan.shape === 'grid') request.depth = words(visual.z);
  const drawn = enginePicture(request);
  if (drawn.problem) host.append(Object.assign(document.createElement('p'), {className: 'note', textContent: drawn.problem}));
  else wirePicture(host, drawn.svg, [], visual, ps, () => {}, null);
}
// A plot that plays through the values of a numeric column, one picture for each, drawn on axes that cover every frame so only the data
// moves. Bars and cells keep their places (a category outside the frame stays, at zero); points of other plots leave the chart.
function animatedPlot(host, page, ps, index, visual, column) {
  const plan = visual.animate, cube = page.cube;
  if (visual.rest && atRest(page, ps, index)) { staticVisual(host, visual.rest, 'rest:' + current + ':' + index, visual.settings); return; }
  if (!engine) { drawPlot(host, visual, null, ps, null, null); return; }
  const note = text => host.append(Object.assign(document.createElement('p'), {className: 'note', textContent: text}));
  const at = name => { const key = cube.keys.indexOf(name); return key >= 0 ? key : cube.keys.length + cube.measures.indexOf(name); };
  const rows = rowsFor(page, ps, index), by = at(plan.by);
  const stamps = [...new Set(rows.map(row => row[by]).filter(v => v !== null))].sort((a, b) => a - b);
  if (!rows.length) { note('No rows match.'); return; }
  if (stamps.length < 2) { note('The column has fewer than two values to animate'); return; }
  if (stamps.length > plan.maxFrames) { note(`The column has ${stamps.length} values; filter the page to at most ${plan.maxFrames}`); return; }
  const span = (values, fromZero) => {
    let low = Infinity, high = -Infinity;
    for (const v of values) if (v !== null) { if (v < low) low = v; if (v > high) high = v; }
    if (fromZero) { low = Math.min(low, 0); high = Math.max(high, 0); }
    const pad = (high - low) * plan.pad;
    return [low - (fromZero && low === 0 ? 0 : pad), high + pad];
  };
  const kind = visual.rowPlot ? visual.rowPlot.shape : 'aggregate';
  const scale = visual.scale === null ? 1 : Number(visual.scale);
  const group = kind === 'aggregate' ? column : visual.group, fixed = {};
  const cellsOver = (label, depth) => {   // the sums of the measure for each pair of categories and each value of the animated column
    const sumsBy = new Map();
    for (const row of rows) { const key = JSON.stringify([row[at(label)], depth === null ? null : row[at(depth)], row[by]]); sumsBy.set(key, (sumsBy.get(key) || 0) + (row[at(visual.measure)] || 0)); }
    return sumsBy.values();
  };
  if (kind === 'aggregate') fixed[visual.plot === 'horizontal' ? 'fixedX' : 'fixedY'] = span(cellsOver(column, null), true);
  else if (kind === 'grid') fixed.fixedZ = span(cellsOver(visual.group, visual.z), true);
  else if (kind === 'xyz') { fixed.fixedX = span(rows.map(r => r[at(visual.group)]), false); fixed.fixedY = span(rows.map(r => r[at(visual.measure)]), false); fixed.fixedZ = span(rows.map(r => r[at(visual.z)]), false); }
  else { fixed.fixedX = span(rows.map(r => r[at(visual.group)]), false); fixed.fixedY = span(rows.map(r => r[at(visual.measure)]), false); }
  const frames = [];
  for (const stamp of stamps) {
    let request;
    if (kind === 'aggregate') {
      const data = sums(page, rows, column, visual.measure, visual.order, visual.limit, false, visual.divide, scale, visual.stat, row => row[by] !== stamp);
      if (!data.labels.length) { note('No rows match.'); return; }
      request = {kind: visual.plot, colour: visual.colour, group: column, measure: visual.measure, z: '', settings: visual.settings || {}, labels: tidyLabels(data.labels), y: data.labels.map(l => data.by.get(l)[0]), format: visual.format};
      const overlay = overlayOf(page, rows, visual, column, data.labels);
      if (overlay) Object.assign(request, overlay);
    } else {
      const numbers = (set, name) => set.map(row => row[at(name)]), words = (set, name) => set.map(row => row[at(name)] === null ? '' : String(row[at(name)]));
      let set = kind === 'grid' ? rows.map(row => row[by] === stamp ? row : row.map((v, k) => k === at(visual.measure) ? 0 : v)) : rows.filter(row => row[by] === stamp);
      const along = visual.rowPlot.sort ? at(visual.group) : -1;
      if (along >= 0) set = set.map((row, k) => [row, k]).sort((a, b) => (a[0][along] === null) - (b[0][along] === null) || (a[0][along] - b[0][along]) || a[1] - b[1]).map(pair => pair[0]);
      if (visual.rowPlot.limit > 0 && set.length > visual.rowPlot.limit) set = set.slice(0, visual.rowPlot.limit);
      request = {kind: visual.plot, colour: visual.colour, group: visual.group, measure: visual.measure, z: visual.z, settings: visual.settings || {}, format: visual.format, y: numbers(set, visual.measure)};
      if (kind === 'xy' || kind === 'xyz') request.x = numbers(set, visual.group);
      if (kind === 'xyz') request.third = numbers(set, visual.z);
      if (kind === 'cat' || kind === 'grid') request.labels = words(set, visual.group);
      if (kind === 'grid') request.depth = words(set, visual.z);
    }
    Object.assign(request, fixed);
    const drawn = enginePicture(request);
    if (drawn.problem) { note(drawn.problem); return; }
    frames.push(drawn.svg);
  }
  host.append(framePlayer({frames, times: stamps.map(v => String(Number(v.toPrecision(12)))), stepMs: plan.stepMs}, null));
}
// The hover page of a plot: its first plots, drawn for the rows of the mark under the pointer.
// A number written in a setting may name a parameter (@name); a plot bound to a parameter takes its column from it.
const paramNumber = (params, raw) => raw === null || raw === undefined || raw === '' ? null : (String(raw).startsWith('@') ? Number(params[String(raw).slice(1)]) : Number(raw));
function withBindings(page, params, visual) {
  const v = Object.assign({}, visual);
  for (const field of ['group', 'measure']) if (visual.bind && visual.bind[field]) v[field] = params[visual.bind[field]];
  // A measure the reader switches to is counted when the file keeps it as a column of categories, and summed when it keeps its totals.
  if (visual.bind && visual.bind.measure && page.cube) v.distinct = page.cube.keys.includes(v.measure) && !page.cube.measures.includes(v.measure);
  if (visual.bind && visual.bind.group) v.levels = [];
  if (visual.auto) v.caption = v.plot === 'kpi' ? v.measure : `${v.measure} by ${v.group}`;
  return v;
}
let card = null;
// Opens a page. Each rule of the page being left that carries a column to the page opening hands over the picked value as a filter,
// shown as a chip there; no pick clears it.
function openPage(to) {
  if (to < 0) return;
  const from = D.pages[current], ps = state[current];
  for (const link of from.links || []) {
    if (!link.carry || D.pages[to].name !== link.target) continue;
    const target = state[to], one = ps.pick && ps.pick.column === link.carry && ps.pick.values.length === 1 ? ps.pick.values[0] : null;
    target.pins = one === null ? {} : {[link.carry]: one};
    const aim = D.pages[to].slicers.find(s => s.column === link.carry && !s.range);
    if (aim) target.slicers[link.carry] = one ?? '';
    target.pick = null; target.drill = null;
  }
  current = to; focused = null; render();
}
function hoverCard(page, ps, visual, column, label, event) {
  card?.remove();
  card = null;
  if (label === null) return;
  const other = D.pages.find(p => p.name === visual.hover);
  if (!other || !other.cube) return;
  const keys = other.cube.keys, conds = [[column, label]];
  if (ps.drill) page.visuals[ps.drill.visual].levels.slice(0, ps.drill.path.length).forEach((level, i) => conds.push([level, ps.drill.path[i]]));
  const rows = other.cube.rows.filter(row => conds.every(([name, value]) => keys.indexOf(name) < 0 || row[keys.indexOf(name)] === value));
  card = document.createElement('div');
  card.className = 'hover';
  card.append(Object.assign(document.createElement('strong'), {textContent: label}));
  const params = state[D.pages.indexOf(other)].params;
  other.visuals.filter(v => v.interactive).slice(0, D.hoverPlots).forEach(source => {
    const v = Object.assign(withBindings(other, params, source), {index: -1});
    card.append(Object.assign(document.createElement('h2'), {textContent: v.caption}));
    // A card, a summary table and a plot are drawn as they are on their own page, for the rows of the mark.
    if (v.kpi) { card.append(kpiValue(other, rows, v, raw => paramNumber(params, raw))); return; }
    if (v.table) { card.append(windowed(summaryTable(other, rows, v), v.table.visible, v.table.fill)); return; }
    const data = sums(other, rows, v.group, v.measure, v.order, v.limit, v.distinct, v.divide, paramNumber(params, v.scale) ?? 1);
    if (data.labels.length) drawPlot(card, v, data, {pick: null}, () => {}, null);
    else card.append(Object.assign(document.createElement('p'), {className: 'note', textContent: 'No rows.'}));
  });
  document.body.append(card);
  const box = card.getBoundingClientRect();
  card.style.left = Math.max(8, Math.min(event.clientX + 14, innerWidth - box.width - 8)) + 'px';
  card.style.top = Math.max(8, Math.min(event.clientY + 14, innerHeight - box.height - 8)) + 'px';
}
// Animated plots play by themselves; at the end, a replay button waits, and a pause/play button is always there.
const players = new Map();
// Play from the first frame when the card first comes into view, so the reader sees it run.
function whenSeen(el, run) {
  if (!('IntersectionObserver' in window)) { run(); return; }
  const watch = new IntersectionObserver(entries => { if (entries.some(e => e.isIntersecting)) { watch.disconnect(); run(); } }, {threshold: 0.4});
  watch.observe(el);
}
function controls(play) {
  const bar = Object.assign(document.createElement('div'), {className: 'player'});
  const toggle = Object.assign(document.createElement('button'), {type: 'button', title: 'Pause', textContent: '❚❚'});
  const again = Object.assign(document.createElement('button'), {type: 'button', title: 'Replay', textContent: '↻'});
  const clock = Object.assign(document.createElement('span'), {className: 'clock'});
  bar.append(again, toggle, clock);
  return {bar, toggle, again, clock};
}
function framePlayer(summary, key) {
  if (key !== null && players.has(key)) return players.get(key).el;
  const el = document.createElement('div'), picture = document.createElement('div'), ui = controls();
  el.append(picture, ui.bar);
  const last = summary.frames.length - 1;
  let at = 0, timer = null;
  const show = () => { picture.innerHTML = summary.frames[at]; ui.clock.textContent = summary.times[at]; ui.toggle.textContent = timer ? '❚❚' : '▶'; ui.toggle.title = timer ? 'Pause' : 'Resume'; ui.toggle.disabled = !timer && at >= last; };
  const stop = () => { clearInterval(timer); timer = null; show(); };
  const start = () => { if (timer || at >= last) return; timer = setInterval(() => { if (at < last) at += 1; if (at >= last) stop(); else show(); }, summary.stepMs); show(); };
  ui.toggle.onclick = () => (timer ? stop() : start());
  ui.again.onclick = () => { stop(); at = 0; start(); };   // always from the first frame
  show();
  if (key !== null) players.set(key, {el});
  whenSeen(el, start);
  return el;
}
function racePlayer(summary, key, settings) {
  if (players.has(key)) return players.get(key).el;
  const {times, names, values} = summary.race, f = summary.format;
  const fmt = numberFormat(f);
  const top = Math.min(Number(settings.raceTop) || 10, names.length), width = 480, height = 300, left = Math.min(150, 14 + 6 * Math.max(...names.map(n => n.length))), row = (height - 36) / top;
  const el = document.createElement('div'), ui = controls();
  const svg = make('svg', {viewBox: `0 0 ${width} ${height}`, role: 'img', 'aria-label': 'Animated bars'});
  const bars = names.map((name, n) => {
    const g = make('g', {style: 'transition:transform .45s ease'});
    const rect = make('rect', {x: left, height: row * .78, fill: shade('#397fc4', n, names.length), style: 'transition:width .45s ease'});
    const label = make('text', {x: left - 6, 'text-anchor': 'end', 'font-size': 11, y: row * .5}); label.textContent = name;
    const value = make('text', {'font-size': 11, y: row * .5}); g.append(rect, label, value); svg.append(g);
    return {g, rect, value};
  });
  el.append(svg, ui.bar);
  const last = times.length - 1;
  let at = 0, timer = null;
  const draw = () => {
    const row_ = values[at], order = names.map((_, n) => n).sort((a, b) => (row_[b] ?? -Infinity) - (row_[a] ?? -Infinity) || a - b);
    const high = Math.max(...row_.map(v => v ?? 0), Number.MIN_VALUE);
    order.forEach((n, rank) => {
      const bar = bars[n], v = row_[n] ?? 0, shown = rank < top && row_[n] != null;
      bar.g.style.opacity = shown ? 1 : 0;
      bar.g.setAttribute('transform', `translate(0 ${6 + Math.min(rank, top) * row})`);
      const w = (width - left - 90) * Math.max(v, 0) / high;
      bar.rect.setAttribute('width', w);
      bar.value.setAttribute('x', left + w + 5); bar.value.textContent = shown ? fmt(v) : '';
    });
    ui.clock.textContent = times[at];
    ui.toggle.textContent = timer ? '❚❚' : '▶'; ui.toggle.title = timer ? 'Pause' : 'Resume'; ui.toggle.disabled = !timer && at >= last;
  };
  const stop = () => { clearInterval(timer); timer = null; draw(); };
  const start = () => { if (timer || at >= last) return; timer = setInterval(() => { if (at < last) at += 1; draw(); if (at >= last) stop(); }, summary.stepMs); draw(); };
  ui.toggle.onclick = () => (timer ? stop() : start());
  ui.again.onclick = () => { stop(); at = 0; start(); };   // always from the first frame
  draw();
  players.set(key, {el});
  whenSeen(el, start);
  return el;
}
// With no slicer, range, pin, drill-down or changed parameter in use, a plot shows exactly what the editor showed (a selection made in the plot itself only veils the other marks).
function atRest(page, ps, index) {
  const unchanged = (page.params || []).every(p => String(ps.params[p.name]) === String(p.value));
  return unchanged && (!ps.pick || ps.pick.visual === index) && !ps.drill && !Object.keys(ps.pins || {}).length &&
    !Object.values(ps.slicers || {}).some(Boolean) && !Object.values(ps.ranges || {}).some(Boolean);
}
// The picture the editor drew, with its marks made clickable: each mark carries the number of the category it draws.
function restingPicture(host, visual, ps, click, hover) {
  wirePicture(host, visual.rest.svg, visual.rest.keys || [], visual, ps, click, hover);
}
function staticVisual(host, summary, key, settings) {
  if (summary.race) { host.append(racePlayer(summary, key, settings || {})); return; }
  if (summary.frames) { host.append(framePlayer(summary, key)); return; }
  // A decomposition tree and the key influencers are listed as tables, each part under the part it belongs to.
  if (summary.tree && !summary.table) {
    const rows = [], walk = (node, depth) => {
      for (const child of node.children) { rows.push(['\u2003'.repeat(depth) + child.label, child.text, `${Math.round(child.share * 100)}%`]); walk(child, depth + 1); }
      if (node.hidden) rows.push(['\u2003'.repeat(depth) + `${node.hidden} smaller parts are not shown`, '', '']);
    };
    walk(summary.tree.root, 0);
    summary = {table: {columns: [{name: `${summary.tree.statistic} of ${summary.tree.measure}`}, {name: 'Value', numeric: true}, {name: 'Share of its group', numeric: true}], rows}};
  } else if (summary.influencers && !summary.table) {
    const {measure, items} = summary.influencers;
    summary = {table: {columns: [{name: 'Column value'}, {name: `Average ${measure}`, numeric: true}, {name: 'Against the others', numeric: true}, {name: 'Rows', numeric: true}],
      rows: items.map(i => [`${i.column} is ${i.value}`, String(i.average), i.change === null ? '' : `${i.higher ? '+' : '-'}${Math.abs(i.change).toFixed(1)}%`, String(i.rows)])}};
  }
  if (summary.svg) { const holder = document.createElement('div'); holder.innerHTML = summary.svg; host.append(holder); }
  else if (summary.table) {
    const t = document.createElement('table');
    if (settings?.tableTextSize) t.style.fontSize = (Number(settings.tableTextSize) / 100) + 'em';
    if (settings?.tableFill === 'true') { t.style.height = '100%'; host.style.flex = '1 1 auto'; host.style.maxHeight = 'none'; }
    t.innerHTML = '<thead><tr>' + summary.table.columns.map(c => `<th class="${c.numeric ? 'n' : ''}"></th>`).join('') + '</tr></thead>';
    summary.table.columns.forEach((c, i) => { t.tHead.rows[0].cells[i].textContent = c.label || c.name; });
    const body = t.createTBody();
    for (const values of summary.table.rows) {
      const tr = body.insertRow();
      values.forEach((v, i) => { const td = tr.insertCell(); td.textContent = v === null ? '—' : v; if (summary.table.columns[i].numeric) td.className = 'n'; });
    }
    host.append(t);
  } else host.append(Object.assign(document.createElement('p'), {textContent: 'This plot is not included in the shared file.', className: 'note'}));
}
// ---- The canvas for the reader's choices. The editor draws a page from the pictures and tables its engine makes; when the reader changes a
// slicer or clicks a mark, the pictures come from the plot engine in this file and the tables and cards from the rows that pass, in the
// form the editor reads, so the page keeps the look the editor gave it. A plot the file cannot recompute keeps the picture it was shared
// with, as before. `null` means this page cannot be drawn so: the page then falls back to the plain layout of the file.
const frozenOf = (page, index) => {
  const view = page.view, selected = Number(D.canvas.report.pages[view.at].selected);
  return index === selected ? {summary: view.summary, error: view.error} : view.others[index] || {};
};
const countAt = page => page.cube.keys.length + page.cube.measures.length;
const rowsCount = (page, rows) => rows.reduce((total, row) => total + row[countAt(page)], 0);
// A table of one row for each value of its group, in the form the editor reads: the shown text of each cell, and the numbers behind it. A table
// that compares periods reads the period the reader chose (else the latest) beside the one before it. The group, the column its rows open into
// and the other choices a reader can make are read from the parameters.
function groupData(page, ps, index, visual, frozen) {
  const cube = page.cube, base = visual.table, key = name => cube.keys.indexOf(name), measure = name => cube.keys.length + cube.measures.indexOf(name);
  const bind = base.bindings || {}, labels = base.labels || {};
  const spec = {...base, columns: base.columns.map(column => ({...column}))};
  const oldGroup = spec.columns[0].name, group = bind.tableGroup ? ps.params[bind.tableGroup] : oldGroup;
  spec.columns[0].name = group;
  spec.columns[0].label = labels[group] ?? group;
  const child = bind.tableGroup2 ? ps.params[bind.tableGroup2] : base.child;
  if (spec.sort === oldGroup) spec.sort = group;
  let columns = spec.columns;
  if (spec.order) {   // the columns shown, in the order the table gives
    const named = spec.order.split(',').map(piece => piece.trim()).filter(Boolean).map(piece => piece === oldGroup ? group : piece);
    const picked = named.map(name => columns.find(column => column.name === name)).filter(Boolean);
    if (picked.length) columns = picked;
  }
  const byName = name => spec.columns.find(column => column.name === name);
  // The rows of the period chosen and of the one before it; the slicer of the period column only says which one is current.
  let now, before = null;
  if (spec.period) {
    const everything = rowsFor(page, ps, index, spec.period), at = key(spec.period), chosen = ps.slicers[spec.period] || '';
    const periods = [...new Set(everything.map(row => row[at]).filter(v => v !== null))].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
    const kept = chosen === '' || k.compare !== 'previous' ? periods : periods.filter(p => p <= chosen);
    now = kept.length ? everything.filter(row => row[at] === kept[kept.length - 1]) : [];
    before = kept.length >= 2 ? everything.filter(row => row[at] === kept[kept.length - 2]) : null;
  } else now = rowsFor(page, ps, index);
  const formats = new Map(spec.columns.map(column => [column.name, numberFormat(column.format)]));
  const summarise = (rows, groupAt) => {
    const groups = new Map();
    for (const row of rows) {
      const label = row[groupAt] === null ? '—' : row[groupAt];
      let entry = groups.get(label);
      if (!entry) groups.set(label, entry = {label, raw: row[groupAt], sums: {}, sets: {}});
      for (const column of spec.columns) {
        if (column.kind === 'sum') entry.sums[column.name] = (entry.sums[column.name] || 0) + row[measure(column.name)];
        else if (column.kind === 'distinct') (entry.sets[column.name] ||= new Set()).add(row[key(column.name)]);
        else if (column.kind === 'ratio') {
          column.parsed ||= parseFormula(column.formula);
          for (const name of column.parsed.inputs) entry.sums['\0' + name] = (entry.sums['\0' + name] || 0) + row[measure(name)];
        }
      }
    }
    const whole = wholeOf(groups.values());
    for (const entry of groups.values()) entry.whole = whole;
    return groups;
  };
  const plain = (entry, column) => column.kind === 'sum' ? entry.sums[column.name] ?? 0 : column.kind === 'distinct' ? (entry.sets[column.name]?.size ?? 0)
    : column.kind === 'ratio' ? calculated(entry, column, entry.whole) : null;
  const valueOf = (entry, column, earlier) => {
    if (column.kind === 'group') return entry.label;
    if (column.kind === 'percent' || column.kind === 'delta') {
      const source = byName(column.source), then = earlier && earlier.get(entry.label);
      if (!source || !then) return null;
      const here = plain(entry, source), was = plain(then, source);
      if (here === null || was === null) return null;
      return column.kind === 'percent' ? (was === 0 ? null : (here - was) / Math.abs(was) * 100) : here - was;
    }
    return plain(entry, column);
  };
  const build = (rowsNow, rowsBefore, groupAt, parents) => {
    const earlier = rowsBefore ? summarise(rowsBefore, groupAt) : null, list = [...summarise(rowsNow, groupAt).values()];
    const table = list.map(entry => ({entry, values: new Map(spec.columns.map(column => [column.name, valueOf(entry, column, earlier)]))}));
    const by = spec.sort && byName(spec.sort);
    if (by) table.sort((a, b) => {
      const x = a.values.get(by.name), y = b.values.get(by.name);
      if (x === null || x === undefined) return y === null || y === undefined ? 0 : 1;
      if (y === null || y === undefined) return -1;
      return (spec.descending ? -1 : 1) * (x < y ? -1 : x > y ? 1 : 0);
    });
    return {table, earlier};
  };
  const cell = (row, column) => { const v = row.values.get(column.name); return v === null || v === undefined || (typeof v === 'number' && !Number.isFinite(v)) ? null : column.kind === 'group' ? String(v) : formats.get(column.name)(v); };
  const rawCell = (row, column) => { const v = row.values.get(column.name); return column.kind === 'group' || typeof v !== 'number' || !Number.isFinite(v) ? null : String(v); };
  const groupAt = key(group), {table: all} = build(now, before, groupAt);
  const shown = all.slice(0, spec.limit);
  let children = null;
  if (child && child !== group && key(child) >= 0) {
    const childAt = key(child);
    children = shown.map(row => {
      const inside = rows => rows && rows.filter(r => r[groupAt] === row.entry.raw);
      const kids = build(inside(now), inside(before), childAt).table.slice(0, spec.limit);
      return kids.map(kid => columns.map((column, i) => i === 0 && column.kind === 'group' ? String(kid.entry.label) : cell(kid, column)));
    });
  }
  let footer = null;
  if (spec.totals && spec.totals !== 'none') {
    const nowEntry = {label: 'Sum', sums: {}, sets: {}}, beforeEntry = before ? {label: 'Sum', sums: {}, sets: {}} : null;
    const listed = new Set(shown.map(row => row.entry.label));   // "Total only the rows shown" adds up the groups the table lists
    const fold = (rows, entry) => { for (const entry2 of summarise(rows, groupAt).values()) { if (spec.totalShown && !listed.has(entry2.label)) continue; for (const [name, v] of Object.entries(entry2.sums)) entry.sums[name] = (entry.sums[name] || 0) + v; } };
    fold(now, nowEntry); if (before) fold(before, beforeEntry);
    // a share is of the whole, so the shown rows' total holds the part of it they make; otherwise the total is its own whole
    nowEntry.whole = spec.totalShown ? wholeOf(summarise(now, groupAt).values()) : wholeOf([nowEntry]);
    if (beforeEntry) beforeEntry.whole = spec.totalShown ? wholeOf(summarise(before, groupAt).values()) : wholeOf([beforeEntry]);
    footer = columns.map(column => {
      if (column.kind === 'group') return null;
      const values = (spec.totalShown ? shown : all).map(row => row.values.get(column.name)).filter(v => typeof v === 'number' && Number.isFinite(v));
      let value = spec.totals === 'sum' ? values.reduce((a, b) => a + b, 0) : spec.totals === 'mean' ? values.reduce((a, b) => a + b, 0) / values.length
        : spec.totals === 'min' ? Math.min(...values) : Math.max(...values);
      if (spec.totals === 'sum') {
        if (column.kind === 'ratio') value = plain(nowEntry, column) ?? NaN;
        else if (column.kind === 'percent' || column.kind === 'delta') {
          const source = byName(column.source), here = plain(nowEntry, source), was = beforeEntry ? plain(beforeEntry, source) : null;
          value = here === null || was === null || (column.kind === 'percent' && was === 0) ? NaN : column.kind === 'percent' ? (here - was) / Math.abs(was) * 100 : here - was;
        }
      }
      return Number.isFinite(value) ? formats.get(column.name)(value) : null;
    });
  }
  const table = {
    columns: columns.map(column => ({name: column.name, label: column.label || column.name, numeric: column.kind !== 'group'})),
    rows: shown.map(row => columns.map(column => cell(row, column))), raw: base.cf || base.cf2 || base.cf3 || base.cf4 ? shown.map(row => columns.map(column => rawCell(row, column))) : null,
    cf: base.cf, cf2: base.cf2, cf3: base.cf3, cf4: base.cf4, children, missing: frozen.table?.missing ?? '—', totals: footer, totalLabel: footer ? (frozen.table?.totalLabel && frozen.table.totalLabel !== 'none' ? frozen.table.totalLabel : 'Sum') : 'none',
    sort: spec.sort || '', descending: !!spec.descending, available: frozen.table?.available ?? []
  };
  return {...frozen, table, shown: shown.length, categories: all.length, rows: rowsCount(page, now)};
}
// A statement: one line for each formula, a column for each period, and the change between the last two.
function statementData(page, rows, visual, frozen, chosen) {
  const cube = page.cube, spec = visual.table, key = name => cube.keys.indexOf(name), measure = name => cube.keys.length + cube.measures.indexOf(name);
  const groupAt = key(spec.columns[0].name), lines = spec.lines.map(line => Object.assign({}, line, parseFormula(line.formula)));
  const inputs = [...new Set(lines.flatMap(line => line.inputs))], groups = new Map();
  for (const row of rows) {
    let totals = groups.get(row[groupAt]);
    if (!totals) groups.set(row[groupAt], totals = {});
    for (const name of inputs) totals[name] = (totals[name] || 0) + row[measure(name)];
  }
  const ascending = [...groups.keys()].sort((a, b) => a === null ? 1 : b === null ? -1 : typeof a === 'number' && typeof b === 'number' ? a - b : String(a).localeCompare(String(b), undefined, {numeric: true}));
  const within = label => typeof label === 'number' && Number.isFinite(Number(chosen)) ? label <= Number(chosen) : label !== null && String(label) <= String(chosen);
  const upTo = chosen === '' || chosen === undefined ? ascending : ascending.filter(within);
  const order = spec.previous ? upTo.slice(-2).reverse() : upTo;
  const change = (spec.change || spec.previous) && order.length >= 2, percent = numberFormat({style: 'percent', decimals: 1, grouping: false, currency: 'USD'});
  const columns = [{name: 'Line', label: spec.heads[0], numeric: false},
    ...order.map((label, i) => ({name: spec.previous && i === 1 ? spec.benchmark : label === null ? '—' : String(label), numeric: true})),
    ...(change ? [{name: 'Change', label: spec.heads[1], numeric: true}, {name: 'Change %', label: spec.heads[2], numeric: true}] : [])];
  const body = [], raw = [];
  for (const line of lines) {
    const amount = !line.percent && !line.rate, decimal = numberFormat({style: 'decimal', decimals: spec.places, grouping: true, currency: 'USD'});
    const show = value => amount && spec.unit !== 1 ? decimal(value / spec.unit) : line.rate && spec.unit !== 1 ? decimal(value) : line.percent && spec.plain ? decimal(value * 100) : numberFormat(line.format)(value);
    const values = order.map(label => line.run(groups.get(label))), shownRow = [line.label], numbers = [null];
    for (const value of values) { shownRow.push(Number.isFinite(value) ? show(value) : null); numbers.push(Number.isFinite(value) ? String(value) : null); }
    if (change) {
      const last = values[spec.previous ? 0 : values.length - 1], before = values[spec.previous ? 1 : values.length - 2], difference = last - before;
      const share = !line.percent && before && Number.isFinite(difference) ? difference / Math.abs(before) : NaN;
      shownRow.push(Number.isFinite(difference) ? show(difference) : null, Number.isFinite(share) ? (spec.plain ? decimal(share * 100) : percent(share)) : null);
      numbers.push(Number.isFinite(difference) ? String(difference) : null, Number.isFinite(share) ? String(share) : null);
    }
    body.push(shownRow); raw.push(numbers);
  }
  const table = {columns, rows: body, raw, cf: spec.cf, cf2: spec.cf2, cf3: spec.cf3, cf4: spec.cf4, missing: frozen.table?.missing ?? '—', totals: null, totalLabel: 'none', sort: '', descending: false, available: []};
  return {...frozen, table, shown: lines.length, categories: lines.length, rows: rowsCount(page, rows)};
}
// The picture of a plot from the rows that pass: the engine draws it from the categories and their numbers.
function plotSummary(page, ps, index, visual, frozen) {
  if (!engine) return null;
  const levels = visual.levels.length ? visual.levels : [visual.group], path = ps.drill && ps.drill.visual === index ? ps.drill.path : [];
  const column = levels[Math.min(path.length, levels.length - 1)], num = raw => paramNumber(ps.params, raw), scale = num(visual.scale) ?? 1;
  const own = visual.settings || {}, parts = (visual.plot === 'pie' ? own.sliceColumns : own.stepColumns) || '';
  if (parts) {   // each ticked column is one slice or bar: the total of the column over the rows that pass; a column marked as falling is taken away
    const names = parts.split('\u001f').filter(Boolean), falls = (own.stepFalls || '').split('\u001f'), rows = rowsFor(page, ps, index);
    const amounts = names.map(name => {
      const at = page.cube.keys.length + page.cube.measures.indexOf(name);
      if (at < page.cube.keys.length) return NaN;
      let total = 0;
      for (const row of rows) if (Number.isFinite(row[at])) total += row[at];
      return falls.includes(name) ? -total : total;
    });
    if (amounts.some(Number.isNaN)) return null;
    const drawnParts = enginePicture({kind: visual.plot, colour: visual.colour, group: 'Step', measure: 'Amount', z: '', settings: own, labels: names, y: amounts, format: visual.format});
    if (drawnParts.problem) return {error: drawnParts.problem};
    const fmtParts = numberFormat(visual.format), sum = amounts.reduce((a, b) => a + b, 0);
    return {summary: {svg: drawnParts.svg, keys: names, keyColumn: 'Step', categories: names.length, unit: 'categories', shown: names.length, window: 'First', rows: rowsCount(page, rows), formatted: true,
      total: fmtParts(sum), average: fmtParts(names.length ? sum / names.length : 0)}};
  }
  if (own.pointGroup) {   // one point for each value of a column: the X, Y and size columns are summed over its rows; one divided by another is the ratio of the two sums
    const cube = page.cube, eachAt = cube.keys.indexOf(own.pointGroup), measureAt = name => cube.keys.length + cube.measures.indexOf(name);
    const rows = rowsFor(page, ps, index), groups = new Map();
    const names = [...new Set([visual.group, visual.measure, visual.z, own.pointXBy, own.pointYBy].filter(Boolean))];
    if (eachAt < 0 || names.some(name => measureAt(name) < cube.keys.length)) return null;
    for (const row of rows) {
      const label = row[eachAt] === null ? '—' : row[eachAt];
      let sumsOf = groups.get(label);
      if (!sumsOf) groups.set(label, sumsOf = Object.fromEntries(names.map(name => [name, 0])));
      for (const name of names) sumsOf[name] += row[measureAt(name)] || 0;
    }
    if (!groups.size) return {error: 'No rows match.'};
    const list = [...groups.values()], total = (name, by) => list.map(sumsOf => by ? sumsOf[name] / sumsOf[by] : sumsOf[name]);
    const request = {kind: visual.plot, colour: visual.colour, group: visual.group, measure: visual.measure, z: visual.z || '', settings: own, format: visual.format,
      x: total(visual.group, own.pointXBy), y: visual.measure !== visual.group ? total(visual.measure, own.pointYBy) : total(visual.group, own.pointXBy)};
    if (visual.z && visual.z !== visual.group && visual.z !== visual.measure) request.third = total(visual.z, '');
    const drawnPoints = enginePicture(request);
    if (drawnPoints.problem) return {error: drawnPoints.problem};
    return {summary: {svg: drawnPoints.svg, keys: [...groups.keys()], keyColumn: own.pointGroup, categories: groups.size, unit: 'points', shown: groups.size, window: 'First', rows: rowsCount(page, rows), formatted: true}};
  }
  const frame = rowsFor(page, ps, index), data = sums(page, frame, column, visual.measure, visual.order, visual.limit, visual.distinct, visual.divide, scale, visual.stat);
  if (!data.labels.length) return {error: 'No rows match.'};
  data.overlay = overlayOf(page, frame, visual, column, data.labels);
  const request = {kind: visual.plot, colour: visual.colour, group: column, measure: visual.measure, z: '', settings: visual.settings || {}, labels: tidyLabels(data.labels),
    y: data.labels.map(l => data.by.get(l)[0]), format: visual.format};
  if (data.overlay) Object.assign(request, data.overlay);
  if (data.fixed) Object.assign(request, data.fixed);
  const drawn = enginePicture(request);
  if (drawn.problem) return {error: drawn.problem};
  const fmt = numberFormat(visual.format), single = visual.distinct || visual.divide;
  return {summary: {svg: drawn.svg, keys: data.labels, keyColumn: column, categories: data.labels.length, unit: 'categories', shown: data.labels.length, window: 'First',
    rows: data.count, formatted: true, total: single ? undefined : fmt(data.total), average: single ? undefined : fmt(data.count ? data.total / data.count : 0),
    drillDown: path.length < levels.length - 1, ...(path.length ? {caption: `${visual.measure} by ${column} (${path.join(', ')})`} : {})}};
}
// A headline card from the numbers the rows give, drawn by the engine as the editor draws it.
function cardSummary(page, ps, index, visual, frozen) {
  if (!engine || !engine._pluss_card) return null;
  const num = raw => paramNumber(ps.params, raw), k = visual.kpi, comparing = k.compare === 'previous' && k.period, own = visual.settings || {};
  const figures = {};
  kpiValue(page, rowsFor(page, ps, index, comparing ? k.period : null), visual, num, comparing ? (ps.slicers[k.period] || '') : '', figures);
  if (k.leader) return null;
  const request = {value: figures.value, target: figures.target, better: k.better, background: own.background || '', reference: figures.reference, gauge: String(k.display === 'gauge'),
    gaugeMin: num(k.gaugeMin) ?? 0, gaugeMax: num(k.gaugeMax) ?? Math.max(figures.value, figures.target ?? figures.value) * 1.25, text: own.kpiText || '', ink: own.kpiInk || own.ink || '', unit: own.kpiUnit || '', prefix: own.kpiPrefix || '', aspect: String(visual.aspect || 0), trendBars: String(own.kpiTrendStyle === 'bars'),
    label: own.kpiLabel || '', nameSize: own.kpiNameSize || '0', icon: own.kpiIcon && own.kpiIcon !== 'none' ? own.kpiIcon : '', left: String(own.kpiAlign === 'left'), benchmark: own.kpiBenchmark || '', trend: figures.series, format: visual.format};
  const drawn = engine.lengthBytesUTF8 ? (() => { const text = JSON.stringify(request), size = engine.lengthBytesUTF8(text) + 1, at = engine._malloc(size);
    engine.stringToUTF8(text, at, size); const answer = engine.UTF8ToString(engine._pluss_card(at)); engine._free(at); return answer; })() : '';
  if (drawn.charCodeAt(0) === 1) return {error: drawn.slice(1)};
  const fmt = numberFormat(visual.format);
  return {summary: {...(frozen.summary || {}), svg: drawn, card: true, formatted: true, rows: rowsCount(page, rowsFor(page, ps, index)), total: fmt(figures.value)}};
}
// The summary of every plot of the page for the reader's choices, or null when one of them cannot be drawn from the file.
function liveView(page, ps) {
  const all = {};
  for (let index = 0; index < page.visuals.length; ++index) {
    const frozen = frozenOf(page, index), visual = withBindings(page, ps.params, page.visuals[index]);
    let made;
    if (!visual.interactive || (visual.rest && visual.rest.svg && atRest(page, ps, index))) made = frozen;
    else if (visual.kpi) made = cardSummary(page, ps, index, visual, frozen);
    else if (visual.table) {
      const statement = visual.table.lines && visual.table.lines.length, comparing = statement && (visual.table.previous || visual.table.change);
      // A statement that sets a period beside the one before it reads every period; the slicer of the period names the one it ends at.
      const rows = rowsFor(page, ps, index, comparing ? visual.table.columns[0].name : null);
      made = frozen.summary ? {summary: statement ? statementData(page, rows, visual, frozen.summary, comparing ? ps.slicers[visual.table.columns[0].name] || '' : '') : groupData(page, ps, index, visual, frozen.summary)} : null;
    } else if (visual.animate || visual.rowPlot || visual.summary?.choices ) made = null;
    else made = plotSummary(page, ps, index, visual, frozen);
    if (!made) return null;
    all[index] = made;
  }
  return all;
}
let focused = null;
function render() {
  const page = D.pages[current], ps = state[current];
  document.querySelectorAll('#tabs button').forEach(b => b.setAttribute('aria-selected', String(Number(b.dataset.page) === current)));
  // The page heading follows the rows the page shows; a button opens another page, carrying the picked value when asked to.
  const head = $('pagehead');
  head.replaceChildren();
  if (page.heading) {
    const rows = page.cube ? rowsFor(page, ps, -1) : [];
    const text = page.heading.replace(/\{([^}]+)\}/g, (_, name) => {
      const at = page.cube ? page.cube.keys.indexOf(name) : -1;
      const values = at < 0 ? [] : [...new Set(rows.map(row => row[at]).filter(v => v !== null))];
      return values.length === 1 ? String(values[0]) : 'All';
    });
    head.append(Object.assign(document.createElement('h2'), {textContent: text}));
  }
  for (const link of page.links || []) {
    if (!link.label) continue;   // a carry rule without a button acts when the page is opened from its tab
    const button = Object.assign(document.createElement('button'), {type: 'button'});
    // An icon button draws the picture and keeps the label as its name; one without an icon shows the label.
    if (link.icon && D.icons[link.icon]) {
      const NS = 'http://www.w3.org/2000/svg', svg = document.createElementNS(NS, 'svg'), path = document.createElementNS(NS, 'path');
      svg.setAttribute('viewBox', '0 0 24 24'); svg.setAttribute('aria-hidden', 'true');
      path.setAttribute('d', D.icons[link.icon]);
      svg.append(path);
      button.append(svg);
      button.className = 'icon';
      button.setAttribute('aria-label', link.label);
      button.title = link.label;
    } else button.textContent = link.label;
    button.addEventListener('click', () => openPage(D.pages.findIndex(p => p.name === link.target)));
    head.append(button);
  }
  const slicers = $('slicers');
  $('reset').onclick = () => { ps.slicers = {}; ps.ranges = {}; ps.pins = {}; ps.pick = null; ps.drill = null; render(); };
  const pinChips = Object.entries(ps.pins || {}).map(([name, value]) => {
    const chip = Object.assign(document.createElement('button'), {type: 'button', className: 'chip pin', textContent: `${name}: ${value}  ✕`, title: 'Remove this filter'});
    chip.addEventListener('click', () => { delete ps.pins[name]; render(); });
    return chip;
  });
  slicers.replaceChildren(...pinChips, ...page.slicers.map(slicer => {
    const label = document.createElement('label');
    if (slicer.range) {
      const bound = key => {
        const input = Object.assign(document.createElement('input'), {type: slicer.date ? 'date' : 'number', placeholder: key});
        input.value = ps.ranges[slicer.column]?.[key] ?? '';
        input.addEventListener('change', () => {
          const range = Object.assign({min: null, max: null}, ps.ranges[slicer.column]);
          range[key] = input.value === '' ? null : slicer.date ? input.value : Number(input.value);
          ps.ranges[slicer.column] = range; if (D.interactions.resetOnSlicer) { ps.pick = null; ps.drill = null; } render();
        });
        return input;
      };
      const at = page.cube.keys.indexOf(slicer.column);
      const seen = !slicer.date && at >= 0 ? page.cube.rows.map(row => row[at]).filter(v => typeof v === 'number') : [];
      if (seen.length) {
        // A number range is two sliders between the smallest and largest value; a slider at its end leaves that side open.
        const low = Math.min(...seen), high = Math.max(...seen);
        const slide = key => {
          const held = ps.ranges[slicer.column]?.[key];
          const input = Object.assign(document.createElement('input'), {type: 'range', min: low, max: high, step: seen.every(Number.isInteger) ? 1 : 'any', value: held ?? (key === 'min' ? low : high)});
          const out = Object.assign(document.createElement('span'), {className: 'note', textContent: `${key === 'min' ? 'From' : 'To'} ${Number(input.value)}`});
          input.addEventListener('input', () => { out.textContent = `${key === 'min' ? 'From' : 'To'} ${Number(input.value)}`; });
          input.addEventListener('change', () => {
            const range = Object.assign({min: null, max: null}, ps.ranges[slicer.column]);
            const value = Number(input.value);
            range[key] = (key === 'min' ? value <= low : value >= high) ? null : value;
            ps.ranges[slicer.column] = range; if (D.interactions.resetOnSlicer) { ps.pick = null; ps.drill = null; } render();
          });
          const wrap = document.createElement('div'); wrap.append(input, out); return wrap;
        };
        label.append(slicer.column, slide('min'), slide('max'));
        return label;
      }
      label.append(slicer.column, bound('min'), bound('max'));
      return label;
    }
    if (panelled && slicer.values.length <= buttonLimit) {
      const row = Object.assign(document.createElement('div'), {className: 'choices'});
      for (const value of slicer.values) {
        const button = Object.assign(document.createElement('button'), {type: 'button', textContent: value});
        button.setAttribute('aria-pressed', String(ps.slicers[slicer.column] === value));
        button.addEventListener('click', () => { ps.slicers[slicer.column] = ps.slicers[slicer.column] === value ? '' : value; if (D.interactions.resetOnSlicer) { ps.pick = null; ps.drill = null; } render(); });
        row.append(button);
      }
      label.append(slicer.column, row);
      return label;
    }
    const select = document.createElement('select');
    select.append(new Option('All', ''), ...slicer.values.map(v => new Option(v, v)));
    select.value = ps.slicers[slicer.column] ?? '';
    select.addEventListener('change', () => { ps.slicers[slicer.column] = select.value; if (D.interactions.resetOnSlicer) { ps.pick = null; ps.drill = null; } render(); });
    label.append(slicer.column, select);
    return label;
  }));
  // Saved views: each bookmark of the page is a button that sets the slicers as they were saved.
  if ((page.views || []).length) {
    const row = Object.assign(document.createElement('div'), {className: 'choices'});
    for (const view of page.views) {
      const button = Object.assign(document.createElement('button'), {type: 'button', textContent: view.name});
      button.addEventListener('click', () => {
        ps.slicers = {}; ps.ranges = {};
        for (const set of view.slicers) setSlicer(ps, set.column, set.relation, set.value);
        if (D.interactions.resetOnSlicer) { ps.pick = null; ps.drill = null; }
        render();
      });
      row.append(button);
    }
    const label = document.createElement('label');
    label.append('Views', row);
    slicers.append(label);
  }
  // Parameters: a slider for a number, a list for a choice.
  for (const spec of page.params || []) {
    const label = document.createElement('label');
    label.className = 'param';
    if (spec.kind === 'number') {
      const slider = Object.assign(document.createElement('input'), {type: 'range', min: spec.low, max: spec.high, step: spec.step, value: ps.params[spec.name]});
      const out = Object.assign(document.createElement('output'), {textContent: ps.params[spec.name]});
      slider.addEventListener('input', () => { out.textContent = slider.value; });
      slider.addEventListener('change', () => { ps.params[spec.name] = slider.value; render(); });
      label.append(spec.name.replace(/([a-z])([A-Z])/g, '$1 $2'), slider, out);
    } else if (spec.kind === 'choice') {
      // A few options show as buttons, one pressed; a longer list stays a list.
      if (spec.options.length <= 4) {
        const row = Object.assign(document.createElement('div'), {className: 'choices'});
        for (const option of spec.options) {
          const button = Object.assign(document.createElement('button'), {type: 'button', textContent: option});
          button.setAttribute('aria-pressed', String(ps.params[spec.name] === option));
          button.addEventListener('click', () => { ps.params[spec.name] = option; render(); });
          row.append(button);
        }
        label.append(spec.name.replace(/([a-z])([A-Z])/g, '$1 $2'), row);
      } else {
        const select = document.createElement('select');
        for (const option of spec.options) select.append(new Option(option, option));
        select.value = ps.params[spec.name];
        select.addEventListener('change', () => { ps.params[spec.name] = select.value; render(); });
        label.append(spec.name.replace(/([a-z])([A-Z])/g, '$1 $2'), select);
      }
    } else continue;
    slicers.append(label);
  }
  const status = $('status');
  status.replaceChildren(ps.drill ? ps.drill.path.join(' › ') : ps.pick ? `${ps.pick.column}: ${ps.pick.values.join(', ')}` : (D.interactions.hint === false ? '' : 'Click a bar or slice to filter the other plots.'));
  const action = (text, run) => { const b = Object.assign(document.createElement('button'), {textContent: text, type: 'button'}); b.onclick = run; status.append(b); };
  if (ps.drill) {
    action('Drill up', () => { ps.drill.path.pop(); if (!ps.drill.path.length) ps.drill = null; render(); });
    action('All levels', () => { ps.drill = null; render(); });
  }
  if (ps.pick) action('Clear', () => { ps.pick = null; render(); });
  // Controls show only when the page has some: slicers, or a selection or drill-down in progress. A page of figures draws none.
  const controlled = slicers.children.length > 0 || !!ps.pick || !!ps.drill || Object.keys(ps.pins || {}).length > 0;
  $('reset').hidden = !controlled;
  status.hidden = !controlled || !status.textContent && !status.children.length;
  $('panel').hidden = !controlled && !panelled;
  const grid = $('grid');
  // The canvas as the editor draws it, while the reader has made no choice of their own; a choice redraws the plots from the rows.
  let stage = $('canvas-host');
  if (!stage) { stage = Object.assign(document.createElement('div'), {id: 'canvas-host'}); grid.before(stage); }
  const untouched = choices(ps) === ps.saved && !ps.pick && !ps.drill;
  const live = D.canvas && page.view && typeof BIViewer !== 'undefined' ? (untouched ? {} : liveView(page, ps)) : null;
  const asSaved = !!live;
  stage.hidden = !asSaved;
  grid.hidden = !!asSaved;
  if (asSaved) {
    BIViewer.show(stage, D.canvas, untouched ? page.view : {at: page.view.at, all: live, parameters: ps.params}, {
      command: (action, params) => {
        const visual = page.visuals[params.visual];
        const levels = visual && (visual.levels.length ? visual.levels : [visual.group]), path = ps.drill && ps.drill.visual === params.visual ? ps.drill.path : [];
        if (action === 'pick' && params.mode === 'clear') ps.pick = null;
        else if (action === 'pick' && visual) {
          const column = levels[Math.min(path.length, levels.length - 1)], same = ps.pick && ps.pick.visual === params.visual && ps.pick.column === column;
          const values = same && params.mode === 'toggle' ? (ps.pick.values.includes(params.value) ? ps.pick.values.filter(v => v !== params.value) : [...ps.pick.values, params.value])
            : same && ps.pick.values.length === 1 && ps.pick.values[0] === params.value ? [] : [params.value];
          ps.pick = values.length ? {visual: params.visual, column, values} : null;
        } else if (action === 'parameter' && params.mode === 'set') ps.params[params.name] = params.value;
        else if (action === 'drill' && visual) { ps.drill = {visual: params.visual, path: [...path, params.value]}; ps.pick = null; }
        else return;
        render();
      },
      pick: () => ps.pick ? {visual: ps.pick.visual, values: ps.pick.values} : null,
      settings: () => ({crossFilter: String(D.interactions.crossFilter), drillClick: String(D.interactions.drillClick), hoverPages: 'false'})
    });
    return;
  }
  const num = raw => paramNumber(ps.params, raw);
  const resolved = visual => withBindings(page, ps.params, visual);
  const makeTile = (source, index, big) => {
    const visual = resolved(source);
    visual.index = index;
    const tile = document.createElement('section');
    tile.className = 'tile';
    const look = visual.style || {};
    if (look.background) { tile.style.background = look.background; tile.classList.add('styled'); }   // a card with a colour of its own shows its figure on that colour
    if (look.ink) tile.style.color = look.ink;
    if (look.edge) tile.style.boxShadow = {left: `inset .3rem 0 0 ${look.edge}`, right: `inset -.3rem 0 0 ${look.edge}`, bottom: `inset 0 -.3rem 0 ${look.edge}`}[look.edgeSide] || `inset 0 .3rem 0 ${look.edge}`;
    if (look.fold) { tile.classList.add('folded'); tile.style.setProperty('--fold', look.fold); }
    const levels = visual.levels.length ? visual.levels : [visual.group];
    const path = ps.drill && ps.drill.visual === index ? ps.drill.path : [];
    const column = levels[Math.min(path.length, levels.length - 1)];
    // The title reads as the editor's does: it can be hidden, aligned, sized and given a subtitle.
    const own = visual.settings || {};
    const heading = Object.assign(document.createElement('h2'), {textContent: visual.caption + (path.length ? ` (${path.join(' › ')})` : '')});
    heading.hidden = own.showTitle === 'false';
    if (own.titleAlign) heading.style.textAlign = own.titleAlign;
    if (own.titleSize) heading.style.fontSize = (0.95 * Number(own.titleSize) / 100) + 'rem';
    if (own.subtitle && !heading.hidden) heading.append(Object.assign(document.createElement('small'), {textContent: own.subtitle, style: 'display:block;font-weight:400;color:var(--muted)'}));
    tile.append(heading);
    if (ps.pick && ps.pick.visual === index) {
      const chip = Object.assign(document.createElement('button'), {type: 'button', className: 'chip', textContent: '✕ Clear selection'});
      chip.addEventListener('click', event => { event.stopPropagation(); ps.pick = null; render(); });
      tile.append(chip);
    }
    if (visual.summary && visual.summary.choices) {
      // Choice parameters as groups of options: the current one is marked, and a press sets the parameter for the whole page.
      heading.hidden = !own.title || own.showTitle === 'false';
      const frame = Object.assign(document.createElement('div'), {className: 'choices-card'});
      frame.style.fontSize = visual.summary.choices.size + 'px';
      for (const name of visual.summary.choices.names) {
        const spec = (page.params || []).find(p => p.name === name), group = Object.assign(document.createElement('div'), {className: 'choice-group'});
        group.append(Object.assign(document.createElement('strong'), {textContent: name.replaceAll('_', ' ')}));
        if (!spec || spec.kind !== 'choice') group.append(Object.assign(document.createElement('small'), {textContent: 'Not a choice parameter'}));
        else for (const option of spec.options) {
          const box = Object.assign(document.createElement('button'), {type: 'button', className: 'choice-box', textContent: option});
          box.setAttribute('aria-pressed', String(ps.params[name] === option));
          box.addEventListener('click', () => { ps.params[name] = option; render(); });
          group.append(box);
        }
        frame.append(group);
      }
      tile.append(frame);
      return tile;
    }
    if (!visual.interactive) { staticVisual(tile, visual.summary, current + ':' + index + (big ? ':big' : ''), visual.settings); return tile; }
    if (visual.kpi) {
      // A card that compares with the previous period reads every period, and takes the current one from the slicer of the period column.
      const comparing = visual.kpi.compare === 'previous' && visual.kpi.period;
      tile.append(kpiValue(page, rowsFor(page, ps, index, comparing ? visual.kpi.period : null), visual, num, comparing ? (ps.slicers[visual.kpi.period] || '') : ''));
      return tile;
    }
    if (visual.table) {
      tile.append(windowed(summaryTable(page, rowsFor(page, ps, index), visual), visual.table.visible, visual.table.fill));
      tile.style.setProperty('--tile-bg', tile.style.background || '#fff');
      return tile;
    }
    if (visual.animate) { animatedPlot(tile, page, ps, index, visual, column); return tile; }
    if (visual.rowPlot) { rowPlot(tile, page, ps, index, visual); return tile; }
    const frame = rowsFor(page, ps, index), scale = num(visual.scale) ?? 1;
    const data = sums(page, frame, column, visual.measure, visual.order, visual.limit, visual.distinct, visual.divide, scale, visual.stat);
    data.overlay = overlayOf(page, frame, visual, column, data.labels);
    const cards = document.createElement('div');
    cards.className = 'cards';
    for (const [name, value] of (visual.distinct || visual.divide ? [['Rows', data.count]] : [['Total ' + visual.measure, data.total], ['Average ' + visual.measure, data.count ? data.total / data.count : 0], ['Rows', data.count]]).filter(([name]) => own.showCards !== 'false' && own['show' + (name === 'Rows' ? 'Rows' : name.split(' ')[0])] !== 'false')) {
      const card = document.createElement('div');
      card.className = 'card';
      card.innerHTML = '<small></small><b></b>';
      card.firstChild.textContent = name; card.lastChild.textContent = name === 'Rows' ? nf.format(value) : numberFormat(name.startsWith('Average') ? {...visual.format, scale: 'none'} : visual.format)(value);   // a mean is what one row holds: no scale
      cards.append(card);
    }
    cards.hidden = !cards.childElementCount;
    tile.append(cards);
    if (!data.labels.length) { tile.append(Object.assign(document.createElement('p'), {className: 'note', textContent: 'No rows match.'})); return tile; }
    const click = (label, many) => {
      const drills = D.interactions.drillClick && path.length < levels.length - 1;
      if (!drills && !D.interactions.crossFilter) return;
      if (drills) { ps.drill = {visual: index, path: [...path, label]}; ps.pick = null; render(); return; }
      const same = ps.pick && ps.pick.visual === index && ps.pick.column === column;
      const values = same && many ? (ps.pick.values.includes(label) ? ps.pick.values.filter(v => v !== label) : [...ps.pick.values, label]) : (same && ps.pick.values.length === 1 && ps.pick.values[0] === label ? [] : [label]);
      ps.pick = values.length ? {visual: index, column, values} : null;
      render();
    };
    if (visual.rest && visual.rest.svg && atRest(page, ps, index)) restingPicture(tile, visual, ps, click, visual.hover ? (label, event) => hoverCard(page, ps, visual, column, label, event) : null);
    else drawPlot(tile, visual, data, ps, click, visual.hover ? (label, event) => hoverCard(page, ps, visual, column, label, event) : null, column);
    return tile;
  };
  // A click on a card, away from its marks, enlarges it over the page; a click outside it or Escape puts it back.
  const tiles = page.visuals.map((visual, index) => {
    const tile = makeTile(visual, index);
    const expand = Object.assign(document.createElement('button'), {type: 'button', className: 'expand', title: 'Enlarge', textContent: '⤢'});
    expand.setAttribute('aria-label', 'Enlarge ' + visual.caption);
    expand.addEventListener('click', event => { event.stopPropagation(); focused = index; render(); });
    tile.append(expand);
    return tile;
  });
  // A card is a frame with a grid of cells; each plot sits in the cell the editor gave it. The finished page draws no cell lines,
  // no divider and no empty cell: only the plots, placed where they were.
  const shown = [], emitted = new Set();
  // A block of merged cells starts in its cell and covers its columns to the right and its rows downwards.
  const place = (node, cell, across, down) => {
    const row = Math.floor((Number(cell) - 1) / page.columns), column = (Number(cell) - 1) % page.columns;
    node.style.gridColumn = (column + 1) + ' / span ' + (Number(across) || 1);
    node.style.gridRow = (row + 1) + ' / span ' + (Number(down) || 1);
  };
  if (page.canvas) {
    // A canvas page: each container sits at its box on the stage, and each card at its box inside the container. Nothing else is drawn.
    const percent = v => Number(v) / 10 + '%', put = (node, x, y, w, h) => { node.style.left = percent(x); node.style.top = percent(y); node.style.width = percent(w); node.style.height = percent(h); };
    const stage = Object.assign(document.createElement('div'), {className: 'stage'});
    // One set of box settings (a section, a card, a pocket); text settings pass down to what a box holds.
    const resolve = (outer = {}, own = {}) => { const merged = {}; for (const key of ['align', 'ink', 'font', 'size']) if (outer[key] !== undefined) merged[key] = outer[key]; return Object.assign(merged, own); };
    const fonts = {serif: 'Georgia, serif', monospace: 'ui-monospace, monospace', rounded: 'ui-rounded, system-ui, sans-serif'}, aligns = {left: 'left', centre: 'center', right: 'right'};
    const wear = (node, look) => {
      node.style.border = look.border && look.border !== 'none' ? (look.border === 'bold' ? '.2rem' : '1px') + ' ' + (look.border === 'dashed' ? 'dashed' : 'solid') + ' ' + (look.borderColour || '#c9d6e4') : '';
      node.style.background = look.background || ''; node.style.color = look.ink || ''; node.style.fontFamily = fonts[look.font] || '';
      node.style.fontSize = look.size && look.size !== '100' ? Number(look.size) / 100 + 'rem' : '';
      node.style.textAlign = aligns[look.align || 'left'];
      node.style.setProperty('--card-text-align', aligns[look.align || 'left']);
      node.style.setProperty('--card-align', {left: 'flex-start', centre: 'center', right: 'flex-end'}[look.align || 'left']);
    };
    const pocketBody = (layer, box, own, outer) => {
      const node = Object.assign(document.createElement('div'), {className: 'pocket'}), body = Object.assign(document.createElement('div'), {className: 'pocket-body'}), look = resolve(outer, own);
      put(node, box.x, box.y, box.w, box.h);
      body.style.inset = Number(look.margin || 0) / 10 + '%';
      wear(body, look);
      node.append(body); layer.append(node);
      return body;
    };
    for (const panel of page.panels || []) {
      const frame = Object.assign(document.createElement('section'), {className: 'panel'}), inner = Object.assign(document.createElement('div'), {className: 'inner'});
      put(frame, panel.x, panel.y, panel.w, panel.h);
      wear(frame, panel.style || {});
      page.visuals.forEach((item, at) => {
        if (item.panel !== panel.name) return;
        const content = tiles[at], card = Object.assign(document.createElement('div'), {className: 'card'}), layer = Object.assign(document.createElement('div'), {className: 'layer'}), look = resolve(panel.style, item.cardStyle);
        put(card, item.bx, item.by, item.bw, item.bh);
        wear(card, look);
        layer.style.inset = Number(look.padding || 0) / 10 + '%';
        pocketBody(layer, item.main || {x: 0, y: 0, w: 1000, h: 1000}, item.mainStyle, look).append(content);
        for (const entry of item.pockets || []) pocketBody(layer, entry.box, entry.style, look).textContent = entry.text;
        card.append(layer);
        inner.append(card);
      });
      frame.append(inner);
      stage.append(frame);
    }
    stage.style.gridColumn = '1 / -1';   // the stage is the whole page
    stage.style.aspectRatio = String(page.stageAspect);   // the shape the report's canvas setting names, the same as in the editor
    shown.push(stage);
  }
  page.visuals.forEach((item, at) => {
    if (page.canvas) return;
    const definition = item.card && (page.cards || []).find(card => card.name === item.card);
    if (!definition) {
      if (page.columns && Number(item.cell)) place(tiles[at], item.cell, item.mergeAcross, item.mergeDown);   // a page of rows and columns keeps each plot in its cells
      else if (!page.columns) {   // a flowing page keeps the width and height the plot was given: a headline number stays small beside a tall table
        tiles[at].style.gridColumn = 'span ' + (Number(item.width) || flowColumns);
        if (Number(item.height)) tiles[at].style.height = item.height + 'rem';
      }
      foldShape(tiles[at], '--fold'); shown.push(tiles[at]); return;
    }
    if (emitted.has(definition.name)) return;
    emitted.add(definition.name);
    const group = document.createElement('div'), first = tiles[at];
    group.className = 'tile cardgroup';
    if (page.columns && Number(definition.cell)) place(group, definition.cell, definition.mergeAcross, definition.mergeDown);
    else group.style.gridColumn = 'span ' + (definition.columns > 1 ? flowColumns : Math.max(1, Math.floor(flowColumns / 2)));   // as the editor: a wide card spans the page, a single column takes half
    group.style.setProperty('--cells', definition.columns);
    const weights = String(definition.heights || '').split(',').map(Number);   // rows of unequal height, as the editor draws them
    if (weights.length === Number(definition.rows) && weights.every(w => w > 0)) group.style.gridTemplateRows = weights.map(w => w + 'fr').join(' ');
    // A plot that keeps an own card inside the card wears its own look; the frame takes the first plot that does not.
    const members = page.visuals.map((m, i) => m.card === definition.name ? i : -1).filter(i => i >= 0);
    const baseAt = members.find(i => !(page.visuals[i].style || {}).solo), base = baseAt === undefined ? null : tiles[baseAt];
    if (base) {
      for (const name of ['background', 'color', 'boxShadow']) group.style[name] = base.style[name];
      group.style.setProperty('--fold', base.style.getPropertyValue('--fold'));
      if (base.classList.contains('folded')) group.classList.add('folded');
    }
    page.visuals.forEach((member, index) => {
      if (member.card !== definition.name) return;
      const tile = tiles[index], cell = Number(member.slot) - 1;
      tile.style.gridColumn = (cell % definition.columns + 1) + ' / span ' + (Number(member.across) || 1);
      tile.style.gridRow = (Math.floor(cell / definition.columns) + 1) + ' / span ' + (Number(member.down) || 1);
      if (!(member.style || {}).solo) {
        tile.classList.remove('folded');
        for (const name of ['background', 'boxShadow']) tile.style[name] = '';
      } else tile.classList.add('solo');
      tile.classList.add('incard');
      foldShape(tile, '--fold');
      group.append(tile);
    });
    foldShape(group, '--fold');
    shown.push(group);
  });
  const shares = (text, n) => { const w = String(text || '').split(',').map(Number); return w.length === n && w.every(v => v > 0) ? w : null; };
  const wide = page.columns && shares(page.weightColumns, Number(page.columns));
  const heights = page.columns ? String(page.rowHeights || '').split(',').map(Number) : [];   // rem; 0 is a row that fits its content
  const tall = heights.length === Number(page.rows) && heights.every(v => v >= 0) && heights.some(v => v > 0) ? heights : null;
  grid.style.gridTemplateColumns = wide ? wide.map(w => `minmax(0, ${w}fr)`).join(' ') : `repeat(${page.columns || flowColumns}, minmax(0, 1fr))`;
  grid.style.gridTemplateRows = tall ? tall.map(h => h > 0 ? `${h}rem` : 'auto').join(' ') : '';
  grid.classList.toggle('sized-rows', !!tall);
  grid.style.alignItems = page.columns ? '' : 'start';   // a flowing page lets each card keep its own height
  grid.replaceChildren(...shown);
  packer.disconnect();
  // A flowing page packs its cards: a row is a small unit, a card spans as many units as its height needs, and a later card fills the
  // hole beside a taller one, so no space is left empty. A page of rows and columns keeps the cells it was given.
  Object.assign(grid.style, page.columns ? {gridAutoFlow: '', gridAutoRows: '', rowGap: ''} : {gridAutoFlow: 'dense', gridAutoRows: packUnit + 'rem', rowGap: '0'});
  if (!page.columns) for (const tile of shown) { packer.observe(tile); span(tile); }
  const old = $('focus');
  if (old) old.remove();
  if (focused !== null && focused < page.visuals.length) {
    const veil = Object.assign(document.createElement('div'), {id: 'focus'});
    const big = makeTile(page.visuals[focused], focused, true);
    big.classList.add('big');
    const close = Object.assign(document.createElement('button'), {type: 'button', className: 'expand', title: 'Close (Esc)', textContent: '✕'});
    close.setAttribute('aria-label', 'Close');
    close.addEventListener('click', () => { focused = null; render(); });
    big.append(close);
    veil.append(big);
    veil.addEventListener('click', event => { if (event.target === veil) { focused = null; render(); } });
    document.body.append(veil);
  }
}
addEventListener('keydown', event => {
  if (event.key !== 'Escape') return;
  if (focused !== null) { focused = null; render(); } else if (state[current].pick) { state[current].pick = null; render(); }
});
// A click on the empty page, away from any card, clears the selection.
document.querySelector('main').addEventListener('click', event => { if (!event.target.closest('.tile, .slicers, button') && state[current].pick) { state[current].pick = null; render(); } });
$('tabs').replaceChildren(...D.pages.map((page, i) => {
  if (page.hoverOnly) return '';
  const button = Object.assign(document.createElement('button'), {textContent: page.name, type: 'button'});
  button.setAttribute('role', 'tab');
  button.dataset.page = i;
  button.onclick = () => openPage(i);
  return button;
}));
render();
</script></html>)SHARE";

}  // namespace pluss::bi::editor
