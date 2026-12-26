/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_XCP_H
#define _FXTRAN_XCP_H

typedef struct FXTRAN_xcp_item
{
  struct FXTRAN_xcp *xcp;
  int c1, c2; 
} FXTRAN_xcp_item;

typedef struct FXTRAN_xcp
{
  struct FXTRAN_xcp *next;
  void *macro;
  int c1, c2; 
  int n;
  FXTRAN_xcp_item s[0];
} FXTRAN_xcp;

typedef struct FXTRAN_xcp_mask_item
{
  int c;       /* Column in the source code, or 0 for the expansion of a macro */
  int c1, c2;  /* Columns of the macro in the source code */
  int d1, d2;  /* Columns of the text removed before this character, or 0 */
  int id;      /* Number of the expansion in the XML, or 0 */
  int did;     /* The same for the text removed */
} FXTRAN_xcp_mask_item;

typedef struct FXTRAN_xcp_mask
{
  int norig, ncode;
  int *orig;
  FXTRAN_xcp_mask_item *code;
} FXTRAN_xcp_mask;


FXTRAN_xcp * FXTRAN_get_xcp (int, int);

void FXTRAN_push_xcp (FXTRAN_xcp *, void *);

void FXTRAN_reset_xcp (void *);

struct FXTRAN_xmlctx;

FXTRAN_xcp_mask *
FXTRAN_delta_back (FXTRAN_xcp * xcp, int len, struct FXTRAN_xmlctx * ctx);

void FXTRAN_cpp_mask_free (FXTRAN_xcp_mask *);
void FXTRAN_xcp_list_free (FXTRAN_xcp *);

#endif

