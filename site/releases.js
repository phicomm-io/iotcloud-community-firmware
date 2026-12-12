'use strict';
const english = document.documentElement.lang === 'en';
const language = english ? 'en' : 'zh-CN';
const t = (zh, en) => english ? en : zh;
const model = document.body.dataset.releaseModel;
const siteBase = new URL(document.body.dataset.siteBase || './', location.href);
const status = document.getElementById('release-status'), source = document.getElementById('source');
const el = (tag, text) => { const n = document.createElement(tag); if (text) n.textContent = text; return n; };
const categories = {feature: t('新功能', 'Features'), improvement: t('功能改进', 'Improvements'), bugfix: t('问题修复', 'Fixes'), security: t('安全更新', 'Security'), breaking: t('重要变化', 'Breaking changes')};
const variantLabels = {full: t('完整版', 'Full'), 'no-frontend-resources': t('精简版，保留配网页', 'Compact, with setup page'), 'fresh-air': t('新风版', 'Fresh air'), 'fresh-air-no-frontend-resources': t('新风精简版，保留配网页', 'Compact fresh air, with setup page'), hub: t('中枢版', 'Hub')};
let generation = 0, active = null;
function link(label, path, base) { const a = el('a', label); a.href = base + path; a.rel = 'noopener'; return a; }
function reviewedNotes(release, manifest) {
  const note = el('div'); note.className = 'notes'; note.dataset.loaded = '1';
  const record = manifest.releases.find(r => r.tag === release.tag);
  if (!record) { note.append(el('p', t('此版本说明尚未整理。', 'Notes for this release are not available yet.'))); return note; }
  if (record.history_status === 'insufficient') note.append(el('p', t('只有提交链接，资料不足，暂不能生成升级差异。', 'There is not enough reviewed information to compare this release.')));
  if (record.history_status === 'pending') note.append(el('p', t('部分说明仍在整理，以下仅展示已审核内容。', 'Some notes are pending. Only reviewed changes are shown.')));
  const rows = manifest.changes.filter(c => c.version === release.version && c.component !== 'service');
  if (!rows.length && record.history_status === 'no_user_changes') note.append(el('p', t('本版没有新增用户可见变化，与上一版使用相同实现。', 'No new user-visible changes in this release.')));
  for (const kind of ReleaseNotes.types) {
    const items = rows.filter(c => c.type === kind); if (!items.length) continue;
    note.append(el('h4', categories[kind]));
    const list = el('ul');
    for (const item of items) {
      const row = el('li'); row.append(el('b', item.title[language] || t('翻译待审核', 'Translation pending review')), el('p', item.description[language] || t('说明待审核', 'Description pending review')));
      row.append(el('small', item.scope.models.map(x => x.toUpperCase()).join(english ? ', ' : '、') + ' · ' + item.scope.variants.map(v => variantLabels[v] || v).join(' / ')));
      list.append(row);
    }
    note.append(list);
  }
  return note;
}
const variantDescriptions = {
 full: t('完整本地网页，适合常规使用。', 'Complete local web interface for normal use.'),
 'no-frontend-resources': t('仅保留配网页，节省设备存储；日常管理使用平台。', 'Keeps the Wi-Fi setup page and saves flash; use the platform for daily management.'),
 'fresh-air': t('A1 外接新风风机适配，包含完整网页；普通 A1 无需选择。', 'A1 external fresh-air fan support with the full web interface.'),
 'fresh-air-no-frontend-resources': t('A1 新风功能，仅保留配网页。', 'A1 fresh-air support with only the setup page.'),
 hub: t('大金中枢功能，需要按中枢说明配置。', 'DAIKIN hub functions; follow the hub setup guide.')
};
const fileTypes = {
 signed: [t('签名 OTA', 'Signed OTA'), t('已安装 OpenIoT 固件的日常升级包，由设备校验签名。', 'Normal update for OpenIoT Firmware; the device checks its signature.')],
 raw: [t('原始 OTA', 'Raw OTA'), t('原厂迁移或教程明确要求的应用包；不是全片镜像。', 'Application image for stock migration or instructions that explicitly require it; not a full flash image.')],
 full: [t('完整镜像', 'Full image'), t('有线首次安装或恢复使用，不能在网页当作 OTA 上传。', 'For wired installation or recovery; never upload it as a web OTA package.')],
 rbl: ['RBL', t('S30M-V1B 原厂免拆安装或社区 URL OTA；设备主动通过 HTTP 下载。', 'S30M-V1B stock network installation or community URL OTA; downloaded by the device over HTTP.')],
 stock_ua: ['STOCK_UA', t('S30M-V1B 串口安装，从 0x11000 写入，保留本机原厂启动器；不能用于网页 OTA。', 'S30M-V1B serial installation at 0x11000, preserving its stock bootloader; not for web OTA.')]
};
const nativeCatalog = JSON.parse(document.getElementById('native-downloads').textContent);
const sizeLabel = bytes => new Intl.NumberFormat(language, {maximumFractionDigits: bytes >= 1024 ** 2 ? 2 : 1})
  .format(bytes / (bytes >= 1024 ** 2 ? 1024 ** 2 : 1024)) + (bytes >= 1024 ** 2 ? ' MiB' : ' KiB');

function filesFor(release) {
  const original = release.models[model];
  if (original) return {original, native: false};
  const native = nativeCatalog.releases.find(entry => entry.tag === release.tag)?.models[model];
  return native ? {original: native, native: true} : null;
}

const fileActions = {
  signed: t('OpenIoT 在线升级', 'Update OpenIoT Firmware'),
  raw: t('原始应用包', 'Raw application package'),
  full: t('有线安装与恢复', 'Wired installation and recovery'),
  rbl: t('免拆安装与在线升级', 'Network installation and update'),
  stock_ua: t('串口安装', 'Serial installation'),
};

function downloadFile(label, description, file, base, action, primary = false) {
  const row = el('div'); row.className = 'firmware-file download-row';
  const head = el('div'); head.className = 'firmware-file-head';
  const text = el('div'); text.className = 'file-text';
  const name = el('div'); name.className = 'file-name';
  const filename = file.path.split('/').pop();
  name.append(el('h4', action || label));
  if (action) {
    const format = el('span', label); format.className = 'badge';
    name.append(format);
  }
  text.append(name, el('p', description));
  const download = link(t('下载 ↓', 'Download ↓'), file.path, base);
  download.className = primary ? 'btn primary' : 'btn';
  download.setAttribute('aria-label', (action || label) + ' · ' + filename);
  head.append(text, el('small', sizeLabel(file.size)), download);

  const info = el('details');
  const list = el('dl');
  for (const [label, value, code] of [
    [t('文件名', 'Filename'), filename, true],
    [t('字节数', 'Bytes'), file.size.toLocaleString(language) + ' B', false],
    ['SHA-256', file.sha256, true],
  ]) {
    const pair = el('div');
    const valueCell = el('dd');
    if (code) valueCell.append(el('code', value));
    else valueCell.textContent = value;
    pair.append(el('dt', label), valueCell);
    list.append(pair);
  }
  info.append(el('summary', t('文件详情', 'File details')), list);
  row.append(head, info);
  return row;
}

function deviceDownload(variant, value, base, collapsed, stable = false) {
  const section = el(collapsed ? 'details' : 'section');
  section.className = 'firmware-variant'; section.dataset.variant = variant;
  section.append(el(collapsed ? 'summary' : 'h4', variantLabels[variant] || variant));
  const description = stable && model !== 's30'
    ? t('联网固件 · 常规使用 · 含完整设备网页', 'Network firmware · Standard use · Full device WebUI')
    : variantDescriptions[variant] || t('本设备原生固件。', 'Native firmware for this device.');
  const intro = el('p', description); intro.className = 'panel-intro';
  section.append(intro);
  for (const [kind, [label, description]] of Object.entries(fileTypes)) {
    const file = value.downloads[kind];
    const usage = kind === 'raw' && model === 'tc1'
      ? t('OpenIoT 原始应用包。原厂 TC1 免拆首装请用教程中的固定过渡包。', 'Raw OpenIoT application. For stock TC1 migration use the transition image in the guide.')
      : description;
    if (file) section.append(downloadFile(label, usage, file, base, fileActions[kind], stable && (kind === 'signed' || kind === 'rbl')));
  }
  return section;
}

const screen = document.getElementById('g3-release-assets');
function showScreenAssets(release, snapshot, candidate = false) {
  if (!screen || !release?.screen || (!candidate && screen.dataset.candidate === 'true')) return;
  const links = el('div');
  for (const [kind, label, use] of [
    ['firmware', t('屏幕 MCU','Screen MCU'), t('网页安装或更新屏幕应用。', 'Install or update the screen application through the WebUI.')],
    ['bootstrap', t('屏幕恢复镜像','Screen recovery image'), t('通过 J-Link 恢复屏幕。', 'Recover the screen through J-Link.')],
    ['font', t('32 px 中文字库','32 px Chinese font'), t('安装或恢复屏幕中文字库。', 'Install or restore Chinese glyphs on the screen.')],
    ['migration', t('免拆迁移工具与教程','Wireless migration tools and guide'), t('按教程从原厂联网固件迁移。', 'Follow the guide to migrate from stock network firmware.')],
  ]) {
    const asset = release.screen[kind], prefix = '/releases/' + release.tag + '/';
    if (!asset || typeof asset.path !== 'string' || !asset.path.startsWith(prefix) ||
        !/^[A-Za-z0-9_.-]+$/.test(asset.path.slice(prefix.length)) ||
        !Number.isSafeInteger(asset.size) || asset.size <= 0 || !/^[a-f0-9]{64}$/.test(asset.sha256)) continue;
    links.append(downloadFile(label, use, asset, snapshot.source));
  }
  if (!links.childElementCount) return;
  screen.dataset.candidate = String(candidate);
  screen.replaceChildren(el('p', release.tag + (candidate ? ' · Beta' : '')), links);
}

function checksumDetails(path) {
  const details = el('details'); details.className = 'release-checksums';
  const raw = link(t('SHA256 校验文件 ↗', 'Original checksum file ↗'), path, '');
  raw.target = '_blank';
  const message = el('p'); message.setAttribute('role', 'status');
  details.append(el('summary', t('SHA256 校验清单', 'SHA256 checksums')), raw, message);
  let loading = false;
  async function load() {
    if (!details.open || loading) return;
    loading = true;
    message.textContent = t('正在读取校验文件…', 'Loading checksums…');
    try {
      const response = await fetch(raw.href, {credentials: 'omit'});
      if (!response.ok) throw Error(response.status);
      const text = await response.text();
      if (!/^[a-f0-9]{64}\s+/im.test(text)) throw Error('Invalid checksum file');
      message.replaceWith(el('pre', text));
      details.removeEventListener('toggle', load);
    } catch {
      message.textContent = t('读取失败，请重新展开或打开校验文件。', 'Reopen to retry or open the original checksum file.');
    } finally {
      loading = false;
    }
  }
  details.addEventListener('toggle', load);
  return details;
}

function releaseCard(release, snapshot, history = false) {
  const record = filesFor(release);
  if (!record) return null;
  const {original, native} = record;
  const box = el(history ? 'details' : 'article'); box.className = 'release';
  box.append(el(history ? 'summary' : 'h3', release.tag));
  box.append(deviceDownload('full', original, native ? '' : snapshot.source, false, !history && release.tag === snapshot.catalog.stable));
  for (const [variant, value] of Object.entries(original.variants || {})) {
    box.append(deviceDownload(variant, value, snapshot.source, true));
  }
  const notes = el('details'); notes.className = 'release-notes';
  const raw = link(t('原始版本说明 ↗', 'Original release notes ↗'), release.notes, snapshot.source);
  raw.target = '_blank';
  notes.append(el('summary', t('本版变化', 'Changes in this release')), raw, reviewedNotes(release, snapshot.manifest));
  const checksums = native ? `/releases/${release.tag}/SHA256SUMS-S30` : `${snapshot.source}/releases/${release.tag}/SHA256SUMS`;
  box.append(notes, checksumDetails(checksums));
  return box;
}

async function loadCatalog() {
  const epoch = ++generation; active?.abort(); active = new AbortController();
  document.getElementById('stable-version').hidden = true;
  document.getElementById('latest').replaceChildren(); document.getElementById('archive').replaceChildren();
  status.textContent = t('正在校验发布说明与版本归档…', 'Verifying release notes and archive…');
  try {
    const snapshot = await ReleaseNotesClient.snapshot(source.value, {signal: active.signal});
    if (epoch !== generation) return;
    const releases = snapshot.catalog.releases;
    const stable = releases.find(r => r.tag === snapshot.catalog.stable);
    if (!stable) throw Error(t('正式最新版不在当前归档中。', 'The latest release is missing from this archive.'));
    const current = releaseCard(stable, snapshot);
    const badge = document.getElementById('stable-version');
    badge.textContent = current ? stable.tag : '';
    badge.hidden = !current;
    const releaseLink = document.getElementById('stable-release-link');
    releaseLink.href = releaseLink.href.split('/releases')[0] + '/releases/tag/' + stable.tag;
    document.getElementById('latest').append(current || el('p', t('此设备暂无当前稳定版。', 'No current stable release for this device.')));
    showScreenAssets(stable, snapshot);
    let total = 0;
    for (const release of releases) {
      if (release === stable) continue;
      const card = releaseCard(release, snapshot, true);
      if (card) { document.getElementById('archive').append(card); total++; }
    }
    if (!total) document.getElementById('archive').append(el('p', t('此设备暂无旧版文件。', 'No older releases for this device.')));
    status.textContent = '';
  } catch (error) {
    if (epoch !== generation || error.code === 'REQUEST_ABORTED') return;
    status.textContent = error.code === 'SOURCE_MISMATCH' ? t('说明与固件目录不同步，请切换完整来源后重试。', 'Notes and firmware do not match. Choose another complete source.') : t('暂时无法校验发布数据，请切换来源或稍后重试。', 'Release data could not be verified. Change source or try again later.');
  }
}
// Candidate downloads stay on this hash-verified archive. Mirror selection
// applies only to stable/history and must never promote a candidate to latest.
async function loadCandidateCatalog() {
  const target = document.getElementById('candidate-releases');
  const message = document.getElementById('candidate-release-status');
  if (!target || !message) return;
  try {
    const snapshot = await ReleaseNotesClient.snapshot('', {channel: 'candidate'});
    const candidate = snapshot.catalog.releases
      .filter(release => release.channel === 'candidate' && release.prerelease === true)
      .sort((a, b) => ReleaseNotes.compareVersions(b.version, a.version))[0];
    const card = candidate && releaseCard(candidate, snapshot);
    target.replaceChildren();
    if (card) {
      target.append(card);
      const heading = card.querySelector('h3');
      const stage = ReleaseNotes.parseVersion(candidate.tag).stage === 'rc' ? 'RC' : 'Beta';
      const summary = document.getElementById('candidate-downloads-title');
      if (summary) summary.textContent = t('测试版', 'Prerelease') + ' · ' + candidate.tag;
      const badge = el('span', stage); badge.className = 'badge'; heading.append(badge);
    }
    showScreenAssets(candidate, snapshot, true);
    message.textContent = card
      ? t('Beta 用于功能预览，RC 用于正式发布前验证。', 'Beta builds preview new features. RC builds are for release qualification.')
      : t('此设备暂无候选版。', 'No current beta release for this device.');
  } catch (error) {
    target.replaceChildren();
    message.textContent = error.code === 'CANDIDATE_UNAVAILABLE'
      ? t('目前没有可用候选版。', 'No release candidate is currently available.')
      : t('暂时无法校验候选版目录，请稍后重试或查看候选版说明。', 'Candidate downloads could not be verified. Try later or read the candidate release notes.');
  }
}
source.addEventListener('change', loadCatalog);
loadCatalog();
loadCandidateCatalog();

// Controller releases include development previews: /releases/latest excludes them.
// Keep this independent of the Wi-Fi catalog and mirror selector.
async function loadM1ControllerReleases(){
 const target=document.getElementById('m1-mcu-versions');
 const message=document.getElementById('m1-mcu-status');
 if(!target||!message)return;
 const repo='https://github.com/phicomm-io/phicomm_m1_mcu_atsamd20';
 const attachments=[['m1-mcu-ota.bin',t('应用 OTA', 'Application OTA')],['m1-mcu-ota.json',t('OTA 清单', 'OTA manifest')],['m1-mcu-debug-recovery.zip',t('调试 / 恢复包', 'Debug / recovery archive')],['SHA256SUMS',t('SHA256 校验', 'SHA256 checksums')],['release.json',t('构建记录', 'Build record')]];
 async function read(url){
  const controller=new AbortController();
  const timer=setTimeout(()=>controller.abort(),8000);
  try{
   const response=await fetch(url,{signal:controller.signal});
   if(!response.ok)throw Error('HTTP '+response.status);
   const data=await response.json();
   if(!Array.isArray(data))throw Error('Invalid releases');
   return data.filter(r=>{
    if(!r||r.draft||!Array.isArray(r.assets))return false;
    try{
     const version=ReleaseNotes.parseVersion(r.tag_name);
     return !version.suffix&&r.tag_name==='v'+version.version;
    }catch{return false;}
   });
  }finally{clearTimeout(timer);}
 }
 let versions,snapshot=false;
 try{versions=await read('https://api.github.com/repos/phicomm-io/phicomm_m1_mcu_atsamd20/releases?per_page=100');}
 catch{
  snapshot=true;
  try{versions=await read(new URL('guides/assets/firmware/m1-mcu/releases.json', siteBase));}
  catch{message.textContent=t('主控版本暂时无法读取，请使用上方 GitHub Releases 入口。', 'Controller releases are unavailable. Use the GitHub Releases link above.');return;}
 }
 // Use the shared version order, including bare RC and numbered candidates.
 versions.sort((a,b)=>ReleaseNotes.compareVersions(b.tag_name,a.tag_name));
 target.replaceChildren();
 for(const [index,release] of versions.entries()){
  const box=el('details');box.className='release';box.open=index===0;
  const preview=release.prerelease||ReleaseNotes.parseVersion(release.tag_name).prerelease;
  box.append(el('summary',release.tag_name+(preview?t(' · 开发预览', ' · Development preview'):t(' · 已发布', ' · Published'))));
  const links=el('div');links.className='actions';
  const add=(label,url)=>{const a=el('a',label);a.href=url;a.rel='noopener noreferrer';links.append(a);};
  for(const [name,label] of attachments){
   if(release.assets.some(a=>a.name===name))add(label,repo+'/releases/download/'+release.tag_name+'/'+name);
  }
  add(t('GitHub 发布页', 'GitHub release'),repo+'/releases/tag/'+release.tag_name);
  box.append(links);target.append(box);
 }
 message.textContent=(snapshot?t('GitHub API 暂不可用，显示本站版本快照；最新版本请查看 GitHub。 ', 'GitHub API is unavailable. Showing the site snapshot; check GitHub for the latest release. '):t('已从 GitHub 同步。 ', 'Synced from GitHub. '))+t(`共 ${versions.length} 个主控版本（含开发预览）。`, `${versions.length} controller releases, including development previews.`);
}
loadM1ControllerReleases();
