(() => {
  const start = UI.start;
  UI.start = function (device) {
    const capabilities = device.capabilities;
    device.capabilities = function (caps) {
      capabilities?.call(this, caps);
      const actions = caps.actions || [];
      const page = document.querySelector('[data-settings-page="device"]');
      if (!actions.includes('mi_home_ble.unbind') || !page || page.querySelector('#miHomeBleSettings')) return;

      const {h, run, toast, confirm} = UI;
      const text = (zh, en) => I18N.lang === 'en' ? en : zh;
      const clear = h('button', {type: 'button', class: 'btn danger'}, text('清除配对', 'Clear pairing'));
      const wake = h('button', {type: 'button', class: 'btn'}, text('允许手机直连', 'Allow direct phone connection'));
      clear.onclick = () => run(clear, async () => {
        const title = text('清除配对', 'Clear pairing');
        const body = text('清除本机的米家蓝牙配对？', 'Clear this device’s Mi Home Bluetooth pairing?');
        if (!await confirm({title, body, ok: title, danger: true})) return;
        const result = await command('mi_home_ble.unbind');
        if (!result?.cleared) throw Error(text('清除配对失败', 'Failed to clear pairing'));
        toast(text('已清除米家配对', 'Mi Home pairing cleared'));
      });
      wake.onclick = () => run(wake, async () => {
        await command('mi_home_ble.wake');
        toast(text('请在两分钟内打开米家设备页', 'Open the device in Mi Home within two minutes'));
      });
      const source = (label, href) => h('a', {href, target: '_blank', rel: 'noopener noreferrer'}, label);
      page.append(h('section', {class: 'card stack', id: 'miHomeBleSettings'},
        h('h2', {}, text('米家蓝牙', 'Mi Home Bluetooth')),
        h('div', {class: 'form-actions'}, wake, clear),
        h('div', {class: 'form-actions'},
          source('MIoT BLE SDK', 'https://github.com/haohaozi328-arch/miot-ble-sdk'),
          source('daikin-t3pro', 'https://github.com/MYHealer/daikin-t3pro'),
          source('airm_daikin_ss006', 'https://github.com/Van64-A/airm_daikin_ss006'),
          source('daikin-air-sensor', 'https://github.com/louliangsheng/daikin-air-sensor'))));
    };
    return start.call(this, device);
  };
})();
