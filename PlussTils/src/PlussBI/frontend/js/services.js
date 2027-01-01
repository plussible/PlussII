// The composition root can replace individual host interactions without
// changing controls, project commands or the local engine protocol.
function createUIServices(overrides = {}) {
  const successDurationMs = 4500;
  // An error stays long enough to read and then clears itself, so a stale one never sits over the next task.
  const errorDurationMs = 15000;
  // A page that carries only the canvas (a shared file) has no notice area: the messages go to one that is never shown.
  const status = document.getElementById('notice') || Object.assign(document.createElement('div'), {hidden: true, innerHTML: '<span role="status"></span><button type="button"></button>'});
  let dismissTimer;
  function notify(message, error = false) {
    clearTimeout(dismissTimer);
    status.hidden = !message;
    status.classList.toggle('error', error);
    status.querySelector('[role=status]').textContent = message || '';
    if (message) dismissTimer = setTimeout(() => notify(''), error ? errorDurationMs : successDurationMs);
  }
  status.querySelector('button').onclick = () => notify('');

  function dialog({title, message, accept = 'OK', cancel = 'Cancel', destructive = false, field, dismiss = false}) {
    const panel = document.getElementById('app-dialog');
    if (panel.open) throw new Error('Close the current dialog first.');
    const input = panel.querySelector('input');
    const primary = panel.querySelector('[type=submit]');
    const secondary = panel.querySelector('[type=button]');
    panel.querySelector('h2').textContent = title;
    panel.querySelector('p').textContent = message || '';
    panel.querySelector('label').hidden = !field;
    panel.querySelector('label span').textContent = field?.label || '';
    input.disabled = !field;
    input.value = field?.value || '';
    primary.textContent = accept;
    primary.classList.toggle('destructive', destructive);
    secondary.textContent = cancel;
    secondary.hidden = !cancel;
    panel.returnValue = '';
    panel.showModal();
    (field ? input : cancel && dismiss !== null ? secondary : primary).focus();
    if (field) input.select();
    return new Promise(resolve => {
      panel.addEventListener('close', () => {
        const accepted = panel.returnValue === 'accept';
        const dismissed = panel.returnValue === '';
        resolve(field ? (accepted ? input.value : null) : dismissed ? dismiss : accepted);
      }, {once: true});
      secondary.onclick = () => panel.close('cancel');
    });
  }

  const enabledMenuItems = ':is([role=menuitem],[role=menuitemradio]):enabled';
  function navigateMenu(event) {
    const entries = [...event.currentTarget.querySelectorAll(enabledMenuItems)];
    if (!entries.length) return;
    const i = entries.indexOf(document.activeElement);
    const next = {ArrowDown: (i + 1) % entries.length, ArrowUp: (i + entries.length - 1) % entries.length,
      Home: 0, End: entries.length - 1}[event.key];
    if (typeof next === 'number') { event.preventDefault(); entries[next].focus(); }
  }

  function showMenu(menu, anchor) {
    const rect = anchor.getBoundingClientRect();
    menu.showPopover({source: anchor});
    const gap = parseFloat(getComputedStyle(menu).getPropertyValue('--menu-gap')) || 0;
    const below = rect.bottom + gap;
    menu.style.left = Math.max(0, Math.min(rect.left, innerWidth - menu.offsetWidth)) + 'px';
    menu.style.top = (below + menu.offsetHeight <= innerHeight ? below :
      Math.max(0, rect.top - gap - menu.offsetHeight)) + 'px';
    menu.addEventListener('keydown', navigateMenu);
    (menu.querySelector('[aria-checked=true]:enabled') || menu.querySelector(enabledMenuItems))?.focus({preventScroll: true});
  }

  function contextMenu(anchor, {label, groups, className}) {
    const menu = document.createElement('div');
    menu.className = 'tool-menu ' + (className || '');
    menu.popover = 'auto';
    menu.setAttribute('role', 'menu');
    menu.setAttribute('aria-label', label);
    for (const group of groups) {
      if (menu.childElementCount) menu.append(document.createElement('hr'));
      for (const {text, action, disabled, destructive, swatch, checked} of group) {
        const entry = document.createElement('button');
        entry.type = 'button';
        entry.textContent = text;
        entry.setAttribute('role', checked === undefined ? 'menuitem' : 'menuitemradio');
        if (checked !== undefined) entry.setAttribute('aria-checked', String(checked));
        if (swatch) {
          entry.classList.add('colour-sample');
          entry.style.setProperty('--swatch', swatch);
        }
        entry.disabled = !!disabled;
        entry.classList.toggle('destructive', !!destructive);
        entry.addEventListener('click', () => { menu.hidePopover(); action(); });
        menu.append(entry);
      }
    }
    menu.addEventListener('toggle', event => {
      if (event.newState === 'closed') menu.remove();
    });
    document.body.append(menu);
    services.showMenu(menu, anchor);
    return menu;
  }

  function enlargeChart(image) {
    const modal = document.createElement('dialog');
    modal.className = 'chart-overlay';
    modal.setAttribute('aria-label', image.alt);
    const content = document.createElement('figure');
    const source = image.closest('figure')?.querySelector('figcaption');
    const title = source ? source.cloneNode(true) : document.createElement('figcaption');
    title.removeAttribute('id');
    if (!source) title.textContent = image.alt;
    const close = document.createElement('button');
    close.type = 'button';
    close.setAttribute('aria-label', 'Close chart');
    close.textContent = '×';
    close.addEventListener('click', () => modal.close());
    const plot = new Image();
    plot.alt = image.alt;
    plot.src = image.src;
    content.append(title, close, plot);
    modal.append(content);
    modal.addEventListener('click', event => { if (event.target === modal) modal.close(); });
    modal.addEventListener('close', () => modal.remove(), {once: true});
    document.body.append(modal);
    modal.showModal();
  }

  async function chooseFile({accept}) {
    const picker = document.createElement('input');
    picker.type = 'file';
    picker.accept = accept;
    return new Promise(resolve => {
      picker.onchange = () => resolve(picker.files[0] || null);
      picker.oncancel = () => resolve(null);
      picker.click();
    });
  }

  const services = {
    notify, showMenu, contextMenu, chooseFile, enlargeChart,
    confirm: options => dialog(options),
    inform: options => dialog({...options, cancel: ''}),
    prompt: ({label, value, ...options}) => dialog({...options, field: {label, value}}),
    ...overrides
  };
  return services;
}

const BIUI = createUIServices();
