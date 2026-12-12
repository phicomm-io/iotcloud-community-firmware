'use strict';
const english = new URLSearchParams(location.search).get('lang') === 'en';
const t = (zh, en) => english ? en : zh;
const byId = id => document.getElementById(id);
const canvas = document.querySelector('canvas');
const context = canvas.getContext('2d');
const form = document.querySelector('form');
const {page, theme, rail, wallpaper, dim, opacity, font, sample, image, bank} = form.elements;
const statusText = byId('status');
const errorText = byId('error');
if (english) {
  document.documentElement.lang = 'en';
  document.querySelectorAll('[data-en]').forEach(node => node.textContent = node.dataset.en);
  document.title = document.querySelector('h1').textContent;
  byId('home').href = '../en/';
  byId('demos').href = '../en/demos/';
  sample.placeholder = 'Morning sunlight in the living room';
}
function options(select, zh, en) {
  t(zh, en).forEach((name, i) => select.add(new Option(name, i, i === 0, i === 0)));
}
options(page, ['时钟', '空气数据', '变化趋势', '户外天气', '提醒事项', '外部数据'],
  ['Clock', 'Air quality', 'Trends', 'Weather', 'Reminders', 'External data']);
options(theme, ['森林', '石墨', '深海', '琥珀', '紫罗兰', '象牙白'],
  ['Forest', 'Graphite', 'Ocean', 'Amber', 'Violet', 'Ivory']);
options(wallpaper, ['无壁纸', '山峦', '极光', '沙丘'], ['None', 'Mountains', 'Aurora', 'Dunes']);
options(font, ['扩展中文 · zh32', '内置精简字库'], ['Chinese · zh32', 'Built-in subset']);

// Match the device's 240 × 427 RGB565 wallpaper bank, with a centered cover crop.
function convertImage(bitmap, pixels) {
  const buffer = document.createElement('canvas');
  buffer.width = 240;
  buffer.height = 427;
  const ctx = buffer.getContext('2d', {alpha: false});
  const scale = Math.max(buffer.width / bitmap.width, buffer.height / bitmap.height);
  const w = bitmap.width * scale, h = bitmap.height * scale;
  ctx.drawImage(bitmap, (buffer.width - w) / 2, (buffer.height - h) / 2, w, h);
  const {data} = ctx.getImageData(0, 0, buffer.width, buffer.height);
  for (let i = 0; i < pixels.length; i++) {
    const at = 4 * i;
    pixels[i] = ((data[at] & 248) << 8) | ((data[at + 1] & 252) << 3) | (data[at + 2] >> 3);
  }
}

async function start() {
  // WASI libc links descriptor operations through printf. No files are open in the browser.
  const badDescriptor = () => 8;
  const {instance} = await WebAssembly.instantiateStreaming(fetch('screen.wasm?v=2'), {
    wasi_snapshot_preview1: {fd_close: badDescriptor, fd_seek: badDescriptor, fd_write: badDescriptor}
  });
  const screen = instance.exports;
  screen._initialize();
  function draw() {
    const now = new Date();
    const day = Date.UTC(now.getFullYear(), now.getMonth(), now.getDate()) / 86400000;
    const address = screen.render(page.value, theme.value, day, now.getHours() * 60 + now.getMinutes(),
                                  english, opacity.value, dim.value, rail.value);
    const pixels = new Uint8ClampedArray(screen.memory.buffer, address, canvas.width * canvas.height * 4);
    context.putImageData(new ImageData(pixels, canvas.width, canvas.height), 0, 0);
  }
  function changeWallpaper() {
    const active = wallpaper.selectedIndex > 0;
    opacity.disabled = dim.disabled = !active;
    byId('wallHint').textContent = active ? t('本地图片居中裁切，仅在浏览器内处理。', 'Local images are center-cropped in your browser.') :
      t('选择壁纸后可调节暗度和卡片不透明度。', 'Select a wallpaper to adjust dimming and card opacity.');
    screen.set_wallpaper(wallpaper.value);
    draw();
  }
  function updateSlider(input) {
    document.querySelector(`output[for="${input.id}"]`).value = `${input.value}%`;
  }
  function updateSample() {
    const text = sample.value || t('TC1 功率 128 W', 'TC1 power: 128 W');
    new Uint8Array(screen.memory.buffer, screen.sample_text(), 193).set(new TextEncoder().encode(text + '\0'));
  }
  let customFont, standardFont;
  function applyFont(bytes) {
    const address = screen.font_buffer(bytes.byteLength);
    if (!address) return false;
    new Uint8Array(screen.memory.buffer, address, bytes.byteLength).set(new Uint8Array(bytes));
    const count = screen.set_font(bytes.byteLength);
    if (!count) return false;
    byId('fontStatus').textContent = t(`已校验 · ${count} 个字形`, `Verified · ${count} glyphs`);
    draw();
    return true;
  }
  function changeFont() {
    if (font.value === '0' && standardFont) return applyFont(standardFont);
    if (font.value === '2') return applyFont(customFont);
    screen.set_font(0);
    byId('fontStatus').textContent = font.value === '0' ? t('正在加载扩展字库…', 'Loading font…') :
      t('仅显示内置字符，缺字显示为 ?。', 'Missing characters appear as ?.');
    draw();
  }
  draw();
  for (const fieldset of form.querySelectorAll('fieldset')) fieldset.disabled = false;
  for (const input of [page, theme, rail]) input.onchange = draw;
  for (const input of [opacity, dim]) {
    updateSlider(input);
    input.oninput = () => { updateSlider(input); draw(); };
  }
  wallpaper.onchange = changeWallpaper;
  font.onchange = changeFont;
  sample.oninput = () => {
    page.value = '5';
    updateSample();
    draw();
  };
  byId('chooseImage').onclick = () => image.click();
  byId('chooseFont').onclick = () => bank.click();
  image.onchange = async () => {
    const file = image.files[0];
    if (!file) return;
    errorText.textContent = '';
    try {
      const bitmap = await createImageBitmap(file);
      if (image.files[0] === file) {
        convertImage(bitmap, new Uint16Array(screen.memory.buffer, screen.wallpaper_buffer(), 240 * 427));
        wallpaper.options[4] = new Option(file.name, '4', false, true);
        changeWallpaper();
      }
      bitmap.close();
    } catch {
      errorText.textContent = t('图片读取失败，请选择 PNG、JPEG 或 WebP。', 'Choose a valid PNG, JPEG or WebP.');
    }
  };
  bank.onchange = async () => {
    const file = bank.files[0];
    if (!file) return;
    errorText.textContent = '';
    try {
      if (!file.size || file.size > 0x7fffffff || !screen.font_buffer(file.size)) throw new Error();
      const bytes = await file.arrayBuffer();
      if (bank.files[0] !== file) return;
      if (!applyFont(bytes)) throw new Error();
      customFont = bytes;
      font.options[2] = new Option(file.name, '2', false, true);
    } catch {
      errorText.textContent = t('字库校验失败，请选择有效的 G3 .iotfnt 文件。', 'Choose a valid G3 .iotfnt file.');
    }
  };
  form.onsubmit = event => event.preventDefault();
  byId('resetSettings').onclick = () => {
    form.reset();
    wallpaper.length = 4;
    font.length = 2;
    customFont = null;
    errorText.textContent = '';
    updateSample();
    updateSlider(dim);
    updateSlider(opacity);
    changeWallpaper();
    changeFont();
  };
  canvas.onclick = () => {
    page.selectedIndex = (page.selectedIndex + 1) % page.length;
    draw();
  };
  setInterval(draw, 15000);
  statusText.textContent = t('LVGL 实时渲染 · 示例数据。点击屏幕可翻页。', 'LVGL · Sample readings. Tap the screen to cycle through pages.');
  changeWallpaper();
  changeFont();
  try {
    const response = await fetch('resources/zh32.iotfnt');
    if (!response.ok) throw new Error();
    standardFont = await response.arrayBuffer();
    if (font.value === '0' && !applyFont(standardFont)) throw new Error();
  } catch {
    font.options[0].disabled = true;
    font.options[0].defaultSelected = false;
    font.options[1].defaultSelected = true;
    if (font.value === '0') font.value = '1';
    changeFont();
    errorText.textContent = t('扩展字库加载失败，请刷新重试。', 'Could not load zh32. Reload to retry.');
  }
}
start().catch(error => {
  console.error(error);
  statusText.textContent = t('LVGL 加载失败，请刷新重试。', 'Could not load LVGL. Reload to retry.');
});
