"""Accessible static history with an optional browser comparison form."""
from datetime import datetime
from html import escape
from pathlib import Path
from zoneinfo import ZoneInfo

import markdown
from public_links import PUBLIC_LINKS
from release_version import version_key
from user_notes import DATA, history_html, history_months, read


def archive_links(manifest, candidates, locale):
    english = locale == 'en'
    root = DATA.parents[1]
    dates = read(DATA / 'display-dates.json')
    known = read(DATA / 'archived-candidates.json')
    stable = {release['tag'] for release in manifest['releases']}
    project = PUBLIC_LINKS['FIRMWARE_URL']
    confirmed = {release['tag'] for release in (candidates or {}).get('releases', ())}
    rows = []
    for tag in (known.keys() | confirmed) - stable:
        date = dates.get(tag, '')
        record = known.get(tag, {})
        source = {'tag': ('标签日期', 'Tag date'), 'release': ('发布日期', 'Release date')}
        date_source = source.get(record.get('source'), ('日期待补', 'Date pending'))[english]
        original = project + ('/tree/' if record.get('source') == 'tag' else '/releases/tag/') + tag
        if tag in confirmed:
            original = f'/releases/{tag}/notes.md'
        elif record.get('notes') and record.get('source') == 'tag':
            original = f'https://phicomm-io.github.io/releases/{tag}/notes.md'
        stamp = f'<time datetime="{escape(date)}">{escape(date)}</time>' if date else ''
        rows.append((date, version_key(tag),
                     f'<p class="history-link" id="{escape(tag)}">{stamp}<strong>{escape(tag)}</strong>'
                     f'<span class="muted small">{date_source}</span>'
                     f'<a href="{escape(original)}">{"Release notes" if english else "版本说明"}</a></p>'))

    controller = []
    for entry in read(root / 'docs/public/assets/firmware/m1-mcu/releases.json'):
        date = datetime.fromisoformat(entry['published_at'].replace('Z', '+00:00')).astimezone(ZoneInfo('Asia/Shanghai')).date().isoformat()
        tag = escape(entry['tag_name'])
        label = ('Preview' if english else '开发预览') if entry['prerelease'] else ('Published' if english else '已发布')
        controller.append((date, version_key(entry['tag_name']),
                           f'<p class="history-link" id="m1-mcu-{tag}"><time datetime="{date}">{date}</time>'
                           f'<strong>{tag}</strong><span class="muted small">{label}</span>'
                           f'<a href="{escape(entry["html_url"])}">{"Release notes" if english else "版本说明"}</a></p>'))
    return history_months(rows, locale), history_months(controller, locale)


def recent_tags(manifest, candidates):
    candidate = (candidates or {}).get('releases', [])
    tags = {'stable': 'v' + manifest['stable']} if manifest.get('stable') else {}
    if candidate:
        beta = [release['tag'] for release in candidate if release['channel'] == 'candidate']
        if beta:
            tags['candidate'] = max(beta, key=version_key)
    if 'candidate' not in tags:
        tags['candidate'] = max(read(DATA / 'archived-candidates.json'), key=version_key)
    return tags


def recent_updates(manifest, candidates, locale):
    english = locale == 'en'
    dates = read(DATA / 'display-dates.json')
    rows = []
    for channel, tag in reversed(recent_tags(manifest, candidates).items()):
        label = ('OpenIoT Firmware · Stable' if english else 'OpenIoT 固件正式版') if channel == 'stable' else (
            'OpenIoT Firmware · Prerelease' if english else 'OpenIoT 固件测试版')
        notes = (manifest if channel == 'stable' else candidates) or {}
        highlights = [change['title'].get(locale) for change in notes.get('changes', ())
                      if change['version'] == tag[1:] and change['title'].get(locale)]
        highlights = list(dict.fromkeys(highlights))[:4]
        details = '<ul>' + ''.join(f'<li>{escape(title)}</li>' for title in highlights) + '</ul>' if highlights else ''
        date = dates.get(tag)
        time = f'<time datetime="{date}">{date}</time>' if date else ''
        target = '#' + tag
        rows.append(f'<article class="card latest-update">{time}<div><h3>{label} <span class="badge {channel}">{escape(tag)}</span></h3>'
                    f'{details}<a href="{escape(target)}">{"Release notes" if english else "查看版本说明"}</a></div></article>')
    return ''.join(rows)



def body(manifest, locale, candidates=None):
    english = locale == 'en'
    def t(zh, en):
        return en if english else zh

    overview_source = Path(__file__).resolve().parents[1] / 'docs/release-notes' / f'v1-overview.{locale}.md'
    overview = markdown.markdown(overview_source.read_text(), extensions=['tables', 'fenced_code'])
    overview_block = f'''<details class="notes-overview" id="v1-overview"><summary>{t('v1.0.0 累计功能（相对 v0.9.27）', 'Cumulative v1.0.0 features since v0.9.27')}</summary>{overview}</details>'''

    candidate_history, controller_history = archive_links(manifest, candidates, locale)
    updates = recent_updates(manifest, candidates, locale)

    return f'''<div class="notes-app" data-release-notes data-locale="{locale}">
<div class="updates-head"><div><h1>{t('更新动态', 'Release updates')}</h1>
<p>{t('查看 OpenIoT 固件和配套组件的变化。', 'See what changed in OpenIoT Firmware and its components.')}</p></div>
<a class="btn" href="#history">{t('查看历史版本 ↓', 'Browse release history ↓')}</a></div>
<div class="updates-layout"><aside class="updates-sidebar">
<section class="card"><h2>{t('查找更多版本', 'Find more releases')}</h2>
<div class="notes-fields"><label for="notes-channel">{t('发布渠道', 'Release channel')}<select id="notes-channel" disabled><option value="stable">{t('稳定版', 'Stable releases')}</option><option value="candidate">Beta / RC</option></select></label></div>
<div class="notes-tabs" role="tablist" aria-label="{t('查看方式', 'View')}">
<button type="button" role="tab" id="notes-history-tab" aria-controls="notes-history" aria-selected="true">{t('版本历史', 'Version history')}</button>
<button type="button" role="tab" id="notes-compare-tab" aria-controls="notes-comparison" aria-selected="false">{t('升级差异', 'Upgrade comparison')}</button>
</div>
<a href="{PUBLIC_LINKS['FIRMWARE_URL']}/releases">{t('GitHub 发布归档 ↗', 'GitHub releases ↗')}</a></section>
<section class="card"><h2>{t('找安装包', 'Get firmware')}</h2>
<a href="{'../../en/' if english else '../'}#releases">{t('按设备下载 →', 'Downloads by device →')}</a></section></aside>
<div class="updates-content">
<section id="notes-candidates" aria-labelledby="notes-candidates-title" hidden>
<h2 id="notes-candidates-title">{t('候选版下载', 'Prerelease downloads')}</h2>
<p>{t('Beta 用于功能预览，RC 用于正式发布前验证。', 'Beta builds are for preview testing. RC builds are for release qualification.')}</p>
<p id="notes-candidate-status" role="status" aria-live="polite"></p>
<div id="notes-candidate-downloads"></div>
</section>
<section id="notes-comparison" role="tabpanel" aria-labelledby="notes-compare-tab" hidden>
<h2>{t('这次升级，有哪些变化？', 'What changes in this upgrade?')}</h2>
<p class="muted">{t('选择设备和版本。查询仅在浏览器中计算，不会检查或安装设备更新。', 'Choose a device and releases. Comparisons run in your browser and do not check for or install device updates.')}</p>
<form id="notes-form">
<div class="notes-fields">
<label for="notes-source">{t('说明与下载来源', 'Notes and download source')}<select id="notes-source"><option value="">{t('本站归档（GitHub）', 'This archive (GitHub)')}</option><option value="https://phicomm.fjrcn.com">{t('境外服务器', 'Global server')}</option><option value="https://phicomm.fjrcn.cn">{t('境内镜像', 'China mirror')}</option></select></label>
<label for="notes-model">{t('设备型号', 'Device model')}<select id="notes-model" required disabled></select></label>
<label for="notes-variant">{t('固件类型', 'Firmware variant')}<select id="notes-variant" required disabled></select></label>
<label for="notes-from">{t('当前固件版本', 'Current firmware version')}<select id="notes-from" required disabled></select></label>
<label for="notes-to">{t('目标版本', 'Target release')}<select id="notes-to" required disabled></select></label>
</div>
<div class="notes-actions"><button type="submit" class="btn primary" id="notes-submit" disabled>{t('查看升级差异', 'Compare upgrade')}</button><a id="notes-share" hidden>{t('分享此查询', 'Share this comparison')}</a></div>
</form>
<details class="notes-device"><summary>{t('可选：读取设备信息', 'Optional: read device information')}</summary>
<p>{t('设备与浏览器需在可互通的内网。无法读取时可继续手动选择；网页密码只用于本次请求。', 'The device must be reachable on your local network. Manual selection is always available; the web password is used only for this request.')}</p>
<form id="notes-device-form"><div class="notes-fields"><label for="notes-address">{t('设备内网地址', 'Device LAN address')}<input id="notes-address" placeholder="192.168.1.100" autocomplete="off" inputmode="url" required></label>
<label for="notes-password">{t('网页管理密码', 'Web management password')}<input id="notes-password" type="password" autocomplete="off"></label></div>
<button type="submit" class="btn" id="notes-read-device">{t('读取一次', 'Read once')}</button></form>
<p id="notes-device-status" role="status" aria-live="polite"></p></details>
<p id="notes-status" role="status" aria-live="polite">{t('正在校验发布数据…', 'Verifying release data…')}</p>
<div id="notes-result" aria-live="polite"></div>
<noscript><p>{t('升级区间计算需要 JavaScript；下方版本历史仍可直接阅读。', 'Upgrade comparisons require JavaScript; the release history below remains readable.')}</p></noscript>
</section>
<section id="notes-history" role="tabpanel" aria-labelledby="notes-history-tab">
<div class="latest-updates" aria-label="{t('最近更新', 'Recent updates')}">{updates}</div>
<h2 id="history">{t('历史版本', 'Release history')}</h2>
<div class="card-links"><a href="#stable-history">{t('稳定版', 'Stable')}</a><a href="#beta-history">{t('测试版', 'Beta')}</a>
<a href="#controller-history">{t('M1 主控', 'M1 controller')}</a></div>
{overview_block}
<div data-notes-channel="stable"><h2 id="stable-history">{t('联网固件 · 稳定版', 'Network firmware · Stable')}</h2>{history_html(manifest, locale)}</div>
<h2 id="beta-history">{t('联网固件 · 测试版', 'Network firmware · Beta')}</h2>{candidate_history}
<h2 id="controller-history">{t('M1 传感器主控', 'M1 sensor controller')}</h2>{controller_history}</section></div></div>
<noscript><p>{t('稳定版历史仍可直接阅读。候选版下载与升级比较需启用 JavaScript。', 'Stable release history remains readable. Enable JavaScript for candidate downloads and upgrade comparisons.')}</p></noscript>
</div>'''
