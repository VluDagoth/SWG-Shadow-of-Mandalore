"""Run only bounded native walker regressions, with networking denied and empty storage."""
import ast
import ctypes as C
import errno
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

source = Path(__file__).resolve().parents[1] / 'player-bounties/run.py'
module = ast.parse(source.read_text())
function = next(n for n in module.body if isinstance(n, ast.FunctionDef) and n.name == 'isolate')
exec(compile(ast.Module(body=[function], type_ignores=[]), str(source), 'exec'))

if sys.argv[1] == '--child':
    isolate()
    os.environ['BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST'] = '1'
    os.execv(sys.argv[2], [sys.argv[2], 'runIsolatedVluTests',
        '--gtest_filter=VluWalkerCannon.*:VluWalkerToolbar.*:VluWalkerPvp.*:PetCallFaction.*:VluMobAccuracy.*', '--gtest_output=xml:result.xml'])

binary = Path(sys.argv[1]).resolve()
evidence = Path(sys.argv[2]).resolve()
evidence.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix='vlu-walker-tests-') as tmp:
    root = Path(tmp)
    (root / 'conf').mkdir()
    (root / 'databases').mkdir()
    (root / 'conf/config.lua').write_text('Core3 = { TrePath = "", TreFiles = {} }\n')
    try:
        run = subprocess.run([sys.executable, str(Path(__file__).resolve()), '--child', str(binary)],
            cwd=root, capture_output=True, text=True, timeout=60)
    except subprocess.TimeoutExpired as error:
        def decoded(value):
            return value.decode(errors='replace') if isinstance(value, bytes) else (value or '')
        partial = decoded(error.stdout) + decoded(error.stderr)
        (evidence / 'native-tests-timeout.log').write_text(partial)
        print(partial[-6000:])
        raise
    (evidence / 'native-tests.log').write_text(run.stdout + run.stderr)
    assert run.returncode == 0, (run.stdout + run.stderr)[-5000:]
    assert 'unreported exception' not in run.stdout + run.stderr
    xml = (root / 'result.xml').read_bytes()
    tree = ET.fromstring(xml)
    assert tree.attrib['tests'] == '25', tree.attrib
    assert tree.attrib['failures'] == tree.attrib['errors'] == tree.attrib['disabled'] == '0'
    assert not list((root / 'databases').iterdir())
    (evidence / 'native-tests.xml').write_bytes(xml)
    print('PASS: eighteen walker/PvP/GCW, five pet-call and two mob accuracy regressions; no database or network access')
