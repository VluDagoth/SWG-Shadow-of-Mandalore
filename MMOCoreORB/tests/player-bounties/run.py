"""Focused native tests; empty storage and kernel-enforced network denial."""
import ctypes as C
import errno
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

def isolate():
    lib = C.CDLL('libseccomp.so.2', use_errno=True)
    lib.seccomp_init.argtypes = [C.c_uint32]
    lib.seccomp_init.restype = C.c_void_p
    lib.seccomp_syscall_resolve_name.argtypes = [C.c_char_p]
    lib.seccomp_rule_add.argtypes = [C.c_void_p, C.c_uint32, C.c_int, C.c_uint]
    lib.seccomp_load.argtypes = [C.c_void_p]
    lib.seccomp_release.argtypes = [C.c_void_p]
    ctx = lib.seccomp_init(0x7fff0000)
    assert ctx
    for name in ['socket','socketpair','connect','bind','listen','accept','accept4','sendto','sendmsg','sendmmsg']:
        number = lib.seccomp_syscall_resolve_name(name.encode())
        assert number >= 0
        assert lib.seccomp_rule_add(ctx, 0x00050000 | errno.EPERM, number, 0) == 0
    assert lib.seccomp_load(ctx) == 0
    lib.seccomp_release(ctx)
    try:
        socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    except OSError as error:
        assert error.errno == errno.EPERM
    else:
        raise AssertionError('Network isolation failed')

if sys.argv[1] == '--child':
    isolate()
    os.execv(sys.argv[2], [sys.argv[2], 'runIsolatedVluTests',
                          '--gtest_filter=PlayerBountyFunding.*:PropellingBoots.*', '--gtest_output=xml:result.xml'])

binary = Path(sys.argv[1]).resolve()
evidence = Path(sys.argv[2]).resolve()
evidence.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix='vlu-player-bounty-tests-') as tmp:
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
    assert tree.attrib['tests'] == '8'
    assert tree.attrib['failures'] == tree.attrib['errors'] == tree.attrib['disabled'] == '0'
    (evidence/'native-tests.xml').write_bytes(xml)
    print('PASS: eight native funding-policy/cleanup tests; empty storage; networking denied and EPERM probe passed')
