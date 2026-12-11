#!/usr/bin/env python3
"""Package the universal ESP32 image; factory images are flashed at address 0."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

project = Path(__file__).resolve().parent
root = project.parent
sys.path.insert(0, str(root / 'tools/release'))
from products import asset_stem
variant = os.environ.get('PHICOMM_FIRMWARE_VARIANT', 'full')
if variant not in ('full', 'hub', 'g3', 'mi-home', 'g3-mi-home'):
    raise ValueError(f'Unsupported DAIKIN variant: {variant}')
g3 = variant in ('g3', 'g3-mi-home')
mi_home = variant in ('mi-home', 'g3-mi-home')
model = 'bry88bba15g' if g3 else 'daikin'
variant = 'hub' if variant == 'hub' else 'full'
stem = asset_stem(model, variant)
build_name = 'daikin-g3' if g3 else 'daikin-hub' if variant == 'hub' else 'daikin'
if mi_home:
    stem += '-mi-home'
    build_name += '-mi-home'
out = root / 'build' / (build_name + '-release')
out.mkdir(parents=True, exist_ok=True)
for pattern in ('daikin-*.bin', 'phicomm_daikin*.bin', stem + '*.bin'):
    for stale in out.glob(pattern): stale.unlink()
core = Path(os.environ.get('PLATFORMIO_CORE_DIR', Path.home() / '.platformio'))
tool = core / 'packages/tool-esptoolpy/esptool.py'
framework = core / 'packages/framework-arduinoespressif32'
manifest = {'hardware_model':'BRY88BBA15G' if g3 else 'BRY88AX151K','flash_size':8388608 if g3 else 4194304,'factory_offset':0,'firmware_variant':variant,'variants':{}}
for sensor_variant in ('auto',):
    name = 'bry88bba15g' if g3 else 'bry88ab-hub' if variant == 'hub' else 'bry88ab'
    if mi_home:
        name += '-mi-home'
    build_dir = project / os.environ.get('PLATFORMIO_BUILD_DIR', '.pio/build')
    build = build_dir / name
    app = (build / 'firmware.bin').read_bytes()
    target = (b'BRY88BBA15G' if g3 else b'BRY88AB151K').ljust(32,b'\0')
    if (len(app) < 352 or app[0] != 0xe9 or
            struct.unpack_from('<I', app, 32)[0] != 0xabcd5432 or app[288:320] != target):
        raise RuntimeError('Missing or misplaced OTA model descriptor: ' + name)
    identities = {('PHICOMM-DAIKIN-1:' + v).encode().ljust(32,b'\0'):v for v in ('full','hub')}
    image_variant = identities.get(app[320:352])
    if image_variant != variant:
        raise RuntimeError('OTA firmware variant identity does not match package target: ' + name)
    application = out / (stem + '.ota.bin')
    shutil.copyfile(build / 'firmware.bin', application)
    factory = out / (stem + '.all.bin')
    subprocess.run([sys.executable,str(tool),'--chip','esp32','merge_bin',
        '--flash_mode','dio','--flash_freq','40m','--flash_size','8MB' if g3 else '4MB','-o',str(factory),
        '0x1000',str(build/'bootloader.bin'),'0x8000',str(build/'partitions.bin'),
        '0xe000',str(framework/'tools/partitions/boot_app0.bin'),
        '0x10000',str(application)],check=True)
    manifest['variants'][sensor_variant] = {'version':json.loads((project/'generated'/name/(name+'-version.json')).read_text()),
        'application':application.name,'factory':factory.name,'target':target.rstrip(b'\0').decode(),
        'firmware_variant':image_variant}
manifest['frontend'] = json.loads((project/'generated'/name/'frontend.json').read_text())
if manifest['frontend'].get('mi_home_ble', False) != mi_home:
    raise RuntimeError('Mi Home build provenance does not match package target')
manifest['mi_home_ble'] = mi_home
if mi_home:
    manifest['mi_home_sources'] = {
        'protocol': 'https://github.com/haohaozi328-arch/miot-ble-sdk',
        'references': [
            'https://github.com/MYHealer/daikin-t3pro',
            'https://github.com/Van64-A/airm_daikin_ss006',
            'https://github.com/louliangsheng/daikin-air-sensor',
        ],
    }
    sources = [manifest['mi_home_sources']['protocol'], *manifest['mi_home_sources']['references']]
    source_links = ', '.join(f"[{url.rsplit('/', 1)[-1]}]({url})" for url in sources)
    (out / 'README.md').write_text(
        f"# {manifest['hardware_model']} 米家蓝牙\n\n"
        f"[OTA 固件]({application.name}) · [全量镜像]({factory.name}) · [SHA-256](SHA256SUMS)\n\n"
        "刷入后，在 WebUI 的「连接服务」开启「米家蓝牙」。\n\n"
        "[开源组件使用说明](https://phicomm-io.github.io/guides/open-source-components.html)\n\n"
        f"协议与参考项目分别适用各自许可证。{source_links}\n",
        encoding='utf-8',
    )
manifest['reference_commit'] = '9519f2916563a4f2d1718b2f0db825169192af82'
(out/'manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
files = sorted([*out.glob(stem + '*.bin'),out/'manifest.json'])
(out/'SHA256SUMS').write_text(''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in files))
print(out)
