#!/usr/bin/env perl
#
# Errors are objects which can be used as strings; form of the source code, links and version.

use strict;
use warnings;
use utf8;

use Test::More tests => 21;

BEGIN { use_ok ('fxtran') };

sub error
{
  eval { &fxtran::run (@_) };
  return $@;
}

my $err = &error ("PROGRAM P\nX = 1\n  Y = 1_+2\nEND\n");

isa_ok ($err, 'fxtran::error');
is ($err->file (), 'string', 'file');
is ($err->line (), 3, 'line');
is ($err->column (), 7, 'column');
is ($err->message (), 'Expected either an integer or an identifier', 'message');
like ($err, qr/^string:3:7: Expected either/, 'an error is a string');
is ("$err", $err->text (), 'text');
ok ($err, 'an error is true');

$err = &error ("X = 'é'; Y = 1_+2 ! é\nEND\n");
is ($err->column (), 14, 'columns are characters');
like ($err, qr/X = 'é'/, 'the source code is quoted');

$err = &error ('-unknown', "END\n");
is ($err->message (), 'Unknown option `-unknown\'', 'error without position');
is ($err->line (), undef, 'line is undefined');

$err = do { eval { &parse (fragment => "X = 1_+2\n") }; $@ };
isa_ok ($err, 'fxtran::error', 'error of parse');
is ($err->line (), 1, 'line');

# Fixed form

like (&fxtran::run (qw (-form fixed), "      X = 1\nC Comment\n      END\n"), qr/<C>C Comment<\/C>/, 'fixed form');
like (&error ("      X = 1\nC Comment\n      END\n") || 'none', qr/./, 'free form is the default');
like (&error (qw (-form f77), "END\n"), qr/Unknown source form/, 'unknown form');

# Version

is (&fxtran::run ('-version', ''), "fxtran $fxtran::VERSION\n", 'version');
like (&fxtran::run ("END\n"), qr/<object [^>]*fxtran-version="\Q$fxtran::VERSION\E"/, 'version in the XML');
is (&fxtran::run ('-namelist', "&N\n X=1\n/\n") =~ m/<namelist [^>]*fxtran-version="([^"]*)"/ ? $1 : '', $fxtran::VERSION, 'version in the XML of a namelist');
