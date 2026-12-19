"""Build the portable Drift, Plate, and Filter Cult manuals from local Rack captures and shared/kit."""
from pathlib import Path
from html import escape
import argparse, base64, hashlib, json, re, shutil, subprocess, sys, tempfile, zipfile
from urllib.parse import quote

args = argparse.ArgumentParser()
args.add_argument('--site', type=Path, help='Build the online manual here, with separate media')
args.add_argument('--manuals-only', action='store_true', help='Skip release packaging')
args = args.parse_args()
site = args.site
if site:
    site.mkdir(exist_ok=True, parents=True)

root = Path(__file__).resolve().parents[1]
kit = root / 'shared' / 'kit'
docs = root / 'docs' / 'drift'
media = docs / 'media'
examples = root / 'examples'


def uri(path, mime='image/png'):
    if site:
        dest = site / 'assets' / path.name
        dest.parent.mkdir(exist_ok=True)
        shutil.copyfile(path, dest)
        return '../assets/' + quote(path.name)
    data = base64.b64encode(path.read_bytes()).decode('ascii')
    return f'data:{mime};base64,{data}'


def read(path):
    return path.read_text(encoding='utf-8')


def js(value):
    return json.dumps(value, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')


manifest = json.loads(read(root / 'plugin.json'))
song = 'Drift - Blacker Vespers'
tech = 'Drift - Druckkammer'
records = ['Drift - ' + t for t in ['The Architecture of Silence', 'Saints in Static', 'Betonherz']]
assets = {
    'NEWPATCHES': js([json.loads(read(examples / (name + '.vcv'))) for name in records]),
    'NEWAUDIO': js([uri(media / (name + '.flac'), 'audio/flac') for name in records]),
    'RELAYPATCH': js(json.loads(read(examples / 'Drift - Velvet Relay.vcv'))),
    'RELAYAUDIO': uri(media / 'Drift - Velvet Relay.flac', 'audio/flac'),
    'MERCYAUDIO': uri(media / 'Drift - Mercy Circuit.flac', 'audio/flac'),
    'MERCYPATCH': js(json.loads(read(examples / 'Drift - Mercy Circuit.vcv'))),
    'TECHAUDIO': uri(media / f'{tech}.flac', 'audio/flac'),
    'TECHCUT': uri(media / f'{tech} - 16 Bars.flac', 'audio/flac'),
    'TECHIMAGE': uri(media / f'{tech}.svg', 'image/svg+xml'),
    'TECHPATCH': js(json.loads(read(examples / f'{tech}.vcv'))),
    'SONGAUDIO': uri(media / f'{song}.flac', 'audio/flac'),
    'SONGIMAGE': uri(media / f'{song}.svg', 'image/svg+xml'),
    'SONGMIDI': uri(media / f'{song} - Bass.mid', 'audio/midi'),
    'SONGPATCH': js(json.loads(read(examples / f'{song}.vcv'))),
    'VERSION': manifest['internalVersion'],
    'ABI': manifest['version'],
    'PALETTE': uri(kit / 'docs' / 'signal cult.vcvm', 'application/json'),
    'FONT': uri(kit / 'assets/brand/Oxanium-SemiBold.ttf', 'font/ttf'),
    'MARK': uri(kit / 'assets/brand/signal-cult-dark.svg', 'image/svg+xml'),
    'FAVICON': uri(kit / 'assets/brand/signal-cult-favicon-dark.svg', 'image/svg+xml'),
    'OFL': escape(read(kit / 'assets/brand/Oxanium-OFL.txt')),
    'NOTICES': escape('\n\n'.join(read(p) for p in [root / 'NOTICES.md', kit / 'assets/brand/Signal-Cult.txt', root / 'licenses/hash-prospector.txt', root / 'LICENSE'])),
    'IMAGES': js([uri(docs / 'captures' / f'page{i}.png') for i in range(12)]),
    'VESPERIMAGE': uri(media / 'Drift - Black Vespers.png'),
    'ALBUM': js([uri(media / f'Drift - {name}.flac', 'audio/flac') for name in ['Four Scenes', 'Stereo Canon', 'Call and Response', 'Black Vespers']]),
    'RACKS': js([uri(media / f'{slug}.png') for slug in ['four-scenes', 'stereo-canon', 'call-and-response']]),
    'LABPATCH': js(json.loads(read(docs / 'lab-template.vcv'))),
    'PATCHES': js([json.loads(read(examples / f'Drift - {name}.vcv')) for name in ['Four Scenes', 'Stereo Canon', 'Call and Response', 'Black Vespers']]),
    'CONTENT': read(docs / 'content.js'),
    'LAB': read(docs / 'examples.js') + '\n' + read(docs / 'vespers.js') + '\n' + read(docs / 'blacker.js') + '\n' + read(docs / 'druckkammer.js') + '\n' + read(docs / 'mercy.js') + '\n' + read(docs / 'lab.js') + '\n' + read(docs / 'relay.js') + '\n' + read(docs / 'phrase.js') + '\n' + read(docs / 'ensemble.js') + '\n' + read(docs / 'app.js'),
}
assert manifest['version'] == '2.' + manifest['internalVersion']


def with_intro(page):
    return page.replace('@@ENTRY_CSS@@', read(root / 'docs/entry.css')).replace('@@INSTALL@@', read(root / 'docs/install.html'))


html = read(docs / 'guide.in.html').replace('@@HOME@@', '../' if site else 'https://rewired.github.io/signal-cult-audio-vcv/')
html = html.replace('@@PLATE_LINK@@', '../plate/#tour' if site else 'Plate.html#tour')
html = html.replace('@@FILTER_LINK@@', '../filtercult/#tour' if site else 'FilterCult.html#tour')
for key, value in reversed(assets.items()):
    html = html.replace('@@' + key + '@@', value)
html = with_intro(html)
assert not re.search('@@[A-Z_]+@@', html)

if site:
    html = html.replace('preload="metadata"', 'preload="none"')
    (site / 'drift').mkdir(exist_ok=True)
    (site / 'drift/index.html').write_text(html, encoding='utf-8')
    landing = with_intro(read(root / 'docs/index.html'))
    landing = landing.replace('@@VERSION@@', manifest['internalVersion'])
    landing = landing.replace('@@TOKENS_CSS@@', read(kit / 'docs/tokens.css'))
    (site / 'index.html').write_text(landing, encoding='utf-8')
else:
    (root / 'Drift.html').write_text(html, encoding='utf-8')
print(f'Manual · {len(html):,} characters')

# Build Plate via the shared Signal Cult manual template engine.
plate_cmd = [
    sys.executable, '-X', 'utf8',
    str(kit / 'docs/build_manual.py'),
    '--config', str(root / 'docs/plate/manual.json'),
    '--project-root', str(root),
]
if site:
    plate_cmd.extend(['--site', str(site.resolve() / 'plate')])
else:
    plate_cmd.extend(['--offline', str(root / 'Plate.html')])
subprocess.run(plate_cmd, check=True)

# Build Filter Cult under the same Pages deployment. Keep Drift's existing URLs.
cmd = [sys.executable, '-X', 'utf8', str(root / 'docs/filtercult/build.py')]
if site:
    cmd.extend(['--site', str(site.resolve() / 'filtercult')])
del html, assets
subprocess.run(cmd, check=True)


def sha256(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


if not site and not args.manuals_only:
    version = manifest['internalVersion']
    release = root / 'release' / f'v{version}'
    release.mkdir(parents=True, exist_ok=True)
    prefix = f'SignalCultAudio-{version}'
    manuals = {name: f'{prefix}-{name}-Manual.html' for name in ('Drift', 'FilterCult', 'Plate')}
    patches = sorted(examples.rglob('*.vcv'))
    with tempfile.TemporaryDirectory(dir=release) as folder:
        stage = Path(folder)
        archive = stage / f'{prefix}-Patches.zip'
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=2) as z:
            for path in [*patches, examples / 'README.md']:
                z.write(path, path.relative_to(examples))
            for path in [root / 'LICENSE', root / 'NOTICES.md', *sorted((root / 'licenses').glob('*.txt'))]:
                z.write(path, path.relative_to(root))
            z.write(root / 'docs' / 'START HERE.txt', 'START HERE.txt')
            z.write(kit / 'docs' / 'signal cult.vcvm', 'signal cult.vcvm')
            z.write(kit / 'docs' / 'migration.html', 'Signal Cult Migration.html')
            for name in manuals:
                z.write(root / f'{name}.html', f'{name}.html')

        # Standalone downloads use versioned names. Inside the ZIP the links stay relative.
        for name, filename in manuals.items():
            page = (root / f'{name}.html').read_bytes()
            for other, target in manuals.items():
                if other == name:
                    continue
                link = f'href="{other}.html#'.encode()
                if link not in page:
                    raise ValueError(f'Missing offline link to {other} in {name}')
                page = page.replace(link, f'href="{target}#'.encode())
            (stage / filename).write_bytes(page)
        outputs = [archive, *(stage / f for f in manuals.values())]
        files = outputs + list(release.glob('*.vcvplugin'))
        sums = stage / 'SHA256SUMS.txt'
        sums.write_text(''.join(f'{sha256(f)}  {f.name}\n' for f in sorted(files, key=lambda p: p.name)), encoding='ascii')
        for path in [*outputs, sums]:
            path.replace(release / path.name)
    print(f'{len(patches)} example patches · {release / archive.name}')
