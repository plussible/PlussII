// Pictures of the report-building features: the File menu, column names, statement tables with change arrows,
// the statement-lines builder and a page that mixes a card and a table.
//
//   node bi_report_shots.mjs <editor-url-with-token> <loan.csv> <out-folder>
// Start the editor on an empty project first. The script loads the table the way the guide does (the import
// command), inserts the visuals, and numbers the parts of each picture from the elements' own boxes.
import {start} from './bi_shots_lib.mjs';

const [url, loan, outDir] = process.argv.slice(2);
if (!url || !loan || !outDir) throw new Error('usage: bi_report_shots.mjs <url> <loan.csv> <out>');
const {run, shot, annotated, open, ribbon, api, pause, setup, close} = await start(url, outDir, {width: 1600, height: 960});
const field = (key, value) => `${key}=${encodeURIComponent(value)}`;
const settings = object => encodeURIComponent(JSON.stringify(object));

try {
  await setup();
  await open();
  await api('/api/start?decision=saved', '');
  await api('/api/import?path=' + encodeURIComponent(loan), '');
  await pause(1500);
  await open();

  // The File menu with its Share submenu.
  await run(`document.getElementById('ribbon-file').click(); await new Promise(r => setTimeout(r, 300));
    const share = document.querySelector('#file-share-menu'); share.dispatchEvent(new MouseEvent('mouseover', {bubbles: true}));
    share.click(); await new Promise(r => setTimeout(r, 400));`);
  await annotated('bi_file_menu', ['#ribbon-file', '#file-recent', '#file-share-menu', '#file-share-flyout']);
  await run(`document.dispatchEvent(new KeyboardEvent('keydown', {key: 'Escape', bubbles: true})); document.getElementById('ribbon-file').blur();`);

  // A table of the loans, one column for each loan length, as a statement.
  await api('/api/report?action=insert&index=0&group=duration&measure=amount&plot=table', '');
  await api('/api/report?action=formatChart&index=0&settings=' + settings({
    tableGroup: 'duration',
    tableLines: ['Amount lent = data[amount]', 'Monthly payments = data[payments]', 'Payment share = data[payments] / data[amount] : percent'].join('\n'),
    tableChange: 'true'}), '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click(); await new Promise(r => setTimeout(r, 1800));
    document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });`);
  await annotated('bi_statement_table', ['#shot-tile-0']);

  // The sidebar of the table: its column names and its statement lines.
  await run(`document.getElementById('plot-style-command').click(); await new Promise(r => setTimeout(r, 600));
    const head = [...document.querySelectorAll('h3.section-title')].find(e => e.textContent.trim() === 'Table' && e.getBoundingClientRect().width > 0);
    if (!head.closest('details').open) head.closest('summary').click(); await new Promise(r => setTimeout(r, 500));
    document.querySelector('.statement-lines').scrollIntoView({block: 'center'}); await new Promise(r => setTimeout(r, 300));`);
  await annotated('bi_statement_lines', ['#shot-tile-0', '.statement-lines']);
  // The same table as plain rows, with display names for its columns.
  await api('/api/report?action=formatChart&index=0&settings=' + settings({
    tableGroup: '', tableLines: '', tableChange: 'false', tableCompare: 'off',
    tableColumns: ['loan_id', 'account_id', 'amount', 'duration', 'payments'].join('\x1f'), tableLimit: '6',
    tableLabels: ['loan_id = Loan number', 'account_id = Account', 'amount = Amount lent', 'duration = Months', 'payments = Monthly payment'].join('\n')}), '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click(); await new Promise(r => setTimeout(r, 1800));
    document.querySelectorAll('.plot-tile').forEach((tile, i) => { tile.id = 'shot-tile-' + i; });
    document.getElementById('plot-style-command').click(); await new Promise(r => setTimeout(r, 600));
    const head = [...document.querySelectorAll('h3.section-title')].find(e => e.textContent.trim() === 'Table' && e.getBoundingClientRect().width > 0);
    if (!head.closest('details').open) head.closest('summary').click(); await new Promise(r => setTimeout(r, 500));
    document.querySelector('.column-names').scrollIntoView({block: 'center'}); await new Promise(r => setTimeout(r, 300));`);
  await annotated('bi_column_names', ['#shot-tile-0', '.column-names']);

  // A card: a frame with its own cells, drawn on the page and set up from Layout.
  await api('/api/report?action=addCard&index=0&columns=2&rows=1', '');
  await open();
  await run(`document.querySelector('a[href="#view"]').click(); await new Promise(r => setTimeout(r, 1800));
    `);
  await ribbon('Visuals');
  await run(`document.getElementById('plot-layout').click(); await new Promise(r => setTimeout(r, 600));`);
  await annotated('bi_card_layout', ['#plot-layout', '.layout-card-tools', '.plot-card']);
} finally {
  close();
}
