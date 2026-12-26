/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include "FXTRAN_ENCODING.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const struct
{
  const char * name;
  FXTRAN_encoding encoding;
} names[] =
{
  { "latin-1",    FXTRAN_ENCODING_LATIN1 },
  { "iso-8859-1", FXTRAN_ENCODING_LATIN1 },
  { "utf-8",      FXTRAN_ENCODING_UTF8   },
  { "auto",       FXTRAN_ENCODING_AUTO   },
  { NULL,         FXTRAN_ENCODING_LATIN1 }
};

int FXTRAN_encoding_from_name (const char * name)
{
  int i;
  for (i = 0; names[i].name; i++)
    if (strcasecmp (names[i].name, name) == 0)
      return names[i].encoding;
  return -1;
}

const char * FXTRAN_encoding_name (FXTRAN_encoding encoding)
{
  return encoding == FXTRAN_ENCODING_UTF8 ? "UTF-8" : "ISO-8859-1";
}

int FXTRAN_utf8_char (const char * str, size_t len, unsigned int * pcode)
{
  static const unsigned int min[] = { 0, 0, 0x80, 0x800, 0x10000 };
  const unsigned char * s = (const unsigned char *) str;
  unsigned int code;
  int n, i;

  if (len == 0)
    return 0;

  if (s[0] < 0x80)
    {
      *pcode = s[0];
      return 1;
    }

  if ((s[0] & 0xE0) == 0xC0)
    n = 2, code = s[0] & 0x1F;
  else if ((s[0] & 0xF0) == 0xE0)
    n = 3, code = s[0] & 0x0F;
  else if ((s[0] & 0xF8) == 0xF0)
    n = 4, code = s[0] & 0x07;
  else
    return 0;

  if ((size_t) n > len)
    return 0;

  for (i = 1; i < n; i++)
    {
      if (! FXTRAN_is_continuation_byte (s[i]))
        return 0;
      code = (code << 6) | (s[i] & 0x3F);
    }

  /* Too long, surrogates, out of range */
  if ((code < min[n]) || ((0xD800 <= code) && (code <= 0xDFFF)) || (code > 0x10FFFF))
    return 0;

  *pcode = code;

  return n;
}

int FXTRAN_utf8_count (const char * str, int len)
{
  int i, n = 0;
  for (i = 0; i < len; i++)
    if (! FXTRAN_is_continuation_byte (str[i]))
      n++;
  return n;
}

/* One byte becomes one or two bytes */
static size_t latin1_to_utf8 (char * u, const char * t, size_t len)
{
  size_t i, j;
  for (i = 0, j = 0; i < len; i++)
    {
      unsigned char c = (unsigned char) t[i];
      if (c < 0x80)
        {
          u[j++] = c;
        }
      else
        {
          u[j++] = 0xC0 | (c >> 6);
          u[j++] = 0x80 | (c & 0x3F);
        }
    }
  return j;
}

int FXTRAN_decode_text (char ** ptext, size_t * plen, FXTRAN_encoding encoding, FXTRAN_text_encoding * te)
{
  char * text = *ptext, * t;
  size_t len = *plen, i, high = 0;
  unsigned int code;
  int bom, line = 1, bad = 0;

  for (i = 0; i < len; i++)
    if ((unsigned char) text[i] >= 0x80)
      high++;

  te->encoding = encoding == FXTRAN_ENCODING_LATIN1 ? FXTRAN_ENCODING_LATIN1 : FXTRAN_ENCODING_UTF8;
  te->ascii = high == 0;
  te->bom = 0;

  if (high == 0)
    return 0;

  bom = (len >= 3) && (memcmp (text, "\xEF\xBB\xBF", 3) == 0);

  if ((encoding != FXTRAN_ENCODING_LATIN1) || bom)
    for (i = 0; i < len; )
      {
        int n = FXTRAN_utf8_char (&text[i], len - i, &code);
        if (n == 0)
          {
            bad = line;
            break;
          }
        if (text[i] == '\n')
          line++;
        i += n;
      }
  else
    bad = 1;

  if (bad && (encoding == FXTRAN_ENCODING_UTF8))
    return bad;

  if (! bad)
    {
      te->encoding = FXTRAN_ENCODING_UTF8;
      if (bom)
        {
          te->bom = 1;
          memmove (text, text + 3, len - 3);
          *plen = len - 3;
        }
      return 0;
    }

  te->encoding = FXTRAN_ENCODING_LATIN1;

  t = (char *) malloc (len + high + 2);
  if (t == NULL)
    return -1;

  *plen = latin1_to_utf8 (t, text, len);
  *ptext = t;
  free (text);

  return 0;
}

char * FXTRAN_latin1_filename (const char * name)
{
  size_t len = strlen (name), i, j;
  int ascii = 1;
  char * t = (char *) malloc (len + 1);

  if (t == NULL)
    return NULL;

  for (i = 0, j = 0; i < len; )
    {
      unsigned int code;
      int n = FXTRAN_utf8_char (&name[i], len - i, &code);
      if ((n == 0) || (code > 0xFF))
        break;
      ascii = ascii && (n == 1);
      t[j++] = (char) code;
      i += n;
    }
  t[j] = '\0';

  if (ascii || (i < len))
    {
      free (t);
      return NULL;
    }

  return t;
}
