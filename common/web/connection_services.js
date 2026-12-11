(() => {
  const labels = {
    connections: ['Connection services', '连接服务'],
    http: ['HTTP', 'HTTP'],
    mqtt: ['MQTT', 'MQTT'],
    udp: ['Local network (UDP)', '局域网（UDP）'],
    bemfa: ['Bemfa', '巴法'],
    xiaomi: ['Mi Home Bluetooth', '米家蓝牙']
  };
  const chinese = (globalThis.I18N?.lang || navigator.language).startsWith('zh');
  const tr = key => labels[key][+chinese];
  const make = (tag, text = '') => Object.assign(document.createElement(tag), {textContent: text});
  const form = make('form');
  form.className = 'stack';
  const fields = make('fieldset');
  const save = make('button', globalThis.I18N?.t('common.save') || (chinese ? '保存' : 'Save'));
  save.className = 'btn primary';
  const result = make('output');
  result.setAttribute('aria-live', 'polite');
  form.append(fields, save, result);
  save.disabled = true;
  function show(values) {
    fields.replaceChildren();
    for (const key of Object.keys(labels)) {
      if (typeof values[key] !== 'boolean') continue;
      const row = make('label', tr(key));
      row.className = 'row';
      const input = make('input');
      input.type = 'checkbox';
      input.name = key;
      input.checked = values[key];
      row.prepend(input);
      fields.append(row);
    }
    save.disabled = false;
  }
  let revision = 0;
  async function load(options) {
    const current = ++revision;
    const values = await command('services.get', {}, options);
    if (current === revision) show(values);
  }
  form.onsubmit = async event => {
    event.preventDefault();
    ++revision;
    fields.disabled = save.disabled = true;
    result.textContent = '';
    const values = Object.fromEntries([...fields.querySelectorAll('input')].map(input => [input.name, input.checked]));
    try {
      show(await command('services.set', values));
      result.textContent = chinese ? '已保存' : 'Saved';
    } catch (error) {
      result.textContent = error.message;
    } finally {
      fields.disabled = save.disabled = false;
    }
  };
  if (globalThis.UI?.start) {
    I18N.extend({'nav.connections': labels.connections});
    const start = UI.start;
    UI.start = function (device) {
      device.groups[0][1].push('connections');
      device.nav.connections = 'nav.connections';
      const panel = make('section');
      panel.className = 'card stack';
      const title = make('h2');
      title.dataset.i18n = 'nav.connections';
      panel.append(title, form);
      device.pages.connections = {el: panel, show: load};
      return start.call(this, device);
    };
  } else {
    const panel = make('details');
    panel.className = 'card';
    panel.append(make('summary', tr('connections')), form);
    document.body.append(panel);
    panel.ontoggle = () => {
      if (panel.open) load().catch(error => {result.textContent = error.message;});
    };
  }
})();
