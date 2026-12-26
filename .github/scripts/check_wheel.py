#!/usr/bin/env python3
"""Check an installed fxtran wheel: transform a Fortran file and a Fortran string.

Usage: check_wheel.py FILE.f90

Run it outside the source tree, so that the installed package is imported.
"""

import html
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import fxtran


def text(xml):
    """The Fortran source of the fxtran XML: the XML without its tags."""
    # Without the XML declaration, and the newline after the root element
    xml = re.sub(r'<\?xml[^>]*\?>', '', xml).rstrip('\n')
    return html.unescape(re.sub(r'<[^>]+>', '', xml))


def check(cond, msg):
    if not cond:
        sys.exit('FAILED: ' + msg)
    print('ok: ' + msg)


def main():
    source = os.path.abspath(sys.argv[1])
    with open(source) as f:
        code = f.read()

    # The package is the installed one
    check(not os.path.abspath(fxtran.__file__).startswith(os.getcwd() + os.sep),
          'fxtran imported from ' + os.path.dirname(fxtran.__file__))

    # A Fortran string
    xml = fxtran.run('REAL :: X (10)\nEND\n')
    check('<T-decl-stmt>' in xml and '<end-program-stmt>' in xml, 'string parsed')
    check(text(xml) == 'REAL :: X (10)\nEND\n', 'string round trip')

    # An error in a Fortran string
    try:
        fxtran.run('X = ..\nEND\n')
    except fxtran.error as err:
        check(isinstance(err, fxtran.Error), 'error raised')
    else:
        check(False, 'error raised')

    # Several threads
    codes = ['X = [%s]\nEND\n' % ','.join(['&\n%d' % n] * n * 10) for n in range(1, 50)]
    xmls = [fxtran.run(c) for c in codes]
    with ThreadPoolExecutor(8) as pool:
        check(list(pool.map(fxtran.run, codes * 4)) == xmls * 4, 'strings parsed in threads')

    # The content of a Fortran file
    xml = fxtran.run('-construct-tag', '-no-include', code)
    check('<module-stmt>' in xml, 'file content parsed')
    check(text(xml) == code, 'file content round trip')

    # A Fortran file, with the fxtran command installed by the wheel
    with tempfile.TemporaryDirectory() as tmp:
        exe = shutil.which('fxtran', path=os.path.dirname(sys.executable)) or shutil.which('fxtran')
        check(exe is not None, 'fxtran command: ' + str(exe))
        out = os.path.join(tmp, 'out.xml')
        subprocess.run([exe, '-o', out, source], check=True)
        with open(out) as f:
            xml = f.read()
        check('<module-stmt>' in xml, 'file parsed by the fxtran command')
        check(text(xml) == code, 'file round trip')

    print('All checks passed')


if __name__ == '__main__':
    main()
