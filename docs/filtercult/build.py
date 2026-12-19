from pathlib import Path
import argparse
import base64, json, io, wave, subprocess, html, os

os.chdir(Path(__file__).resolve().parents[2])
parser = argparse.ArgumentParser()
parser.add_argument('--site', type=Path)
site = parser.parse_args().site
if site:
    (site / 'assets').mkdir(parents=True, exist_ok=True)


def read(name):
    return Path(name).read_text(encoding='utf-8-sig')


def uri(data, mime, filename):
    if site:
        (site / 'assets' / filename).write_bytes(data)
        return 'assets/' + filename
    return 'data:' + mime + ';base64,' + base64.b64encode(data).decode()


def fragment(path, start, end):
    src = read(path)
    return src[src.index(start):src.index(end, src.index(start))]


Path('build').mkdir(exist_ok=True)
Path('build/catalogue.inc').write_text(
    fragment('src/filtercult/plugin.cpp', 'std::string narrow', 'struct ExtraQuantity')
    + fragment('src/filtercult/browser.hpp', 'struct Family', 'void selectFilter'),
    encoding='utf8',
)
subprocess.run(['g++', '-std=gnu++20', '-O2', 'docs/filtercult/render.cpp', '-o', 'build/examples.exe'], check=True)
subprocess.run(['./build/examples.exe'], check=True)
rows = [line.split('\t') for line in read('build/labels.tsv').splitlines()]
assert sorted(int(row[0]) for row in rows) == list(range(71))
curves = [list(map(int, line.split())) for line in read('build/curves.txt').splitlines()]
assert len(curves) == len(rows) and all(len(c) == 411 for c in curves)
clips = []
with open('build/clips.pcm', 'rb') as f:
    for _ in range(len(rows) + 1):
        pcm = f.read(76800 * 2)
        assert len(pcm) == 153600
        data = io.BytesIO()
        with wave.open(data, 'wb') as wav:
            wav.setparams((1, 2, 48000, 0, 'NONE', ''))
            wav.writeframes(pcm)
        clips.append(uri(data.getvalue(), 'audio/wav', f'clip-{len(clips):02}.wav'))

page = read('docs/filtercult/guide.in.html')
page = page.replace('@@ENTRY_CSS@@', read('docs/entry.css')).replace('@@INSTALL@@', read('docs/install.html'))
assets = {
    'PLATE_LINK': '../plate/#tour' if site else 'Plate.html#tour',
    'PALETTE': uri(Path('shared/kit/docs/signal cult.vcvm').read_bytes(), 'application/json', 'signal cult.vcvm'),
    'HOME': '../' if site else 'https://rewired.github.io/signal-cult-audio-vcv/',
    'DRIFT_LINK': '../drift/#all' if site else 'Drift.html#all',
    'CSS': read('docs/filtercult/drift.css') + read('docs/filtercult/guide.css'),
    'JS': read('docs/filtercult/guide.js'),
    'VERSION': json.loads(read('plugin.json'))['internalVersion'],
    'DATA': json.dumps(rows),
    'NOTICES': ''.join(
        '<details><summary>' + p.name + '</summary><pre>' + html.escape(read(p)) + '</pre></details>'
        for p in [Path('LICENSE'), *sorted(Path('licenses').glob('*.txt'))]
    ),
    'CURVES': json.dumps(curves),
    'CLIPS': json.dumps(clips),
}
for key, path, mime in [
    ('FONT', 'shared/kit/assets/brand/Oxanium-SemiBold.ttf', 'font/ttf'),
    ('LOGO', 'shared/kit/assets/brand/signal-cult-dark.svg', 'image/svg+xml'),
    ('FAVICON', 'shared/kit/assets/brand/signal-cult-favicon-dark.svg', 'image/svg+xml'),
    ('audio', 'docs/filtercult/media/Chord.wav', 'audio/wav'),
    *((p.stem, p, 'image/png') for p in Path('docs/filtercult/media').glob('*.png')),
    *((p, 'examples/filtercult/' + p + '.vcv', 'application/json') for p in ('Chord', 'FilterCult')),
]:
    assets[key] = uri(Path(path).read_bytes(), mime, Path(path).name)
for key, value in assets.items():
    page = page.replace('@@' + key + '@@', value)
assert '@@' not in page
(site / 'index.html' if site else Path('FilterCult.html')).write_text(page, encoding='utf-8')
