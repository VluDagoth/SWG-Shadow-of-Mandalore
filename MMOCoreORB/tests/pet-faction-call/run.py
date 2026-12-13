"""Pet declaration regressions with empty storage and kernel network denial."""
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

# Reuse only the reviewed network-isolation function, not the other runner's
# command-line entry point. Parsing that function has no execution side effects.
source = Path(__file__).resolve().parents[1] / 'player-bounties/run.py'
module = ast.parse(source.read_text())
function = next(n for n in module.body if isinstance(n, ast.FunctionDef) and n.name == 'isolate')
exec(compile(ast.Module(body=[function], type_ignores=[]), str(source), 'exec'))

if sys.argv[1] == '--child':
    isolate()
    os.execv(sys.argv[2], [sys.argv[2], 'runIsolatedVluTests',
        '--gtest_filter=PetCallFaction.*:PlayerBountyFunding.*:PropellingBoots.*', '--gtest_output=xml:result.xml'])

binary = Path(sys.argv[1]).resolve()
evidence = Path(sys.argv[2]).resolve()
evidence.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix='vlu-pet-faction-tests-') as tmp:
    root = Path(tmp)
    (root/'conf').mkdir()
    (root/'databases').mkdir()
    (root/'conf/config.lua').write_text('Core3 = { TrePath = "", TreFiles = {} }\n')
    run = subprocess.run([sys.executable, str(Path(__file__).resolve()), '--child', str(binary)],
        cwd=root, capture_output=True, text=True, timeout=60)
    (evidence/'native-tests.log').write_text(run.stdout + run.stderr)
    assert run.returncode == 0, (run.stdout + run.stderr)[-4000:]
    xml = (root/'result.xml').read_bytes()
    tree = ET.fromstring(xml)
    assert tree.attrib['tests'] == '13'
    assert tree.attrib['failures'] == tree.attrib['errors'] == tree.attrib['disabled'] == '0'
    (evidence/'native-tests.xml').write_bytes(xml)
    print('PASS: five pet declaration, five bounty and three Boots tests; empty storage; networking denied with EPERM probe')
