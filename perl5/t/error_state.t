#!/usr/bin/env perl
#
# An error must not change the result of the next parses in the same process.

use strict;
use warnings;

use Test::More tests => 6;

BEGIN { use_ok ('fxtran') };

my @text = ("PROGRAM P\nX = Y\nEND\n", "PROGRAM P\nX = 1\nEND\n");

my @xml = map { &fxtran::run ($_) } @text;

for my $i (0 .. $#text)
  {
    # The error is raised while the expression parser looks ahead
    eval { &fxtran::run ("PROGRAM P\nX = 1_+2\nEND\n") };
    like ($@, qr/Expected either an integer or an identifier/, 'error is raised');
    is (eval { &fxtran::run ($text[$i]) }, $xml[$i], 'next parse is not changed');
  }

like ($xml[0], qr/<named-E>/, 'expressions are tagged');
