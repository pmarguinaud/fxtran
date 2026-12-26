"""
Characters which are not ASCII: a str is given to fxtran and recovered as it is.
"""
import xml.etree.ElementTree as ET

import pytest

# conftest.py sets the paths
import conftest  # noqa: F401

import fxtran

TEXT = 'PROGRAM P\n! caf\u00e9 \u20ac \U0001d538\nX = "\u00e9"\nEND\n'


def test_characters():
    xml = fxtran.run(TEXT)
    assert '<C>! caf&#233; &#8364; &#120120;</C>' in xml
    assert all(ord(c) < 128 for c in xml)


def test_round_trip():
    assert ''.join(ET.fromstring(fxtran.run('-construct-tag', TEXT)).itertext()).strip() == TEXT.strip()


def test_encoding_is_known():
    # The encoding of a str does not depend on the options
    assert fxtran.run('-encoding', 'latin-1', TEXT) == fxtran.run(TEXT)


def test_line_length():
    assert '</string-E>' in fxtran.run('X = "' + '\u00e9' * 100 + '"\nEND\n')


def test_error_message():
    with pytest.raises(fxtran.error) as err:
        fxtran.run('PROGRAM P\n! \u20ac\nX = 1_+2\nEND\n')
    assert '! \u20ac' in str(err.value)
