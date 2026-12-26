#!/usr/bin/env perl
#
# Strings of characters, and strings of bytes with option -encoding.

use strict;
use warnings;

use Encode qw (encode);
use Test::More tests => 10;

BEGIN { use_ok ('fxtran') };

# e acute, euro
my $text = "PROGRAM P\n! \x{e9} \x{20ac}\nX = \"\x{e9}\"\nEND\n";
my $xml = &fxtran::run ($text);

like ($xml, qr/<C>! &#233; &#8364;<\/C>/, 'string of characters');
is (&fxtran::run ('-encoding', 'utf-8', &encode ('UTF-8', $text)), $xml, 'UTF-8 bytes, -encoding utf-8');
is (&fxtran::run ('-encoding', 'latin-1', $text), $xml, 'the encoding of a string of characters is known');

(my $text1 = $text) =~ s/ \x{20ac}//o;
(my $xml1 = $xml) =~ s/ &#8364;//o;

&utf8::upgrade ($text1);
is (&fxtran::run ($text1), $xml1, 'Latin-1 letters, internal UTF-8');
like (&fxtran::run (&encode ('iso-8859-1', $text1)), qr/<C>! &#233;<\/C>/, 'Latin-1 bytes');

is ('XML::LibXML'->load_xml (string => $xml)->documentElement ()->textContent (), $text, 'the source code is recovered');

eval { &fxtran::run ("PROGRAM P\n! \x{20ac}\nX = 1_+2\nEND\n") };
like ($@, qr/! \x{20ac}/, 'error message with characters');

eval { &fxtran::run ('-encoding', 'utf-8', "PROGRAM P\n! \xe9\nEND\n") };
like ($@, qr/is not valid UTF-8 \(line 2\)/, 'bytes which are not UTF-8');

my ($stmt) = &fxtran::s ("X = \"\x{20ac}\"");
is ($stmt->textContent (), "X = \"\x{20ac}\"", 'statement');
