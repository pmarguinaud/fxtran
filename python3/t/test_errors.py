"""Errors with their position; form of the source code and version."""

import pickle

import pytest

import fxtran


def error(*args):
    with pytest.raises(fxtran.Error) as info:
        fxtran.run(*args)
    return info.value


def test_position():
    err = error('PROGRAM P\nX = 1\n  Y = 1_+2\nEND\n')
    assert (err.file, err.line, err.column) == ('string', 3, 7)
    assert err.message == 'Expected either an integer or an identifier'
    assert str(err).startswith('string:3:7: ' + err.message)


def test_position_in_characters():
    err = error("X = '\u00e9\u20ac'; Y = 1_+2\nEND\n")
    assert (err.line, err.column) == (1, 15)
    assert "'\u00e9\u20ac'" in str(err)


def test_no_position():
    err = error('-unknown', 'END\n')
    assert (err.file, err.line, err.column) == (None, None, None)
    assert err.message == "Unknown option `-unknown'"
    assert fxtran.error('other').line is None


def test_pickle():
    # Errors go through multiprocessing
    err = error('X = 1_+2\nEND\n')
    copy = pickle.loads(pickle.dumps(err))
    assert (copy.line, copy.message, str(copy)) == (err.line, err.message, str(err))


def test_form():
    text = '      X = 1\nC Comment\n      END\n'
    assert '<C>C Comment</C>' in fxtran.run('-form', 'fixed', text)
    assert 'Unknown source form' in error('-form', 'f77', text).message


def test_version():
    assert fxtran.run('-version', '') == 'fxtran ' + fxtran.__version__ + '\n'
    assert ' fxtran-version="' + fxtran.__version__ + '"' in fxtran.run('END\n')
