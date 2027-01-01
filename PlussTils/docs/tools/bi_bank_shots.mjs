// Pictures of the multi-table features, from a running editor that holds the bank tables and their links.
//
//   node bi_bank_shots.mjs <editor-url-with-token> <data-folder> <out-folder>
// Start the editor on an empty project, import the tables from <data-folder> and add the suggested links first
// (the guide's own steps do the same by hand).
import {start} from './bi_shots_lib.mjs';

const [url, folder, outDir] = process.argv.slice(2);
if (!url || !folder || !outDir) throw new Error('usage: bi_bank_shots.mjs <url> <data-folder> <out>');
const {run, shot, annotated, open, ribbon, api, pause, setup, close} = await start(url, outDir);

try {
  await setup();
  await open();
  await ribbon('Data', 'Relations');
  await run(`
    for (let i = 0; i < 100 && document.querySelectorAll('#relations-lines path').length === 0; i++) await new Promise(r => setTimeout(r, 200));`);
  await pause(500);
  await annotated('bi_relations', ['#view-relations', '#relations-cards', '#relations-inspector .tool-section']);

  // The left panel: the Columns section on the largest table, with the list cut to five rows.
  await ribbon('Data', 'Data view');
  await pause(500);
  const side = await run(`const b = document.querySelector('aside.sidebar').getBoundingClientRect(); return {x: b.left, y: b.top, width: b.width, height: b.height};`);
  await run(`const list = document.querySelector('#column-list'); list.scrollTop = 0;`);
  await annotate_columns();
  async function annotate_columns() {
    await annotated('bi_columns', ['#project-columns > summary', '#column-summary', '#column-list em', '#column-list', 'details[data-section="steps"] > summary']);
  }

  // Cross-filtering: three plots of the order table, one category picked in the first.
  await run(`[...document.querySelectorAll('#sources > *')].find(x => x.textContent.includes('order')).click(); await new Promise(r => setTimeout(r, 2500));`);
  await api('/api/report?action=insert&index=0&group=bank_to&measure=amount&plot=column', '');
  await api('/api/report?action=insert&index=0&group=k_symbol&measure=amount&plot=horizontal', '');
  await api('/api/report?action=insert&index=0&group=bank_to&measure=amount&plot=pie', '');
  await api('/api/report?action=pick&index=0&visual=0&value=WX&mode=set', '');
  await open();
  console.log('tiles', await run(`document.querySelector('a[href="#view"]').click();
    for (let i = 0; i < 40 && document.querySelectorAll('.plot-tile').length < 3; i++) await new Promise(r => setTimeout(r, 250));
    await new Promise(r => setTimeout(r, 1500));
    document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });
    return document.querySelectorAll('.plot-tile').length + ' ' + document.querySelector('#report-message')?.textContent;`));
  await ribbon('View');
  await run(`document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });`);
  await annotated('bi_cross_filter', ['#show-interactions', '#shot-tile-0', '#shot-tile-1', '#interactions-section']);
  await api('/api/report?action=pick&index=0&visual=0&mode=clear', '');

  // Drill-down: the pie gets two levels and is opened at one bank.
  const levels = ['bank_to', 'k_symbol'].join('\x1f');
  await api('/api/report?action=levels&index=0&visual=2&levels=' + encodeURIComponent(levels), '');
  await api('/api/report?action=drill&index=0&visual=2&mode=down&value=QR', '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click();
    for (let i = 0; i < 40 && document.querySelectorAll('.plot-tile').length < 3; i++) await new Promise(r => setTimeout(r, 250));
    await new Promise(r => setTimeout(r, 1500));
    document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });
    document.getElementById('show-interactions').click(); await new Promise(r => setTimeout(r, 600));`);
  await annotated('bi_drill', ['#shot-tile-2', '#drill-levels', '#drill-apply', '#drill-path', '#drill-up']);

  // Hover page, bookmarks and parameters, and a table with a conditional formatting rule.
  await api('/api/report?action=parameter&index=0&mode=set&name=floor&value=1000', '');
  await api('/api/report?action=bookmark&index=0&mode=save&name=' + encodeURIComponent('All banks'), '');
  await api('/api/report?action=add&index=0', '');
  await api('/api/report?action=bind&index=1&group=k_symbol&measure=amount&plot=horizontal', '');
  await api('/api/report?action=rename&index=1&name=Detail', '');
  await api('/api/report?action=select&index=0', '');
  await api('/api/report?action=tooltip&index=0&visual=0&page=Detail', '');
  await api('/api/report?action=levels&index=0&visual=2&levels=', '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click();
    for (let i = 0; i < 40 && document.querySelectorAll('.plot-tile').length < 3; i++) await new Promise(r => setTimeout(r, 250));
    await new Promise(r => setTimeout(r, 1500));
    document.getElementById('show-interactions').click(); await new Promise(r => setTimeout(r, 600));
    document.getElementById('hover-title').scrollIntoView({block: 'start'}); await new Promise(r => setTimeout(r, 300));`);
  await annotated('bi_interactions', ['#hover-page', '#bookmark-name', '#bookmark-list', '#parameter-name', '#parameter-list']);
  await api('/api/report?action=insert&index=0&group=bank_to&measure=amount&plot=table', '');
  await api('/api/report?action=formatChart&index=0&settings=' + encodeURIComponent(JSON.stringify({cfRule: 'colour scale', cfColour: '#2f7de1', tableLimit: '10', tableColumns: ['bank_to', 'k_symbol', 'amount'].join('\x1f')})), '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click();
    for (let i = 0; i < 40 && !document.querySelector('.data-table td[style]'); i++) await new Promise(r => setTimeout(r, 250));
    await new Promise(r => setTimeout(r, 800));`);
  await ribbon('Plot');
  await run(`document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });`);
  await annotated('bi_cond_format', ['#shot-tile-3']);

  // Settings, Data: the largest file the editor will open.
  await run(`document.querySelector('.rail-icon[title="Settings"]').click(); await new Promise(r => setTimeout(r, 500));
    document.querySelector('[data-settings-page="data"]').click(); await new Promise(r => setTimeout(r, 400));`);
  await annotated('bi_settings_data', ['[data-settings-page="data"]', '#app-data > :nth-child(1)', '#app-data > :nth-child(2)', '#import-limit-note']);
  await run(`document.querySelector('#settings-close').click();`);

  // Add table: the folder browser, pointed at the data folder.
  await run(`document.querySelector('#csv').click(); await new Promise(r => setTimeout(r, 600));
    const path = document.querySelector('#file-path'); path.value = ${JSON.stringify(folder)};
    document.querySelector('#file-goto').requestSubmit(); await new Promise(r => setTimeout(r, 1200));`);
  await annotated('bi_add_table', ['#csv', '#file-goto', '#file-list']);
} finally {
  close();
}
