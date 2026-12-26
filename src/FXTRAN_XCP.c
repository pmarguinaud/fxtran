/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include "FXTRAN_XCP.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_XML.h"

#include <string.h>
#include <stdlib.h>

/* Length of the replacement text */
static int
expansion_len (FXTRAN_xcp * xcp)
{
  int len = 0;
  int i;
  for (i = 0; i < xcp->n; i++)
    {
      FXTRAN_xcp_item *xci = &xcp->s[i];
      if (xci->c1 < 0)
        len += strlen ((char *) xci->xcp + xci->c2);
      else
        len += xci->c2 - xci->c1;
    }
  return len;
}

static FXTRAN_xcp_mask *
FXTRAN_get_xcp_mask (int norig, int ncode)
{
  FXTRAN_xcp_mask * cpp_mask =
    (FXTRAN_xcp_mask *) calloc (1, sizeof (FXTRAN_xcp_mask) +
				   sizeof (FXTRAN_xcp_mask_item) * (ncode+1) +
				   sizeof (int) * (norig+1));
  cpp_mask->norig = norig;
  cpp_mask->ncode = ncode;
  cpp_mask->code = (FXTRAN_xcp_mask_item *) (cpp_mask + 1);
  cpp_mask->orig = (int *) (cpp_mask->code + ncode + 1);

  return cpp_mask;
}

/* Relate the columns of a preprocessed line (len characters) to the columns of the source code.
 * The preprocessor has replaced the characters [c1,c2[ by some text, which may be empty (removed
 * comments, escaped newlines, macros with an empty expansion). Go back from the last replacement
 * to the first */
FXTRAN_xcp_mask *
FXTRAN_delta_back (FXTRAN_xcp * xcp, int len, struct FXTRAN_xmlctx * ctx)
{
  int *p0; /* Column (from 1) in the preprocessed line, or 0 for replaced characters */
  int i, j, len0, kc1, kc2;
  FXTRAN_xcp_mask * cpp_mask;

  if (xcp == NULL)
    return NULL;

  len0 = len;
  p0 = (int *) malloc (sizeof (int) * (len0 + 1));
  for (i = 0; i < len0; i++)
    p0[i] = i + 1;

  for (; xcp; xcp = xcp->next)
    {
      int lenx = expansion_len (xcp);
      int leno = xcp->c2 - xcp->c1;
      int len1 = len0 + leno - lenx;
      int *p1;

      if ((xcp->c1 < 0) || (leno < 0) || (xcp->c1 + lenx > len0))
        {
          free (p0);
          FXTRAN_ABORT ("cpp hacking failed");
        }

      p1 = (int *) malloc (sizeof (int) * (len1 + 1));
      memcpy (p1, p0, sizeof (int) * xcp->c1);
      memset (p1 + xcp->c1, 0, sizeof (int) * leno);
      memcpy (p1 + xcp->c2, p0 + xcp->c1 + lenx, sizeof (int) * (len0 - xcp->c1 - lenx));

      free (p0);
      p0 = p1;
      len0 = len1;
    }

  cpp_mask = FXTRAN_get_xcp_mask (len0, len);

  /* j is the next character of the preprocessed line ; [kc1,kc2] was replaced before it */
  for (i = 0, j = 0, kc1 = kc2 = 0; i <= len0; i++)
    {
      int c = i < len0 ? p0[i] : len + 1;

      if (i < len0)
        cpp_mask->orig[i] = c;

      if (c == 0)
        {
          if (kc1 == 0)
            kc1 = i + 1;
          kc2 = i + 1;
          continue;
        }

      if (j < c - 1)
        {
          int id = ++ctx->cpp_id;
          for (; j < c - 1; j++)
            {
              cpp_mask->code[j].c1 = kc1;
              cpp_mask->code[j].c2 = kc2;
              cpp_mask->code[j].id = id;
            }
        }
      else if (kc1 > 0) /* Replaced by nothing */
        {
          cpp_mask->code[j].d1 = kc1;
          cpp_mask->code[j].d2 = kc2;
          cpp_mask->code[j].did = ++ctx->cpp_id;
        }

      if (i < len0)
        cpp_mask->code[j].c = i + 1;

      j = c;
      kc1 = kc2 = 0;
    }

  free (p0);

  return cpp_mask;
}

void FXTRAN_cpp_mask_free (FXTRAN_xcp_mask * cpp_mask)
{
  free (cpp_mask);
}

void FXTRAN_xcp_list_free (FXTRAN_xcp * xcp)
{
  FXTRAN_xcp * xcp1;
  for (; xcp;)
    {
      xcp1 = xcp->next;
      free (xcp);
      xcp = xcp1;
    }
}
