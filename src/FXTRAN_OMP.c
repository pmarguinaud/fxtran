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

static int omp_variables (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const char * list_tag)
{
  return FXTRAN_directive_names_list (t, ci, ctx, lang, list_tag, _T(_S(VARIABLE)));
}

static void omp_flush (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    omp_variables (t, ci, ctx, lang, "list");
}

static void omp_threadprivate (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  omp_variables (t, ci, ctx, lang, _T(_S(LIST)));
}

static int omp_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return FXTRAN_directive_names_list (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(NAME)), _T(_S(NAME)));
}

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

#define CLAUSES FXTRAN_directive_clauses
#define OPTIONAL_NAME FXTRAN_directive_optional_name

#define D(keyword, tag, args) FXTRAN_DIRECTIVE_ROW (keyword, _T(tag H _S(OPENMP)), args)

static const FXTRAN_directive directives[] =
{
  D (ATOMIC,               _S(ATOMIC),                                    CLAUSES),
  D (CRITICAL,             _S(CRITICAL),                                  OPTIONAL_NAME),
  D (DO,                   _S(DO),                                        CLAUSES),
  D (DOSIMD,               _S(DO) H _S(SIMD),                             CLAUSES),
  D (ENDCRITICAL,          _S(END) H _S(CRITICAL),                        OPTIONAL_NAME),
  D (ENDDO,                _S(END) H _S(DO),                              CLAUSES),
  D (ENDDOSIMD,            _S(END) H _S(DO) H _S(SIMD),                   CLAUSES),
  D (ENDMASTER,            _S(END) H _S(MASTER),                          CLAUSES),
  D (ENDORDERED,           _S(END) H _S(ORDERED),                         CLAUSES),
  D (ENDPARALLEL,          _S(END) H _S(PARALLEL),                        CLAUSES),
  D (ENDPARALLELDO,        _S(END) H _S(PARALLEL) H _S(DO),               CLAUSES),
  D (ENDPARALLELSECTIONS,  _S(END) H _S(PARALLEL) H _S(SECTIONS),         CLAUSES),
  D (ENDPARALLELWORKSHARE, _S(END) H _S(PARALLEL) H _S(WORK) H _S(SHARE), CLAUSES),
  D (ENDSECTIONS,          _S(END) H _S(SECTIONS),                        CLAUSES),
  D (ENDSINGLE,            _S(END) H _S(SINGLE),                          CLAUSES),
  D (ENDWORKSHARE,         _S(END) H _S(WORK) H _S(SHARE),                CLAUSES),
  D (FLUSH,                _S(FLUSH),                                     omp_flush),
  D (MASTER,               _S(MASTER),                                    CLAUSES),
  D (ORDERED,              _S(ORDERED),                                   CLAUSES),
  D (PARALLEL,             _S(PARALLEL),                                  CLAUSES),
  D (PARALLELDO,           _S(PARALLEL) H _S(DO),                         CLAUSES),
  D (PARALLELSECTIONS,     _S(PARALLEL) H _S(SECTIONS),                   CLAUSES),
  D (PARALLELWORKSHARE,    _S(PARALLEL) H _S(WORK) H _S(SHARE),           CLAUSES),
  D (SECTIONS,             _S(SECTIONS),                                  CLAUSES),
  D (SINGLE,               _S(SINGLE),                                    CLAUSES),
  D (THREADPRIVATE,        _S(THREAD) H _S(PRIVATE),                      omp_threadprivate),
  D (WORKSHARE,            _S(WORK) H _S(SHARE),                          CLAUSES),
  { NULL }
};

#undef D

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

static const FXTRAN_clause clauses[] =
{
  C (COPYIN,       omp_list,               NULL),
  C (COPYPRIVATE,  omp_list,               NULL),
  C (DEFAULT,      FXTRAN_clause_type,     NULL),
  C (FIRSTPRIVATE, omp_list,               NULL),
  C (IF,           FXTRAN_clause_expr,     NULL),
  C (LASTPRIVATE,  omp_list,               NULL),
  C (NOWAIT,       NULL,                   NULL),
  C (NUM_THREADS,  FXTRAN_clause_expr,     NULL),
  C (ORDERED,      NULL,                   NULL),
  C (PRIVATE,      omp_list,               NULL),
  C (REDUCTION,    omp_reduction,          NULL),
  C (SCHEDULE,     FXTRAN_clause_schedule, NULL),
  C (SHARED,       omp_list,               NULL),
  { NULL }
};

#undef C

const FXTRAN_directive_lang FXTRAN_omp_lang =
{
  "OpenMP", "$omp", FXTRAN_OMD, _T(_S(BROKEN) H _S(OPENMP)), directives, clauses
};

