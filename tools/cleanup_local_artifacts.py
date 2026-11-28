#!/usr/bin/env python3
"""Remove only exact, untracked duplicates catalogued in the cleanup manifest.
Default is a dry run. Never deletes builds, unknown files, or Git history.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile

ROOT=Path(__file__).resolve().parents[1]
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--apply',action='store_true'); args=p.parse_args()
    manifest=json.loads((ROOT/'docs/fixture-cleanup.json').read_text())
    for item in manifest['removed']:
        rel=item['path']; path=ROOT/rel
        if not path.is_file() or path.is_symlink(): continue
        if subprocess.run(['git','ls-files','--error-unmatch','--',rel],cwd=ROOT,capture_output=True).returncode==0:
            print('KEEP tracked:',rel); continue
        if digest(path)!=item['sha256']:
            print('KEEP changed:',rel); continue
        safe=False
        if 'retained' in item:
            target=ROOT/item['retained']; safe=target.is_file() and digest(target)==item['sha256']
        elif 'archive_members' in item:
            with zipfile.ZipFile(path) as z:
                safe=all((ROOT/dest).is_file() and digest(ROOT/dest)==hashlib.sha256(z.read(name)).hexdigest()
                         for name,dest in item['archive_members'].items())
        # Old comparisons tracked in base history are not removed here.
        if safe:
            print(('REMOVE ' if args.apply else 'WOULD REMOVE ')+rel)
            if args.apply:path.unlink()
        else:print('KEEP no verified copy:',rel)
    return 0
if __name__=='__main__':raise SystemExit(main())
