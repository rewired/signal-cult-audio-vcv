"""Collect the compositions and lesson downloads for Drift."""
import base64
import json
from build_manual import write_site_asset


def prepare(config, *, site, project_root):
    root = project_root
    kit = root / 'shared/kit'
    docs = root / 'docs/drift'
    examples = root / 'examples'
    media = docs / 'media'
    def uri(path, mime='image/png'):
        if site:
            return write_site_asset(site, path.read_bytes(), path.stem, path.suffix[1:])
        data = base64.b64encode(path.read_bytes()).decode('ascii')
        return f'data:{mime};base64,{data}'


    def read(path):
        return path.read_text(encoding='utf-8')


    def js(value):
        return json.dumps(value, ensure_ascii=False, separators=(',', ':')).replace('</', '<\\/')


    manifest = json.loads(read(root / 'plugin.json'))
    config['version'] = manifest['internalVersion']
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
        'VESPERIMAGE': uri(media / 'Drift - Black Vespers.png'),
        'ALBUM': js([uri(media / f'Drift - {name}.flac', 'audio/flac') for name in ['Four Scenes', 'Stereo Canon', 'Call and Response', 'Black Vespers']]),
        'RACKS': js([uri(media / f'{slug}.png') for slug in ['four-scenes', 'stereo-canon', 'call-and-response']]),
        'LABPATCH': js(json.loads(read(docs / 'lab-template.vcv'))),
        'PATCHES': js([json.loads(read(examples / f'Drift - {name}.vcv')) for name in ['Four Scenes', 'Stereo Canon', 'Call and Response', 'Black Vespers']]),
    }
    assert manifest['version'] == '2.' + manifest['internalVersion']
    assets['INSTALL'] = read(root / 'docs/install.html')
    return assets
