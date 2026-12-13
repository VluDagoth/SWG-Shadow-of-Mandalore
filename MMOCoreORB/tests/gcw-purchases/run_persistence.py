"""Exercise native GCW checkpoints in private empty databases with sockets denied.

Keeps evidence and scratch storage. Never reads Live configuration or databases.
"""
import argparse
import ast
import ctypes as C
import errno
import hashlib
import json
import os
import resource
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

HERE=Path(__file__).resolve().parent
tree=ast.parse((HERE.parent/'player-bounties/run.py').read_text())
function=next(n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=='isolate')
exec(compile(ast.Module(body=[function],type_ignores=[]),'reviewed-seccomp-isolation','exec'))
if len(sys.argv)>1 and sys.argv[1]=='--child':
    assert os.geteuid()!=0
    assert Path.cwd().name.startswith('vlu-gcw-purchase-')
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))
    isolate()
    suite=os.environ['VLU_GCW_TEST_SUITE']
    assert suite in ('VluGcwPurchasePersistence','VluGcwInventoryPersistence','VluAdventureInventoryPersistence')
    os.execv(sys.argv[2],[sys.argv[2],'runIsolatedVluTests',
        '--gtest_filter='+suite+'.*','--gtest_output=xml:'+sys.argv[3]])

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('binary',type=Path)
parser.add_argument('--sha256',required=True)
parser.add_argument('--inventory',action='store_true',help='Exercise atomic inventory delivery instead of balance checkpoints')
parser.add_argument('--upgrade',action='store_true',help='Exercise permanent upgrade and receipt persistence after item delivery')
parser.add_argument('--services',action='store_true',help='Exercise station claim, campaign and guild durable receipts')
parser.add_argument('--service-kind',choices=('support_healing','support_shield','support_ammunition','reward_escape'),default='support_healing')
parser.add_argument('--medical',action='store_true',help='Exercise a native 50-charge StimPack delivery')
parser.add_argument('--adventure',action='store_true',help='Exercise the separate adventure journal and atomic delivery')
args=parser.parse_args()
assert not args.adventure or not any((args.inventory,args.upgrade,args.services,args.medical))
assert os.geteuid()!=0
scratch=Path(tempfile.mkdtemp(prefix='vlu-gcw-purchase-'))
binary=scratch/'core3'
shutil.copyfile(args.binary.resolve(strict=True),binary);binary.chmod(0o700)
digest=hashlib.file_digest(binary.open('rb'),'sha256').hexdigest()
assert digest==args.sha256,'Wrong or changing executable'
(scratch/'conf').mkdir();(scratch/'databases').mkdir()
(scratch/'conf/config.lua').write_text('Core3 = { TrePath = "", TreFiles = {} }\n')
print('Private evidence: '+str(scratch),flush=True)
suite='VluGcwInventoryPersistence' if args.inventory or args.upgrade or args.services or args.medical else 'VluGcwPurchasePersistence'
if args.adventure: suite='VluAdventureInventoryPersistence'
report={'binarySha256':digest,'suite':suite,'productionDataUsed':False,'phases':{}}
for phase in ('write','read'):
    env=os.environ.copy();env['VLU_GCW_PURCHASE_SCRATCH']='1';env['VLU_GCW_PURCHASE_PHASE']=phase
    env['VLU_GCW_TEST_SUITE']=suite
    if args.medical: env['VLU_GCW_MEDICAL_TEST']='1'
    else: env.pop('VLU_GCW_MEDICAL_TEST',None)
    if args.upgrade: env['VLU_GCW_UPGRADE_TEST']='1'
    else: env.pop('VLU_GCW_UPGRADE_TEST',None)
    if args.services: env['VLU_GCW_SERVICES_TEST']='1'
    else: env.pop('VLU_GCW_SERVICES_TEST',None)
    env['VLU_GCW_SERVICE_KIND']=args.service_kind
    with (scratch/(phase+'.log')).open('w') as log:
        run=subprocess.run([sys.executable,str(Path(__file__).resolve()),'--child',str(binary),phase+'.xml'],
            cwd=scratch,env=env,stdout=log,stderr=subprocess.STDOUT,timeout=120)
    result=scratch/(phase+'.xml')
    entry={'exit':run.returncode,'passed':False}
    if result.exists():
        root=ET.parse(result).getroot()
        entry.update({key:int(root.get(key,0)) for key in ('tests','failures','errors','disabled')})
        entry['skipped']=len(root.findall('.//skipped'))
        entry['passed']=run.returncode==0 and entry['tests']==1 and not any(entry[k] for k in ('failures','errors','disabled','skipped'))
    report['phases'][phase]=entry
    (scratch/'report.json').write_text(json.dumps(report,indent=2)+'\n')
    print(phase,entry,flush=True)
    if not entry['passed']:
        print((scratch/(phase+'.log')).read_text()[-6000:])
        raise SystemExit(1)
print('PASS: '+suite+' write and fresh-process database readback; see XML for exact assertions.')
