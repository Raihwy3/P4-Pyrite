"""Native parser errors and Golden/PS2 mode isolation, using original fixtures."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from golden_movie_fixtures import movie, chunk

COMMAND = sys.argv[1:]
sys.argv = sys.argv[:1]


class Movies(unittest.TestCase):
    def run_parser(self, data):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'synthetic.usm'
            path.write_bytes(data)
            return subprocess.run(COMMAND+['--parse',str(path)], capture_output=True, text=True, check=False)

    def test_valid(self):
        result = self.run_parser(movie())
        self.assertEqual(result.returncode,0,result.stderr)
        info = json.loads(result.stdout)
        self.assertEqual(info['frames'],1)
        self.assertEqual(info['video_packets'],1)
        self.assertEqual(info['audio'][0]['bytes'],4)
        self.assertEqual(info['audio'][0]['samples'],1024)

    def test_header_bounds(self):
        original = movie()
        cases = [original[:n] for n in (0,1,7,8,31,len(original)-1)]
        for offset, value in ((4,b'\xff'*4),(9,b'\x17'),(10,b'\xff\xff'),(15,b'\x04')):
            bad = bytearray(original)
            bad[offset:offset+len(value)] = value
            cases.append(bad)
        for bad in cases:
            with self.subTest(length=len(bad)):
                self.assertEqual(self.run_parser(bad).returncode,1)

    def test_missing_duplicate_unknown(self):
        original=movie()
        length=struct.unpack_from('>I',original,4)[0]+8
        for bad in (original[length:],original[:length]+original,
                    original+chunk(b'@SBT',b'not silently discarded'),
                    original+chunk(b'@SFA',b'data',channel=15)):
            self.assertEqual(self.run_parser(bad).returncode,1)

    def test_ivf_bounds(self):
        original=movie()
        start=original.index(b'DKIF')
        for offset, value in ((start,b'NOPE'),(start+8,b'VP80'),(start+24,struct.pack('<I',2)),
                              (start+32,struct.pack('<I',2)),(start+36,struct.pack('<Q',1))):
            bad=bytearray(original);bad[offset:offset+len(value)]=value
            self.assertEqual(self.run_parser(bad).returncode,1)

    def test_native_video_audio_decode(self):
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/'synthetic.usm'
            prefix=Path(directory)/'decoded'
            path.write_bytes(movie(decodable=True))
            env=dict(os.environ,P4PC_CONFIG='none',P4PC_MODE='golden',P4PC_INPUT='script')
            run=subprocess.run(COMMAND+['--decode',str(path),str(prefix),'0'],env=env,
                               capture_output=True,text=True,check=False)
            self.assertEqual(run.returncode,0,run.stdout+run.stderr)
            info,video,audio=map(json.loads,run.stdout.splitlines())
            self.assertEqual(video['decoded_frames'],3)
            self.assertEqual(audio['audio_frames'],3904)
            self.assertEqual(info['audio'][0]['samples'],3904)
            self.assertEqual(len(list(Path(directory).glob('decoded-*.png'))),3)

    def test_ps2_no_reader_or_decoder(self):
        env=dict(os.environ,P4PC_CONFIG='none',P4PC_MODE='ps2')
        result=subprocess.run(COMMAND+['--isolation'],env=env,check=False)
        self.assertEqual(result.returncode,0)


if __name__=='__main__':
    unittest.main()
