/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_ALLOC_H
#define _FXTRAN_ALLOC_H

#include <stddef.h>

/* Work area for temporary arrays: they are never freed one by one, but all at once when the next
 * statement begins. The stack is not used, since its size is limited, in particular in threads; and
 * nothing is lost after an error (longjmp), because the memory belongs to the context */

struct FXTRAN_xmlctx;

typedef struct FXTRAN_alloc_block
{
  struct FXTRAN_alloc_block * next;
  size_t size, used;
} FXTRAN_alloc_block;

typedef struct FXTRAN_alloc_area
{
  FXTRAN_alloc_block * first, * curr;
} FXTRAN_alloc_area;

/* Position in the work area */
typedef struct FXTRAN_alloc_mark
{
  FXTRAN_alloc_block * block;
  size_t used;
} FXTRAN_alloc_mark;

/* Declare and allocate an array of n elements: alloc (int, K, n); is used as int K[n]; */
#define alloc(type, name, n) \
  type * name = (type *)FXTRAN_alloc (ctx, (size_t)(n) * sizeof (type))

/* Raise an error if there is no memory left */
void * FXTRAN_alloc (struct FXTRAN_xmlctx *, size_t);

/* Recycle the arrays allocated after FXTRAN_alloc_save */
FXTRAN_alloc_mark FXTRAN_alloc_save (struct FXTRAN_xmlctx *);
void FXTRAN_alloc_restore (struct FXTRAN_xmlctx *, FXTRAN_alloc_mark);

/* Recycle all arrays: never call this while a statement is being processed */
void FXTRAN_alloc_release (struct FXTRAN_xmlctx *);

/* Give the memory back to the system */
void FXTRAN_alloc_free (struct FXTRAN_xmlctx *);

#endif
