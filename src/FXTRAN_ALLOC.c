/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <stdlib.h>

#include "FXTRAN_ALLOC.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_ERROR.h"

/* With the address sanitizer, detect accesses outside of the arrays */
#if defined (__has_feature) /* Clang */
#if __has_feature (address_sanitizer) && ! defined (__SANITIZE_ADDRESS__)
#define __SANITIZE_ADDRESS__
#endif
#endif

#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/asan_interface.h>
#define REDZONE 32
#define poison(p, n)   ASAN_POISON_MEMORY_REGION (p, n)
#define unpoison(p, n) ASAN_UNPOISON_MEMORY_REGION (p, n)
#else
#define REDZONE 0
#define poison(p, n)
#define unpoison(p, n)
#endif

#define ALIGN 16
#define round_up(n) (((n) + ALIGN - 1) / ALIGN * ALIGN)

#define HEADER round_up (sizeof (FXTRAN_alloc_block))
#define MINSIZE (64 * 1024 - HEADER)

#define block_data(b) ((char *)(b) + HEADER)

static void free_blocks (FXTRAN_alloc_block * b)
{
  while (b)
    {
      FXTRAN_alloc_block * next = b->next;
      free (b);
      b = next;
    }
}

void * FXTRAN_alloc (FXTRAN_xmlctx * ctx, size_t n)
{
  FXTRAN_alloc_area * area = &ctx->alloc_area;
  FXTRAN_alloc_block * b = area->curr;
  size_t need = round_up (n) + REDZONE;
  char * p;

  if (need < n)
    FXTRAN_THROW ("Cannot allocate memory");

  if ((b == NULL) || (b->size - b->used < need))
    {
      FXTRAN_alloc_block ** pb = b ? &b->next : &area->first;

      /* Take the next block if it is large enough, otherwise replace all next blocks by a larger one */
      if ((*pb == NULL) || ((*pb)->size < need))
        {
          size_t size = b ? 2 * b->size : MINSIZE;

          if (size < need)
            size = need;

          free_blocks (*pb);
          *pb = (size + HEADER > size) ? (FXTRAN_alloc_block *)malloc (HEADER + size) : NULL;

          if (*pb == NULL)
            FXTRAN_THROW ("Cannot allocate memory");

          (*pb)->next = NULL;
          (*pb)->size = size;
          poison (block_data (*pb), size);
        }

      b = area->curr = *pb;
      b->used = 0;
    }

  p = block_data (b) + b->used;
  b->used += need;
  unpoison (p, n);

  return p;
}

FXTRAN_alloc_mark FXTRAN_alloc_save (FXTRAN_xmlctx * ctx)
{
  FXTRAN_alloc_mark mark;
  mark.block = ctx->alloc_area.curr;
  mark.used  = mark.block ? mark.block->used : 0;
  return mark;
}

void FXTRAN_alloc_restore (FXTRAN_xmlctx * ctx, FXTRAN_alloc_mark mark)
{
  FXTRAN_alloc_area * area = &ctx->alloc_area;

  /* The next blocks are kept, and are emptied when they are used again */
  area->curr = mark.block;

  if (mark.block)
    {
      poison (block_data (mark.block) + mark.used, mark.block->size - mark.used);
      mark.block->used = mark.used;
    }
}

void FXTRAN_alloc_release (FXTRAN_xmlctx * ctx)
{
  FXTRAN_alloc_mark mark = { NULL, 0 };
  FXTRAN_alloc_restore (ctx, mark);
}

void FXTRAN_alloc_free (FXTRAN_xmlctx * ctx)
{
  FXTRAN_alloc_release (ctx);
  free_blocks (ctx->alloc_area.first);
  ctx->alloc_area.first = NULL;
}
