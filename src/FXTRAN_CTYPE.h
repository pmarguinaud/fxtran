/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_CTYPE_H
#define _FXTRAN_CTYPE_H

/* As ctype.h, for ASCII characters only: the locale has no effect, and the bytes
 * of the other characters, which are negative when char is signed, are allowed */

static inline int FXTRAN_isdigit (int c)
{
  return ('0' <= c) && (c <= '9');
}

static inline int FXTRAN_isalpha (int c)
{
  return (('a' <= c) && (c <= 'z')) || (('A' <= c) && (c <= 'Z'));
}

static inline int FXTRAN_isalnum (int c)
{
  return FXTRAN_isalpha (c) || FXTRAN_isdigit (c);
}

static inline int FXTRAN_isspace (int c)
{
  return (c == ' ') || (('\t' <= c) && (c <= '\r'));
}

static inline int FXTRAN_toupper (int c)
{
  return ('a' <= c) && (c <= 'z') ? c - 'a' + 'A' : c;
}

#endif
