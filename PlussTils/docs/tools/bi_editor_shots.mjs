// Regenerates the PlussBI editor guide pictures from a running editor.
//
//   node bi_editor_shots.mjs <editor-url-with-token> <orders.csv> <out-folder>
//
// It drives a headless browser through the steps the guide describes, so every
// picture is the real window. Start the editor on an empty project first:
//   pluss bi guide.pbw --no-browser
import {readFileSync} from 'node:fs';
import {start} from './bi_shots_lib.mjs';

const [url, csvPath, outDir] = process.argv.slice(2);
if (!url || !csvPath || !outDir) throw new Error('usage: bi_editor_shots.mjs <url> <orders.csv> <out>');
const {run, shot, annotated, open, ribbon, api, setup, close} = await start(url, outDir);
const hover = text => run(`
  const row = [...document.querySelectorAll('.cascade-row')].filter(r => r.offsetParent).find(r => r.textContent.trim() === ${JSON.stringify(text)});
  row.dispatchEvent(new MouseEvent('mouseover', {bubbles: true}));
  await new Promise(r => setTimeout(r, 250));`);
const describe = async (tab, command) => {
  await ribbon(tab, command);
  console.log('== ' + tab + ' / ' + command + ': ' + await run(`return document.querySelector('[aria-label="Workspace tools"]').innerText.replace(/\\n+/g, ' | ');`));
};

try {
  await setup();
  await open();
  await shot('bi_empty');

  await api('/api/import', readFileSync(csvPath, 'utf8'), {'X-PlussBI-Filename': 'orders.csv'});
  await open();
  await ribbon('Data', 'Data view');
  await shot('bi_data');
  await annotated('bi_tour', ['header.topbar', 'nav.rail', 'aside.sidebar', 'nav.workspace-toolbar', '.data-grid', 'aside.inspector']);

  await ribbon('Data', 'Data quality');
  await shot('bi_quality');

  await ribbon('Data', 'Operations');
  await run(`document.querySelector('#operation-id-trigger').click(); await new Promise(r => setTimeout(r, 300));`);
  await hover('Time series');
  await hover('Changes');
  await annotated('bi_operations_menu', ['#operation-id-trigger', '.picker-results .cascade-row[aria-expanded="true"]', '.control-picker > .picker-flyout', '.picker-flyout .picker-flyout']);
  await run(`document.querySelector('.control-picker')?.hidePopover();`);

  // Home: filter and sort, each opened from its own ribbon command.
  await ribbon('Data', 'Data view');
  await ribbon('Home', 'Filter');
  await shot('bi_filter');
  await ribbon('Home', 'Sort');
  await shot('bi_sort');

  // An applied step: a group statistic column, then the Applied steps list.
  await ribbon('Data', 'Operations');
  await run(`
    const select = document.querySelector('#operation-id');
    select.value = [...select.options].find(o => o.textContent === 'Add group statistic column').value;
    select.dispatchEvent(new Event('change'));
    await new Promise(r => setTimeout(r, 500));
    const form = document.querySelector('#operation-form');
    const tick = (list, name) => [...list.querySelectorAll('input')].find(b => b.parentElement.textContent.trim() === name).click();
    const lists = [...form.querySelectorAll('.column-checklist')];
    tick(lists[0], 'region');
    const measure = form.querySelector('[name=arg1]'); measure.value = 'units'; measure.dispatchEvent(new Event('change'));
    const name = form.querySelector('[name=arg3]'); name.value = 'region_total'; name.dispatchEvent(new Event('input'));
    const statistic = form.querySelector('[name=arg2]'); statistic.value = 'Sum'; statistic.dispatchEvent(new Event('change'));
    await new Promise(r => setTimeout(r, 400));`);
  await annotated('bi_operation_form', ['#operation-id-trigger', '#operation-fields', '#operation-apply']);
  await run(`document.querySelector('#operation-apply').click(); await new Promise(r => setTimeout(r, 900));`);
  await ribbon('Data', 'Data view');
  await annotated('bi_steps', ['#project-steps', '.data-grid', 'aside.inspector']);

  // An operation with optional settings: the Options section, opened.
  await ribbon('Data', 'Operations');
  await run(`
    const select = document.querySelector('#operation-id');
    select.value = [...select.options].find(o => o.textContent === 'Rolling statistic').value;
    select.dispatchEvent(new Event('change'));
    await new Promise(r => setTimeout(r, 500));
    document.querySelector('#operation-fields details.operation-options').open = true;
    await new Promise(r => setTimeout(r, 300));`);
  await annotated('bi_operation_options', ['#operation-fields', '#operation-fields details.operation-options']);

  // Plots: the gallery, then a plot on the page.
  await ribbon('Insert', 'Plot');
  await annotated('bi_gallery', ['#gallery-search', '.gallery-tile']);
  await api('/api/report?action=insert&index=0&group=region&measure=units&plot=column', '');
  await api('/api/report?action=insert&index=0&group=units&measure=units&plot=histogram', '');
  await open();
  await run(`document.querySelector('a[href="#view"], [data-rail="pages"]')?.click(); await new Promise(r => setTimeout(r, 600));`);
  await annotated('bi_page', ['#project-pages', '.plot-tile', 'aside.inspector']);

  // A second page with the summary visuals: KPI card, Table, Matrix.
  console.log('add page', await api('/api/report?action=add&index=0', ''));
  console.log('select', await api('/api/report?action=select&index=1', ''));
  console.log('kpi', await api('/api/report?action=insert&index=1&group=units&measure=units&plot=kpi', ''));
  console.log('table', await api('/api/report?action=insert&index=1&group=region&measure=units&plot=table', ''));
  console.log('matrix', await api('/api/report?action=insert&index=1&group=region&measure=units&plot=matrix&z=product', ''));
  await open();
  await run(`document.querySelector('a[href="#view"], [data-rail="pages"]')?.click(); await new Promise(r => setTimeout(r, 600));`);
  await shot('bi_summary_page');
  await api('/api/report?action=select&index=0', '');
  await open();

  await ribbon('File');
  await shot('bi_file');
  await ribbon('Plot', 'Style');
  await shot('bi_style');
  await ribbon('View', 'Slicers');
  await shot('bi_slicers');

  if (process.env.DESCRIBE) {
    for (const [tab, commands] of Object.entries({File: ['New', 'Open', 'Recent', 'Save', 'Save as', 'Package', 'Export'],
        Home: ['Filter', 'Sort', 'Clean'], Data: ['Format', 'Assign', 'Summarize', 'Formula'],
        Insert: ['New page', 'KPI', 'Table', 'Matrix'], Plot: ['Discrete', 'Continuous', 'Mixed', 'Distribution', 'Layout'],
        View: ['Page filter', 'Slicers']}))
      for (const command of commands) await describe(tab, command);
  }
} finally {
  close();
}
