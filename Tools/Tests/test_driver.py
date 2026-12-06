"""Build synchronous C++ test adapters in a disposable directory."""
import os
from pathlib import Path
import subprocess
import tempfile

HEADERS = Path(__file__).resolve().parents[2]/'Plugins/SimpsonsGame/Source/SimpsonsGame/Public'

def compile_and_run(name, source, optimise=True):
    compiler = os.environ.get('CXX') or ('cl' if os.name == 'nt' else 'g++')
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        cpp = work/(name+'.cpp')
        exe = work/(name + ('.exe' if os.name == 'nt' else ''))
        cpp.write_text(source, encoding='utf-8')
        if Path(compiler).stem.lower() in ('cl', 'clang-cl'):
            options = ['/nologo','/std:c++20','/EHsc','/utf-8','/permissive-', '/W3',
                       '/O2' if optimise else '/Od', '/I'+str(HEADERS), '/Fe'+str(exe)]
        else:
            options = ['-std=c++20', '-O2' if optimise else '-O0', '-Wall', '-Wextra',
                       '-Werror', '-I'+str(HEADERS), '-o', str(exe)]
        subprocess.run([compiler, *options, str(cpp)], check=True, cwd=tmp)
        subprocess.run([str(exe)], check=True, cwd=tmp)
