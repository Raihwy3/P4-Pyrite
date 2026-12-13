"""Original synthetic movie through real VFS/MWPLY, no disc or Golden assets."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from golden_movie_fixtures import movie

with tempfile.TemporaryDirectory() as directory:
    path=Path(directory)/'DATA'/'MOVIE'
    path.mkdir(parents=True)
    (path/'SYNTH.USM').write_bytes(movie(decodable=True))
    env=dict(os.environ,P4PC_CONFIG='none',P4PC_MODE='golden',P4PC_INPUT='script')
    result=subprocess.run(sys.argv[1:]+[directory],env=env,check=False)
    raise SystemExit(result.returncode)
