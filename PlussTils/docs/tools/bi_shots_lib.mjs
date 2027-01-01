// Shared by the guide-picture scripts: starts a headless browser on a running editor and offers the steps they use
// (run a script in the page, take a picture, number the parts of a picture, open a ribbon command).
import {spawn} from 'node:child_process';
import {mkdtempSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';

export async function start(url, outDir, {width = 1440, height = 900} = {}) {
  const chrome = process.env.CHROME || '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome';
  const port = 9300 + Math.floor(Math.random() * 500);
  const proc = spawn(chrome, ['--headless=new', `--remote-debugging-port=${port}`, `--window-size=${width},${height}`,
    `--user-data-dir=${mkdtempSync(join(tmpdir(), 'bi-shots-'))}`, '--hide-scrollbars', 'about:blank'], {stdio: 'ignore'});
  const pause = ms => new Promise(r => setTimeout(r, ms));
  async function connect() {
    for (let i = 0; i < 60; i++) {
      try {
        const pages = await (await fetch(`http://127.0.0.1:${port}/json`)).json();
        const page = pages.find(p => p.type === 'page');
        if (page) return page.webSocketDebuggerUrl;
      } catch { /* browser still starting */ }
      await pause(250);
    }
    throw new Error('browser did not start');
  }
  const socket = new WebSocket(await connect());
  await new Promise(resolve => socket.addEventListener('open', resolve));
  let nextId = 0;
  const waiting = new Map();
  socket.addEventListener('message', event => {
    const message = JSON.parse(event.data);
    if (message.id && waiting.has(message.id)) waiting.get(message.id)(message);
  });
  const send = (method, params = {}) => new Promise(resolve => {
    const id = ++nextId;
    waiting.set(id, resolve);
    socket.send(JSON.stringify({id, method, params}));
  });
  async function run(expression) {
    const reply = await send('Runtime.evaluate', {expression: `(async () => { ${expression} })()`, awaitPromise: true, returnByValue: true});
    if (reply.result.exceptionDetails) throw new Error(reply.result.exceptionDetails.exception?.description || 'script failed');
    return reply.result.result.value;
  }
  async function shot(name, clip) {
    const reply = await send('Page.captureScreenshot', {format: 'png', ...(clip ? {clip: {...clip, scale: 1}} : {})});
    writeFileSync(join(outDir, name + '.png'), Buffer.from(reply.result.data, 'base64'));
    console.log('wrote', name);
  }
  // Numbered callouts: each selector gets an outline and a badge, placed from the element's own box, so the
  // pictures stay right when the interface moves. The guide's steps refer to the numbers.
  const annotate = selectors => run(`
    const colour = '#e0245e';
    const layer = document.createElement('div');
    layer.id = 'guide-callouts';
    layer.popover = 'manual';
    layer.style.cssText = 'position:fixed;inset:0;width:100%;height:100%;margin:0;padding:0;border:0;background:none;overflow:visible;pointer-events:none';
    ${JSON.stringify(selectors)}.forEach((selector, index) => {
      const element = [...document.querySelectorAll(selector)].find(e => e.getBoundingClientRect().width > 0);
      if (!element) throw new Error('callout target not found: ' + selector);
      const box = element.getBoundingClientRect();
      const outline = document.createElement('div');
      outline.style.cssText = 'position:fixed;border:2px solid ' + colour + ';border-radius:6px;box-sizing:border-box;' +
        'left:' + box.left + 'px;top:' + box.top + 'px;width:' + box.width + 'px;height:' + box.height + 'px';
      const badge = document.createElement('div');
      badge.textContent = index + 1;
      badge.style.cssText = 'position:fixed;width:24px;height:24px;border-radius:50%;background:' + colour +
        ';color:#fff;font:700 13px/24px sans-serif;text-align:center;left:' + Math.max(2, box.left - 10) + 'px;top:' + Math.max(2, box.top - 10) + 'px';
      layer.append(outline, badge);
    });
    document.body.append(layer);
    layer.showPopover();`);
  const clearCallouts = () => run(`document.getElementById('guide-callouts')?.remove();`);
  async function annotated(name, selectors) {
    await annotate(selectors);
    await shot(name);
    await clearCallouts();
  }

  async function open() {
    await send('Page.navigate', {url});
    await pause(1800);
    await run(`const recover = [...document.querySelectorAll('button')].find(b => b.textContent.trim() === 'Recover'); recover?.click();`);
    await pause(800);
  }
  const ribbon = (tab, command) => run(`
    [...document.querySelectorAll('[aria-label="Ribbon sections"] button')].find(b => b.textContent.trim() === ${JSON.stringify(tab)}).click();
    await new Promise(r => setTimeout(r, 300));
    ${command ? `[...document.querySelectorAll('[aria-label$="commands"] button')].find(b => b.offsetParent && b.textContent.trim() === ${JSON.stringify(command)}).click();
    await new Promise(r => setTimeout(r, 700));` : ''}`);

  const api = (path, body, headers = {}) => run(`
    const response = await fetch(${JSON.stringify(path)}, {method: 'POST', headers: {'X-PlussBI-Client': 'editor', ...${JSON.stringify(headers)}}, body: ${JSON.stringify(body)}});
    return response.status;`);
  async function setup() {
    await send('Page.enable');
    await send('Emulation.setDeviceMetricsOverride', {width, height, deviceScaleFactor: 1, mobile: false});
  }
  const close = () => { socket.close(); proc.kill(); };
  return {send, run, shot, annotated, annotate, clearCallouts, pause, open, ribbon, api, setup, close};
}
