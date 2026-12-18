"""Exchange one four-bar block of written Drift steps with a Standard MIDI File.

Install mido and zstandard (see requirements-midi.txt). The destination must be
new. Import writes plain Rack JSON. Export renders stored steps, not live DSP.
"""
import argparse
import io
import json
import tarfile
from pathlib import Path
import mido
import zstandard as zstd

def read_patch(path):
    raw = path.read_bytes()
    if raw.startswith(b'\x28\xb5\x2f\xfd'):
        with zstd.ZstdDecompressor().stream_reader(io.BytesIO(raw)) as stream:
            with tarfile.open(fileobj=stream, mode='r|') as archive:
                for entry in archive:
                    if entry.name in ('patch.json', './patch.json') and entry.isfile():
                        return json.load(archive.extractfile(entry))
        raise ValueError('Missing patch.json')
    return json.loads(raw)

def export_midi(module, path):
    file = mido.MidiFile(type=1, ticks_per_beat=480)
    params = {p['id']: round(p['value']) for p in module['params']}
    notes = 0
    for i, cells in enumerate(module['data']['steps']):
        track = file.add_track('Drift '+str(i+1))
        if not i:
            track.append(mido.MetaMessage('set_tempo', tempo=mido.bpm2tempo(params.get(5,120))))
        cursor = 0
        for j, word in enumerate(cells[:params.get(25+28*i,16)]):
            if word & 255 < 2:
                continue
            pitch = min(127,max(0,60+params.get(6,0)+(word & 255)-128))
            level = (word >> 12) & 127 or 80
            velocity = min(127,max(1,round(level*1.27)))
            track.append(mido.Message('note_on',channel=i,note=pitch,velocity=velocity,time=j*120-cursor))
            track.append(mido.Message('note_off',channel=i,note=pitch,velocity=0,time=108))
            cursor = j*120+108
            notes += 1
        track.append(mido.MetaMessage('end_of_track',time=len(cells[:params.get(25+28*i,16)])*120-cursor))
    if not notes:
        raise ValueError('Capture or pin notes before export')
    with path.open('xb') as f:
        file.save(file=f)
    print(notes, 'notes exported to', len(file.tracks), 'tracks')

def import_midi(source, module, start):
    midi = mido.MidiFile(source)
    if midi.ticks_per_beat<=0 or midi.type==2:
        raise ValueError('Use a type 0 or 1 file with musical ticks')
    if start < 1:
        raise ValueError('Bar numbers begin at 1')
    tempo = 120
    for event in mido.merge_tracks(midi.tracks):
        if event.type == 'set_tempo':
            tempo = min(300,max(20,round(mido.tempo2bpm(event.tempo))))
            break
    native = midi.type == 1 and len(midi.tracks) == 8 and all(
        track.name == f'Drift {i+1}' for i, track in enumerate(midi.tracks))
    lanes = {}
    for ti, track in enumerate(midi.tracks):
        tick = 0
        for message in track:
            tick += message.time
            if message.type!='note_on' or not message.velocity:
                continue
            step = round(tick*4/midi.ticks_per_beat)-16*(start-1)
            if 0<=step<64:
                key = ti if midi.type==1 else message.channel
                lanes.setdefault(key,{}).setdefault(step,message)
    if not lanes:
        raise ValueError('No notes in this four-bar window')
    data = module['data']
    params = {p['id']:p['value'] for p in module['params']}
    params.update({5:tempo,6:0,7:12,308:0,341:0})
    for i,lane in enumerate(sorted(lanes)[:8]):
        if native:
            i = lane
        cells = [1]*64
        for j,event in lanes[lane].items():
            cells[j] = 128+event.note-60 | (max(1,round(event.velocity/1.27))<<12)
        data['steps'][i] = cells+[0]*64+[-1]*8
        params.update({25+28*i:64,26+28*i:20,27+28*i:0,334+i:0})
    module['params'] = [dict(id=k,value=v) for k,v in sorted(params.items())]
    print(min(8,len(lanes)), 'lanes imported')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--bar',type=int,default=1)
    parser.add_argument('--instance',type=int,default=1)
    args = parser.parse_args()
    if args.source.suffix.lower() in ('.mid','.midi'):
        patch = read_patch(Path(__file__).resolve().parents[1]/'docs/drift/lab-template.vcv')
        module = next(m for m in patch['modules'] if m['model']=='Drift')
        module['data'] = {'steps':[[1]*64+[0]*64+[-1]*8 for _ in range(8)],'scenes':[[] for _ in range(8)]}
        module['params'] = [{'id':0,'value':1}]
        import_midi(args.source,module,args.bar)
        with args.destination.open('x',encoding='utf8') as out:
            json.dump(patch,out,indent=2)
    else:
        modules = [m for m in read_patch(args.source)['modules'] if m['model']=='Drift']
        if not 1<=args.instance<=len(modules):
            raise ValueError('No such Drift instance')
        export_midi(modules[args.instance-1],args.destination)
