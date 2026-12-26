package fxtran::error;

use strict;
use warnings;

# Used as a string, the object is the full text of the error, with an extract of the source code
use overload
  '""'     => sub { $_[0]->{text} },
  bool     => sub { 1 },
  fallback => 1;

sub file
{
  my $self = shift;
  return $self->{file};
}

sub line
{
  my $self = shift;
  return $self->{line};
}

sub column
{
  my $self = shift;
  return $self->{column};
}

sub message
{
  my $self = shift;
  return $self->{message};
}

sub text
{
  my $self = shift;
  return $self->{text};
}

1;

=pod

=head1 NAME

fxtran::error - Errors raised by fxtran

=head1 SYNOPSIS

  my $xml = eval { &fxtran::run ('-construct-tag', $text) };

  if (my $err = $@)
    {
      die ($err) unless (ref ($err));
      printf ("%d:%d: %s\n", $err->line (), $err->column (), $err->message ());
    }

=head1 METHODS

=over 4

=item file, line, column

Position in the source code; the file is C<string> for the text itself. Lines and columns (in characters) start at 1.
They are undefined when they are unknown, for instance when an option is wrong.

=item message

The message alone.

=item text

The full text: position, message, extract of the source code. This is also the value of the object used as a string.

=back

=head1 AUTHOR

pmarguinaud@hotmail.com

=cut
