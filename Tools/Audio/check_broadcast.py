"""Check optional licensed audio locally, using the runtime's own slot list."""
from pathlib import Path
import argparse
import re
import wave
import sys

ROOT=Path(__file__).resolve().parents[2]
HEADER=ROOT/'Plugins/SimpsonsGame/Source/SimpsonsGame/Public/NxtSound.h'
FILES=set(n+'.wav' for n in re.findall(r'"(TV_[A-Za-z0-9_]+)"',HEADER.read_text(encoding='utf-8')))
if len(FILES)!=12:
    raise RuntimeError("Expected 12 entries in the runtime broadcast bank")

def check(folder):
    found=set()
    issues=[]
    for p in sorted(folder.rglob('*')):
        if not p.is_file() or p.name=='README.txt': continue
        if p.parent!=folder or p.name not in FILES:
            issues.append(f'Unrecognised slot or nested file {p.relative_to(folder)}')
            continue
        try:
            with wave.open(str(p),'rb') as w:
                if w.getnchannels() not in (1,2) or w.getsampwidth()!=2 or w.getcomptype()!='NONE':
                    raise ValueError('use mono or stereo PCM16')
                if not 8000<=w.getframerate()<=96000 or w.getnframes()<=0: raise ValueError('bad rate or duration')
                samples=w.getnframes()
                audible=False
                while samples:
                    count=min(samples,65536)
                    block=w.readframes(count)
                    if len(block)!=count*2*w.getnchannels(): raise ValueError('truncated PCM data')
                    audible=audible or bool(block.strip(b'\0'))
                    samples-=count
                if not audible: raise ValueError('silent recording')
                print(f'{p.name}  {w.getframerate()} Hz  {w.getnframes()/w.getframerate():.2f} s')
                found.add(p.name)
        except (OSError,ValueError,EOFError,wave.Error) as exc:
            issues.append(f'{p.name}  {exc}')
    return found,issues

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',nargs='?',type=Path,default=ROOT/'AudioSource'/'Broadcast')
    folder=parser.parse_args().folder
    if not folder.is_dir(): parser.error('Select a folder containing approved WAV files.')
    found,issues=check(folder)
    for message in issues: print(message,file=sys.stderr)
    print(f'{len(found)} of 12 optional recordings present. Missing slots use the built-in mix.')
    sys.exit(1 if issues else 0)
