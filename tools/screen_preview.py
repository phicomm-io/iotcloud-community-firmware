"""Build the published screen simulator from a checksum-pinned source archive."""
import hashlib
import json
import os
import re
import shutil
import tarfile
import urllib.request
from pathlib import Path


def source_archive(root):
    lock = json.loads((root / 'screen-preview.lock.json').read_text())
    if (lock['repository'] != 'phicomm-io/iotcloud-bry88bba15g-screenmcu'
            or not re.fullmatch('[0-9a-f]{40}', lock['commit'])
            or not re.fullmatch('[0-9a-f]{64}', lock['sha256'])):
        raise ValueError('Invalid screen preview source')
    cache = Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'phicomm/screen-preview'
    cache.mkdir(parents=True, exist_ok=True)
    file = cache / lock['sha256']
    if file.exists() and hashlib.sha256(file.read_bytes()).hexdigest() == lock['sha256']:
        return lock, file
    url = f"https://codeload.github.com/{lock['repository']}/tar.gz/{lock['commit']}"
    with urllib.request.urlopen(url, timeout=90) as response:
        data = response.read(16000000)
    if hashlib.sha256(data).hexdigest() != lock['sha256']:
        raise ValueError('Screen preview archive digest mismatch')
    file.write_bytes(data)
    return lock, file


def build(root, output):
    lock, source = source_archive(root)
    assets = root / 'site/screen'
    if hashlib.sha256((assets / 'screen.wasm').read_bytes()).hexdigest() != lock['wasm_sha256']:
        raise ValueError('Rebuild the LVGL demo with tools/screen_wasm/build.sh')
    out = Path(output) / 'dakin_lvgl'
    shutil.copytree(assets, out, dirs_exist_ok=True)
    prefix = 'iotcloud-bry88bba15g-screenmcu-' + lock['commit'] + '/'
    with tarfile.open(source, 'r:gz') as archive:
        for member in archive:
            if not member.isfile() or not member.name.startswith(prefix):
                continue
            path = Path(member.name[len(prefix):])
            if path.is_absolute() or '..' in path.parts:
                raise ValueError('Invalid screen asset path')
            if path.parts[:2] == ('simulator', 'ui-preview'):
                path = path.relative_to('simulator/ui-preview')
                if path.suffix not in ('.html', '.js', '.css', '.svg', '.json'):
                    raise ValueError('Unexpected preview asset')
                if path.name == 'index.html':
                    path = Path('editor.html')
            elif path != Path('resources/zh32.iotfnt') and path.name != 'LICENSE' and path.parts[0] != 'licenses':
                continue
            target = out / path
            target.parent.mkdir(parents=True, exist_ok=True)
            data = archive.extractfile(member).read()
            if path.parts[0] == 'licenses':
                data = b'\n'.join(line.rstrip() for line in data.rstrip().splitlines()) + b'\n'
            target.write_bytes(data)
    editor = out / 'editor.html'
    editor.write_text(editor.read_text().replace('<header class="app-header">',
        '<header class="app-header"><a href="./">← 返回屏幕演示</a>'))
    page = out / 'index.html'
    page.write_text(page.read_text().replace('SCREEN_SOURCE',
        f"https://github.com/{lock['repository']}/tree/{lock['commit']}/src/ui.c"))
    (out / 'source.json').write_text(json.dumps(lock, indent=2) + '\n')
