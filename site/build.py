#!/usr/bin/env python3
"""Build the public allowlist; never copy the private source tree or Wiki.

Guide pages come from docs/public/*.md, laid out by site/pages.py so file
names, navigation order and the Wiki pages cannot drift apart. The page shell
(header, sidebar, footer) is generated here so every guide shares the site's
design language instead of carrying its own markup.
"""
import argparse, hashlib, html, json, re, shutil, sys
from pathlib import Path

import markdown
from markdown.extensions.toc import slugify_unicode

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools/release'))
from pages import ALIASES, DEVICE_SECTIONS, GROUPS, PAGES, PARENTS, SITE_URL, EN_GROUPS, EN_PAGES, validate_translations  # noqa: E402
from demo_navigation import add_navigation
from public_links import expand_public_links, PUBLIC_LINKS
from release_version import TAG_PATTERN, version_key
from seo import EN_INDEX_TITLE, EN_INDEX_DESCRIPTION, guide_metadata, metadata, write_discovery  # noqa: E402

EXTENSIONS = ['tables', 'fenced_code', 'attr_list', 'toc']
SITE_NAME = 'OpenIoT'
DOWNLOAD_MODELS = {'tc1': 'tc1', 'm1': 'm1', 'a1': 'a1', 's30': 's30',
                   'daikin': 'daikin', 'daikin-g3': 'bry88bba15g'}
DEVICE_GUIDES = {
    'tc1': ('TC1', '智能排插 · A1 硬件版', 'Power strip · A1 hardware', 'tc1-no-disassembly-ethernet-wifi-ap', 'tc1-guide'),
    'm1': ('M1', '空气检测仪', 'Air quality monitor', 'm1-no-disassembly', 'm1-guide'),
    'a1': ('A1', '空气净化器', 'Air purifier', 'a1-no-disassembly', 'a1-guide'),
    's30': ('S30', '智能插座 · S30M-V1B', 'Smart socket · S30M-V1B', 's30-flash', 's30-guide'),
    'daikin': ('G2', '空气检测仪 · BRY88AB151K', 'Air quality monitor · BRY88AB151K', 'daikin-stock-ota', 'daikin-guide'),
    'daikin-g3': ('G3', '带屏空气检测仪 · BRY88BBA15G', 'Display monitor · BRY88BBA15G', 'daikin-g3-flash', 'daikin-g3-guide'),
}
QQ_GROUP = 'https://qm.qq.com/q/9L150V85kk?from=tim'
BRAND_ICON = (HERE / 'illustrations' / 'cloud.svg').read_text().strip()


def directory_footer(base, language, alternate):
    english = language == 'en'
    links = (
        (QQ_GROUP, 'QQ group 1021750178' if english else 'QQ群 1021750178'),
        (PUBLIC_LINKS['COMMUNITY_URL'] + '/issues', 'Report an issue' if english else '问题反馈'),
        (base + 'iotcloud/', 'Platform' if english else '管理平台'),
        (base + 'local/', 'Local control' if english else '本地管理'),
    )
    items = ''.join(f'<a href="{url}">{label}</a>' for url, label in links)
    caption = 'OpenIoT Firmware' if english else 'OpenIoT 固件'
    return (f'<footer class="directory-footer"><div class="directory-wrap"><span>{caption}</span>'
            f'<div class="directory-links">{items}<a href="{alternate}" lang="{"zh-CN" if english else "en"}"'
            f'{" data-home-language" if alternate == (base if english else "en/") else ""}>'
            f'{"简体中文" if english else "English"}</a></div></div></footer>')


def demo_url(base, group):
    return base + 'demos/' + ('s30-v1b' if group == 's30' else group) + '/'


def directory_cards(base, language, section):
    english = language == 'en'
    home = base + ('en/' if english else '')
    guides = base + ('guides/en/' if english else 'guides/')
    rows = []
    for group, (name, zh, en, install, usage) in DEVICE_GUIDES.items():
        if group.startswith('daikin'):
            name = ('Daikin ' if english else '大金 ') + name
        install_label = {'home': ('安装', 'Install'), 'downloads': ('安装指南', 'Installation guide'),
                         'docs': ('安装手册', 'Installation guide')}[section][english]
        use_label = ('使用', 'Use')[english] if section == 'home' else ('使用指南', 'User guide')[english]
        download_label = {'home': ('下载 →', 'Download →'), 'downloads': ('查看固件 →', 'View firmware →'),
                          'docs': ('固件下载 ↗', 'Firmware downloads ↗')}[section][english]
        use_link = f'<a href="{guides}{usage}.html">{use_label}</a>' if section != 'downloads' else ''
        if section == 'home':
            use_link += f'<a href="{demo_url(base, group)}">{"Demo" if english else "演示"}</a>'
            if group == 'daikin-g3':
                screen = base + 'dakin_lvgl/' + ('?lang=en' if english else '')
                use_link += f'<a href="{screen}">{"Screen" if english else "屏幕"}</a>'
        rows.append(
            f'<article class="device-card" data-device="{DOWNLOAD_MODELS[group]}">'
            f'<div class="device-info">{device_art(group)}<div><h3>{name}</h3><p>{en if english else zh}</p></div></div>'
            f'<div class="card-links"><a href="{guides}{install}.html">{install_label}</a>{use_link}'
            f'<a class="download-link" href="{home}downloads/{group}/">{download_label}</a></div></article>')
    return '<div class="directory-grid">' + ''.join(rows) + '</div>'


def resource_grid(entries, english):
    return '<div class="directory-grid">' + ''.join(
        f'<article class="resource"><h3><a href="{esc(url)}">{esc(label[english])}</a></h3>'
        f'<p>{esc(description[english])}</p></article>' for url, label, description in entries) + '</div>'


def render_directory(section, language):
    english = language == 'en'
    base = '../../' if english else '../'
    home = base + ('en/' if english else '')
    guides = base + ('guides/en/' if english else 'guides/')
    title, description = {
        'demos': (('在线演示', 'Live demos'),
                  ('使用示例数据体验设备操作、G3 屏幕和管理平台。', 'Explore device controls, the G3 screen and the platform with sample data.')),
        'community': (('社群与反馈', 'Community and feedback'),
                      ('交流安装与使用经验，反馈固件问题，或参与项目贡献。', 'Share installation and usage tips, report firmware issues, or contribute.')),
        'downloads': (('固件下载', 'Firmware downloads'),
                      ('选择与设备铭牌一致的型号。每个型号有自己的版本和文件列表。', 'Choose the model on your device label to find its versions and files.')),
        'docs': (('文档中心', 'Documentation'),
                 ('按型号找安装与使用文档，或从常见问题开始排查。', 'Find installation and user guides by model, or start with troubleshooting.')),
    }[section]
    title, description = title[english], description[english]
    if section == 'demos':
        devices = [(demo_url(base, group), (name + ' 网页演示 →', name + ' web demo →'), (zh, en))
                   for group, (name, zh, en, _, _) in DEVICE_GUIDES.items()]
        content = resource_grid(devices + [
            (base + 'dakin_lvgl/' + ('?lang=en' if english else ''), ('大金 G3 屏幕演示 →', 'Daikin G3 screen →'),
             ('用 LVGL 预览字库、壁纸和配色。', 'Preview fonts, wallpapers and palettes in LVGL.')),
            (base + 'demos/platform/', ('管理平台演示 →', 'Platform demo →'),
             ('免登录体验六台模拟设备。', 'Try six simulated devices without signing in.')),
        ], english)
    elif section == 'community':
        content = resource_grid((
            (QQ_GROUP, ('加入 QQ 群 ↗', 'Join QQ group ↗'), ('IoTCloud 社群 · 1021750178', 'IoTCloud community · 1021750178')),
            (PUBLIC_LINKS['COMMUNITY_URL'] + '/issues', ('提交问题 ↗', 'Report an issue ↗'), ('在 GitHub 留下型号、固件版本和问题现象。', 'Include your model, firmware version, and what happened on GitHub.')),
            ('https://github.com/phicomm-io', ('GitHub 组织 ↗', 'GitHub organization ↗'), ('浏览社区项目和贡献说明。', 'Explore projects and contribution guides.')),
            (PUBLIC_LINKS['FIRMWARE_URL'], ('固件源码 ↗', 'Firmware source ↗'), ('设备端固件及构建环境。', 'Device firmware and build environment.')),
            (PUBLIC_LINKS['FRONTEND_URL'], ('前端源码 ↗', 'Frontend source ↗'), ('设备 WebUI 和独立前端。', 'Device WebUI and standalone frontend.')),
            (PUBLIC_LINKS['PLATFORM_URL'], ('平台服务源码 ↗', 'Platform source ↗'), ('IoTCloud 平台与 MQTT 服务。', 'IoTCloud platform and MQTT service.')),
            (PUBLIC_LINKS['MCU_URL'], ('M1 主控源码 ↗', 'M1 controller source ↗'), ('M1 传感器主控固件。', 'M1 sensor controller firmware.')),
            (PUBLIC_LINKS['PROTOCOLS_URL'] + ('en/' if english else ''), ('协议文档 ↗', 'Protocol reference ↗'), ('设备本地接口与协议参考。', 'Local device interfaces and protocol reference.')),
            ('mailto:fjrcn@outlook.com', ('邮件联系', 'Contact by email'), ('fjrcn@outlook.com', 'fjrcn@outlook.com')),
        ), english)
    else:
        content = directory_cards(base, language, section)
    if section == 'docs':
        links = resource_grid((
            (guides + 'faq.html', ('故障排查 →', 'Troubleshooting →'), ('连接指示灯、Wi-Fi 和恢复出厂。', 'Connection LEDs, Wi-Fi, and factory reset.')),
            (guides + 'release-log.html?view=compare', ('版本比较 ↗', 'Compare releases ↗'), ('按版本、型号与固件变体追溯变化。', 'Track changes by release, model, and firmware variant.')),
            (home + '#docs', ('完整文档目录 ↗', 'Complete guide directory ↗'), ('包含自动化、协议、调试和开发资料。', 'Automation, protocols, debugging, and development.')),
        ), english)
        content += f'<section class="directory-resources"><h2>{"General resources" if english else "通用资料"}</h2>{links}</section>'
    other = base + ('' if english else 'en/') + section + '/'
    path = ('en/' if english else '') + section + '/'
    return (f'<!doctype html><html lang="{"en" if english else "zh-CN"}"><head><meta charset="utf-8">'
            f'<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'{metadata(title, description, path, "en" if english else "zh-CN")}'
            f'<link rel="stylesheet" href="{base}style.css"><link rel="stylesheet" href="{base}directory.css">'
            f'<script src="{base}theme.js"></script></head><body class="directory-page">'
            f'{header(base, language, section, directory=True)}<main class="directory-main directory-wrap">'
            f'<div class="directory-heading"><h1>{title}</h1><p>{description}</p></div>{content}</main>'
            f'{directory_footer(base, language, other)}<script src="{base}site.js"></script></body></html>')


def esc(text):
    return html.escape(str(text), quote=True)


def header(base, language="zh", current=None, directory=False):
    english = language == 'en'
    home = base + ('en/' if english else '')
    guides = base + ('guides/en/' if english else 'guides/')
    links = (
        ('home', home, '首页', 'Home'),
        ('downloads', home + 'downloads/', '固件下载', 'Downloads'),
        ('docs', home + 'docs/', '文档', 'Documentation'),
        ('updates', guides + 'release-log.html', '更新动态', 'Updates'),
        ('community', home + 'community/', '社群', 'Community'),
        ('source', PUBLIC_LINKS['FIRMWARE_URL'], '源码', 'Source'),
    )
    if directory:
        links = (*links[:2], ('demos', home + 'demos/', '演示', 'Demos'), *links[2:])
    nav = ''.join(f'<a href="{href}"{" aria-current=page" if section == current else ""}>'
                  f'{en if english else zh}</a>' for section, href, zh, en in links)
    if directory:
        brand = 'OpenIoT Firmware' if english else 'OpenIoT 固件'
        label = 'Toggle dark mode' if english else '切换深色模式'
        return (f'<header class="directory-header"><div class="directory-wrap">'
                f'<a class="brand" href="{home}">{BRAND_ICON}{brand}</a>'
                f'<nav class="site-nav" aria-label="{"Main navigation" if english else "主导航"}">{nav}</nav>'
                f'<button type="button" class="directory-theme" aria-label="{label}" aria-pressed="false">☾</button>'
                '</div></header>')
    theme, system, light, dark = (('Theme', 'System', 'Light', 'Dark') if english else
                                  ('主题', '跟随系统', '浅色', '深色'))
    return (f'<header class="site-header"><div class="wrap">'
            f'<a class="brand" href="{home or "./"}"><span class="mark">{BRAND_ICON}</span>'
            f'<span>{"OpenIoT Firmware" if english else "OpenIoT 固件"}</span></a>'
            f'<nav class="site-nav" aria-label="{"Main navigation" if english else "主导航"}">{nav}</nav>'
            f'<div class="prefs"><label class="sr" for="themePick">{theme}</label>'
            f'<select id="themePick"><option value="system">{system}</option>'
            f'<option value="light">{light}</option><option value="dark">{dark}</option></select></div>'
            '</div></header>')


def footer(language="zh", guide_base=""):
    english = language == 'en'
    description = ('Community maintained and independent of the manufacturers. See each source repository for component and third-party licenses.' if english else
                   '社区维护，与原厂无隶属关系。各组件许可及第三方说明见对应源码仓库。')
    names = ('Quick start', 'Troubleshooting', 'Release notes') if english else ('快速开始', '故障排查', '发布说明')
    guides = ''.join(f'<li><a href="{guide_base}{slug}.html">{name}</a></li>' for slug, name in
                     zip(('quick-start', 'faq', 'release-log'), names))
    source = ('Developer documentation', 'Shared frontend', 'IoTCloud platform', 'M1 sensor controller') if english else ('开发文档', '统一前端', 'IoTCloud 平台', 'M1 传感器主控')
    urls = [PUBLIC_LINKS[key] for key in ('PROTOCOLS_URL', 'FRONTEND_URL', 'PLATFORM_URL', 'MCU_URL')]
    if english:
        urls[0] += 'en/'
    links = ''.join(f'<li><a href="{url}">{name}</a></li>' for url, name in zip(urls, source))
    return ('<footer class="site-footer"><div class="wrap">'
            f'<div><b>OpenIoT</b><p>{description}</p></div>'
            f'<div><b>{"Guides" if english else "使用指南"}</b><ul>{guides}</ul></div>'
            f'<div><b>{"Source and protocols" if english else "源码与协议"}</b><ul>{links}</ul></div>'
            '</div></footer>')


def device_sections(group, base, language="zh", active_slug=None):
    english = language == 'en'
    titles = {slug: title for slug, title, *_ in (EN_PAGES if english else PAGES)}
    sections = []
    for name, chinese_title, english_title, entries in DEVICE_SECTIONS.get(group, []):
        links = []
        for slug, chinese, translated, chinese_label, english_label in entries:
            anchor = translated if english else chinese
            target = base + slug + '.html' + ('#' + anchor if anchor else '')
            current = ' aria-current="page"' if slug == active_slug and not anchor else ''
            label = (english_label if english else chinese_label) or titles[slug]
            links.append(f'<li><a href="{esc(target)}"{current}>{esc(label)}</a></li>')
        title = english_title if english else chinese_title
        sections.append(f'<section data-device-section="{name}"><h4>{esc(title)}</h4>'
                        f'<ul>{"".join(links)}</ul></section>')
    return (f'<div class="device-doc-sections" data-device-sections="{group}">'
            f'{"".join(sections)}</div>') if sections else ''


def section_pages(group):
    return {entry[0] for _, _, _, entries in DEVICE_SECTIONS.get(group, []) for entry in entries}


def guide_nav(active_slug, language="zh"):
    out = []
    for group, title, items in (EN_GROUPS if language == "en" else GROUPS):
        opened = ' open' if any(slug == active_slug for slug, *_ in items) else ''
        out.append(f'<details class="guide-nav-group guide-section" data-guide-group="{group}"{opened}>'
                   f'<summary>{esc(title)}</summary>{device_sections(group, "", language, active_slug if opened else None)}')
        featured = section_pages(group)
        for slug, page_title, _, _ in items:
            if slug in featured:
                continue
            current = ' aria-current="page"' if slug == active_slug else ''
            child = ' class="guide-child"' if slug in PARENTS else ''
            out.append(f'<a href="{slug}.html"{child}{current}>{esc(page_title)}</a>')
        out.append('</details>')
    label = 'Documentation navigation' if language == 'en' else '文档导航'
    return (f'<details class="guide-directory" open><summary>{label}</summary>'
            f'<nav class="guide-nav" aria-label="{label}">{"".join(out)}</nav></details>')


def guide_breadcrumb(slug, language="zh"):
    groups = EN_GROUPS if language == "en" else GROUPS
    titles = dict((page[0], page[1]) for _, _, items in groups for page in items)
    products = [title for _, title, items in groups if any(page[0] == slug for page in items)]
    home = '../../en/#docs' if language == 'en' else '../#docs'
    label, docs = ('Breadcrumb', 'Documentation') if language == 'en' else ('当前位置', '文档')
    items = [f'<li><a href="{home}">{docs}</a></li>', f'<li>{esc(" / ".join(products))}</li>']
    if slug in PARENTS:
        parent = PARENTS[slug]
        items.append(f'<li><a href="{parent}.html">{esc(titles[parent])}</a></li>')
    return f'<nav class="guide-breadcrumb" aria-label="{label}"><ol>{"".join(items)}</ol></nav>'


def guide_contents(body, language="zh"):
    headings = re.findall(r'<h2\b[^>]*\bid="([^"]+)"[^>]*>(.*?)</h2>', body, re.S)
    if len(headings) < 2:
        return ""
    links = ''.join(f'<li><a href="#{esc(anchor)}">{esc(html.unescape(re.sub(r"<[^>]+>", "", title)))}</a></li>'
                    for anchor, title in headings)
    label = 'On this page' if language == 'en' else '本文目录'
    return (f'<details class="guide-toc" open><summary>{label}</summary>'
            f'<nav aria-label="{label}"><ul>{links}</ul></nav></details>')


def pager(slug, language="zh"):
    pages = EN_PAGES if language == "en" else PAGES
    order = [page[0] for page in pages]
    index = order.index(slug)
    parts = []
    if index > 0:
        prev = pages[index - 1]
        parts.append(f'<a href="{prev[0]}.html">{"Previous" if language == "en" else "上一页"}<b>{esc(prev[1])}</b></a>')
    if index < len(pages) - 1:
        nxt = pages[index + 1]
        parts.append(f'<a class="next" href="{nxt[0]}.html">{"Next" if language == "en" else "下一页"}<b>{esc(nxt[1])}</b></a>')
    return f'<div class="guide-pager">{"".join(parts)}</div>' if parts else ''


def docs_index(language="zh", base="guides/"):
    """Device guides first, followed by shared setup and developer material."""
    out = []
    for group, title, items in (EN_GROUPS if language == 'en' else GROUPS):
        featured = section_pages(group)
        links = ''.join(
            f'<li class="{"doc-child" if slug in PARENTS else "doc-page"}"><a href="{base}{slug}.html">{esc(page_title)}'
            f'<span>{esc(summary)}</span></a></li>'
            for slug, page_title, summary, _ in items if slug not in featured)
        opened = ' open' if group in DEVICE_SECTIONS else ''
        listing = f'<ul>{links}</ul>' if links else ''
        out.append(f'<details class="doc-group" id="docs-{group}"{opened}><summary>{esc(title)}</summary>'
                   f'{device_sections(group, base, language)}{listing}</details>')
    return ''.join(out)


def native_downloads(archive=None, formal=False):
    """Publish only explicit native images, with hashes checked in formal builds."""
    catalog = json.loads((HERE / 'native-downloads.json').read_text())
    retained = archive / 'releases/native-downloads.json' if archive else None
    if retained and retained.is_file():
        catalog = json.loads(retained.read_text())
    if catalog.get('schema') != 1:
        raise ValueError('Unsupported native download catalog')
    if formal:
        expected = set()
        for name in ('index.json', 'candidates.json'):
            path = archive / 'releases' / name
            if path.is_file():
                expected.update(r['tag'] for r in json.loads(path.read_text())['releases']
                                if 's30' not in r['models'] and version_key(r['tag']) >= version_key('v1.0.0-rc.4'))
        if expected - {r['tag'] for r in catalog['releases']}:
            raise ValueError('Native S30 downloads missing for a published release')
    for release in catalog['releases']:
        tag = release['tag']
        if not TAG_PATTERN.fullmatch(tag):
            raise ValueError('Invalid native release tag')
        prefix = 'https://github.com/phicomm-io/iotcloud-community-firmware/releases/download/' + tag + '/'
        for model, record in release['models'].items():
            if model != 's30' or record['checksums'] != prefix + 'SHA256SUMS-S30':
                raise ValueError('Invalid native device or checksum URL')
            for kind, file in record['downloads'].items():
                pattern = {'rbl': 'BL2028N_OTA_' + tag[1:] + '.rbl',
                           'stock_ua': 'BL2028N_STOCK_UA_' + tag[1:] + '.bin'}
                if kind not in pattern or file['path'] != prefix + pattern[kind]:
                    raise ValueError('Invalid native image path')
                if not re.fullmatch('[0-9a-f]{64}', file['sha256']) or file['size'] <= 0:
                    raise ValueError('Invalid native image identity')
                if formal:
                    path = archive / 'releases' / tag / pattern[kind] if archive else None
                    if not path or not path.is_file() or path.stat().st_size != file['size'] or hashlib.sha256(path.read_bytes()).hexdigest() != file['sha256']:
                        raise ValueError('Native release image missing or mismatched: ' + pattern[kind])
    return json.dumps(catalog, ensure_ascii=False).replace('<', '\u003c')


def stock_backups(language, guide_base, only_model=None):
    """Render only catalogued, hash-verified stock components."""
    import gzip
    from pathlib import PurePosixPath
    assets = ROOT / 'docs/public'
    catalog = json.loads((assets / 'assets/firmware/stock/manifest.json').read_text())
    if catalog['schema'] != 1:
        raise ValueError('Unsupported stock backup manifest')
    groups = {key: [] for key in ('tc1', 'm1', 'a1', 's30', 'daikin', 'bry88bba15g')}
    names = {'tc1': 'TC1 A1', 'm1': 'M1', 'a1': 'A1', 's30': 'S30M-V1B / S30M_V1B',
             'daikin': 'DAIKIN G1 / G2', 'bry88bba15g': 'DAIKIN G3'}
    seen = set()
    for entry in catalog['files']:
        if only_model and entry['model'] != only_model:
            continue
        path = PurePosixPath(entry['path'])
        if (path.is_absolute() or '..' in path.parts or
                not str(path).startswith('assets/firmware/') or str(path) in seen):
            raise ValueError('Invalid stock backup path')
        seen.add(str(path))
        body = (assets / str(path)).read_bytes()
        if len(body) != entry['size'] or hashlib.sha256(body).hexdigest() != entry['sha256']:
            raise ValueError('Stock backup missing or mismatched: ' + str(path))
        raw = gzip.decompress(body) if str(path).endswith('.gz') else body
        if len(raw) != entry['image_size'] or hashlib.sha256(raw).hexdigest() != entry['image_sha256']:
            raise ValueError('Stock backup image mismatched: ' + str(path))
        label = html.escape(entry['label'][language])
        checksum = html.escape(entry['sha256'])
        groups[entry['model']].append(
            f'<li><a href="{guide_base}{html.escape(str(path))}">{label}</a>'
            f'<small>{entry["size"]:,} B</small><details><summary>SHA-256</summary>'
            f'<code>{checksum}</code></details></li>')
    for entry in catalog['unavailable']:
        groups[entry['model']].append('<li class="muted small">' + html.escape(entry['label'][language]) + '</li>')
    return ''.join(f'<article class="card" data-stock-model="{model}"><h4>{names[model]}</h4>'
                   f'<ul class="stock-files">{"".join(files)}</ul></article>'
                   for model, files in groups.items() if files and (only_model is None or model == only_model))


def device_art(group):
    svg = (HERE / 'illustrations' / f'{group}.svg').read_text()
    return f'<div class="art">{svg}</div>'


def download_links(language):
    titles = {group: title for group, title, _ in (EN_GROUPS if language == 'en' else GROUPS)}
    return '<div class="download-device-links">' + ''.join(
        f'<a class="btn" href="downloads/{group}/">{esc(titles[group])}</a>' for group in DOWNLOAD_MODELS
    ) + '</div>'


def mi_home(group, language, guides):
    data = json.loads((HERE / 'mi-home-downloads.json').read_text())
    tag = data['tag']
    release = PUBLIC_LINKS['FIRMWARE_URL'] + '/releases/'
    download = f'{release}download/{tag}/'
    product = 'BRY88AX151K' if group == 'daikin' else 'BRY88BBA15G'
    english = language == 'en'
    def t(zh, en):
        return en if english else zh

    rows = []
    for suffix, label, use in [
        ('signed.bin', t('签名 OTA', 'Signed OTA'), t('已安装兼容米家版时升级。', 'Update an installed compatible Mi Home build.')),
        ('raw.bin', t('原始 OTA', 'Raw OTA'), t('按对应迁移教程安装。', 'Use with the matching migration instructions.')),
        ('all.bin', t('完整镜像', 'Full image'), t('串口安装或恢复。', 'Serial installation or recovery.')),
    ]:
        name = f'daikin_{product}-mi-home.{suffix}'
        asset = data['assets'][name]
        rows.append(f'<div class="firmware-file"><div class="firmware-file-head">'
                    f'<a href="{download}{name}">{label}</a><small>{asset["size"]:,} B</small></div>'
                    f'<p>{use}</p><details><summary>{t("文件名与校验", "Filename and checksum")}</summary>'
                    f'<code>{name}</code><small>SHA-256 {asset["sha256"]}</small></details></div>')
    return (f'<section class="card download-extra" id="mi-home"><h2>{t("米家版", "Mi Home edition")} · {tag}</h2>'
            f'<p>{t("独立测试固件。首次切换前按发布说明核对机型、安装方式及配对要求。", "Separate beta firmware. Check the release notes for model, installation and pairing before switching.")}</p>'
            f'{"".join(rows)}<div class="card-links"><a href="{release}tag/{tag}">{t("米家版发布说明", "Mi Home release notes")}</a>'
            f'<a href="{download}SHA256SUMS-mi-home-bin">{t("SHA256 校验文件", "SHA256 checksums")}</a>'
            f'<a href="{guides}open-source-components.html">{t("开源组件说明", "Open-source component notices")}</a></div></section>')


def render_download(group, title, language, native):
    english = language == 'en'
    base = '../../../' if english else '../../'
    home = base + ('en/' if english else '')
    guides = base + ('guides/en/' if english else 'guides/')
    model = DOWNLOAD_MODELS[group]

    def t(zh, en):
        return en if english else zh

    art = device_art(group)
    alternates = [('zh-CN', f'downloads/{group}/'), ('en', f'en/downloads/{group}/'),
                  ('x-default', f'downloads/{group}/')]
    page_title = t(f'{title}下载', f'{title} downloads')
    head = metadata(page_title + ' · IoTCloud', t('选联网固件、安装资源与原厂备份。', 'Find network firmware, installation resources and stock backups.'),
                    f'{"en/" if english else ""}downloads/{group}/', t('zh-CN', 'en'), alternates)
    other_language = base + ('' if english else 'en/') + f'downloads/{group}/'
    notes = guides + 'release-log.html'
    extras = ''
    resource = {'m1': 'controller', 'daikin-g3': 'screen'}.get(group)
    if resource:
        partial = HERE / f'download-{resource}{"-en" if english else ""}.html'
        extras = expand_public_links(partial.read_text().replace('{{GUIDES}}', guides))
    if group in ('daikin', 'daikin-g3'):
        extras += mi_home(group, language, guides)
    stock = stock_backups(language, base + 'guides/', model)
    short_names = ('TC1', 'M1', 'A1', 'S30', t('大金 G2', 'Daikin G2'), t('大金 G3', 'Daikin G3'))
    _, zh, en, install, usage = DEVICE_GUIDES[group]
    product = en if english else zh
    short_name = short_names[list(DOWNLOAD_MODELS).index(group)]
    heading = t(f'{short_name} 固件下载', f'{short_name} firmware downloads')
    switcher = ''.join(
        f'<a href="{home}downloads/{device}/"{" aria-current=page" if device == group else ""}>{name}</a>'
        for device, name in zip(DOWNLOAD_MODELS, short_names))
    transition = (f'<li><a href="{guides}{install}.html#{"1-prepare-equipment-and-downloads" if english else "1-准备设备和文件"}">'
                  f'{t("原厂免拆过渡包", "Stock transition image")} →</a></li>' if group == 'tc1' else '')
    compatibility = {
        'tc1': t('仅适用 A1 硬件版（EMW3031 / MK3031）。先核对原厂固件版本和过渡包。',
                 'A1 hardware only (EMW3031 / MK3031). Check the stock version and migration file.'),
        'm1': t('联网模块和传感器主控分别升级。', 'The Wi-Fi module and sensor controller update separately.'),
        'a1': t('接了外部新风风机才需要选择新风版。', 'Choose a fresh-air variant for an external fresh-air fan.'),
        's30': t('先核对铭牌 S30M-V1B。', 'Verify the S30M-V1B model label.'),
        'daikin': t('核对 G2 铭牌 BRY88AB151K。', 'Verify the G2 model label BRY88AB151K.'),
        'daikin-g3': t('联网固件和屏幕固件分别选，安装顺序见指南。', 'Select network and screen firmware separately. Follow the guide for the installation order.'),
    }[group]
    scripts = ''.join(f'<script src="{base}{name}.js"></script>'
                      for name in ('releases/notes/core', 'releases/notes/client', 'releases', 'site'))
    return f"""<!doctype html><html lang="{t('zh-CN', 'en')}"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">{head}
<link rel="stylesheet" href="{base}style.css"><link rel="stylesheet" href="{base}directory.css"><script src="{base}theme.js"></script>
<script type="application/json" id="native-downloads">{native}</script></head>
<body class="directory-page" data-site-base="{base}" data-release-model="{model}">
<a class="skip" href="#main">{t('跳到主要内容', 'Skip to content')}</a>{header(base, language, 'downloads', directory=True)}
<main class="directory-main directory-wrap" id="main">
<nav class="crumbs" aria-label="{t('当前位置', 'Breadcrumb')}"><a href="{home}">{t('首页', 'Home')}</a> /
<a href="{home}downloads/">{t('固件下载', 'Downloads')}</a> / {short_name}</nav>
<div class="directory-heading"><div class="download-heading">{art}<div><h1>{heading}</h1><p>{esc(product)}</p></div></div>
<nav class="download-device-links" aria-label="{t('切换设备', 'Switch device')}">{switcher}</nav></div>
<div class="download-layout"><div class="download-stack">
<section aria-labelledby="stable-downloads-title" class="panel download-section download-stable">
<div class="panel-head"><h2 id="stable-downloads-title">{t('正式版', 'Stable release')}</h2><span id="stable-version" class="badge stable" hidden></span></div>
<p id="release-status" class="muted small" role="status" aria-live="polite"></p><div id="latest"></div>
<noscript><p><a href="{PUBLIC_LINKS['FIRMWARE_URL']}/releases">{t('在 GitHub 查找固件文件', 'Find firmware files on GitHub')}</a></p></noscript>
</section>
<details class="panel collection download-section download-beta" open>
<summary id="candidate-downloads-title">{t('测试版', 'Prerelease')}</summary><div class="collection-body">
<p id="candidate-release-status" class="muted small" role="status" aria-live="polite"></p><div id="candidate-releases"></div>
<noscript><p><a href="{notes}?channel=candidate">{t('Beta 版本说明', 'Beta release notes')}</a></p></noscript></div></details>
{extras}
<details class="panel collection download-section download-options"><summary>{t('历史版本与版本比较', 'Release history and comparison')}</summary><div class="collection-body">
<p><a href="{notes}?view=compare&amp;model={model}">{t('比较固件版本 ↗', 'Compare firmware versions ↗')}</a></p>
<div class="release-toolbar"><label for="source">{t('下载来源', 'Download source')}
<select id="source"><option value="">{t('本站归档（GitHub）', 'This archive (GitHub)')}</option>
<option value="https://phicomm.fjrcn.com">{t('境外服务器', 'Global server')}</option>
<option value="https://phicomm.fjrcn.cn">{t('境内镜像', 'China mirror')}</option></select></label></div><div id="archive"></div></div></details>
<section id="stock-backups" class="download-section"><h2>{t('原厂备份', 'Stock backups')}</h2>
{stock}<p><a href="{guides}stock-backups.html">{t('备份格式与恢复文档', 'Backup formats and recovery')}</a></p></section></div>
<aside class="download-sidebar">
<section class="panel"><h2>{t('下载前确认', 'Before downloading')}</h2><p>{compatibility}</p>
<ul><li><a href="{guides}{install}.html">{t('安装指南', 'Installation guide')} →</a></li>
<li><a href="{guides}{usage}.html">{t('使用文档', 'User guides')} →</a></li>{transition}</ul></section>
<section class="panel"><h2>{t('发布记录', 'Release history')}</h2><ul><li><a href="{notes}">{t('更新动态', 'Updates')} →</a></li>
<li><a id="stable-release-link" href="{PUBLIC_LINKS['FIRMWARE_URL']}/releases">{t('正式版 GitHub 发布', 'Stable release on GitHub')} ↗</a></li></ul></section>
</aside></div>
</main>{directory_footer(base, language, other_language)}{scripts}</body></html>"""



def rewrite_links(text):
    """Point inter-page links at the generated .html names.

    Guide markdown links a sibling by slug (``quick-start`` or
    ``quick-start.md``), which is also what the Wiki sync understands.
    """
    known = {page[0] for page in PAGES}

    def one(match):
        target = match.group(1).strip()
        anchor = ''
        if '#' in target:
            target, anchor = target.split('#', 1)
            anchor = '#' + anchor
        if target in known:
            return f']({target}.html{anchor})'
        if target.endswith('.md') and target[:-3] in known:
            return f']({target[:-3]}.html{anchor})'
        return match.group(0)

    return re.sub(r'\]\(([^\s)]+)\)', one, text)


def expand_site_url(text):
    """Fill the {{SITE_URL}} placeholder that docs use to link the live site."""
    return expand_public_links(text.replace('{{SITE_URL}}', SITE_URL))


def render_guide_body(text, language):
    """Keep OS choices in Markdown; Wiki and no-JS readers retain all steps."""
    def render(fragment):
        return markdown.markdown(fragment, extensions=EXTENSIONS,
                                 extension_configs={'toc': {'slugify': slugify_unicode}})

    def os_block(match):
        systems = match[1].split()
        if not systems or set(systems) - {'windows', 'mac', 'linux'}:
            raise ValueError(f'Unknown guide operating system: {match[1]}')
        return f'<div data-guide-os="{esc(" ".join(systems))}">\n{render(match[2])}\n</div>'

    text = re.sub(r'<!-- os:([\w ]+) -->\s*\n(.*?)<!-- /os -->', os_block, text, flags=re.S)
    legend = 'Your computer' if language == 'en' else '选择电脑系统'
    hint = ('Only instructions for your selected system are shown. Your choice is saved.' if language == 'en'
            else '只展示所选系统的操作，选择会自动保存。')
    picker = (f'<fieldset class="guide-os-picker" hidden><legend>{legend}</legend>'
              '<div class="guide-os-options">' + ''.join(
                  f'<label><input type="radio" name="guide-os" value="{value}"><span>{label}</span></label>'
                  for value, label in [('mac', 'macOS'), ('windows', 'Windows'), ('linux', 'Linux')])
              + f'</div><p>{hint}</p></fieldset>')
    return render(text.replace('<!-- os-picker -->', picker))


def render_guide(slug, title, summary, source, language="zh", notes_manifest=None, candidates=None):
    english = language == "en"
    base = "../../" if english else "../"
    text = source.read_text(encoding="utf-8")
    if english:
        text = text.replace("](assets/", "](../assets/")
    switch = (f'<a href="../{slug}.html" lang="zh-CN">简体中文</a> · English' if english else
              f'简体中文 · <a href="en/{slug}.html" lang="en">English</a>')
    body = render_guide_body(rewrite_links(expand_site_url(text)), language)
    scripts = ''
    if slug == 'release-log' and notes_manifest is not None:
        from notes_ui import body as notes_body
        body = notes_body(notes_manifest, 'en' if english else 'zh-CN', candidates)
        scripts = ''.join(f'<script src="{base}releases/notes/{name}.js"></script>'
                          for name in ('core', 'client', 'page'))
    contents = guide_contents(body, language) if slug != 'release-log' else ''
    if slug == 'release-log' and notes_manifest is not None:
        return (f'<!doctype html><html lang="{"en" if english else "zh-CN"}"><head><meta charset="utf-8">'
                f'<meta name="viewport" content="width=device-width,initial-scale=1">'
                f'{guide_metadata(slug, title, summary, language)}'
                f'<link rel="stylesheet" href="{base}style.css"><script src="{base}theme.js"></script></head><body>'
                f'<a class="skip" href="#main">{"Skip to content" if english else "跳到主要内容"}</a>'
                f'{header(base, language, "updates")}<main class="wrap updates-page" id="main">'
                f'<p class="guide-language">{switch}</p>{body}</main>{footer(language)}'
                f'<script src="{base}site.js"></script>{scripts}</body></html>')
    if slug != 'release-log':
        group = next(group for group, _, entries in GROUPS if any(row[0] == slug for row in entries))
        download = (f' <a href="{base}{"en/" if english else ""}downloads/{group}/">'
                    f'{"Device downloads" if english else "设备下载"}</a>') if group in DOWNLOAD_MODELS else ''
        if slug == 'tc1-no-disassembly-ethernet-wifi-ap':
            headings = re.findall(r'<h2 id="([^"]+)">', body)
            labels = ('Prepare files', 'Network setup', 'Troubleshooting') if english else ('准备设备和文件', '网线及无线网络', '排查问题')
            shortcuts = ''.join(f'<a class="btn" href="#{anchor}">{label}</a>'
                                for anchor, label in zip((headings[0], headings[1], headings[-1]), labels))
            download = download.replace('<a href=', '<a class="btn primary" href=').replace(
                'Device downloads', 'TC1 downloads →').replace('设备下载', '本型号下载 →')
            intro = f'<p class="guide-intro">{esc(summary)}</p><nav class="guide-shortcuts">{shortcuts}{download}</nav>'
        else:
            intro = f'<p class="guide-intro">{esc(summary)}{download}</p>'
        body = body.replace('</h1>', '</h1>' + intro, 1)
    return (f'<!doctype html><html lang="{"en" if english else "zh-CN"}"><head><meta charset="utf-8">'
            f'<meta name="viewport" content="width=device-width,initial-scale=1">'
            f'{guide_metadata(slug, title, summary, language)}'
            f'<link rel="stylesheet" href="{base}style.css"><script src="{base}theme.js"></script></head><body>'
            f'<a class="skip" href="#main">{"Skip to content" if english else "跳到主要内容"}</a>'
            f'{header(base, language, "docs")}'
            f'<div class="guide-layout">'
            f'{guide_nav(slug, language)}'
            f'<main class="guide-main" id="main">'
            f'<div class="guide-context">{guide_breadcrumb(slug, language)}'
            f'<p class="guide-language" aria-label="Language">{switch}</p></div>'
            f'<div class="guide-reading{" with-toc" if contents else ""}">{contents}<article class="prose">{body}</article></div>'
            f'{pager(slug, language)}'
            f'</main></div>'
            f'{footer(language)}'
            f'<script src="{base}site.js"></script>{scripts}</body></html>')


def markdown_sources():
    """slug -> source path. Release Log is frozen from the Wiki into docs/release."""
    sources = {}
    for slug, _, _, _ in PAGES:
        public = ROOT / 'docs' / 'public' / f'{slug}.md'
        if slug == 'release-log':
            frozen = ROOT / 'docs' / 'release' / 'Release-Log.md'
            sources[slug] = frozen if frozen.exists() else public
        else:
            sources[slug] = public
    return sources


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--archive', type=Path, help='Retained published archive; originals are copied unchanged')
    parser.add_argument('--formal', action='store_true', help='Verify actual firmware, signatures and source locks')
    args = parser.parse_args()
    validate_translations(ROOT)
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    # Prepare the archive before compiling notes or generating any page. Local
    # builds may use the fixed catalog snapshot; publication requires real files.
    from user_notes import DATA, display_dates, write_public
    if args.archive:
        if out.resolve() == args.archive.resolve():
            parser.error('output must be separate from the retained archive')
        for folder in ('releases', 'ota'):
            if (args.archive / folder).is_dir():
                shutil.copytree(args.archive / folder, out / folder, dirs_exist_ok=True)
    else:
        (out / 'releases').mkdir(exist_ok=True)
        shutil.copyfile(DATA / 'catalog.snapshot.json', out / 'releases/index.json')
    notes_manifest = write_public(out, archive=out if args.archive else None, formal=args.formal)
    has_candidates = bool(args.archive and (out / 'releases/candidates.json').is_file())
    candidates = None
    if has_candidates:
        # Retained archives may contain an older notes pointer even after their
        # candidate firmware catalog has been refreshed. Recompile both together.
        candidates = write_public(out, archive=out, formal=args.formal, include_candidates=True)

    for name in ['style.css', 'directory.css', 'theme.js', 'site.js', 'releases.js']:
        shutil.copyfile(HERE / name, out / name)

    (out / 'illustrations').mkdir(exist_ok=True)
    shutil.copyfile(HERE / 'illustrations/daikin-g3.svg', out / 'illustrations/daikin-g3.svg')
    # The standalone converter shares the exact APP1/RGB565 codec with device UI.
    import hashlib, json
    converter = ROOT / 'tools' / 'screen_wallpaper'
    codec_lock = json.loads((converter / 'codec.lock.json').read_text())
    if hashlib.sha256((converter / 'codec.js').read_bytes()).hexdigest() != codec_lock['sha256']:
        raise SystemExit('Wallpaper converter codec lock mismatch')
    target = out / 'tools' / 'screen-wallpaper'
    target.mkdir(parents=True, exist_ok=True)
    for name in ('index.html', 'app.js', 'codec.js'):
        shutil.copyfile(converter / name, target / name)
    (out / '.nojekyll').touch()

    native = native_downloads(args.archive, args.formal)
    directory_paths = []
    from notes_ui import recent_tags
    published_tags = recent_tags(notes_manifest, candidates)
    dates = display_dates()
    if args.formal:
        missing_dates = {r['tag'] for r in (candidates or notes_manifest)['releases']} - dates.keys()
        if missing_dates:
            raise ValueError('Missing release dates: ' + ', '.join(sorted(missing_dates)))
    recent = max(published_tags.values(), key=lambda tag: (dates.get(tag) or '', version_key(tag)))
    recent_date = dates.get(recent)
    for language, source_name, destination, guide_base in (
        ('zh', 'index.html', out / 'index.html', 'guides/'),
        ('en', 'index-en.html', out / 'en/index.html', '../guides/en/'),
    ):
        home = expand_public_links((HERE / source_name).read_text(encoding='utf-8'))
        base = '../' if language == 'en' else './'
        alternate = '../' if language == 'en' else 'en/'
        home = home.replace('<!-- directory-header -->', header(base, language, 'home', directory=True))
        home = home.replace('<!-- directory-cards -->', directory_cards(base, language, 'home'))
        home = home.replace('<!-- directory-footer -->', directory_footer(base, language, alternate))
        for section in ('downloads', 'community', 'docs'):
            target = destination.parent / section / 'index.html'
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(render_directory(section, language), encoding='utf-8')
            directory_paths.append(('en/' if language == 'en' else '') + section + '/')
        release_label = esc(recent)
        if recent_date:
            _, month, day = recent_date.split('-')
            date_label = f'{int(month)} 月 {int(day)} 日' if language == 'zh' else recent_date
            release_label = f'<time datetime="{esc(recent_date)}">{date_label}</time> · {release_label}'
        home = home.replace('<!-- recent-release -->', release_label)
        home = home.replace('<!-- download-index -->', download_links(language))
        for group, title, _ in (EN_GROUPS if language == 'en' else GROUPS):
            if group in DOWNLOAD_MODELS:
                path = ('en/' if language == 'en' else '') + f'downloads/{group}/'
                target = out / path
                target.mkdir(parents=True, exist_ok=True)
                (target / 'index.html').write_text(render_download(group, title, language, native), encoding='utf-8')
                directory_paths.append(path)
        placeholder = '<div class="doc-groups" id="docs-index"></div>'
        if placeholder not in home:
            raise SystemExit(f'site/{source_name}: docs index container not found')
        home = home.replace(placeholder, f'<div class="doc-groups" id="docs-index">{docs_index(language, guide_base)}</div>')
        stock_base = '../guides/' if language == 'en' else guide_base
        home = home.replace('<div id="stock-backup-index"></div>',
                            f'<div id="stock-backup-index">{stock_backups(language, stock_base)}</div>')
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_text(home, encoding='utf-8')

    # Both languages are built together, so missing translations fail publication.
    english_dir = out / 'guides' / 'en'
    english_dir.mkdir(parents=True, exist_ok=True)
    for slug, title, summary, _ in EN_PAGES:
        source = ROOT / 'docs' / 'public' / 'en' / f'{slug}.md'
        if not source.is_file():
            raise SystemExit(f'Missing English guide: {source}')
        (english_dir / f'{slug}.html').write_text(render_guide(slug, title, summary, source, 'en', notes_manifest, candidates), encoding='utf-8')
    (english_dir / 'index.html').write_text(
        '<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">'
        + metadata(EN_INDEX_TITLE, EN_INDEX_DESCRIPTION, 'guides/en/', 'en') + '<link rel="stylesheet" href="../../style.css">'
        '<script src="../../theme.js"></script></head><body>' + header('../../', 'en') +
        '<main class="wrap docs-directory" id="main"><p><a href="../../#docs" lang="zh-CN">简体中文</a> · English</p>'
        '<h1>Guides by device</h1><p>Choose a device for flashing methods, common functions, automation and device features.</p>'
        '<div class="doc-groups">' + docs_index('en', '') + '</div></main>' + footer('en') +
        '<script src="../../site.js"></script></body></html>', encoding='utf-8')
    sources = markdown_sources()
    missing, guides = [], out / 'guides'
    guides.mkdir(exist_ok=True)
    for slug, title, summary, _ in PAGES:
        source = sources[slug]
        if not source.exists():
            missing.append(f'{slug} ({source.relative_to(ROOT)})')
            continue
        (guides / f'{slug}.html').write_text(render_guide(slug, title, summary, source, notes_manifest=notes_manifest, candidates=candidates), encoding='utf-8')
    if missing:
        print('Missing guide sources: ' + ', '.join(missing), file=sys.stderr)

    for alias, target in ALIASES.items():
        slug, separator, query = target.partition('?')
        destination = slug + '.html' + (separator + query if separator else '')
        for language, directory in (('zh-CN', guides), ('en', english_dir)):
            prefix = 'en/' if language == 'en' else ''
            label = 'Open the updated guide' if language == 'en' else '查看更新后的文档'
            (directory / f'{alias}.html').write_text(
                f'<!doctype html><html lang="{language}"><head><meta charset="utf-8">'
                f'<meta http-equiv="refresh" content="0;url={esc(destination)}">'
                f'<link rel="canonical" href="{SITE_URL}guides/{prefix}{slug}.html"><title>{label}</title>'
                f'</head><body><a href="{esc(destination)}">{label}</a></body></html>', encoding='utf-8')

    # Every demo comes from the same pinned frontend release as firmware UI.
    from frontend_release import fetch
    bundle = fetch(ROOT / 'frontend.lock.json')
    if (out / 'demos').exists():
        shutil.rmtree(out / 'demos')
    shutil.copytree(bundle / 'demos', out / 'demos')
    add_navigation(out)
    for language, path in (('zh', 'demos/'), ('en', 'en/demos/')):
        (out / path).mkdir(exist_ok=True)
        (out / path / 'index.html').write_text(render_directory('demos', language))
        directory_paths.append(path)
    from screen_preview import build as build_screen_preview
    build_screen_preview(ROOT,out)
    if not (bundle / 'local/index.html').is_file():
        raise SystemExit('Pinned frontend release has no standalone local console')
    if (out / 'local').exists():
        shutil.rmtree(out / 'local')
    shutil.copytree(bundle / 'local', out / 'local')

    shutil.copytree(ROOT / 'docs' / 'public' / 'assets', guides / 'assets', dirs_exist_ok=True)
    write_discovery(out, directory_paths)
    from user_notes import verify_output
    verify_output(out, formal=args.formal)
    if has_candidates:
        verify_output(out, formal=args.formal, include_candidates=True)
    print(f'Wrote {len(PAGES) - len(missing)} guide pages to {out}')


if __name__ == '__main__':
    main()
