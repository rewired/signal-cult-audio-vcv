"""Render the model browser data and listening examples from the DSP."""
import base64
import io
import json
import os
from pathlib import Path
import subprocess
import wave
from build_manual import write_site_asset


def prepare(config, *, site, project_root):
    config['version'] = json.loads((project_root / 'plugin.json').read_bytes())['internalVersion']
    cwd = Path.cwd()
    try:
        if site:
            (site / 'assets').mkdir(parents=True, exist_ok=True)
        os.chdir(project_root)
        return render(site)
    finally:
        os.chdir(cwd)


def render(site):
    def read(name):
        return Path(name).read_text(encoding='utf-8-sig')


    def uri(data, mime, filename):
        if site:
            path = Path(filename)
            return write_site_asset(site, data, path.stem, path.suffix[1:])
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

    assets = {
        'INSTALL': read('docs/install.html'),
        'PALETTE': uri(Path('shared/kit/docs/signal cult.vcvm').read_bytes(), 'application/json', 'signal cult.vcvm'),
        'DATA': json.dumps(rows),
        'CURVES': json.dumps(curves),
        'CLIPS': json.dumps(clips),
    }
    for key, path, mime in [
        ('audio', 'docs/filtercult/media/Chord.wav', 'audio/wav'),
        *((p.stem, p, 'image/png') for p in Path('docs/filtercult/media').glob('*.png')),
        *((p, 'examples/filtercult/' + p + '.vcv', 'application/json') for p in ('Chord', 'FilterCult')),
    ]:
        assets[key] = uri(Path(path).read_bytes(), mime, Path(path).name)
    return assets
