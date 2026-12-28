/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <string.h>

#include "FXTRAN_DIRECTIVE.h"
#include "FXTRAN_MASK.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_CHARINFO.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"

/* What is accepted in the parentheses of a clause */
enum
{
  ACC_LIST        = 1,  /* list of expressions, or common blocks, with a tag for the list */
  ACC_PREFIX      = 2,  /* word, ... : before the first expression, without a tag */
  ACC_PREFIX_EACH = 4,  /* word : before each expression, without a tag */
  ACC_STAR        = 8,  /* * instead of an expression */
  ACC_SEVERAL     = 16  /* the same as ACC_LIST, without a tag for the list */
};

/* Length of word : or, if there may be several words, of word, ... : */
static int acc_prefix (const char * t, int several)
{
  int n = 0;

  while (1)
    {
      int k = FXTRAN_eat_word (&t[n]);
      if (k == 0)
        return 0;
      n += k;
      if (t[n] == ':')
        return n+1;
      if ((! several) || (t[n] != ','))
        return 0;
      n++;
    }
}

/* Expressions and the ) which follows */
static int acc_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                      const FXTRAN_directive_lang * lang, int flags, const char * list_tag)
{
  const char * T = t;

  if (flags & ACC_PREFIX)
    XAD (acc_prefix (t, 1));

  if (flags & ACC_LIST)
    XST (list_tag ? list_tag : _T(_S(EXPR) H _S(LIST)));

  while (1)
    {
      int k, kp;

      if (flags & ACC_PREFIX_EACH)
        XAD (acc_prefix (t, 0));

      kp = FXTRAN_str_at_level (t, ci, ")", 0);
      k = flags & (ACC_LIST | ACC_SEVERAL) ? FXTRAN_str_at_level_ir (t, ci, ",", 1, kp) : 0;

      if (k == 0)
        k = kp;

      if ((flags & ACC_STAR) && (t[0] == '*'))
        {
          XST (_T(_S(SIZE)));
          XAD (1);
          XET ();
        }
      else if ((flags & (ACC_LIST | ACC_SEVERAL)) && (t[0] == '/'))
        {
          XAD (FXTRAN_directive_common (t, ci, ctx));
        }
      else
        {
          FXTRAN_expr (t, ci, k-1, ctx);
          XAD (k-1);
        }

      if ((! (flags & (ACC_LIST | ACC_SEVERAL))) || (t[0] != ','))
        break;

      XAD (1);
    }

  if (flags & ACC_LIST)
    XET ();

  FXTRAN_EXPECT (')');

  return t - T;
}

static int acc_exprs_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                           const FXTRAN_directive_lang * lang, int flags, const char * list_tag)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (acc_exprs (t, ci, ctx, lang, flags, list_tag));

  return t - T;
}

static int acc_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, 0, NULL);
}

/* (word : expr) */
static int acc_prefix_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, ACC_PREFIX_EACH, NULL);
}

/* (expr, ...) */
static int acc_several_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                              const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, ACC_SEVERAL, NULL);
}

/* [(expr, ...)] : for SELF, a condition or, with UPDATE, a list of variables */
static int acc_optional_several_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                       const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return t[0] == '(' ? acc_exprs_list (t, ci, ctx, lang, ACC_SEVERAL, NULL) : 0;
}

static int acc_optional_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                              const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return t[0] == '(' ? acc_exprs_list (t, ci, ctx, lang, 0, NULL) : 0;
}

static int acc_optional_prefix_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return t[0] == '(' ? acc_exprs_list (t, ci, ctx, lang, ACC_PREFIX_EACH | ACC_SEVERAL, NULL) : 0;
}

static int acc_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, ACC_LIST, clause->list_tag);
}

static int acc_prefix_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, ACC_LIST | ACC_PREFIX, clause->list_tag);
}

static int acc_tile (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return acc_exprs_list (t, ci, ctx, lang, ACC_LIST | ACC_STAR, clause->list_tag);
}

/* [(*)] or [(device, ...)] */
static int acc_device_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  if (t[0] != '(')
    return 0;

  XAD (1);

  if (t[0] == '*')
    {
      XAD (1);
    }
  else
    {
      XST (_T(_S(DEVICE) H _S(LIST)));
      while ((k = FXTRAN_eat_word (t)))
        {
          XST (_T(_S(DEVICE) H _S(NAME)));
          XAD (k);
          XET ();
          if (t[0] == ',')
            XAD (1);
        }
      XET ();
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

static int acc_reduction (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_operator (t, ci, ctx, lang, _T(_S(PROCEDURE) H _S(NAME))));
  XAD (acc_exprs (t, ci, ctx, lang, ACC_LIST, NULL));

  return t - T;
}

static int acc_default (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                        const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  if (t[0] == '(')
    {
      XAD (1);
      XAD (FXTRAN_eat_word (t));
      FXTRAN_EXPECT (')');
    }

  return t - T;
}

/* [([devnum : expr :] [queues :] expr, ...)] */
static int acc_wait (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int i, n, k;

  if (t[0] != '(')
    return 0;

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  for (i = 0, n = 0; i < k; i++)
    if (t[i] == ':')
      n++;

  if (n > 3)
    FXTRAN_THROW ("Malformed %s directive", lang->name);

  XAD (1);

  if (n >= 1)
    {
      XAD (FXTRAN_eat_word (t));
      FXTRAN_EXPECT (':');
    }
  if (n >= 2)
    {
      k = FXTRAN_str_at_level (t, ci, ":", 1);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD (k);
    }
  if (n >= 3)
    {
      XAD (FXTRAN_eat_word (t));
      FXTRAN_EXPECT (':');
    }

  XAD (acc_exprs (t, ci, ctx, lang, ACC_LIST, NULL));

  return t - T;
}

/* (name) or (string) */
static int acc_bind (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');

  if (FXTRAN_isalpha (t[0]))
    {
      k = FXTRAN_eat_word (t);
      XNT (_T(_S(NAME)), k);
      XAD (k);
    }
  else
    {
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD (k-1);
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

static void acc_routine (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                         const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    {
      int k;
      XAD (1);
      k = FXTRAN_eat_word (t);
      XNT (_T(_S(NAME)), k);
      XAD (k);
      if (t[0] != ')')
        FXTRAN_THROW ("Malformed %s directive", lang->name);
      XAD (1);
    }

  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

static void acc_cache (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    acc_exprs_list (t, ci, ctx, lang, ACC_LIST | ACC_PREFIX, NULL);
}

static void acc_wait_directive (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                const FXTRAN_directive_lang * lang)
{
  XAD (acc_wait (t, ci, ctx, lang, NULL));
  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

#define CLAUSES FXTRAN_directive_clauses
#define VARIABLES _T(_S(VARIABLE) H _S(LIST))
#define SIZES _T(_S(SIZE) H _S(EXPR) H _S(LIST))

#define D(keyword, tag, args) FXTRAN_DIRECTIVE_ROW (keyword, _T(tag H _S(OPENACC)), args)

static const FXTRAN_directive directives[] =
{
  D (ATOMIC,          _S(ATOMIC),                        NULL),
  D (CACHE,           _S(CACHE),                         acc_cache),
  D (DATA,            _S(DATA),                          CLAUSES),
  D (DECLARE,         _S(DECLARE),                       CLAUSES),
  D (ENDATOMIC,       _S(END) H _S(ATOMIC),              CLAUSES),
  D (ENDDATA,         _S(END) H _S(DATA),                CLAUSES),
  D (ENDHOST_DATA,    _S(END) H _S(HOST) H _S(DATA),     CLAUSES),
  D (ENDKERNELS,      _S(END) H _S(KERNELS),             CLAUSES),
  D (ENDKERNELSLOOP,  _S(END) H _S(KERNELS) H _S(LOOP),  CLAUSES),
  D (ENDLOOP,         _S(END) H _S(LOOP),                CLAUSES),
  D (ENDPARALLEL,     _S(END) H _S(PARALLEL),            CLAUSES),
  D (ENDPARALLELLOOP, _S(END) H _S(PARALLEL) H _S(LOOP), CLAUSES),
  D (ENDSERIAL,       _S(END) H _S(SERIAL),              CLAUSES),
  D (ENDSERIALLOOP,   _S(END) H _S(SERIAL) H _S(LOOP),   CLAUSES),
  D (ENTERDATA,       _S(ENTER) H _S(DATA),              CLAUSES),
  D (EXITDATA,        _S(EXIT) H _S(DATA),               CLAUSES),
  D (HOST_DATA,       _S(HOST) H _S(DATA),               CLAUSES),
  D (INIT,            _S(INIT),                          CLAUSES),
  D (KERNELS,         _S(KERNELS),                       CLAUSES),
  D (KERNELSLOOP,     _S(KERNELS) H _S(LOOP),            CLAUSES),
  D (LOOP,            _S(LOOP),                          CLAUSES),
  D (PARALLEL,        _S(PARALLEL),                      CLAUSES),
  D (PARALLELLOOP,    _S(PARALLEL) H _S(LOOP),           CLAUSES),
  D (ROUTINE,         _S(ROUTINE),                       acc_routine),
  D (SERIAL,          _S(SERIAL),                        CLAUSES),
  D (SERIALLOOP,      _S(SERIAL) H _S(LOOP),             CLAUSES),
  D (SET,             _S(SET),                           CLAUSES),
  D (SHUTDOWN,        _S(SHUTDOWN),                      CLAUSES),
  D (UPDATE,          _S(UPDATE),                        CLAUSES),
  D (WAIT,            _S(WAIT),                          acc_wait_directive),
  { NULL }
};

#undef D

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

static const FXTRAN_clause clauses[] =
{
  C (ASYNC,              acc_optional_expr,          NULL),
  C (ATTACH,             acc_prefix_list,            VARIABLES),
  C (AUTO,               NULL,                       NULL),
  C (BIND,               acc_bind,                   NULL),
  C (COLLAPSE,           acc_prefix_expr,            NULL),
  C (COPY,               acc_prefix_list,            VARIABLES),
  C (COPYIN,             acc_prefix_list,            VARIABLES),
  C (COPYOUT,            acc_prefix_list,            VARIABLES),
  C (CREATE,             acc_prefix_list,            VARIABLES),
  C (DEFAULT,            acc_default,                NULL),
  C (DEFAULT_ASYNC,      acc_expr,                   NULL),
  C (DELETE,             acc_prefix_list,            VARIABLES),
  C (DETACH,             acc_prefix_list,            VARIABLES),
  C (DEVICE,             acc_list,                   VARIABLES),
  C (DEVICEPTR,          acc_prefix_list,            VARIABLES),
  C (DEVICE_NUM,         acc_expr,                   NULL),
  C (DEVICE_RESIDENT,    acc_list,                   VARIABLES),
  C (DEVICE_TYPE,        acc_device_type,            NULL),
  C (DTYPE,              acc_device_type,            NULL),
  C (FINALIZE,           NULL,                       NULL),
  C (FIRSTPRIVATE,       acc_prefix_list,            VARIABLES),
  C (GANG,               acc_optional_prefix_expr,   NULL),
  C (HOST,               acc_list,                   VARIABLES),
  C (IF,                 acc_expr,                   NULL),
  C (IF_PRESENT,         NULL,                       NULL),
  C (INDEPENDENT,        NULL,                       NULL),
  C (LINK,               acc_list,                   VARIABLES),
  C (NOHOST,             NULL,                       NULL),
  C (NO_CREATE,          acc_prefix_list,            VARIABLES),
  C (NUM_GANGS,          acc_several_exprs,          NULL),
  C (NUM_WORKERS,        acc_expr,                   NULL),
  C (PCOPY,              acc_prefix_list,            VARIABLES),
  C (PCOPYIN,            acc_prefix_list,            VARIABLES),
  C (PCOPYOUT,           acc_prefix_list,            VARIABLES),
  C (PCREATE,            acc_prefix_list,            VARIABLES),
  C (PRESENT,            acc_prefix_list,            VARIABLES),
  C (PRESENT_OR_COPY,    acc_prefix_list,            VARIABLES),
  C (PRESENT_OR_COPYIN,  acc_prefix_list,            VARIABLES),
  C (PRESENT_OR_COPYOUT, acc_prefix_list,            VARIABLES),
  C (PRESENT_OR_CREATE,  acc_prefix_list,            VARIABLES),
  C (PRIVATE,            acc_prefix_list,            VARIABLES),
  C (REDUCTION,          acc_reduction,              NULL),
  C (SELF,               acc_optional_several_exprs, NULL),
  C (SEQ,                NULL,                       NULL),
  C (TILE,               acc_tile,                   SIZES),
  C (USE_DEVICE,         acc_prefix_list,            VARIABLES),
  C (VECTOR,             acc_optional_prefix_expr,   NULL),
  C (VECTOR_LENGTH,      acc_expr,                   NULL),
  C (WAIT,               acc_wait,                   NULL),
  C (WORKER,             acc_optional_prefix_expr,   NULL),
  { NULL }
};

#undef C

const FXTRAN_directive_lang FXTRAN_acc_lang =
{
  "OpenACC", "$acc", FXTRAN_ACC, _T(_S(BROKEN) H _S(OPENACC)), directives, clauses, NULL
};

