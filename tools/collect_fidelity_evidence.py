#!/usr/bin/env python3
"""Render existing SIG controls and gather machine-readable research evidence.

No VM, Pillow, GUI interaction or new proprietary fixtures required. Outputs
are placed in a new directory, never beside original documents. The existing
visual-regression tool handles comparisons with frozen reference renders.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

from probe_graphic_view import ROOT, inspect

CASES = [
    'pri1/abc_italic_b.sig', 'batch_2/plain_abc_new.sig',
    'batch_2/abc_all_bold.sig', 'pri4/rect_green.sig',
    'pri4/rect_shadow.sig', 'pri4/rect_outline.sig',
    'pri4/rect_thick_outline.sig', 'pri6/headline_plain.sig',
    'pri6/headline_shadow.sig', 'pri6/headline_outline.sig',
    'pri6/abc_curved.sig', 'pmw/CONSUME.sig',
    'art/if cigs r so bad why do they look so cool.sig',
]


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cli', type=Path, default=ROOT/'build/debug/avryj-printshop-cli')
    p.add_argument('--out', type=Path, default=ROOT/'build/fidelity-evidence')
    p.add_argument('--dpi', type=int, default=180)
    args=p.parse_args()
    if not 1<=args.dpi<=600:
        p.error('Evidence DPI must be 1..600')
    cli=args.cli.resolve()
    if not cli.is_file():
        p.error(f'Build CLI first: {cli}')
    out=args.out.resolve()
    # Never delete or overwrite prior evidence or user-supplied files.
    out.mkdir(parents=True, exist_ok=True)
    if any(out.iterdir()):
        p.error(f'Output directory is not empty: {out}; choose a new --out')
    env=dict(os.environ, QT_QPA_PLATFORM='offscreen')
    report={'dpi':args.dpi, 'cli_sha256':hashlib.sha256(cli.read_bytes()).hexdigest(),
            'cases':[]}
    if shutil.which('git'):
        result=subprocess.run(['git','rev-parse','HEAD'], cwd=ROOT, capture_output=True,text=True)
        if result.returncode==0: report['checkout_revision']=result.stdout.strip()
    if shutil.which('fc-match'):
        report['font_matches']={}
        for name in ['Times New Roman','Comic Sans MS','NewZurica','BBH Bogle','Hanken Grotesk']:
            result=subprocess.run(['fc-match','-f','%{family}\t%{style}\n',name],capture_output=True,text=True)
            report['font_matches'][name]=result.stdout.strip()
    probe=inspect([ROOT/'tests/fixtures'])
    (out/'graphic-view.json').write_text(json.dumps(probe,indent=2)+'\n',encoding='utf-8')
    for i, relative in enumerate(CASES,1):
        source=ROOT/'tests/fixtures'/relative
        folder=out/f'{i:02d}-{source.stem}'
        folder.mkdir()
        entry={'source':relative,'sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'directory':folder.name,'commands':{}}
        for mode in ['scene','layout','warnings','fonts','export']:
            cmd=[str(cli),str(source),'--'+mode]
            if mode=='export':
                cmd += [str(folder/'current.png'),'--canvas','--dpi',str(args.dpi),'--allow-approximate']
            result=subprocess.run(cmd,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=120)
            (folder/f'{mode}.txt').write_text(result.stdout,encoding='utf-8')
            (folder/f'{mode}.stderr.txt').write_text(result.stderr,encoding='utf-8')
            entry['commands'][mode]=result.returncode
        report['cases'].append(entry)
        print(f'{i}/{len(CASES)} {relative}: '+str(entry['commands']),flush=True)
    (out/'summary.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print('Evidence:',out)
    return int(any(code for case in report['cases'] for code in case['commands'].values()))


if __name__=='__main__':
    raise SystemExit(main())
