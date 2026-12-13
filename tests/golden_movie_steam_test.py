#!/usr/bin/env python3
"""Steam USM qualification; assets and captures never leave the owner's PC."""
import array
import collections
import hashlib
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools/golden_mode'))
import census_scripts
import formats


def main(command):
    install=os.environ.get('P4PC_GOLDEN_STEAM')
    manifest=os.environ.get('P4PC_GOLDEN_INVENTORY')
    output=os.environ.get('P4PC_GOLDEN_MOVIE_OUT')
    if not all((install,manifest,output)):
        print('SKIP: local Steam inventory/movie output not configured')
        return 77
    if os.name!='nt':
        raise RuntimeError('Owner-PC only: never transfer USM files or captures to build hosts')
    install=Path(install).resolve(); output=Path(output).resolve()
    if output.is_relative_to(ROOT) or output.is_relative_to(install):
        raise RuntimeError('Movie evidence must be outside source and install')
    census_scripts.verify_steam(install)
    output.mkdir(parents=True,exist_ok=True)
    rows=[json.loads(line) for line in Path(manifest).open(encoding='utf8')]
    rows=[r for r in rows if r['path'].lower().endswith('.usm')]
    counts=collections.Counter(); results=[]; errors=[]
    env=dict(os.environ,P4PC_CONFIG='none',P4PC_MODE='golden',P4PC_INPUT='script')
    with (install/'data_movie.cpk').open('rb') as archive, tempfile.TemporaryDirectory(prefix='raw-usm-',dir=output) as temporary:
        entries={name:(offset,stored,expanded) for name,offset,stored,expanded in formats.cpk_entries(formats.file_reader(archive))}
        raw=Path(temporary)/'input.usm'
        def extract(row):
            name=row['path'].split('::')[1]
            offset,stored,expanded=entries[name]
            archive.seek(offset); data=archive.read(stored)
            if len(data)!=stored: raise ValueError('Truncated source')
            if stored!=expanded: data=formats.crilayla(data)
            if hashlib.sha256(data).hexdigest()!=row['sha256']: raise ValueError('Inventory hash mismatch')
            raw.write_bytes(data)
            return len(data)
        for row in rows:
            size=extract(row)
            run=subprocess.run(command+['--audit',str(raw)],env=env,text=True,capture_output=True,check=False)
            if run.returncode:
                errors.append({'path':row['path'],'exit':run.returncode,'stderr':run.stderr})
                continue
            audit=json.loads(run.stdout)
            info=audit['info']
            counts['hca_headers']+=audit['hca_headers']
            counts['nonzero_cipher']+=audit['nonzero_cipher']
            counts['movies']+=1; counts['bytes']+=size; counts['chunks']+=info['chunks']
            counts['video_frames']+=info['video_packets']; counts['audio_tracks']+=len(info['audio'])
            for audio in info['audio']:
                counts['audio_packets_'+str(audio['channel'])]+=audio['packets']
                if audio['codec']!=4 or audio['rate']!=48000 or audio['channels']!=2: raise AssertionError(audio)
            results.append({'path':row['path'],'sha256':row['sha256'],'info':info})
        receipt={'inventory_sha256':hashlib.sha256(Path(manifest).read_bytes()).hexdigest(),
                 'source_build':10836033,'counts':dict(counts),'objects':results,'errors':errors}
        (output/'movie-receipt.json').write_text(json.dumps(receipt,indent=2))
        expected=dict(movies=38,bytes=1326857216,video_frames=116536,audio_tracks=76,
                      audio_packets_0=182466,audio_packets_1=182280,hca_headers=76,nonzero_cipher=0)
        for key,value in expected.items():
            if counts[key]!=value: raise AssertionError((key,counts[key],value,errors[:3]))
        if errors: raise AssertionError(errors)
        row=next(r for r in rows if r['path'].endswith('/P4CT001.usm'))
        extract(row)
        prefix=output/'P4CT001'
        run=subprocess.run(command+['--decode',str(raw),str(prefix),'0'],env=env,text=True,capture_output=True,check=False)
        (output/'decode.log').write_text(run.stdout+'\n'+run.stderr)
        if run.returncode: raise RuntimeError('Native movie decode failed: '+str(run.returncode)+' '+run.stdout+' '+run.stderr)
        lines=[json.loads(line) for line in run.stdout.splitlines()]
        info,video,audio=lines
        if video['decoded_frames']!=info['frames']: raise AssertionError(video)
        meta=info['audio'][0]
        with wave.open(str(prefix)+'.wav') as wav:
            assert wav.getnframes()==meta['samples'] and wav.getframerate()==meta['rate']
            assert wav.getnchannels()==meta['channels'] and wav.getsampwidth()==2
            pcm=array.array('h',wav.readframes(wav.getnframes()))
        rms=math.sqrt(sum(float(x)*x for x in pcm)/len(pcm))
        if abs(rms-audio['rms'])>0.001 or rms<=1 or abs(audio['duration']-meta['samples']/meta['rate'])>1e-8:
            raise AssertionError((rms,audio,meta))
        outputs=[]
        for path in sorted(output.glob('P4CT001-*png'))+[Path(str(prefix)+'.wav')]:
            outputs.append({'file':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'size':path.stat().st_size})
        if len(outputs)!=4: raise AssertionError(outputs)
        receipt['witness']={'source':row['path'],'source_sha256':row['sha256'],'video':video,'audio':audio,'outputs':outputs}
        (output/'movie-receipt.json').write_text(json.dumps(receipt,indent=2))
        print(json.dumps({'counts':dict(counts),'video':video,'audio':audio}),flush=True)
    return 0


if __name__=='__main__':
    raise SystemExit(main(sys.argv[1:]))
