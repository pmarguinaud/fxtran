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

/*
 * OpenMP (-openmp) : only the directives and the clauses whose XML is not the same as with -openmp-target. The
 * others are found in the tables of FXTRAN_OMP_TARGET.c (see next, in FXTRAN_directive_lang).
 */

static int omp_variables (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const char * list_tag)
{
  return FXTRAN_directive_names_list (t, ci, ctx, lang, list_tag, _T(_S(VARIABLE)));
}

/* [memory order] [(variable, ...)] [clause ...] */
static void omp_flush (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  int k = FXTRAN_eat_word (t);

  /* The list would be read as the argument of the clause */
  if (k && (t[k] == '('))
    XAD (FXTRAN_directive_nested (t, ci, ctx, lang, k, 1));

  if (t[0] == '(')
    XAD (omp_variables (t, ci, ctx, lang, "list"));

  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

static void omp_threadprivate (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  omp_variables (t, ci, ctx, lang, _T(_S(LIST)));
}

/* [(name)] [clause ...] */
static void omp_critical (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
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

/* ([prefix, ... :] variable, ...) */
static int omp_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(NAME)), _T(_S(NAME))));
  FXTRAN_EXPECT (')');

  return t - T;
}

/* ([modifier, ...] operator : variable, ...) */
static int omp_reduction (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_operator (t, ci, ctx, lang, _T(_S(PROCEDURE) H _S(NAME))));
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE))));
  FXTRAN_EXPECT (')');

  return t - T;
}

#define D(keyword, tag, args) FXTRAN_DIRECTIVE_ROW (keyword, _T(tag H _S(OPENMP)), args)

static const FXTRAN_directive directives[] =
{
  D (CRITICAL,      _S(CRITICAL),             omp_critical),
  D (ENDCRITICAL,   _S(END) H _S(CRITICAL),   omp_critical),
  D (FLUSH,         _S(FLUSH),                omp_flush),
  D (THREADPRIVATE, _S(THREAD) H _S(PRIVATE), omp_threadprivate),
  { NULL }
};

#undef D

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

static const FXTRAN_clause clauses[] =
{
  C (COPYIN,       omp_list,      NULL),
  C (COPYPRIVATE,  omp_list,      NULL),
  C (FIRSTPRIVATE, omp_list,      NULL),
  C (LASTPRIVATE,  omp_list,      NULL),
  C (PRIVATE,      omp_list,      NULL),
  C (REDUCTION,    omp_reduction, NULL),
  C (SHARED,       omp_list,      NULL),
  { NULL }
};

#undef C

const FXTRAN_directive_lang FXTRAN_omp_lang =
{
  "OpenMP", "$omp", FXTRAN_OMD, _T(_S(BROKEN) H _S(OPENMP)), directives, clauses, &FXTRAN_omp_target_lang
};
