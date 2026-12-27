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

/* a, b(1:n), c%x : until ) */
static int omp_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                      const FXTRAN_directive_lang * lang)
{
  const char * T = t;

  while (t[0] != ')')
    {
      int kp = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);
      int kc = FXTRAN_str_at_level_ir (t, ci, ",", ci->parens, kp);

      if (! kc)
        kc = kp;

      FXTRAN_expr (t, ci, kc-1, ctx);
      XAD (kc-1);

      if (t[0] == ',')
        XAD (1);
      else if (t[0] != ')')
        FXTRAN_THROW ("Malformed %s clause", lang->name);
    }

  return t - T;
}

/* Words before a colon, if there is one : always, tofrom : */
static int omp_prefixes (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                         const FXTRAN_directive_lang * lang)
{
  const char * T = t;
  int kp = FXTRAN_str_at_level (t, ci, ")", 0);
  int k = FXTRAN_str_at_level_ir (t, ci, ":", 1, kp);

  if (k == 0)
    return 0;

  while (t[0] != ':')
    {
      k = FXTRAN_eat_word (t);
      if (k == 0)
        FXTRAN_THROW ("Malformed %s clause; expected a word", lang->name);
      XST (_T(_S(PREFIX)));
      XAD (k);
      XET ();
      if (t[0] == ',')
        XAD (1);
      else if (t[0] != ':')
        FXTRAN_THROW ("Malformed %s clause", lang->name);
    }

  XAD (1);

  return t - T;
}

/* ([prefix, ... :] expr, ...) */
static int omp_map (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                    const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (omp_prefixes (t, ci, ctx, lang));
  XST (_T(_S(EXPR) H _S(LIST)));
  XAD (omp_exprs (t, ci, ctx, lang));
  XET ();
  FXTRAN_EXPECT (')');

  return t - T;
}

/* The same, without a tag for the list */
static int omp_lastprivate (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (omp_prefixes (t, ci, ctx, lang));
  XAD (omp_exprs (t, ci, ctx, lang));
  FXTRAN_EXPECT (')');

  return t - T;
}

/* ([prefix :] expr) */
static int omp_prefix_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');

  k = FXTRAN_str_at_level (t, ci, ")", 0);
  k = FXTRAN_str_at_level_ir (t, ci, ":", 1, k);
  if (k && (FXTRAN_eat_word (t) != k-1))
    FXTRAN_THROW ("Malformed %s clause; expected a single word before `:'", lang->name);

  XAD (omp_prefixes (t, ci, ctx, lang));
  k = FXTRAN_str_at_level (t, ci, ")", 0);
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD (k);

  return t - T;
}

/* [(expr, ...)] */
static int omp_expr_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  if (t[0] == '(')
    {
      XAD (1);
      XST (_T(_S(EXPR) H _S(LIST)));
      XAD (omp_exprs (t, ci, ctx, lang));
      XAD (1);
      XET ();
    }

  return t - T;
}

/* ([[modifier,] type :] expr, ...) */
static int omp_type_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                           const FXTRAN_directive_lang * lang, const char * modifier_tag)
{
  const char * T = t;
  int kp, k, km;

  FXTRAN_EXPECT ('(');

  kp = FXTRAN_str_at_level (t, ci, ")", 0);
  k = FXTRAN_str_at_level_ir (t, ci, ":", 1, kp);

  if (k)
    {
      km = modifier_tag ? FXTRAN_str_at_level_ir (t, ci, ",", 1, k) : 0;
      if (km)
        {
          XST (modifier_tag);
          XAD (km-1);
          XET ();
          XAD (1);
        }
      XNT (_T(_S(TYPE)), k-km-1);
      XAD (k-km);
    }

  XST (_T(_S(EXPR) H _S(LIST)));
  XAD (omp_exprs (t, ci, ctx, lang));
  XET ();

  FXTRAN_EXPECT (')');

  return t - T;
}

static int omp_depend (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return omp_type_exprs (t, ci, ctx, lang, _T(_S(DEPEND) H _S(MODIFIER)));
}

static int omp_doacross (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                         const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return omp_type_exprs (t, ci, ctx, lang, NULL);
}

static int omp_reduction (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');

  k = FXTRAN_eat_word (t);

  if (k && (t[k] == ','))
    {
      XNT (_T(_S(MODIFIER) H _S(NAME)), k);
      XAD (k+1);
    }

  XAD (FXTRAN_directive_operator (t, ci, ctx, lang, _T(_S(OPERATOR))));
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE))));
  FXTRAN_EXPECT (')');

  return t - T;
}

/* (variable, ... [: alignment]) */
static int omp_aligned (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                        const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE))));

  if (t[0] == ':')
    {
      int k;
      XAD (1);
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD (k-1);
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

static int is_linear_modifier (const char * t, int k)
{
  return ((k == 3) && (strncmp (t, "REF", 3) == 0)) ||
         ((k == 3) && (strncmp (t, "VAL", 3) == 0)) ||
         ((k == 4) && (strncmp (t, "UVAL", 4) == 0)) ||
         ((k == 4) && (strncmp (t, "STEP", 4) == 0));
}

/* (variable, ... [: step]) or (variable, ... : modifier, ...) */
static int omp_linear (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE))));

  if (t[0] == ':')
    {
      XAD (1);

      if (is_linear_modifier (t, FXTRAN_eat_word (t)))
        {
          /* OpenMP 5.2 modifier list */
          XST (_T(_S(MODIFIER) H _S(LIST)));
          while (t[0] != ')')
            {
              int step;

              k = FXTRAN_eat_word (t);
              if (k == 0)
                FXTRAN_THROW ("Malformed %s clause; expected a word", lang->name);
              step = (k == 4) && (strncmp (t, "STEP", 4) == 0);

              XST (_T(_S(MODIFIER)));
              XST (_T(_S(NAME)));
              XAD (k);
              XET ();
              if (step && (t[0] == '('))
                {
                  k = FXTRAN_str_at_level (t, ci, ")", ci->parens);
                  XAD (1);
                  FXTRAN_expr (t, ci, k-2, ctx);
                  XAD (k-1);
                }
              XET ();

              if (t[0] == ',')
                XAD (1);
              else if (t[0] != ')')
                FXTRAN_THROW ("Malformed %s clause", lang->name);
            }
          XET ();
        }
      else
        {
          k = FXTRAN_str_at_level (t, ci, ")", 0);
          FXTRAN_expr (t, ci, k-1, ctx);
          XAD (k-1);
        }
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

static int omp_variables (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang)
{
  return FXTRAN_directive_names_list (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE) H _S(NAME)));
}

static int omp_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return omp_variables (t, ci, ctx, lang);
}

static void omp_names (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  omp_variables (t, ci, ctx, lang);
}

static void omp_optional_names (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    omp_variables (t, ci, ctx, lang);
}

static void omp_critical (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    {
      int k;
      XAD (1);
      k = FXTRAN_eat_word (t);
      if (k == 0)
        FXTRAN_THROW ("Malformed CRITICAL label");
      XST (_T(_S(NAME)));
      XAD (k);
      XET ();
      if (t[0] != ')')
        FXTRAN_THROW ("Malformed CRITICAL label");
    }
}

static void omp_flush (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  omp_expr_list (t, ci, ctx, lang, NULL);
}

#define CLAUSES FXTRAN_directive_clauses

#define D(keyword, tag, args) FXTRAN_DIRECTIVE_ROW (keyword, _T(tag H _S(OPENMP)), args)

static const FXTRAN_directive directives[] =
{
  D (ALLOCATORS,                             _S(ALLOCATORS),                                                                       CLAUSES),
  D (ASSUME,                                 _S(ASSUME),                                                                           CLAUSES),
  D (ASSUMES,                                _S(ASSUMES),                                                                          CLAUSES),
  D (ATOMIC,                                 _S(ATOMIC),                                                                           CLAUSES),
  D (BARRIER,                                _S(BARRIER),                                                                          CLAUSES),
  D (CRITICAL,                               _S(CRITICAL),                                                                         omp_critical),
  D (DECLARE,                                _S(DECLARE),                                                                          CLAUSES),
  D (DECLARETARGET,                          _S(DECLARE) H _S(TARGET),                                                             omp_optional_names),
  D (DEPOBJ,                                 _S(DEPOBJ),                                                                           omp_names),
  D (DISTRIBUTE,                             _S(DISTRIBUTE),                                                                       CLAUSES),
  D (DISTRIBUTEPARALLELDO,                   _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                                               CLAUSES),
  D (DISTRIBUTEPARALLELDOSIMD,               _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),                                    CLAUSES),
  D (DISTRIBUTESIMD,                         _S(DISTRIBUTE) H _S(SIMD),                                                            CLAUSES),
  D (DO,                                     _S(DO),                                                                               CLAUSES),
  D (DOSIMD,                                 _S(DO) H _S(SIMD),                                                                    CLAUSES),
  D (ENDALLOCATORS,                          _S(END) H _S(ALLOCATORS),                                                             CLAUSES),
  D (ENDASSUME,                              _S(END) H _S(ASSUME),                                                                 CLAUSES),
  D (ENDATOMIC,                              _S(END) H _S(ATOMIC),                                                                 CLAUSES),
  D (ENDCRITICAL,                            _S(END) H _S(CRITICAL),                                                               omp_critical),
  D (ENDDECLARETARGET,                       _S(END) H _S(DECLARE) H _S(TARGET),                                                   CLAUSES),
  D (ENDDISTRIBUTE,                          _S(END) H _S(DISTRIBUTE),                                                             CLAUSES),
  D (ENDDISTRIBUTEPARALLELDO,                _S(END) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                                     CLAUSES),
  D (ENDDISTRIBUTEPARALLELDOSIMD,            _S(END) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),                          CLAUSES),
  D (ENDDISTRIBUTESIMD,                      _S(END) H _S(DISTRIBUTE) H _S(SIMD),                                                  CLAUSES),
  D (ENDDO,                                  _S(END) H _S(DO),                                                                     CLAUSES),
  D (ENDDOSIMD,                              _S(END) H _S(DO) H _S(SIMD),                                                          CLAUSES),
  D (ENDLOOP,                                _S(END) H _S(LOOP),                                                                   CLAUSES),
  D (ENDMASKED,                              _S(END) H _S(MASKED),                                                                 CLAUSES),
  D (ENDMASKEDTASKLOOP,                      _S(END) H _S(MASKED) H _S(TASKLOOP),                                                  CLAUSES),
  D (ENDMASKEDTASKLOOPSIMD,                  _S(END) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                       CLAUSES),
  D (ENDMASTER,                              _S(END) H _S(MASTER),                                                                 CLAUSES),
  D (ENDMASTERTASKLOOP,                      _S(END) H _S(MASTER) H _S(TASKLOOP),                                                  CLAUSES),
  D (ENDMASTERTASKLOOPSIMD,                  _S(END) H _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                                       CLAUSES),
  D (ENDORDERED,                             _S(END) H _S(ORDERED),                                                                CLAUSES),
  D (ENDPARALLEL,                            _S(END) H _S(PARALLEL),                                                               CLAUSES),
  D (ENDPARALLELDO,                          _S(END) H _S(PARALLEL) H _S(DO),                                                      CLAUSES),
  D (ENDPARALLELDOSIMD,                      _S(END) H _S(PARALLEL) H _S(DO) H _S(SIMD),                                           CLAUSES),
  D (ENDPARALLELLOOP,                        _S(END) H _S(PARALLEL) H _S(LOOP),                                                    CLAUSES),
  D (ENDPARALLELMASKED,                      _S(END) H _S(PARALLEL) H _S(MASKED),                                                  CLAUSES),
  D (ENDPARALLELMASKEDTASKLOOP,              _S(END) H _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP),                                   CLAUSES),
  D (ENDPARALLELMASKEDTASKLOOPSIMD,          _S(END) H _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                        CLAUSES),
  D (ENDPARALLELMASTER,                      _S(END) H _S(PARALLEL) H _S(MASTER),                                                  CLAUSES),
  D (ENDPARALLELSECTIONS,                    _S(END) H _S(PARALLEL) H _S(SECTIONS),                                                CLAUSES),
  D (ENDPARALLELWORKSHARE,                   _S(END) H _S(PARALLEL) H _S(WORK) H _S(SHARE),                                        CLAUSES),
  D (ENDSCOPE,                               _S(END) H _S(SCOPE),                                                                  CLAUSES),
  D (ENDSECTION,                             _S(END) H _S(SECTION),                                                                CLAUSES),
  D (ENDSECTIONS,                            _S(END) H _S(SECTIONS),                                                               CLAUSES),
  D (ENDSINGLE,                              _S(END) H _S(SINGLE),                                                                 CLAUSES),
  D (ENDTARGET,                              _S(END) H _S(TARGET),                                                                 CLAUSES),
  D (ENDTARGETDATA,                          _S(END) H _S(TARGET) H _S(DATA),                                                      CLAUSES),
  D (ENDTARGETPARALLEL,                      _S(END) H _S(TARGET) H _S(PARALLEL),                                                  CLAUSES),
  D (ENDTARGETPARALLELDO,                    _S(END) H _S(TARGET) H _S(PARALLEL) H _S(DO),                                         CLAUSES),
  D (ENDTARGETPARALLELDOSIMD,                _S(END) H _S(TARGET) H _S(PARALLEL) H _S(DO) H _S(SIMD),                              CLAUSES),
  D (ENDTARGETPARALLELLOOP,                  _S(END) H _S(TARGET) H _S(PARALLEL) H _S(LOOP),                                       CLAUSES),
  D (ENDTARGETSIMD,                          _S(END) H _S(TARGET) H _S(SIMD),                                                      CLAUSES),
  D (ENDTARGETTEAMS,                         _S(END) H _S(TARGET) H _S(TEAMS),                                                     CLAUSES),
  D (ENDTARGETTEAMSDISTRIBUTE,               _S(END) H _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE),                                    CLAUSES),
  D (ENDTARGETTEAMSDISTRIBUTEPARALLELDO,     _S(END) H _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),            CLAUSES),
  D (ENDTARGETTEAMSDISTRIBUTEPARALLELDOSIMD, _S(END) H _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD), CLAUSES),
  D (ENDTARGETTEAMSDISTRIBUTESIMD,           _S(END) H _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                         CLAUSES),
  D (ENDTARGETTEAMSLOOP,                     _S(END) H _S(TARGET) H _S(TEAMS) H _S(LOOP),                                          CLAUSES),
  D (ENDTASK,                                _S(END) H _S(TASK),                                                                   CLAUSES),
  D (ENDTASKGROUP,                           _S(END) H _S(TASKGROUP),                                                              CLAUSES),
  D (ENDTASKLOOP,                            _S(END) H _S(TASKLOOP),                                                               CLAUSES),
  D (ENDTASKLOOPSIMD,                        _S(END) H _S(TASKLOOP) H _S(SIMD),                                                    CLAUSES),
  D (ENDTEAMS,                               _S(END) H _S(TEAMS),                                                                  CLAUSES),
  D (ENDTEAMSDISTRIBUTE,                     _S(END) H _S(TEAMS) H _S(DISTRIBUTE),                                                 CLAUSES),
  D (ENDTEAMSDISTRIBUTEPARALLELDO,           _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                         CLAUSES),
  D (ENDTEAMSDISTRIBUTEPARALLELDOSIMD,       _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),              CLAUSES),
  D (ENDTEAMSDISTRIBUTESIMD,                 _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                                      CLAUSES),
  D (ENDTEAMSLOOP,                           _S(END) H _S(TEAMS) H _S(LOOP),                                                       CLAUSES),
  D (ENDTILE,                                _S(END) H _S(TILE),                                                                   CLAUSES),
  D (ENDUNROLL,                              _S(END) H _S(UNROLL),                                                                 CLAUSES),
  D (ENDWORKSHARE,                           _S(END) H _S(WORK) H _S(SHARE),                                                       CLAUSES),
  D (ERROR,                                  _S(ERROR),                                                                            CLAUSES),
  D (FLUSH,                                  _S(FLUSH),                                                                            omp_flush),
  D (LOOP,                                   _S(LOOP),                                                                             CLAUSES),
  D (MASKED,                                 _S(MASKED),                                                                           CLAUSES),
  D (MASKEDTASKLOOP,                         _S(MASKED) H _S(TASKLOOP),                                                            CLAUSES),
  D (MASKEDTASKLOOPSIMD,                     _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                                 CLAUSES),
  D (MASTER,                                 _S(MASTER),                                                                           CLAUSES),
  D (MASTERTASKLOOP,                         _S(MASTER) H _S(TASKLOOP),                                                            CLAUSES),
  D (MASTERTASKLOOPSIMD,                     _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                                                 CLAUSES),
  D (ORDERED,                                _S(ORDERED),                                                                          CLAUSES),
  D (PARALLEL,                               _S(PARALLEL),                                                                         CLAUSES),
  D (PARALLELDO,                             _S(PARALLEL) H _S(DO),                                                                CLAUSES),
  D (PARALLELDOSIMD,                         _S(PARALLEL) H _S(DO) H _S(SIMD),                                                     CLAUSES),
  D (PARALLELLOOP,                           _S(PARALLEL) H _S(LOOP),                                                              CLAUSES),
  D (PARALLELMASKED,                         _S(PARALLEL) H _S(MASKED),                                                            CLAUSES),
  D (PARALLELMASKEDTASKLOOP,                 _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP),                                             CLAUSES),
  D (PARALLELMASKEDTASKLOOPSIMD,             _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                  CLAUSES),
  D (PARALLELMASTER,                         _S(PARALLEL) H _S(MASTER),                                                            CLAUSES),
  D (PARALLELSECTIONS,                       _S(PARALLEL) H _S(SECTIONS),                                                          CLAUSES),
  D (PARALLELWORKSHARE,                      _S(PARALLEL) H _S(WORK) H _S(SHARE),                                                  CLAUSES),
  D (REQUIRES,                               _S(REQUIRES),                                                                         CLAUSES),
  D (SCAN,                                   _S(SCAN),                                                                             CLAUSES),
  D (SCOPE,                                  _S(SCOPE),                                                                            CLAUSES),
  D (SECTION,                                _S(SECTION),                                                                          CLAUSES),
  D (SECTIONS,                               _S(SECTIONS),                                                                         CLAUSES),
  D (SIMD,                                   _S(SIMD),                                                                             CLAUSES),
  D (SINGLE,                                 _S(SINGLE),                                                                           CLAUSES),
  D (TARGET,                                 _S(TARGET),                                                                           CLAUSES),
  D (TARGETDATA,                             _S(TARGET) H _S(DATA),                                                                CLAUSES),
  D (TARGETENTERDATA,                        _S(TARGET) H _S(ENTER) H _S(DATA),                                                    CLAUSES),
  D (TARGETEXITDATA,                         _S(TARGET) H _S(EXIT) H _S(DATA),                                                     CLAUSES),
  D (TARGETPARALLEL,                         _S(TARGET) H _S(PARALLEL),                                                            CLAUSES),
  D (TARGETPARALLELDO,                       _S(TARGET) H _S(PARALLEL) H _S(DO),                                                   CLAUSES),
  D (TARGETPARALLELDOSIMD,                   _S(TARGET) H _S(PARALLEL) H _S(DO) H _S(SIMD),                                        CLAUSES),
  D (TARGETPARALLELLOOP,                     _S(TARGET) H _S(PARALLEL) H _S(LOOP),                                                 CLAUSES),
  D (TARGETSIMD,                             _S(TARGET) H _S(SIMD),                                                                CLAUSES),
  D (TARGETTEAMS,                            _S(TARGET) H _S(TEAMS),                                                               CLAUSES),
  D (TARGETTEAMSDISTRIBUTE,                  _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE),                                              CLAUSES),
  D (TARGETTEAMSDISTRIBUTEPARALLELDO,        _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                      CLAUSES),
  D (TARGETTEAMSDISTRIBUTEPARALLELDOSIMD,    _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),           CLAUSES),
  D (TARGETTEAMSDISTRIBUTESIMD,              _S(TARGET) H _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                                   CLAUSES),
  D (TARGETTEAMSLOOP,                        _S(TARGET) H _S(TEAMS) H _S(LOOP),                                                    CLAUSES),
  D (TARGETUPDATE,                           _S(TARGET) H _S(UPDATE),                                                              CLAUSES),
  D (TASK,                                   _S(TASK),                                                                             CLAUSES),
  D (TASKGROUP,                              _S(TASKGROUP),                                                                        CLAUSES),
  D (TASKLOOP,                               _S(TASKLOOP),                                                                         CLAUSES),
  D (TASKLOOPSIMD,                           _S(TASKLOOP) H _S(SIMD),                                                              CLAUSES),
  D (TASKWAIT,                               _S(TASKWAIT),                                                                         CLAUSES),
  D (TASKYIELD,                              _S(TASKYIELD),                                                                        CLAUSES),
  D (TEAMS,                                  _S(TEAMS),                                                                            CLAUSES),
  D (TEAMSDISTRIBUTE,                        _S(TEAMS) H _S(DISTRIBUTE),                                                           CLAUSES),
  D (TEAMSDISTRIBUTEPARALLELDO,              _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                                   CLAUSES),
  D (TEAMSDISTRIBUTEPARALLELDOSIMD,          _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),                        CLAUSES),
  D (TEAMSDISTRIBUTESIMD,                    _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                                                CLAUSES),
  D (TEAMSLOOP,                              _S(TEAMS) H _S(LOOP),                                                                 CLAUSES),
  D (THREADPRIVATE,                          _S(THREADPRIVATE),                                                                    omp_names),
  D (TILE,                                   _S(TILE),                                                                             CLAUSES),
  D (UNROLL,                                 _S(UNROLL),                                                                           CLAUSES),
  D (WORKSHARE,                              _S(WORK) H _S(SHARE),                                                                 CLAUSES),
  { NULL }
};

#undef D

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

static const FXTRAN_clause clauses[] =
{
  C (ACQUIRE,                  NULL,                   NULL),
  C (ACQ_REL,                  NULL,                   NULL),
  C (AFFINITY,                 FXTRAN_clause_expr,     NULL),
  C (ALIGNED,                  omp_aligned,            NULL),
  C (AT,                       FXTRAN_clause_type,     NULL),
  C (ATOMIC_DEFAULT_MEM_ORDER, FXTRAN_clause_type,     NULL),
  C (BIND,                     FXTRAN_clause_type,     NULL),
  C (CAPTURE,                  NULL,                   NULL),
  C (COLLAPSE,                 FXTRAN_clause_expr,     NULL),
  C (COPYIN,                   omp_list,               NULL),
  C (COPYPRIVATE,              omp_list,               NULL),
  C (DEFAULT,                  FXTRAN_clause_type,     NULL),
  C (DEFAULTMAP,               omp_map,                NULL),
  C (DEPEND,                   omp_depend,             NULL),
  C (DETACH,                   FXTRAN_clause_expr,     NULL),
  C (DEVICE,                   omp_prefix_expr,        NULL),
  C (DEVICE_TYPE,              FXTRAN_clause_type,     NULL),
  C (DIST_SCHEDULE,            FXTRAN_clause_schedule, NULL),
  C (DOACROSS,                 omp_doacross,           NULL),
  C (DYNAMIC_ALLOCATORS,       NULL,                   NULL),
  C (ENTER,                    omp_list,               NULL),
  C (EXCLUSIVE,                omp_list,               NULL),
  C (FILTER,                   FXTRAN_clause_expr,     NULL),
  C (FINAL,                    FXTRAN_clause_expr,     NULL),
  C (FIRSTPRIVATE,             omp_list,               NULL),
  C (FROM,                     omp_expr_list,          NULL),
  C (FULL,                     NULL,                   NULL),
  C (GRAINSIZE,                FXTRAN_clause_expr,     NULL),
  C (HAS_DEVICE_ADDR,          omp_list,               NULL),
  C (HINT,                     FXTRAN_clause_expr,     NULL),
  C (HOLDS,                    FXTRAN_clause_expr,     NULL),
  C (IF,                       omp_prefix_expr,        NULL),
  C (INBRANCH,                 NULL,                   NULL),
  C (INCLUSIVE,                omp_list,               NULL),
  C (INDIRECT,                 NULL,                   NULL),
  C (IN_REDUCTION,             omp_reduction,          NULL),
  C (IS_DEVICE_PTR,            omp_list,               NULL),
  C (LASTPRIVATE,              omp_lastprivate,        NULL),
  C (LINEAR,                   omp_linear,             NULL),
  C (MAP,                      omp_map,                NULL),
  C (MERGEABLE,                NULL,                   NULL),
  C (MESSAGE,                  FXTRAN_clause_expr,     NULL),
  C (NOGROUP,                  NULL,                   NULL),
  C (NOTINBRANCH,              NULL,                   NULL),
  C (NOWAIT,                   NULL,                   NULL),
  C (NO_PARALLELISM,           NULL,                   NULL),
  C (NUM_TEAMS,                FXTRAN_clause_expr,     NULL),
  C (NUM_THREADS,              FXTRAN_clause_expr,     NULL),
  C (ORDERED,                  FXTRAN_clause_expr,     NULL),
  C (PARTIAL,                  FXTRAN_clause_expr,     NULL),
  C (PRIORITY,                 FXTRAN_clause_expr,     NULL),
  C (PRIVATE,                  omp_list,               NULL),
  C (PROC_BIND,                FXTRAN_clause_expr,     NULL),
  C (READ,                     NULL,                   NULL),
  C (REDUCTION,                omp_reduction,          NULL),
  C (RELEASE,                  NULL,                   NULL),
  C (REVERSE_OFFLOAD,          NULL,                   NULL),
  C (SAFELEN,                  FXTRAN_clause_expr,     NULL),
  C (SCHEDULE,                 FXTRAN_clause_schedule, NULL),
  C (SEVERITY,                 FXTRAN_clause_type,     NULL),
  C (SHARED,                   omp_list,               NULL),
  C (SIMD,                     FXTRAN_clause_expr,     NULL),
  C (SIMDLEN,                  FXTRAN_clause_expr,     NULL),
  C (SIZES,                    omp_expr_list,          NULL),
  C (TASK_REDUCTION,           omp_reduction,          NULL),
  C (THREAD_LIMIT,             FXTRAN_clause_expr,     NULL),
  C (TO,                       omp_expr_list,          NULL),
  C (UNIFIED_ADDRESS,          NULL,                   NULL),
  C (UNIFIED_SHARED_MEMORY,    NULL,                   NULL),
  C (UNIFORM,                  omp_list,               NULL),
  C (UNTIED,                   NULL,                   NULL),
  C (UPDATE,                   NULL,                   NULL),
  C (USES_ALLOCATORS,          omp_list,               NULL),
  C (VARIANT,                  FXTRAN_clause_expr,     NULL),
  C (WRITE,                    NULL,                   NULL),
  { NULL }
};

#undef C

const FXTRAN_directive_lang FXTRAN_omp_target_lang =
{
  "OpenMP Target", "$omp", FXTRAN_OTD, _T(_S(BROKEN) H _S(OPENMP)), directives, clauses
};

