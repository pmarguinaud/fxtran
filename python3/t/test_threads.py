"""
Several threads parse at the same time; no DOM layer is needed.
"""
import threading
from concurrent.futures import ThreadPoolExecutor

# conftest.py sets the paths
import conftest  # noqa: F401

import fxtran

TEXTS = ['SUBROUTINE S%d\nX = [%s]\nEND\n' % (n, ','.join(['&\n%d' % n] * n * 10)) for n in range(1, 60)]


def test_same_result():
    expected = [fxtran.run(t) for t in TEXTS]
    with ThreadPoolExecutor(8) as pool:
        assert list(pool.map(fxtran.run, TEXTS * 4)) == expected * 4


def test_errors():
    def parse(i):
        try:
            return fxtran.run('X = %s\nEND\n' % ('1' if i % 2 else '..'))
        except fxtran.error:
            return None
    with ThreadPoolExecutor(8) as pool:
        assert [r is None for r in pool.map(parse, range(100))] == [i % 2 == 0 for i in range(100)]


def test_other_threads_run():
    # The lock is released: this thread works while another one parses
    text = 'X = [%s]\nEND\n' % ','.join(['&\n1234567'] * 200000)
    thread = threading.Thread(target=fxtran.run, args=(text,))
    thread.start()
    count = 0
    while thread.is_alive():
        count += 1
    thread.join()
    assert count > 1000
