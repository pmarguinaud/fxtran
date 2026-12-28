"""fxtran: Fortran source to XML.

The core, run(), help() and the exceptions, needs only the _fxtran extension:
it returns the XML as a str, as before the DOM layer existed.

The DOM layer (parse, s, e, t, n, setOptions, fxtran.parser, fxtran.xpath)
returns xml_libxml nodes, and needs xml_libxml and xpath_parser
(github.com/pmarguinaud/python-libxml2 and github.com/pmarguinaud/python-xpath_parser,
which are not on PyPI). These modules are imported when it is first used.
"""

import importlib

import _fxtran

FXTRAN_NS = 'http://fxtran.net/#syntax'

# Exported as in Perl (@EXPORT); setOptions, help and run are fxtran.setOptions, ...
__all__ = ['parse', 's', 't', 'e', 'n']

# The exception of the extension, as before the DOM layer existed
error = _fxtran.error

__version__ = _fxtran.version


class Error(_fxtran.error):
    """Error of fxtran, or of the fxtran command that parseString and parseLocation run.

    str(err) is the full text, with an extract of the source code. For the errors of
    run(), err.message is the message alone, and err.file, err.line and err.column give
    the position in the source code ('string' is the text itself). They are None when
    they are unknown.
    """


def _require(*modules):
    """Import the modules of the DOM layer, with a clear message if one is missing."""
    for module in modules:
        try:
            importlib.import_module(module)
        except ImportError as err:
            raise ImportError(
                "{} is not installed: it is needed by the DOM layer of fxtran "
                "(parse, s, e, t, n, setOptions, fxtran.parser, fxtran.xpath); "
                "see github.com/pmarguinaud/python-libxml2 and github.com/pmarguinaud/python-xpath_parser. "
                "fxtran.run() works without it.".format(module),
                name=module) from err


def run(*args):
    """Run fxtran on the text, with options: run(option, ..., text)."""
    try:
        return _fxtran.run(*args)
    except Error:
        raise
    except _fxtran.error as err:
        error_ = Error(*err.args)
        for attr in ('file', 'line', 'column', 'message'):
            setattr(error_, attr, getattr(err, attr))
        raise error_ from None


def t(content):
    """A text node."""
    _require('xml_libxml')
    from xml_libxml import Text
    return Text(content)


def s(statement):
    """Parse a statement."""
    return parse(statement=statement)


def e(expr):
    """Parse an expression."""
    return parse(expr=expr)


_xml_parser = None


def n(xml):
    """Nodes from fxtran XML: one node, or a list if there are several."""
    global _xml_parser
    if _xml_parser is None:
        _require('xml_libxml')
        from xml_libxml import Parser
        _xml_parser = Parser()
    doc = _xml_parser.load_xml(
        string='<?xml version="1.0"?><object xmlns="' + FXTRAN_NS + '">' + xml + '</object>'
    )
    children = list(doc.documentElement.childNodes())
    if len(children) > 1:
        return children
    else:
        return children[0]


def parse(**kwargs):
    """Parse Fortran code: parse(string=...), program, location, fragment, statement or expr."""
    from fxtran.parser import PARSER
    return PARSER.parse(**kwargs)


def setOptions(*args):
    """Change the options of the parser."""
    from fxtran.parser import PARSER
    return PARSER.setOptions(*args)


def help():
    """The help of fxtran, as XML."""
    return _fxtran.run('-help-xml', '')


def main():
    """The fxtran command, installed by pip: fxtran [option ...] file."""
    import sys
    sys.stdout.flush()
    sys.stderr.flush()
    sys.exit(_fxtran.main(['fxtran'] + sys.argv[1:]))
