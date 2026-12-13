"""Original synthetic USM/IVF framing, not extracted game data."""
import struct
from golden_audio_fixtures import utf, hca

# Generated from lavfi testsrc2=size=16x16:rate=30, three frames, libvpx-vp9.
# Encoder output is synthetic test data, not vendored decoder implementation.
VP9_IVF = bytes.fromhex(
    '444b49460000200056503930100010001e000000010000000300000000000000'
    '090100000000000000000000824983420000f000f60038241c184a00002020007c68bc3ffff3fc0d60392528c06edfffb1bad3d8bfe8e5419621068f72e7ffff4e8e985055c2c70cbf3944effff96a317922710bda61eb6347fd730d66cfff82364c7fbc4e51562df065a8a768ccb5a81280149b13576246d8efb1df84e281c5e6be63ec7eaa2ef1652a5e21ffebc762f89d63ba188ec58f42513ad561caffe2806c20701341d78368a3fc84bdbff944cfeabaa029fa3fffd049987ce014a666d0c4bffbf957f0402fccf8dd02cc3dd7b905dab4efbc24d87193742dcdea28ffcd17a605946a3f3f08633fbd1afc33539f162c007687edffb8e926e2c97b02e59e5bfeef6fc2aaa9956e8d3a7cc308c2efa2de1800'
    '0f0000000100000000000000860040929c00500000032000004240'
    '0f0000000200000000000000860040929c004ee000032000004240')


def chunk(tag, payload, channel=0, kind=0, padding=0):
    header = struct.pack('>BBHBBBBII8x', 0, 24, padding, channel, 0, 0, kind, 0, 3000)
    return tag + struct.pack('>I', len(header) + len(payload) + padding) + header + payload + bytes(padding)


def movie(decodable=False):
    directory = utf([('fmtver','u32')], [dict(fmtver=1)], name='CRID')
    v = dict(mpeg_codec=9,width=16,height=16,disp_width=16,disp_height=16,
             total_frames=3 if decodable else 1,framerate_n=30,framerate_d=1)
    video = utf([(x,'u32') for x in v], [v], name='VIDEO_HDRINFO')
    a = dict(audio_codec=4,sampling_rate=48000,num_channels=2,total_samples=3904 if decodable else 1024)
    audio = utf([(x,'u32') for x in a], [a], name='AUDIO_HDRINFO')
    ivf = VP9_IVF if decodable else struct.pack('<4sHH4sHHIIII', b'DKIF',0,32,b'VP90',16,16,30,1,1,0)+struct.pack('<IQ',1,0)+b'\0'
    packets=[]
    pos=32
    while pos<len(ivf):
        size=12+struct.unpack_from('<I',ivf,pos)[0]
        packets.append(chunk(b'@SFV',ivf[:32]+ivf[pos:pos+size] if pos==32 else ivf[pos:pos+size]))
        pos+=size
    return (chunk(b'CRID',directory,kind=1)+chunk(b'@SFV',video,kind=1)+chunk(b'@SFA',audio,kind=1)
            +b''.join(packets)+chunk(b'@SFA',hca(channels=2,rate=48000) if decodable else b'fake',padding=12))
