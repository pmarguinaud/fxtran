/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 *
 * Fuzz target: parse any text. fxtran must return some XML or an error, but never crash; and
 * - the source code is recovered from the XML, as in tests/roundtrip;
 * - with -keep-going, the result is the same if there is no error.
 *
 * It is linked with libFuzzer, or with replay.c to read again some files. The set of options is chosen by the
 * environment variable FXTRAN_FUZZ_MODE; see fuzz.sh.
 */
#define _GNU_SOURCE /* memfd_create */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "FXTRAN/RUN.h"

#define MAXOPT 8

typedef struct
{
  const char * name;
  int cpp;        /* The preprocessor only reads files */
  int keep_going; /* The option -keep-going has an effect */
  const char * opt[MAXOPT];
} fuzz_mode;

static const fuzz_mode modes[] =
{
  { "free",         0, 1, { "-form", "free",  "-construct-tag", "-cray-pointer" } },
  { "fixed",        0, 1, { "-form", "fixed", "-construct-tag", "-cray-pointer" } },
  { "tags",         0, 1, { "-form", "free",  "-encoding", "auto", "-code-tag", "-name-attr", "-show-lines", "-flat-expr" } },
  { "openmp",       0, 1, { "-form", "free",  "-openmp", "-openacc" } },
  { "openmptarget", 0, 1, { "-form", "free",  "-openmp-target" } },
  { "cpp",          1, 1, { "-form", "free",  "-cpp" } },
  { "namelist",     0, 0, { "-namelist" } },
};

#define NMODES ((int)(sizeof (modes) / sizeof (modes[0])))

int LLVMFuzzerTestOneInput (const uint8_t * data, size_t size);

static const fuzz_mode * get_mode (void)
{
  static const fuzz_mode * mode = NULL;
  const char * name = getenv ("FXTRAN_FUZZ_MODE");
  int i;

  if (mode)
    return mode;

  for (i = 0; name && (i < NMODES); i++)
    if (strcmp (modes[i].name, name) == 0)
      return mode = &modes[i];

  fprintf (stderr, "FXTRAN_FUZZ_MODE must be one of:");
  for (i = 0; i < NMODES; i++)
    fprintf (stderr, " %s", modes[i].name);
  fprintf (stderr, "\n");
  _exit (2);
}

/* fxtran has not crashed, but the result is wrong */
static void failed (const char * what, const char * detail)
{
  const fuzz_mode * mode = get_mode ();
  int i;

  fprintf (stderr, "FAILED : %s%s%s\nfxtran -no-include", what, detail ? ": " : "", detail ? detail : "");
  if (! mode->cpp)
    fprintf (stderr, " -no-cpp");
  for (i = 0; (i < MAXOPT) && mode->opt[i]; i++)
    fprintf (stderr, " %s", mode->opt[i]);
  fprintf (stderr, " FILE\n");
  abort ();
}

/* Return the XML, or NULL after an error */
static char * run (char * text, char * file, int keep_going)
{
  const fuzz_mode * mode = get_mode ();
  char * argv[MAXOPT + 8], * xml = NULL;
  FXTRAN_error error;
  int argc = 0, i, err;

  argv[argc++] = "fxtran";
  argv[argc++] = "-no-include";
  if (keep_going)
    argv[argc++] = "-keep-going";
  for (i = 0; (i < MAXOPT) && mode->opt[i]; i++)
    argv[argc++] = (char *)mode->opt[i];
  argv[argc++] = file;
  argv[argc] = NULL;

  err = FXTRAN_RUN_error (argc, argv, text, &xml, &error);

  if (err && ((error.message == NULL) || (error.text == NULL)))
    failed ("error without a message", NULL);
  if ((! err) && (xml == NULL))
    failed ("no error and no XML", NULL);

  FXTRAN_error_free (&error);

  if (err)
    {
      free (xml);
      return NULL;
    }

  return xml;
}

/* The identifiers of macros are addresses: they are ignored */
static int same (const char * a, const char * b)
{
  while (*a && (*a == *b))
    if ((a[0] == '"') && (strncmp (a, "\"0x", 3) == 0) && (strncmp (b, "\"0x", 3) == 0))
      {
        a += 3 + strspn (a + 3, "0123456789abcdef");
        b += 3 + strspn (b + 3, "0123456789abcdef");
      }
    else
      {
        a++;
        b++;
      }

  return *a == *b;
}

/* Length of a valid UTF-8 character, or 0 */
static int utf8_length (const unsigned char * s)
{
  int n = s[0] < 0x80 ? 1 : s[0] < 0xC2 ? 0 : s[0] < 0xE0 ? 2 : s[0] < 0xF0 ? 3 : s[0] < 0xF5 ? 4 : 0, i;

  for (i = 1; i < n; i++)
    if ((s[i] & 0xC0) != 0x80)
      return 0;

  if (((s[0] == 0xE0) && (s[1] < 0xA0)) || ((s[0] == 0xED) && (s[1] > 0x9F)) ||
      ((s[0] == 0xF0) && (s[1] < 0x90)) || ((s[0] == 0xF4) && (s[1] > 0x8F)))
    return 0;

  return n;
}

/* Write a character in UTF-8; return the number of bytes */
static int put_utf8 (unsigned long c, char * t)
{
  if (c < 0x80)
    return t[0] = c, 1;
  if (c < 0x800)
    return t[0] = 0xC0 | (c >> 6), t[1] = 0x80 | (c & 0x3F), 2;
  if (c < 0x10000)
    return t[0] = 0xE0 | (c >> 12), t[1] = 0x80 | ((c >> 6) & 0x3F), t[2] = 0x80 | (c & 0x3F), 3;
  return t[0] = 0xF0 | (c >> 18), t[1] = 0x80 | ((c >> 12) & 0x3F), t[2] = 0x80 | ((c >> 6) & 0x3F),
         t[3] = 0x80 | (c & 0x3F), 4;
}

/* Text which is expected in the XML: UTF-8, without carriage returns, with a final newline */
static char * expected_text (const char * text)
{
  const fuzz_mode * mode = get_mode ();
  const unsigned char * s;
  size_t len = strlen (text);
  char * expected = (char *)malloc (2 * len + 2), * t = expected;
  int utf8 = strncmp (text, "\xEF\xBB\xBF", 3) == 0, i;

  for (i = 0; (i < MAXOPT) && mode->opt[i]; i++)
    if (strcmp (mode->opt[i], "auto") == 0)
      utf8 = 1;

  for (s = (const unsigned char *)text; utf8 && *s; s += utf8_length (s))
    if (utf8_length (s) == 0)
      {
        utf8 = 0;
        break;
      }

  for (s = (const unsigned char *)text; *s; s++)
    if (utf8 && (*s != '\r'))
      *t++ = *s;
    else if (*s != '\r')
      t += put_utf8 (*s, t);

  if ((len == 0) || (text[len-1] != '\n'))
    *t++ = '\n';
  *t = '\0';

  return expected;
}

/* The XML without its tags, and without the expansion of macros: <cpp ref="...">...</cpp>. The characters which are not
 * allowed in XML are written <unknown-char code="1">?</unknown-char> */
static char * recovered_text (const char * xml)
{
  static const struct { const char * name; char c; } entity[] =
    { { "&lt;", '<' }, { "&gt;", '>' }, { "&amp;", '&' }, { "&quot;", '"' }, { "&apos;", '\'' } };
  char * text = (char *)malloc (strlen (xml) + 1), * t = text;
  const char ** tag = (const char **)malloc ((strlen (xml) / 3 + 1) * sizeof (char *));
  int ntag = 0, skip = 0, i;

  while (*xml)
    if (*xml == '<')
      {
        static const char unknown[] = "<unknown-char code=\"", close[] = "\">?</unknown-char>";
        const char * end = strchr (xml, '>'), * next = strchr (xml + 1, '<');

        if (strncmp (xml, unknown, sizeof (unknown) - 1) == 0)
          {
            char * p;
            unsigned long c = strtoul (xml + sizeof (unknown) - 1, &p, 10);
            if (strncmp (p, close, sizeof (close) - 1) != 0)
              failed ("malformed <unknown-char>", NULL);
            if (skip == 0)
              t += put_utf8 (c, t);
            xml = p + sizeof (close) - 1;
            continue;
          }

        if ((end == NULL) || (next && (next < end)))
          failed ("`<' in the text or in a tag", NULL);

        if (xml[1] == '/')
          {
            size_t len = end - xml - 2;
            if ((ntag == 0) || strncmp (tag[ntag-1], xml + 2, len) || (! strchr (" >", tag[ntag-1][len])))
              failed ("tags are not balanced", NULL);
            if (skip == ntag)
              skip = 0;
            ntag--;
          }
        else if ((xml[1] != '?') && (end[-1] != '/'))
          {
            tag[ntag++] = xml + 1;
            if ((skip == 0) && (strncmp (xml, "<cpp ref=", 9) == 0))
              skip = ntag;
          }

        xml = end + 1;
      }
    else if (skip || (ntag == 0)) /* There is a newline after the root element */
      {
        xml++;
      }
    else if (*xml != '&')
      {
        if ((unsigned char)*xml >= 0x80)
          failed ("the XML is not in ASCII", NULL);
        *t++ = *xml++;
      }
    else if (xml[1] == '#')
      {
        char * end;
        t += put_utf8 (strtoul (xml + 2, &end, 10), t);
        if (*end != ';')
          failed ("malformed character reference", NULL);
        xml = end + 1;
      }
    else
      {
        for (i = 0; (i < 5) && strncmp (xml, entity[i].name, strlen (entity[i].name)); i++);
        if (i == 5)
          failed ("unknown entity", NULL);
        *t++ = entity[i].c;
        xml += strlen (entity[i].name);
      }

  if (ntag)
    failed ("a tag is not closed", NULL);

  *t = '\0';
  free (tag);

  return text;
}

static void check_source (const char * text, const char * xml)
{
  char * expected = expected_text (text), * recovered = recovered_text (xml);

  if (strcmp (expected, recovered) != 0)
    {
      char detail[256];
      int i, i0 = 0, line = 1;
      for (i = 0; expected[i] == recovered[i]; i++)
        if (expected[i] == '\n')
          {
            line++;
            i0 = i + 1;
          }
      snprintf (detail, sizeof (detail), "line %d\n  source : %.*s\n  XML    : %.*s", line,
                (int)strcspn (&expected[i0], "\n") % 100, &expected[i0],
                (int)strcspn (&recovered[i0], "\n") % 100, &recovered[i0]);
      failed ("the source code is not recovered from the XML", detail);
    }

  free (expected);
  free (recovered);
}

/* Open a file for the preprocessor */
static int open_file (char * name, size_t len)
{
#ifdef MFD_CLOEXEC
  /* In memory: this is faster, always has the same name, and nothing is left after a crash */
  int fd = memfd_create ("fuzz", 0);
  snprintf (name, len, "/proc/self/fd/%d", fd);
  return fd;
#else
  const char * tmp = getenv ("TMPDIR");
  snprintf (name, len, "%s/fxtran-fuzz-XXXXXX", tmp ? tmp : "/tmp");
  return mkstemp (name);
#endif
}

int LLVMFuzzerTestOneInput (const uint8_t * data, size_t size)
{
  const fuzz_mode * mode = get_mode ();
  char * text, * xml, * xmlk, file[1024] = "fuzz.F90";
  int fd = -1;

  /* fxtran takes a string */
  if (memchr (data, '\0', size))
    return -1;

  text = (char *)malloc (size + 1);
  memcpy (text, data, size);
  text[size] = '\0';

  if (mode->cpp)
    {
      fd = open_file (file, sizeof (file));
      if ((fd < 0) || (write (fd, data, size) != (ssize_t)size))
        {
          perror (file);
          _exit (2);
        }
    }

  xml = run (fd < 0 ? text : NULL, file, 0);
  if (xml)
    check_source (text, xml);

  if (mode->keep_going)
    {
      xmlk = run (fd < 0 ? text : NULL, file, 1);
      if (xml && ((xmlk == NULL) || (! same (xml, xmlk))))
        failed ("-keep-going changes the result", NULL);
      if (xmlk && (xml == NULL))
        check_source (text, xmlk);
      free (xmlk);
    }

  free (xml);
  free (text);
  if (fd >= 0)
    {
      close (fd);
      if (strncmp (file, "/proc/", 6) != 0)
        unlink (file);
    }

  return 0;
}
