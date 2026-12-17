const token = new URL(location.href).searchParams.get('token');
const $ = id => document.getElementById(id);
let state = null;

function notice(message, error = false) {
  $('notice').textContent = message;
  $('notice').classList.toggle('error', error);
}

async function request(path, body, headers = {}) {
  const response = await fetch(path, {method: body === undefined ? 'GET' : 'POST', body,
    headers: {'X-PlussBI-Token': token, ...headers}, cache: 'no-store'});
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || 'Request failed');
  return data;
}

function render(next) {
  state = next;
  $('table-name').textContent = next.table || 'Your data view';
  $('source').textContent = next.table ? `${next.table}.csv` : 'No file imported';
  $('project-path').textContent = `Project: ${next.file}`;
  $('preview').innerHTML = next.preview;
  const previous = $('column').value;
  $('column').replaceChildren();
  for (const name of next.columns) {
    const option = document.createElement('option');
    option.value = name;
    option.textContent = name;
    $('column').append(option);
  }
  if (next.columns.includes(previous)) $('column').value = previous;
  $('steps').replaceChildren();
  for (const step of next.steps) {
    const item = document.createElement('li');
    item.textContent = `${step.feature} ${step.relation.replace('_', ' ')} ${step.value}`;
    $('steps').append(item);
  }
  $('apply').disabled = !next.table;
  $('undo').disabled = !next.steps.length;
  $('export').disabled = !next.table;
}

async function act(path, body, headers, success) {
  try { render(await request(path, body, headers)); notice(success); }
  catch (error) { notice(error.message, true); }
}

document.addEventListener('DOMContentLoaded', async () => {
  if (!token) { notice('Missing editor session token', true); return; }
  try { render(await request('/api/state')); }
  catch (error) { notice(error.message, true); }
  $('csv').addEventListener('change', async event => {
    const file = event.target.files[0];
    if (!file) return;
    if (file.size > 32 * 1024 * 1024) { notice('CSV exceeds the 32 MiB import limit', true); return; }
    await act('/api/import', await file.arrayBuffer(), {'X-PlussBI-Filename': encodeURIComponent(file.name)}, 'CSV imported');
  });
  $('apply').addEventListener('click', async () => {
    const body = new URLSearchParams({feature: $('column').value, relation: $('relation').value, value: $('value').value});
    await act('/api/filter', body, {'Content-Type': 'application/x-www-form-urlencoded'}, 'Filter applied');
  });
  $('undo').addEventListener('click', () => act('/api/undo', '', {}, 'Last step removed'));
  $('save').addEventListener('click', () => act('/api/save', '', {}, 'Project saved'));
  $('export').addEventListener('click', () => act('/api/export', '', {}, 'Read-only HTML exported beside your project'));
});
