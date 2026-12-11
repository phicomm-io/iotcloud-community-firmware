'use strict';
const english = new URLSearchParams(location.search).get('lang') === 'en';
const canvas = document.querySelector('canvas');
const context = canvas.getContext('2d');
const page = document.querySelector('#page');
const palette = document.querySelector('#theme');
const statusText = document.querySelector('#status');
if (english) {
  document.documentElement.lang = 'en';
  document.title = document.querySelector('h1').textContent = 'Daikin G3 screen demo';
  document.querySelector('#home').href = '../en/';
  document.querySelector('#demos').href = '../en/demos/';
  document.querySelectorAll('nav a, label span').forEach((node, i) => {
    node.textContent = ['← Home', 'All demos', 'Local control', 'Screen', 'Palette', 'G3 web demo', 'Layout editor', 'Build source', 'LVGL UI'][i];
  });
  statusText.textContent = 'Loading LVGL…';
}
const pages = english ? ['Clock', 'Air quality', 'Trends', 'Weather', 'Reminders', 'External data'] :
  ['时钟', '空气数据', '变化趋势', '户外天气', '提醒事项', '外部数据'];
const themes = english ? ['Forest', 'Graphite', 'Ocean', 'Amber', 'Violet', 'Ivory'] :
  ['森林', '石墨', '深海', '琥珀', '紫罗兰', '象牙白'];
pages.forEach(name => page.add(new Option(name)));
themes.forEach(name => palette.add(new Option(name)));

async function start() {
  // WASI libc links descriptor operations through printf. No files are open in the browser.
  const badDescriptor = () => 8;
  const {instance} = await WebAssembly.instantiateStreaming(fetch('screen.wasm'), {
    wasi_snapshot_preview1: {fd_close: badDescriptor, fd_seek: badDescriptor, fd_write: badDescriptor}
  });
  const screen = instance.exports;
  screen._initialize();
  function draw() {
    const now = new Date();
    const day = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate()) / 86400000;
    const address = screen.render(page.selectedIndex, palette.selectedIndex, day,
                                  now.getHours() * 60 + now.getMinutes(), english);
    const pixels = new Uint8ClampedArray(screen.memory.buffer, address, canvas.width * canvas.height * 4);
    context.putImageData(new ImageData(pixels, canvas.width, canvas.height), 0, 0);
  }
  draw();
  for (const input of [page, palette]) {
    input.disabled = false;
    input.addEventListener('change', draw);
  }
  canvas.addEventListener('click', () => {
    page.selectedIndex = (page.selectedIndex + 1) % pages.length;
    draw();
  });
  setInterval(draw, 15000);
  statusText.textContent = english ? 'LVGL · Sample readings. Tap the screen to cycle through pages.' :
    'LVGL 实时渲染 · 示例数据。点击屏幕可翻页。';
}
start().catch(error => {
  console.error(error);
  statusText.textContent = english ? 'Could not load LVGL. Reload to retry.' : 'LVGL 加载失败，请刷新重试。';
});
