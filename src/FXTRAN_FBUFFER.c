/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

#include <stdio.h>
#include <string.h>

#include "FXTRAN_FBUFFER.h"
#include "FXTRAN_CTYPE.h"
#include "FXTRAN_ENCODING.h"

/* A tab in the XML */
#define TAB "&#009;"
#define TAB_LEN 6

int FXTRAN_FBUFFER_append_escaped_str 
(FXTRAN_FBUFFER * buf, const char * str, int len, 
 int uppercase, int code, int strip_linefeed, 
 int strip_spaces, int in_stmt)
{
  int i;
  int pos0 = FXTRAN_FBUFFER_len (buf), pos1;
  for (i = 0; i < len; i++)
    {
      unsigned char u;
      unsigned int ucode;
      int n;
      char c = str[i];
      switch (c)
        {
          case ' ':
            if (! strip_spaces)
              FXTRAN_FBUFFER_putc (buf, ' ');
          break;
          case '\t':
            if (! strip_spaces)
              FXTRAN_FBUFFER_printf (buf, TAB);
          break;
          case '\n':
            {
              if (strip_linefeed)
                {
                  int j;
                  int len = FXTRAN_FBUFFER_len (buf);
                  if ((len > 0) && (FXTRAN_FBUFFER_cur (buf)[-1] == '\n'))
                    {
                      FXTRAN_FBUFFER_new_line (buf);
                      goto next;
                    }
                  for (j = len-1; j >= 0; j--)
                    if (FXTRAN_FBUFFER_str (buf)[j] == '\n')
                      {
                        buf->cur = buf->str + j + 1;
                        FXTRAN_FBUFFER_new_line (buf);
                        goto next;
                      }
                    else if ((j >= TAB_LEN-1) && (strncmp (&FXTRAN_FBUFFER_str (buf)[j-TAB_LEN+1], TAB, TAB_LEN) == 0))
                      {
                        j -= TAB_LEN-1;
                      }
                    else if (FXTRAN_FBUFFER_str (buf)[j] != ' ')
                      {
                        break;
                      }
		  if (! in_stmt)
                    FXTRAN_FBUFFER_putc (buf, '\n');
                }
	      else
                {
                  FXTRAN_FBUFFER_putc (buf, '\n');
		}
            }
            break;
          case '"':
            FXTRAN_FBUFFER_printf (buf, "&quot;");
            break;
          case '<':
            FXTRAN_FBUFFER_printf (buf, "&lt;");
            break;
          case '>':
            FXTRAN_FBUFFER_printf (buf, "&gt;");
            break;
          case '&':
            FXTRAN_FBUFFER_printf (buf, "&amp;");
            break;
          default:
            u = (unsigned char) c;
            if ((u > 31) && (u < 127))
              {
                if (uppercase)
                  c = FXTRAN_toupper (c);
		if (strip_spaces && code)
                  {
                    int ok = 1;
                    char c1, c2 = c;

                    if (i == 0)
                      {
                        if (buf->pos1oflaststr > 0)
                          {
                            c1 = buf->str[buf->pos1oflaststr-1];
                          }
                        else
                          {
                            ok = 0;
                          }
                      }
                    else
                      {
                        c1 = buf->cur[-1];
                      }
                    
                    if (ok)
                      {
                        if (FXTRAN_isalnum (c1) && (c2 == '('))
                          FXTRAN_FBUFFER_putc (buf, ' ');
                        if ((c1 == ')') && FXTRAN_isalnum (c2))
                          FXTRAN_FBUFFER_putc (buf, ' ');
                      }
                  }
                FXTRAN_FBUFFER_putc (buf, c);
              }
            else if ((u > 127) && ((n = FXTRAN_utf8_char (&str[i], len - i, &ucode)) > 0))
              {
                if ((ucode == 0xFFFE) || (ucode == 0xFFFF)) /* Not allowed in XML */
                  FXTRAN_FBUFFER_printf (buf, "<unknown-char code=\"%u\">?</unknown-char>", ucode);
                else
                  FXTRAN_FBUFFER_printf (buf, "&#%3.3u;", ucode);
                i += n - 1;
              }
            else if ((u >= 127) || (u == 10) || (u == 13))
              {
                FXTRAN_FBUFFER_printf (buf, "&#%3.3d;", u);
              }
            else
              {
                FXTRAN_FBUFFER_printf (buf, "<unknown-char code=\"%d\">?</unknown-char>", u);
              }
	    break;
        }

next:
      continue;

    }
  pos1 = FXTRAN_FBUFFER_len (buf);
  if (pos0 < pos1)
    {
      buf->pos0oflaststr = pos0;
      buf->pos1oflaststr = pos1;
    }
  return 0;
}

int FXTRAN_FBUFFER_printf (FXTRAN_FBUFFER * buf, const char * fmt, ...)
{
  int n;
  va_list ap;
  int size;

  while (1) 
    {
      size = FXTRAN_FBUFFER_spce (buf);

      va_start (ap, fmt);
      n = vsnprintf (buf->cur, size, fmt, ap);
      va_end (ap);

      if (n < 0)
        return -1;

      if (n < size)
        {
          buf->cur += n;
	  buf->cur[0] = 0;
          return n;
	}

      FXTRAN_FBUFFER_extend (buf, n+1);

    }

  return 0;
}

int FXTRAN_FBUFFER_ncat (FXTRAN_FBUFFER * buf, int n, const char * str)
{
  FXTRAN_FBUFFER_extend (buf, n+1);
  memcpy (buf->cur, str, n);
  buf->cur += n;
  buf->cur[0] = 0;
  return n;
}

int FXTRAN_FBUFFER_append (FXTRAN_FBUFFER * buf1, const FXTRAN_FBUFFER * buf2)
{
  return FXTRAN_FBUFFER_ncat (buf1, FXTRAN_FBUFFER_len (buf2), FXTRAN_FBUFFER_str (buf2));
}

