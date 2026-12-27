#!/usr/bin/env perl

# Check that the source code is recovered from the XML, for any file and without a reference:
# - tags are balanced;
# - without the tags and the expansion of macros, the text is the source, blanks and newlines included.
# The only differences allowed are those made on purpose: carriage returns are removed, and a newline is
# added after the last line if it is missing.
#
# Usage: roundtrip.pl [--fxtran path/to/fxtran] [--name NAME] [--options "OPTIONS OF FXTRAN"] FILE|DIRECTORY ...

use strict;
use warnings;

use File::Find;
use FileHandle;
use Getopt::Long;

my $fxtran  = $ENV{FXTRAN} // '../../bin/fxtran';
my $options = '';
my $name;
my $help;

my %entity = (lt => '<', gt => '>', amp => '&', quot => '"', apos => "'");

sub slurp
{
  my ($file) = @_;

  my $fh = 'FileHandle'->new ("<$file") or die ("Cannot open $file: $!");
  binmode ($fh);
  local $/ = undef;

  return scalar (<$fh>) // '';
}

sub decodeEntity
{
  my ($e) = @_;

  return $entity{$e} if (exists ($entity{$e}));

  my ($n) = ($e =~ m/^#(\d+)$/o) or die ("unknown entity &$e;\n");
  my $c = chr ($n);
  utf8::encode ($c);

  return $c;
}

# Text of the document, without the expansion of macros: <cpp ref="...">...</cpp>

sub recoverSource
{
  my ($xml) = @_;

  my ($text, @tag, $skip) = ('');

  while ($xml =~ m/\G(?:<([^<>]*)>|([^<>]+))/goc)
    {
      my ($tag, $str) = ($1, $2);

      if (defined ($str))
        {
          next if ($skip || (! @tag)); # there is a newline after the root element
          $str =~ s/&([^;&]*);/&decodeEntity ($1)/goe;
          $text .= $str;
        }
      elsif ($tag =~ m{^/(.*)$}o)
        {
          my $open = pop (@tag) // 'nothing';
          die ("</$1> closes <$open>\n") if ($open ne $1);
          $skip = 0 if ($skip && ($skip > scalar (@tag)));
        }
      elsif ($tag =~ m/^([\w:.-]+)[^<>]*?(\/?)$/o)
        {
          next if ($2);
          push (@tag, $1);
          $skip ||= scalar (@tag) if ($tag =~ m/^cpp\s.*\bref=/o);
        }
      elsif ($tag !~ m/^\?/o)
        {
          die ("unexpected tag <$tag>\n");
        }
    }

  die ("unexpected `<' or `>' in the text\n") if ((pos ($xml) // 0) < length ($xml));
  die ("<$tag[-1]> is not closed\n") if (@tag);

  return $text;
}

# Source code, converted to UTF-8 as in the XML

sub readSource
{
  my ($file) = @_;

  my $text = &slurp ($file);

  $text =~ s/\r//go;
  $text .= "\n" unless ($text =~ m/\n\z/o);

  # Latin-1 is the default; a file which begins with a byte order mark is always in UTF-8

  my ($encoding) = ($options =~ m/-encoding\s+(\S+)/o);
  my $utf8 = ($text =~ m/^\xEF\xBB\xBF/o) || (($encoding // 'latin-1') eq 'utf-8');
  $utf8 ||= utf8::decode (my $copy = $text) if (($encoding // '') eq 'auto');
  utf8::encode ($text) unless ($utf8);

  return $text;
}

sub firstDifference
{
  my ($source, $text) = @_;

  my @source = split (m/^/mo, $source);
  my @text = split (m/^/mo, $text);

  for my $i (0 .. ((@source > @text) ? $#source : $#text))
    {
      my ($s, $t) = map { $_ // "end of file\n" } ($source[$i], $text[$i]);
      return sprintf ("line %d\n  source : %s  XML    : %s", $i + 1, $s, $t) if ($s ne $t);
    }
}

# Returns nothing if the source is recovered, or the reason

sub check
{
  my ($file) = @_;

  my $source = &readSource ($file);

  my $pid = open (my $fh, '-|') // die ("Cannot fork: $!");

  unless ($pid)
    {
      open (STDERR, '>', '/dev/null');
      exec ($fxtran, split (' ', $options), '-o', '-', $file) or exit (127);
    }

  binmode ($fh);
  my $xml = do { local $/ = undef; <$fh> } // '';
  close ($fh);

  return "status " . ($? >> 8) . ", signal " . ($? & 127) . "\n" if ($?);

  my $text = eval { &recoverSource ($xml) };
  return "XML: $@" if ($@);

  return $text eq $source ? undef : &firstDifference ($source, $text);
}

&GetOptions
(
  'fxtran=s'  => \$fxtran,
  'options=s' => \$options,
  'name=s'    => \$name,
  'help'      => \$help,
) or exit (1);

die ("Usage: $0 [--fxtran FXTRAN] [--name NAME] [--options OPTIONS] FILE|DIRECTORY ...\n") if ($help || (! @ARGV));

my @file;

&find ({no_chdir => 1, wanted => sub { push (@file, $_) if ((-f $_) && m/\.(?:f|for|f77|f90|f95|f03|f08)$/io) }}, @ARGV);

die ("FAILED : no Fortran file in @ARGV\n") unless (@file);

my $failed = 0;

for my $file (sort (@file))
  {
    (my $reason = &check ($file)) // next;
    print ("FAILED : $file: $reason");
    $failed++;
  }

$name //= $options;

print ("FAILED : round trip, $name, $failed of ", scalar (@file), " files\n") if ($failed);
print ("ok     : round trip, $name, ", scalar (@file), " files\n") unless ($failed);

exit ($failed ? 1 : 0);
