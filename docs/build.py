"""Build the portable Drift field guide from local Rack captures and example patches."""
from pathlib import Path
from html import escape
import argparse, base64, json, re, shutil
from urllib.parse import quote
args=argparse.ArgumentParser()
args.add_argument('--site',type=Path,help='Build the online manual here, with separate media')
site=args.parse_args().site
if site:
    site.mkdir(exist_ok=True,parents=True)
root=Path(__file__).resolve().parents[1]
docs=root/'docs'/'drift'
media=docs/'media'
examples=root/'examples'
def uri(path, mime='image/png'):
    if site:
        dest=site/'assets'/path.name
        dest.parent.mkdir(exist_ok=True)
        shutil.copyfile(path,dest)
        return '../assets/'+quote(path.name)
    data=base64.b64encode(path.read_bytes()).decode('ascii')
    return f'data:{mime};base64,{data}'
def read(path):
    return path.read_text(encoding='utf-8')
def js(value):
    return json.dumps(value,ensure_ascii=False,separators=(',',':')).replace('</','<\\/')
manifest=json.loads(read(root/'plugin.json'))
song='Drift - Blacker Vespers'
tech='Drift - Druckkammer'
records=['Drift - '+t for t in ['The Architecture of Silence','Saints in Static','Betonherz']]
assets={
    'NEWPATCHES':js([json.loads(read(examples/(name+'.vcv'))) for name in records]),
    'NEWAUDIO':js([uri(media/(name+'.flac'),'audio/flac') for name in records]),
    'RELAYPATCH':js(json.loads(read(examples/'Drift - Velvet Relay.vcv'))),
    'RELAYAUDIO':uri(media/'Drift - Velvet Relay.flac','audio/flac'),
    'MERCYAUDIO':uri(media/'Drift - Mercy Circuit.flac','audio/flac'),
    'MERCYPATCH':js(json.loads(read(examples/'Drift - Mercy Circuit.vcv'))),
    'TECHAUDIO':uri(media/f'{tech}.flac','audio/flac'),
    'TECHCUT':uri(media/f'{tech} - 16 Bars.flac','audio/flac'),
    'TECHIMAGE':uri(media/f'{tech}.svg','image/svg+xml'),
    'TECHPATCH':js(json.loads(read(examples/f'{tech}.vcv'))),
    'SONGAUDIO':uri(media/f'{song}.flac','audio/flac'),
    'SONGIMAGE':uri(media/f'{song}.svg','image/svg+xml'),
    'SONGMIDI':uri(media/f'{song} - Bass.mid','audio/midi'),
    'SONGPATCH':js(json.loads(read(examples/f'{song}.vcv'))),
    'VERSION':manifest['internalVersion'],
    'ABI':manifest['version'],
    'PALETTE':uri(root/'docs'/'signal cult.vcvm','application/json'),
    'FONT':uri(root/'res/brand/Oxanium-SemiBold.ttf','font/ttf'),
    'MARK':uri(root/'res/brand/signal-cult-dark.svg','image/svg+xml'),
    'OFL':escape(read(root/'licenses/Oxanium-OFL.txt')),
    'NOTICES':escape('\n\n'.join(read(root/f) for f in ['NOTICES.md','licenses/Signal-Cult.txt','licenses/hash-prospector.txt','LICENSE'])),
    'IMAGES':js([uri(docs/'captures'/f'page{i}.png') for i in range(12)]),
    'VESPERIMAGE':uri(media/'Drift - Black Vespers.png'),
    'ALBUM':js([uri(media/f'Drift - {name}.flac','audio/flac') for name in ['Four Scenes','Stereo Canon','Call and Response','Black Vespers']]),
    'RACKS':js([uri(media/f'{slug}.png') for slug in ['four-scenes','stereo-canon','call-and-response']]),
    'LABPATCH':js(json.loads(read(docs/'lab-template.vcv'))),
    'PATCHES':js([json.loads(read(examples/f'Drift - {name}.vcv')) for name in ['Four Scenes','Stereo Canon','Call and Response','Black Vespers']]),
    'CONTENT':read(docs/'content.js'),'LAB':read(docs/'examples.js')+'\n'+read(docs/'vespers.js')+'\n'+read(docs/'blacker.js')+'\n'+read(docs/'druckkammer.js')+'\n'+read(docs/'mercy.js')+'\n'+read(docs/'lab.js')+'\n'+read(docs/'relay.js')+'\n'+read(docs/'phrase.js')+'\n'+read(docs/'ensemble.js')+'\n'+read(docs/'app.js')
}
assert manifest['version']=='2.'+manifest['internalVersion']
html=read(docs/'guide.in.html').replace('@@HOME@@', '../' if site else 'https://rewired.github.io/signal-cult-audio-vcv/')
html=html.replace('@@FILTER_LINK@@','../filtercult/#tour' if site else 'FilterCult.html#tour')
for key,value in reversed(assets.items()):
    html=html.replace('@@'+key+'@@',value)
assert not re.search('@@[A-Z]+@@',html)
if site:
    html=html.replace('preload="metadata"','preload="none"')
    (site/'drift').mkdir(exist_ok=True)
    (site/'drift/index.html').write_text(html,encoding='utf-8')
    landing=read(root/'docs/index.html').replace('@@VERSION@@',manifest['internalVersion'])
    (site/'index.html').write_text(landing,encoding='utf-8')
else:
    (root/'Drift.html').write_text(html,encoding='utf-8')
print(f'Manual · {len(html):,} characters')

# Build both manuals under one Pages deployment. Keep Drift's existing URLs.
import subprocess, sys
cmd=[sys.executable,'-X','utf8',str(root/'docs/filtercult/build.py')]
if site:
    cmd.extend(['--site',str(site.resolve()/'filtercult')])
subprocess.run(cmd,check=True)
