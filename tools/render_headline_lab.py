#!/usr/bin/env python3
"""Collect native renders and diagnostics for the controlled XP fixture lab."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import zipfile

ROOT=Path(__file__).resolve().parents[1]


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cli',type=Path,default=ROOT/'build/debug/avryj-printshop-cli')
    p.add_argument('--out',type=Path,default=ROOT/'build/headline-lab-native')
    a=p.parse_args(); out=a.out.resolve(); out.mkdir(parents=True,exist_ok=True)
    cli=a.cli.resolve()
    if not cli.is_file(): p.error(f'Build native CLI first: {cli}')
    env=dict(os.environ,QT_QPA_PLATFORM='offscreen')
    report=[]; files=[]
    for sig in sorted((ROOT/'tests/fixtures/headline-lab').glob('*.sig')):
        name=sig.stem; image=out/(name+'.png'); image.unlink(missing_ok=True)
        row={'name':name,'commands':{}}
        for mode in ('scene','warnings','fonts','export'):
            cmd=[str(cli),str(sig),'--'+mode]
            if mode=='export': cmd += [str(image),'--canvas','--dpi','150','--allow-approximate']
            result=subprocess.run(cmd,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=60)
            row['commands'][mode]=result.returncode
            log=out/(name+'.'+mode+'.txt');log.write_text(result.stdout+'\n--- stderr ---\n'+result.stderr,encoding='utf-8');files.append(log)
        if image.is_file(): files.append(image)
        row['image_exists']=image.is_file(); report.append(row)
        print(name,'PASS' if row['image_exists'] and not any(row['commands'].values()) else 'FAIL')
    # Record provenance without requiring another manual checkout upload.
    def git_info(*args):
        try:
            r=subprocess.run(['git','-C',str(ROOT),*args],capture_output=True,
                             text=True,timeout=10)
            return r.stdout.strip() if r.returncode==0 else None
        except (OSError,subprocess.TimeoutExpired):
            return None
    sources=('src/formats/pmw/pmwtextrenderer.cpp',
             'src/formats/pmw/pmwgraphicrenderer.cpp',
             'src/formats/pmw/pmwtext.cpp', 'tests/unit/outputtest.cpp')
    provenance={'head':git_info('rev-parse','HEAD'),
                'tree':git_info('rev-parse','HEAD^{tree}'),
                'tracked_status':git_info('status','--porcelain','--untracked-files=no'),
                'source_sha256':{f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest()
                                 for f in sources if (ROOT/f).is_file()},
                'cli_sha256':hashlib.sha256(cli.read_bytes()).hexdigest()}
    meta=out/'provenance.json'; meta.write_text(json.dumps(provenance,indent=2)+'\n');files.append(meta)
    summary=out/'summary.json'; summary.write_text(json.dumps(report,indent=2)+'\n');files.append(summary)
    archive=out.with_suffix('.zip')
    with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for file in files:z.write(file,file.name)
    print('Evidence:',archive)
    return int(not report or any(not r['image_exists'] or any(r['commands'].values()) for r in report))

if __name__=='__main__': raise SystemExit(main())
