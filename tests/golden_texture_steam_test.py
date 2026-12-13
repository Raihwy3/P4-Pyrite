#!/usr/bin/env python3
"""Local Steam-only decode witness. Never commits or exports game pixels."""
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools' / 'golden_mode'))
import inventory
import census_scripts


def decoded(path):
    data = path.read_bytes()
    count, = struct.unpack_from('<I', data)
    cursor = 4
    result = []
    for _ in range(count):
        index, w, h = struct.unpack_from('<iII', data, cursor)
        cursor += 12
        n = w*h*4
        if not w or not h or n > len(data)-cursor:
            raise ValueError('invalid decoder output')
        result.append((index, w, h, data[cursor:cursor+n]))
        cursor += n
    if cursor != len(data):
        raise ValueError('trailing decoder output')
    return result

def selector_vectors(command):
    with tempfile.TemporaryDirectory(prefix='golden-item-indices-') as directory:
        directory=Path(directory)
        source,target=directory/'flags.bin',directory/'indices.bin'
        for flags,expected in [([],[]),([0,0x81,0x10000000,0x20000000,0xffffffff],[-1,0x33,0x41,-1,0x33])]:
            source.write_bytes(struct.pack('<I',len(flags))+b''.join(struct.pack('<I',value) for value in flags))
            subprocess.run(command+[source.name,target.name,'item-flags'],cwd=directory,check=True)
            observed=target.read_bytes()
            if observed!=struct.pack('<I',len(expected))+b''.join(struct.pack('<i',value) for value in expected):
                raise AssertionError('native item flag protocol/priority')
        for malformed in [b'',struct.pack('<I',1),struct.pack('<II',0,0),struct.pack('<I',0xffffffff)]:
            source.write_bytes(malformed)
            result=subprocess.run(command+[source.name,target.name,'item-flags'],cwd=directory)
            if result.returncode==0:
                raise AssertionError('malformed native item flags accepted')
    print('Native item selector protocol: no-draw, priority, 22nd mask and malformed frames passed')


def main():
    end=sys.argv.index('--driver-end')
    command=sys.argv[1:end]
    if '--synthetic' in sys.argv[end+1:]:
        selector_vectors(command)
        return 0
    install, inv, out = (os.environ.get(k) for k in
                        ('P4PC_GOLDEN_STEAM', 'P4PC_GOLDEN_INVENTORY', 'P4PC_GOLDEN_TEXTURE_OUT'))
    if not all((install, inv, out)):
        print('local Steam texture qualification inputs not configured; skipping')
        return 77
    from PIL import Image, ImageDraw
    root = census_scripts.verify_steam(install)
    output = inventory.check_output(out, root)
    output.mkdir(parents=True, exist_ok=True)
    rows = [json.loads(x) for x in Path(inv).open(encoding='utf-8')]
    variants = output / 'texture-variants.json'
    samples = {}
    if variants.exists():
        for variant, example in json.loads(variants.read_text(encoding='utf-8'))['examples'].items():
            if not variant.startswith('spr/'):
                samples[example['path']] = None
    else:
        for kind in ('dds', 'tmx', 'png'):
            choices = [r for r in rows if r.get('signature') == kind]
            for row in sorted(choices, key=lambda r: r['size'])[:2]:
                samples[row['path']] = None
        for row in rows:
            if row['path'].lower().endswith('.tga'):
                samples[row['path']] = None
    atlas = 'data_e.cpk::init_free.bin::init/camp.arc::c_main01x2.spr'
    selectors = [0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3b,0x3d,0x3f,0x40,0x3e,
                 0x50,0x51,0x53,0x4f,0x52,0x54,0x4d,0x3c,0x4c,0x41,
                 *range(0x55,0x6d),0x251,0x252,0x253]
    samples[atlas] = selectors
    by_path = {r['path']: r for r in rows}
    cards, records = [], []
    with tempfile.TemporaryDirectory(dir=output, prefix='decode-') as tmp:
        tmp = Path(tmp)
        for chain, indices in samples.items():
            row = by_path[chain]
            data = inventory.read_object(root, chain)
            digest = hashlib.sha256(data).hexdigest()
            if digest != row['sha256']:
                raise ValueError('Steam member hash mismatch: ' + chain)
            source, target = tmp/'member.bin', tmp/'decoded.rgba'
            source.write_bytes(data)
            args = command + [str(source), str(target)]
            if row.get('signature') == 'spr' and indices is None:
                args += ['0']
            elif indices is not None:
                args += [hex(i) for i in indices]
            subprocess.run(args, check=True)
            images = decoded(target)
            for index, w, h, rgba in images:
                # A second complete decode must hash identically; member identity
                # is independently pinned to the census above.
                records.append({'path': chain, 'source_sha256': digest, 'index': index,
                                'width': w, 'height': h, 'rgba_sha256': hashlib.sha256(rgba).hexdigest()})
                im = Image.frombytes('RGBA', (w, h), rgba)
                im.thumbnail((160, 128), Image.Resampling.NEAREST)
                cards.append((chain.rsplit('::',1)[-1].rsplit('/',1)[-1]+':'+hex(index), im))
            first = hashlib.sha256(target.read_bytes()).hexdigest()
            subprocess.run(args, check=True)
            if hashlib.sha256(target.read_bytes()).hexdigest() != first:
                raise ValueError('non-deterministic native decode')
        # M7d's converter preserves the native 68-byte rows through +0x24,
        # including flags at +4 (golden_mode_steam_test.c). Check every real
        # row, not just one synthetic example of each of the 22 masks.
        item_chain='data_e.cpk::init_free.bin::init/itemtbl.bin'
        item_data=inventory.read_object(root,item_chain)
        item_digest=hashlib.sha256(item_data).hexdigest()
        if item_digest!=by_path[item_chain]['sha256']:
            raise ValueError('Steam item-table hash mismatch')
        count,=struct.unpack_from('<I',item_data)
        if count!=2560 or len(item_data)<16+count*68:
            raise ValueError('Steam item-table row layout')
        source,target=tmp/'item-flags.bin',tmp/'item-sprites.bin'
        source.write_bytes(struct.pack('<I',count)+b''.join(item_data[20+id*68:24+id*68] for id in range(count)))
        subprocess.run(command+[str(source),str(target),'item-flags'],check=True)
        selected=target.read_bytes()
        if len(selected)!=4+count*4 or struct.unpack_from('<I',selected)[0]!=count:
            raise ValueError('native item selector output framing')
        indices=struct.unpack_from('<'+'i'*count,selected,4)
        admitted={record['index'] for record in records if record['path']==atlas}
        by_sprite={}
        for id,index in enumerate(indices):
            if index!=-1 and (index not in selectors[:22] or index not in admitted):
                raise ValueError('item has no admitted native atlas crop: '+str(id))
            by_sprite.setdefault(str(index),[]).append(id)
        item_icons={'path':item_chain,'source_sha256':item_digest,'rows':count,
                    'expanded_rows':count-1536,'draw_rows':sum(index!=-1 for index in indices),
                    'expanded_draw_rows':sum(index!=-1 for index in indices[1536:]),
                    'by_sprite':by_sprite}
    cols, cw, ch = 6, 180, 160
    sheet = Image.new('RGB', (cols*cw, ((len(cards)+cols-1)//cols)*ch), '#505050')
    draw = ImageDraw.Draw(sheet)
    for i, (title, im) in enumerate(cards):
        x, y = (i%cols)*cw, (i//cols)*ch
        for yy in range(0,128,16):
            for xx in range(0,160,16):
                draw.rectangle((x+xx,y+yy,x+xx+15,y+yy+15),fill='#999999' if (xx+yy)%32 else '#dddddd')
        sheet.paste(im,(x,y),im)
        draw.text((x,y+132),title[:27],fill='white')
    filename = output/'contact-sheet.png'
    sheet.save(filename)
    (output/'decode-receipt.json').write_text(json.dumps({'members':len(samples), 'images':records,
        'item_icons':item_icons,'contact_sheet_sha256':hashlib.sha256(filename.read_bytes()).hexdigest()},indent=2)+'\n',encoding='utf-8')
    print('Steam native decode members=%d images=%d contact-sheet=%s' % (len(samples),len(cards),filename))
    return 0


if __name__ == '__main__':
    sys.exit(main())
