// The canvas of a shared page. The editor draws a page with VisualCanvas and the tile functions of tiles.js, from the pictures and
// tables its engine sends; a shared page draws the same canvas with the same code, from the same pictures and tables, inside its own
// shadow root so the editor's style sheet reaches the canvas and nothing else.
const BIViewer = (() => {
  // The tile of the editor's canvas, with the handles for moving and resizing that a shared page never shows.
  const tileMarkup = `<section class="plot-tile" tabindex="0">
              <button type="button" class="plot-move" draggable="true" title="Move plot · Drag or use arrow keys" aria-label="Move plot with arrow keys">⠿</button>
              <button type="button" class="plot-remove" title="Remove plot" aria-label="Remove plot">×</button>
              <div class="report-metrics"></div>
              <figure class="report-chart">
                <figcaption></figcaption>
                <button type="button" class="icon-button chart-format-shortcut" aria-label="Style chart" title="Plot style"><svg aria-hidden="true"><use href="#icon-tools"/></svg></button>
                <button type="button" class="icon-button chart-expand" aria-label="Enlarge chart" title="Enlarge chart" aria-haspopup="dialog"><svg aria-hidden="true"><use href="#icon-magnify"/></svg></button>
                <img alt="" draggable="false">
              </figure>
              <button type="button" class="plot-resize" title="Resize plot · Drag or use arrow keys · Double-click to reset" aria-label="Resize plot with arrow keys, Enter to reset">◢</button>
             </section>`;
  let shadow, host, canvas, tiles, report, options, stages;

  function setup(container, settings) {
    options = settings;
    if (shadow && shadow.host.parentNode === container) return;
    const element = Object.assign(document.createElement('div'), {id: 'viewer'});
    shadow = element.attachShadow({mode: 'open'});
    const css = document.getElementById('viewer-css').textContent, icons = document.getElementById('viewer-icons').textContent;
    shadow.innerHTML = `<style>${css}
:host { display: block; }
.plot-move, .plot-remove, .plot-resize, .chart-format-shortcut, .plot-empty, .track-divider { display: none !important; }
.plot-card::before { display: none !important; }   /* the cell guides are for placing plots */   /* a reader does not edit the layout */
#report-canvas { min-height: 0; }
/* The dashed frames of the stage and of each section are the editor's guides to the layout; a reader sees a section's edge only when its style gives it one. */
#report-visuals.canvas-stage, .canvas-panel { border: 0; background: none; border-radius: 0; }
.enlarged { position: fixed; inset: 0; z-index: 50; display: grid; place-items: center; background: #0008; }
.enlarged img { max-width: 92vw; max-height: 92vh; background: #fff; border-radius: .5rem; padding: 1rem; }
</style>${icons}<article id="report-canvas"><div id="report-visuals"></div></article><template id="plot-template">${tileMarkup}</template>`;
    container.replaceChildren(element);
    host = shadow.getElementById('report-visuals');
    stages = {
      race: BIControls.create('RaceStage', {autoplay: () => true}),
      data: BIControls.create('DataStage', {}),
      frame: BIControls.create('FrameStage', {autoplay: () => true})
    };
    tiles = BITiles.create({
      report: () => report, stages,
      command: (action, params) => options.command(action, params),
      pick: () => options.pick(),
      settings: () => options.settings(),
      hover: {cancel() {}, hide() {}, later() {}}
    });
    const none = () => {};
    canvas = BIControls.create('VisualCanvas', {
      plotTitle: BITiles.plotTitle, host, template: shadow.getElementById('plot-template'), run: none, select: none, insert: none,
      render: (tile, page, summary) => tiles.renderPlot(tile, page, summary),
      // The frame of a card of several plots wears the style of its first plot; the plots inside wear none of their own.
      card(group, first, members) {
        const base = members.find(tile => !tile.classList.contains('solo'));
        for (const name of ['--tile-background', '--tile-ink', '--tile-edge', '--tile-fold'])
          group.style.setProperty(name, base ? base.style.getPropertyValue(name) : '');
        for (const name of ['edged', 'folded']) group.classList.toggle(name, !!base && base.classList.contains(name));
        for (const tile of members) { if (!tile.classList.contains('solo')) tile.classList.remove('edged', 'folded'); BITiles.foldShape(tile, '--tile-fold'); }
        BITiles.foldShape(group, '--tile-fold');
      }
    });
  }

  // A plot enlarged over the page: its picture, until a click or Escape puts it back.
  function enlarge(image) {
    const veil = Object.assign(document.createElement('div'), {className: 'enlarged'});
    veil.append(Object.assign(document.createElement('img'), {src: image.src, alt: image.alt}));
    const close = () => { veil.remove(); removeEventListener('keydown', onKey); };
    const onKey = event => { if (event.key === 'Escape') close(); };
    veil.addEventListener('click', close);
    addEventListener('keydown', onKey);
    shadow.append(veil);
  }

  // Draws one page: `canvas` is what the file keeps of the editor's report, `view` the pictures and tables of this page.
  function show(container, data, view, settings) {
    setup(container, settings);
    report = data.report;
    report.active = view.at;
    host.dataset.padding = report.settings?.cardPadding || 'normal';
    if (view.parameters) report.parameters = {...report.parameters, ...view.parameters};   // the choices the reader has made
    const page = {...report.pages[view.at], locked: true, selected: -1};
    for (const stage of [stages.race, stages.frame]) stage.keep(new Set(page.visuals.map((_, visual) => view.at + ':' + visual)));
    // The plot the editor had selected keeps its own picture in `summary`; the others are in `others`. A page redrawn for the reader's
    // choices brings the summary of every plot in `all`.
    const selected = Number(report.pages[view.at].selected);
    const all = view.all || {...view.others, [selected]: {summary: view.summary, error: view.error}};
    canvas.sync(page, data.layout, all, {summary: undefined, error: 'Nothing to show'}, 0, '');
    for (const button of shadow.querySelectorAll('.chart-expand')) button.onclick = () => enlarge(button.parentElement.querySelector('img'));
  }

  return {show};
})();
