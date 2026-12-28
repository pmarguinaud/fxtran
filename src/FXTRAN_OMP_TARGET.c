/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <string.h>

#include "FXTRAN_DIRECTIVE.h"
#include "FXTRAN_MASK.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_STMT.h"
#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_CHARINFO.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"

/* ([prefix, ... :] expr, ...) */
static int omp_map (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                    const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
  XST (_T(_S(EXPR) H _S(LIST)));
  XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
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
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
  XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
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

  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
  k = FXTRAN_str_at_level (t, ci, ")", 0);
  FXTRAN_expr (t, ci, k-1, ctx);
  XAD (k);

  return t - T;
}

/* [([prefix, ... :] expr, ...)] */
static int omp_expr_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  if (t[0] == '(')
    {
      XAD (1);
      XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
      XST (_T(_S(EXPR) H _S(LIST)));
      XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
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
  XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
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

/* ([modifier, ...] operator : variable, ...) */
static int omp_reduction (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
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

/* ([prefix, ... :] variable, ...) */
static int omp_variables (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, _T(_S(VARIABLE) H _S(LIST)), _T(_S(VARIABLE) H _S(NAME))));
  FXTRAN_EXPECT (')');

  return t - T;
}

static int omp_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return omp_variables (t, ci, ctx, lang);
}

static int omp_optional_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                              const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  return t[0] == '(' ? omp_variables (t, ci, ctx, lang) : 0;
}

/* ([prefix, ... :] type), or (type : category) */
static int omp_prefix_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));

  k = FXTRAN_eat_word (t);
  if (k == 0)
    FXTRAN_THROW ("Malformed %s clause; expected a word", lang->name);

  XST (_T(_S(TYPE)));
  XAD (k);
  XET ();

  FXTRAN_EXPECT (')');

  return t - T;
}

/* ([lower :] upper) */
static int omp_num_teams (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k, kp;

  FXTRAN_EXPECT ('(');

  kp = FXTRAN_str_at_level (t, ci, ")", 0);
  k = FXTRAN_str_at_level_ir (t, ci, ":", 1, kp);

  if (k == 0)
    {
      FXTRAN_expr (t, ci, kp-1, ctx);
      XAD (kp-1);
    }
  else
    {
      XST (_T(_S(LOWER) H _S(BOUND)));
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD (k-1);
      XET ();
      XAD (1);
      XST (_T(_S(UPPER) H _S(BOUND)));
      FXTRAN_expr (t, ci, kp-k-1, ctx);
      XAD (kp-k-1);
      XET ();
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

/* variable = expr, or a call : subroutine (arg, ...), or an expression; until ) */
static int omp_assignment (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                           const FXTRAN_directive_lang * lang)
{
  const char * T = t;
  int i, k = FXTRAN_str_at_level (t, ci, ")", ci->parens-1)-1;

  for (i = 1; i < k; i++)
    if ((t[i] == '=') && (ci[i].parens == ci->parens) && (ci[i].mask == FXTRAN_COD))
      break;

  if ((i < k) && (t[i+1] != '=') && (strchr ("=/<>", t[i-1]) == NULL))
    {
      XST (_T(_S(EXPR) H "1"));
      FXTRAN_expr (t, ci, i, ctx);
      XAD (i);
      XET ();
      FXTRAN_xml_word_tag (_T(_S(ASSIGNMENT)), ci->offset, ci->offset+1, ctx);
      XAD (1);
      k = k-i-1;
      XST (_T(_S(EXPR) H "2"));
      FXTRAN_expr (t, ci, k, ctx);
      XAD (k);
      XET ();
    }
  else
    {
      FXTRAN_expr (t, ci, k, ctx);
      XAD (k);
    }

  return t - T;
}

/* (omp_priv = expr) or (subroutine (omp_priv, omp_orig)) */
static int omp_initializer (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (omp_assignment (t, ci, ctx, lang));
  FXTRAN_EXPECT (')');

  return t - T;
}

/* Length of the current item, inside parentheses */
static int omp_item (const char * t, const FXTRAN_char_info * ci)
{
  int kp = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);
  int k = FXTRAN_str_at_level_ir (t, ci, ",", ci->parens, kp);
  return (k ? k : kp)-1;
}

/* ([prefix, ... :] directive, ...) */
static int omp_directives (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                           const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));

  while (t[0] != ')')
    {
      int k = omp_item (t, ci);
      if (k)
        XAD (FXTRAN_directive_nested (t, ci, ctx, lang, k, 0));
      if (t[0] == ',')
        XAD (1);
    }

  XAD (1);

  return t - T;
}

/* name = { name [([score (expr) :] expr, ...)], ... }, ... : until : or ) */
static int omp_selectors (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          const FXTRAN_directive_lang * lang)
{
  const char * T = t;
  int k;

  XST (_T(_S(SELECTOR) H _S(LIST)));

  while ((k = FXTRAN_eat_word (t)))
    {
      int construct = (k == 9) && (strncmp (t, "CONSTRUCT", 9) == 0);

      XST (_T(_S(SELECTOR)));
      XST (_T(_S(NAME)));
      XAD (k);
      XET ();
      FXTRAN_EXPECT ('=');
      FXTRAN_EXPECT ('{');
      XST (_T(_S(TRAIT) H _S(LIST)));

      while ((k = FXTRAN_eat_word (t)))
        {
          XST (_T(_S(TRAIT)));
          XST (_T(_S(NAME)));
          XAD (k);
          XET ();
          if (t[0] == '(')
            {
              XAD (1);
              if (construct)
                {
                  k = FXTRAN_str_at_level (t, ci, ")", ci->parens-1)-1;
                  XAD (FXTRAN_directive_nested (t, ci, ctx, lang, k, 1));
                }
              else
                {
                  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));
                  XST (_T(_S(EXPR) H _S(LIST)));
                  XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
                  XET ();
                }
              FXTRAN_EXPECT (')');
            }
          XET ();
          if (t[0] == ',')
            XAD (1);
        }

      XET ();
      FXTRAN_EXPECT ('}');
      XET ();
      if (t[0] == ',')
        XAD (1);
    }

  XET ();

  return t - T;
}

/* (selector, ...) */
static int omp_match (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                      const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (omp_selectors (t, ci, ctx, lang));
  FXTRAN_EXPECT (')');

  return t - T;
}

/* ([selector, ... :] [directive]) : WHEN, OTHERWISE and DEFAULT of METADIRECTIVE; the clauses of the
 * directive are those of the other directives (lang->next) */
static int omp_when (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');

  if (strcmp (clause->keyword, "WHEN") == 0)
    {
      XAD (omp_selectors (t, ci, ctx, lang->next));
      FXTRAN_EXPECT (':');
    }

  if (t[0] != ')')
    {
      k = FXTRAN_str_at_level (t, ci, ")", 0)-1;
      XAD (FXTRAN_directive_nested (t, ci, ctx, lang->next, k, 0));
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

static void omp_names (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  omp_variables (t, ci, ctx, lang);
}

/* [(variable, ...)] [clause ...] */
static void omp_names_clauses (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    XAD (omp_variables (t, ci, ctx, lang));
  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

/* [([base :] procedure)] [clause ...] : DECLARE SIMD, DECLARE VARIANT */
static void omp_declare_procedure (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                   const FXTRAN_directive_lang * lang)
{
  if (t[0] == '(')
    {
      XAD (1);
      while (t[0] != ')')
        {
          int k = FXTRAN_eat_word (t);
          if (k == 0)
            FXTRAN_THROW ("Malformed %s directive; expected a name", lang->name);
          XNT (_T(_S(PROCEDURE) H _S(NAME)), k);
          XAD (k);
          if (t[0] == ':')
            XAD (1);
          else if (t[0] != ')')
            FXTRAN_THROW ("Malformed %s directive", lang->name);
        }
      XAD (1);
    }
  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

/* INTEGER, TYPE (T), T */
static int omp_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                     const FXTRAN_directive_lang * lang)
{
  if (FXTRAN_eat_word (t) == 0)
    FXTRAN_THROW ("Malformed %s directive; expected a type", lang->name);
  if ((strncmp (t, "TYPE(", 5) == 0) || (strncmp (t, "CLASS(", 6) == 0))
    return FXTRAN_typespec (t, ci, ctx);
  return ts_with_args (t, ci, ctx);
}

/* ([mapper :] type :: variable) [clause ...] */
static void omp_declare_mapper (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                const FXTRAN_directive_lang * lang)
{
  int k;

  FXTRAN_EXPECT ('(');

  k = FXTRAN_eat_word (t);
  if (k && (t[k] == ':') && (t[k+1] != ':'))
    {
      XNT (_T(_S(MAPPER) H _S(NAME)), k);
      XAD (k+1);
    }

  XAD (omp_type (t, ci, ctx, lang));
  FXTRAN_EXPECT (':');
  FXTRAN_EXPECT (':');

  k = FXTRAN_eat_word (t);
  if (k == 0)
    FXTRAN_THROW ("Malformed %s directive; expected a name", lang->name);
  XNT (_T(_S(VARIABLE) H _S(NAME)), k);
  XAD (k);
  FXTRAN_EXPECT (')');

  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

/* (operator : type, ... [: combiner]) [clause ...] : DECLARE REDUCTION, DECLARE INDUCTION */
static void omp_declare_operator (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                  const FXTRAN_directive_lang * lang)
{
  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_operator (t, ci, ctx, lang, _T(_S(OPERATOR))));

  XST (_T(_S(TYPE) H _S(LIST)));
  while ((t[0] != ':') && (t[0] != ')'))
    {
      XAD (omp_type (t, ci, ctx, lang));
      if (t[0] == ',')
        XAD (1);
      else if ((t[0] != ':') && (t[0] != ')'))
        FXTRAN_THROW ("Malformed %s directive", lang->name);
    }
  XET ();

  if (t[0] == ':')
    {
      XAD (1);
      XST (_T(_S(COMBINER)));
      XAD (omp_assignment (t, ci, ctx, lang));
      XET ();
    }

  FXTRAN_EXPECT (')');

  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

/* What is cancelled is written as a clause */
static const FXTRAN_clause cancel_clauses[] =
{
  C (DO,        NULL, NULL),
  C (PARALLEL,  NULL, NULL),
  C (SECTIONS,  NULL, NULL),
  C (TASKGROUP, NULL, NULL),
  { NULL }
};

/* DEFAULT has another meaning in the other directives */
static const FXTRAN_clause metadirective_clauses[] =
{
  C (DEFAULT,   omp_when, NULL),
  C (OTHERWISE, omp_when, NULL),
  C (WHEN,      omp_when, NULL),
  { NULL }
};

#undef C

/* Clauses of a single directive, followed by the clauses of the language */
static void omp_own_clauses (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                             const FXTRAN_directive_lang * lang, const FXTRAN_clause * clauses)
{
  FXTRAN_directive_lang own = *lang;
  own.clauses = clauses;
  own.next = lang;
  FXTRAN_directive_clauses (t, ci, ctx, &own);
}

static void omp_cancel (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                        const FXTRAN_directive_lang * lang)
{
  omp_own_clauses (t, ci, ctx, lang, cancel_clauses);
}

static void omp_metadirective (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  omp_own_clauses (t, ci, ctx, lang, metadirective_clauses);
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
      XAD (1);
    }
  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

/* [memory order] [(variable, ...)] [clause ...] */
static void omp_flush (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       const FXTRAN_directive_lang * lang)
{
  int k = FXTRAN_eat_word (t);

  /* The list would be read as the argument of the clause */
  if (k && (t[k] == '('))
    XAD (FXTRAN_directive_nested (t, ci, ctx, lang, k, 1));

  XAD (omp_expr_list (t, ci, ctx, lang, NULL));
  FXTRAN_directive_clauses (t, ci, ctx, lang);
}

#define CLAUSES FXTRAN_directive_clauses

#define D(keyword, tag, args) FXTRAN_DIRECTIVE_ROW (keyword, _T(tag H _S(OPENMP)), args)

/* Some names have two spellings : DECLARE TARGET, and DECLARE_TARGET since OpenMP 6.0 */
static const FXTRAN_directive directives[] =
{
  D (ALLOCATE,                               _S(ALLOCATE),                                                                         omp_names_clauses),
  D (ALLOCATORS,                             _S(ALLOCATORS),                                                                       CLAUSES),
  D (ASSUME,                                 _S(ASSUME),                                                                           CLAUSES),
  D (ASSUMES,                                _S(ASSUMES),                                                                          CLAUSES),
  D (ATOMIC,                                 _S(ATOMIC),                                                                           CLAUSES),
  D (BARRIER,                                _S(BARRIER),                                                                          CLAUSES),
  D (BEGINMETADIRECTIVE,                     _S(BEGIN) H _S(METADIRECTIVE),                                                        omp_metadirective),
  D (CANCEL,                                 _S(CANCEL),                                                                           omp_cancel),
  D (CANCELLATIONPOINT,                      _S(CANCELLATION) H _S(POINT),                                                         omp_cancel),
  D (CANCELLATION_POINT,                     _S(CANCELLATION) H _S(POINT),                                                         omp_cancel),
  D (CRITICAL,                               _S(CRITICAL),                                                                         omp_critical),
  D (DECLAREINDUCTION,                       _S(DECLARE) H _S(INDUCTION),                                                          omp_declare_operator),
  D (DECLAREMAPPER,                          _S(DECLARE) H _S(MAPPER),                                                             omp_declare_mapper),
  D (DECLAREREDUCTION,                       _S(DECLARE) H _S(REDUCTION),                                                          omp_declare_operator),
  D (DECLARESIMD,                            _S(DECLARE) H _S(SIMD),                                                               omp_declare_procedure),
  D (DECLARETARGET,                          _S(DECLARE) H _S(TARGET),                                                             omp_names_clauses),
  D (DECLAREVARIANT,                         _S(DECLARE) H _S(VARIANT),                                                            omp_declare_procedure),
  D (DECLARE_INDUCTION,                      _S(DECLARE) H _S(INDUCTION),                                                          omp_declare_operator),
  D (DECLARE_MAPPER,                         _S(DECLARE) H _S(MAPPER),                                                             omp_declare_mapper),
  D (DECLARE_REDUCTION,                      _S(DECLARE) H _S(REDUCTION),                                                          omp_declare_operator),
  D (DECLARE_SIMD,                           _S(DECLARE) H _S(SIMD),                                                               omp_declare_procedure),
  D (DECLARE_TARGET,                         _S(DECLARE) H _S(TARGET),                                                             omp_names_clauses),
  D (DECLARE_VARIANT,                        _S(DECLARE) H _S(VARIANT),                                                            omp_declare_procedure),
  D (DEPOBJ,                                 _S(DEPOBJ),                                                                           omp_names_clauses),
  D (DISPATCH,                               _S(DISPATCH),                                                                         CLAUSES),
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
  D (ENDDECLARE_TARGET,                      _S(END) H _S(DECLARE) H _S(TARGET),                                                   CLAUSES),
  D (ENDDISPATCH,                            _S(END) H _S(DISPATCH),                                                               CLAUSES),
  D (ENDDISTRIBUTE,                          _S(END) H _S(DISTRIBUTE),                                                             CLAUSES),
  D (ENDDISTRIBUTEPARALLELDO,                _S(END) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                                     CLAUSES),
  D (ENDDISTRIBUTEPARALLELDOSIMD,            _S(END) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),                          CLAUSES),
  D (ENDDISTRIBUTESIMD,                      _S(END) H _S(DISTRIBUTE) H _S(SIMD),                                                  CLAUSES),
  D (ENDDO,                                  _S(END) H _S(DO),                                                                     CLAUSES),
  D (ENDDOSIMD,                              _S(END) H _S(DO) H _S(SIMD),                                                          CLAUSES),
  D (ENDFUSE,                                _S(END) H _S(FUSE),                                                                   CLAUSES),
  D (ENDINTERCHANGE,                         _S(END) H _S(INTERCHANGE),                                                            CLAUSES),
  D (ENDLOOP,                                _S(END) H _S(LOOP),                                                                   CLAUSES),
  D (ENDMASKED,                              _S(END) H _S(MASKED),                                                                 CLAUSES),
  D (ENDMASKEDTASKLOOP,                      _S(END) H _S(MASKED) H _S(TASKLOOP),                                                  CLAUSES),
  D (ENDMASKEDTASKLOOPSIMD,                  _S(END) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                       CLAUSES),
  D (ENDMASTER,                              _S(END) H _S(MASTER),                                                                 CLAUSES),
  D (ENDMASTERTASKLOOP,                      _S(END) H _S(MASTER) H _S(TASKLOOP),                                                  CLAUSES),
  D (ENDMASTERTASKLOOPSIMD,                  _S(END) H _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                                       CLAUSES),
  D (ENDMETADIRECTIVE,                       _S(END) H _S(METADIRECTIVE),                                                          CLAUSES),
  D (ENDORDERED,                             _S(END) H _S(ORDERED),                                                                CLAUSES),
  D (ENDPARALLEL,                            _S(END) H _S(PARALLEL),                                                               CLAUSES),
  D (ENDPARALLELDO,                          _S(END) H _S(PARALLEL) H _S(DO),                                                      CLAUSES),
  D (ENDPARALLELDOSIMD,                      _S(END) H _S(PARALLEL) H _S(DO) H _S(SIMD),                                           CLAUSES),
  D (ENDPARALLELLOOP,                        _S(END) H _S(PARALLEL) H _S(LOOP),                                                    CLAUSES),
  D (ENDPARALLELMASKED,                      _S(END) H _S(PARALLEL) H _S(MASKED),                                                  CLAUSES),
  D (ENDPARALLELMASKEDTASKLOOP,              _S(END) H _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP),                                   CLAUSES),
  D (ENDPARALLELMASKEDTASKLOOPSIMD,          _S(END) H _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                        CLAUSES),
  D (ENDPARALLELMASTER,                      _S(END) H _S(PARALLEL) H _S(MASTER),                                                  CLAUSES),
  D (ENDPARALLELMASTERTASKLOOP,              _S(END) H _S(PARALLEL) H _S(MASTER) H _S(TASKLOOP),                                   CLAUSES),
  D (ENDPARALLELMASTERTASKLOOPSIMD,          _S(END) H _S(PARALLEL) H _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                        CLAUSES),
  D (ENDPARALLELSECTIONS,                    _S(END) H _S(PARALLEL) H _S(SECTIONS),                                                CLAUSES),
  D (ENDPARALLELWORKSHARE,                   _S(END) H _S(PARALLEL) H _S(WORK) H _S(SHARE),                                        CLAUSES),
  D (ENDREVERSE,                             _S(END) H _S(REVERSE),                                                                CLAUSES),
  D (ENDSCOPE,                               _S(END) H _S(SCOPE),                                                                  CLAUSES),
  D (ENDSECTION,                             _S(END) H _S(SECTION),                                                                CLAUSES),
  D (ENDSECTIONS,                            _S(END) H _S(SECTIONS),                                                               CLAUSES),
  D (ENDSIMD,                                _S(END) H _S(SIMD),                                                                   CLAUSES),
  D (ENDSINGLE,                              _S(END) H _S(SINGLE),                                                                 CLAUSES),
  D (ENDSPLIT,                               _S(END) H _S(SPLIT),                                                                  CLAUSES),
  D (ENDSTRIPE,                              _S(END) H _S(STRIPE),                                                                 CLAUSES),
  D (ENDTARGET,                              _S(END) H _S(TARGET),                                                                 CLAUSES),
  D (ENDTARGETDATA,                          _S(END) H _S(TARGET) H _S(DATA),                                                      CLAUSES),
  D (ENDTARGETLOOP,                          _S(END) H _S(TARGET) H _S(LOOP),                                                      CLAUSES),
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
  D (ENDTARGETTEAMSWORKDISTRIBUTE,           _S(END) H _S(TARGET) H _S(TEAMS) H _S(WORKDISTRIBUTE),                                CLAUSES),
  D (ENDTARGET_DATA,                         _S(END) H _S(TARGET) H _S(DATA),                                                      CLAUSES),
  D (ENDTASK,                                _S(END) H _S(TASK),                                                                   CLAUSES),
  D (ENDTASKGRAPH,                           _S(END) H _S(TASKGRAPH),                                                              CLAUSES),
  D (ENDTASKGROUP,                           _S(END) H _S(TASKGROUP),                                                              CLAUSES),
  D (ENDTASKLOOP,                            _S(END) H _S(TASKLOOP),                                                               CLAUSES),
  D (ENDTASKLOOPSIMD,                        _S(END) H _S(TASKLOOP) H _S(SIMD),                                                    CLAUSES),
  D (ENDTEAMS,                               _S(END) H _S(TEAMS),                                                                  CLAUSES),
  D (ENDTEAMSDISTRIBUTE,                     _S(END) H _S(TEAMS) H _S(DISTRIBUTE),                                                 CLAUSES),
  D (ENDTEAMSDISTRIBUTEPARALLELDO,           _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                         CLAUSES),
  D (ENDTEAMSDISTRIBUTEPARALLELDOSIMD,       _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),              CLAUSES),
  D (ENDTEAMSDISTRIBUTESIMD,                 _S(END) H _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                                      CLAUSES),
  D (ENDTEAMSLOOP,                           _S(END) H _S(TEAMS) H _S(LOOP),                                                       CLAUSES),
  D (ENDTEAMSWORKDISTRIBUTE,                 _S(END) H _S(TEAMS) H _S(WORKDISTRIBUTE),                                             CLAUSES),
  D (ENDTILE,                                _S(END) H _S(TILE),                                                                   CLAUSES),
  D (ENDUNROLL,                              _S(END) H _S(UNROLL),                                                                 CLAUSES),
  D (ENDWORKDISTRIBUTE,                      _S(END) H _S(WORKDISTRIBUTE),                                                         CLAUSES),
  D (ENDWORKSHARE,                           _S(END) H _S(WORK) H _S(SHARE),                                                       CLAUSES),
  D (ERROR,                                  _S(ERROR),                                                                            CLAUSES),
  D (FLUSH,                                  _S(FLUSH),                                                                            omp_flush),
  D (FUSE,                                   _S(FUSE),                                                                             CLAUSES),
  D (GROUPPRIVATE,                           _S(GROUPPRIVATE),                                                                     omp_names_clauses),
  D (INTERCHANGE,                            _S(INTERCHANGE),                                                                      CLAUSES),
  D (INTEROP,                                _S(INTEROP),                                                                          CLAUSES),
  D (LOOP,                                   _S(LOOP),                                                                             CLAUSES),
  D (MASKED,                                 _S(MASKED),                                                                           CLAUSES),
  D (MASKEDTASKLOOP,                         _S(MASKED) H _S(TASKLOOP),                                                            CLAUSES),
  D (MASKEDTASKLOOPSIMD,                     _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                                 CLAUSES),
  D (MASTER,                                 _S(MASTER),                                                                           CLAUSES),
  D (MASTERTASKLOOP,                         _S(MASTER) H _S(TASKLOOP),                                                            CLAUSES),
  D (MASTERTASKLOOPSIMD,                     _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                                                 CLAUSES),
  D (METADIRECTIVE,                          _S(METADIRECTIVE),                                                                    omp_metadirective),
  D (NOTHING,                                _S(NOTHING),                                                                          CLAUSES),
  D (ORDERED,                                _S(ORDERED),                                                                          CLAUSES),
  D (PARALLEL,                               _S(PARALLEL),                                                                         CLAUSES),
  D (PARALLELDO,                             _S(PARALLEL) H _S(DO),                                                                CLAUSES),
  D (PARALLELDOSIMD,                         _S(PARALLEL) H _S(DO) H _S(SIMD),                                                     CLAUSES),
  D (PARALLELLOOP,                           _S(PARALLEL) H _S(LOOP),                                                              CLAUSES),
  D (PARALLELMASKED,                         _S(PARALLEL) H _S(MASKED),                                                            CLAUSES),
  D (PARALLELMASKEDTASKLOOP,                 _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP),                                             CLAUSES),
  D (PARALLELMASKEDTASKLOOPSIMD,             _S(PARALLEL) H _S(MASKED) H _S(TASKLOOP) H _S(SIMD),                                  CLAUSES),
  D (PARALLELMASTER,                         _S(PARALLEL) H _S(MASTER),                                                            CLAUSES),
  D (PARALLELMASTERTASKLOOP,                 _S(PARALLEL) H _S(MASTER) H _S(TASKLOOP),                                             CLAUSES),
  D (PARALLELMASTERTASKLOOPSIMD,             _S(PARALLEL) H _S(MASTER) H _S(TASKLOOP) H _S(SIMD),                                  CLAUSES),
  D (PARALLELSECTIONS,                       _S(PARALLEL) H _S(SECTIONS),                                                          CLAUSES),
  D (PARALLELWORKSHARE,                      _S(PARALLEL) H _S(WORK) H _S(SHARE),                                                  CLAUSES),
  D (REQUIRES,                               _S(REQUIRES),                                                                         CLAUSES),
  D (REVERSE,                                _S(REVERSE),                                                                          CLAUSES),
  D (SCAN,                                   _S(SCAN),                                                                             CLAUSES),
  D (SCOPE,                                  _S(SCOPE),                                                                            CLAUSES),
  D (SECTION,                                _S(SECTION),                                                                          CLAUSES),
  D (SECTIONS,                               _S(SECTIONS),                                                                         CLAUSES),
  D (SIMD,                                   _S(SIMD),                                                                             CLAUSES),
  D (SINGLE,                                 _S(SINGLE),                                                                           CLAUSES),
  D (SPLIT,                                  _S(SPLIT),                                                                            CLAUSES),
  D (STRIPE,                                 _S(STRIPE),                                                                           CLAUSES),
  D (TARGET,                                 _S(TARGET),                                                                           CLAUSES),
  D (TARGETDATA,                             _S(TARGET) H _S(DATA),                                                                CLAUSES),
  D (TARGETENTERDATA,                        _S(TARGET) H _S(ENTER) H _S(DATA),                                                    CLAUSES),
  D (TARGETEXITDATA,                         _S(TARGET) H _S(EXIT) H _S(DATA),                                                     CLAUSES),
  D (TARGETLOOP,                             _S(TARGET) H _S(LOOP),                                                                CLAUSES),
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
  D (TARGETTEAMSWORKDISTRIBUTE,              _S(TARGET) H _S(TEAMS) H _S(WORKDISTRIBUTE),                                          CLAUSES),
  D (TARGETUPDATE,                           _S(TARGET) H _S(UPDATE),                                                              CLAUSES),
  D (TARGET_DATA,                            _S(TARGET) H _S(DATA),                                                                CLAUSES),
  D (TARGET_ENTER_DATA,                      _S(TARGET) H _S(ENTER) H _S(DATA),                                                    CLAUSES),
  D (TARGET_EXIT_DATA,                       _S(TARGET) H _S(EXIT) H _S(DATA),                                                     CLAUSES),
  D (TARGET_UPDATE,                          _S(TARGET) H _S(UPDATE),                                                              CLAUSES),
  D (TASK,                                   _S(TASK),                                                                             CLAUSES),
  D (TASKGRAPH,                              _S(TASKGRAPH),                                                                        CLAUSES),
  D (TASKGROUP,                              _S(TASKGROUP),                                                                        CLAUSES),
  D (TASKLOOP,                               _S(TASKLOOP),                                                                         CLAUSES),
  D (TASKLOOPSIMD,                           _S(TASKLOOP) H _S(SIMD),                                                              CLAUSES),
  D (TASKWAIT,                               _S(TASKWAIT),                                                                         CLAUSES),
  D (TASKYIELD,                              _S(TASKYIELD),                                                                        CLAUSES),
  D (TASK_ITERATION,                         _S(TASK) H _S(ITERATION),                                                             CLAUSES),
  D (TEAMS,                                  _S(TEAMS),                                                                            CLAUSES),
  D (TEAMSDISTRIBUTE,                        _S(TEAMS) H _S(DISTRIBUTE),                                                           CLAUSES),
  D (TEAMSDISTRIBUTEPARALLELDO,              _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO),                                   CLAUSES),
  D (TEAMSDISTRIBUTEPARALLELDOSIMD,          _S(TEAMS) H _S(DISTRIBUTE) H _S(PARALLEL) H _S(DO) H _S(SIMD),                        CLAUSES),
  D (TEAMSDISTRIBUTESIMD,                    _S(TEAMS) H _S(DISTRIBUTE) H _S(SIMD),                                                CLAUSES),
  D (TEAMSLOOP,                              _S(TEAMS) H _S(LOOP),                                                                 CLAUSES),
  D (TEAMSWORKDISTRIBUTE,                    _S(TEAMS) H _S(WORKDISTRIBUTE),                                                       CLAUSES),
  D (THREADPRIVATE,                          _S(THREADPRIVATE),                                                                    omp_names),
  D (TILE,                                   _S(TILE),                                                                             CLAUSES),
  D (UNROLL,                                 _S(UNROLL),                                                                           CLAUSES),
  D (WORKDISTRIBUTE,                         _S(WORKDISTRIBUTE),                                                                   CLAUSES),
  D (WORKSHARE,                              _S(WORK) H _S(SHARE),                                                                 CLAUSES),
  { NULL }
};

#undef D

#define C(keyword, args, list_tag) FXTRAN_CLAUSE_ROW (keyword, args, list_tag)

/* Most of the clauses without argument accept a logical expression since OpenMP 6.0 */
static const FXTRAN_clause clauses[] =
{
  C (ABSENT,                   omp_directives,         NULL),
  C (ACQUIRE,                  FXTRAN_clause_expr,     NULL),
  C (ACQ_REL,                  FXTRAN_clause_expr,     NULL),
  C (ADJUST_ARGS,              omp_map,                NULL),
  C (AFFINITY,                 omp_lastprivate,        NULL),
  C (ALIGN,                    FXTRAN_clause_expr,     NULL),
  C (ALIGNED,                  omp_aligned,            NULL),
  C (ALLOCATE,                 omp_map,                NULL),
  C (ALLOCATOR,                FXTRAN_clause_expr,     NULL),
  C (APPEND_ARGS,              omp_map,                NULL),
  C (APPLY,                    omp_directives,         NULL),
  C (AT,                       FXTRAN_clause_type,     NULL),
  C (ATOMIC_DEFAULT_MEM_ORDER, FXTRAN_clause_type,     NULL),
  C (BIND,                     FXTRAN_clause_type,     NULL),
  C (CAPTURE,                  FXTRAN_clause_expr,     NULL),
  C (COLLAPSE,                 FXTRAN_clause_expr,     NULL),
  C (COLLECTOR,                omp_initializer,        NULL),
  C (COMBINER,                 omp_initializer,        NULL),
  C (COMPARE,                  FXTRAN_clause_expr,     NULL),
  C (CONTAINS,                 omp_directives,         NULL),
  C (COPYIN,                   omp_list,               NULL),
  C (COPYPRIVATE,              omp_list,               NULL),
  C (COUNTS,                   omp_map,                NULL),
  C (DEFAULT,                  omp_prefix_type,        NULL),
  C (DEFAULTMAP,               omp_map,                NULL),
  C (DEPEND,                   omp_depend,             NULL),
  C (DESTROY,                  omp_optional_list,      NULL),
  C (DETACH,                   FXTRAN_clause_expr,     NULL),
  C (DEVICE,                   omp_prefix_expr,        NULL),
  C (DEVICE_SAFESYNC,          FXTRAN_clause_expr,     NULL),
  C (DEVICE_TYPE,              FXTRAN_clause_type,     NULL),
  C (DIST_SCHEDULE,            FXTRAN_clause_schedule, NULL),
  C (DOACROSS,                 omp_doacross,           NULL),
  C (DYNAMIC_ALLOCATORS,       FXTRAN_clause_expr,     NULL),
  C (DYN_GROUPPRIVATE,         omp_lastprivate,        NULL),
  C (ENTER,                    omp_list,               NULL),
  C (EXCLUSIVE,                omp_list,               NULL),
  C (FAIL,                     FXTRAN_clause_type,     NULL),
  C (FILTER,                   FXTRAN_clause_expr,     NULL),
  C (FINAL,                    FXTRAN_clause_expr,     NULL),
  C (FIRSTPRIVATE,             omp_list,               NULL),
  C (FROM,                     omp_expr_list,          NULL),
  C (FULL,                     FXTRAN_clause_expr,     NULL),
  C (GRAINSIZE,                omp_prefix_expr,        NULL),
  C (GRAPH_ID,                 FXTRAN_clause_expr,     NULL),
  C (GRAPH_RESET,              FXTRAN_clause_expr,     NULL),
  C (HAS_DEVICE_ADDR,          omp_list,               NULL),
  C (HINT,                     FXTRAN_clause_expr,     NULL),
  C (HOLDS,                    FXTRAN_clause_expr,     NULL),
  C (IF,                       omp_prefix_expr,        NULL),
  C (INBRANCH,                 FXTRAN_clause_expr,     NULL),
  C (INCLUSIVE,                omp_list,               NULL),
  C (INDIRECT,                 FXTRAN_clause_expr,     NULL),
  C (INDUCTION,                omp_reduction,          NULL),
  C (INDUCTOR,                 omp_initializer,        NULL),
  C (INIT,                     omp_map,                NULL),
  C (INITIALIZER,              omp_initializer,        NULL),
  C (INIT_COMPLETE,            FXTRAN_clause_expr,     NULL),
  C (INTEROP,                  omp_map,                NULL),
  C (IN_REDUCTION,             omp_reduction,          NULL),
  C (IS_DEVICE_PTR,            omp_list,               NULL),
  C (LASTPRIVATE,              omp_lastprivate,        NULL),
  C (LINEAR,                   omp_linear,             NULL),
  C (LINK,                     omp_list,               NULL),
  C (LOCAL,                    omp_list,               NULL),
  C (LOOPRANGE,                omp_map,                NULL),
  C (MAP,                      omp_map,                NULL),
  C (MATCH,                    omp_match,              NULL),
  C (MEMSCOPE,                 FXTRAN_clause_type,     NULL),
  C (MERGEABLE,                FXTRAN_clause_expr,     NULL),
  C (MESSAGE,                  FXTRAN_clause_expr,     NULL),
  C (NOCONTEXT,                FXTRAN_clause_expr,     NULL),
  C (NOGROUP,                  FXTRAN_clause_expr,     NULL),
  C (NONTEMPORAL,              omp_list,               NULL),
  C (NOTINBRANCH,              FXTRAN_clause_expr,     NULL),
  C (NOVARIANTS,               FXTRAN_clause_expr,     NULL),
  C (NOWAIT,                   FXTRAN_clause_expr,     NULL),
  C (NO_OPENMP,                FXTRAN_clause_expr,     NULL),
  C (NO_OPENMP_CONSTRUCTS,     FXTRAN_clause_expr,     NULL),
  C (NO_OPENMP_ROUTINES,       FXTRAN_clause_expr,     NULL),
  C (NO_PARALLELISM,           FXTRAN_clause_expr,     NULL),
  C (NUM_TASKS,                omp_prefix_expr,        NULL),
  C (NUM_TEAMS,                omp_num_teams,          NULL),
  C (NUM_THREADS,              omp_lastprivate,        NULL),
  C (ORDER,                    omp_prefix_type,        NULL),
  C (ORDERED,                  FXTRAN_clause_expr,     NULL),
  C (PARTIAL,                  FXTRAN_clause_expr,     NULL),
  C (PERMUTATION,              omp_map,                NULL),
  C (PRIORITY,                 FXTRAN_clause_expr,     NULL),
  C (PRIVATE,                  omp_list,               NULL),
  C (PROC_BIND,                FXTRAN_clause_expr,     NULL),
  C (READ,                     FXTRAN_clause_expr,     NULL),
  C (REDUCTION,                omp_reduction,          NULL),
  C (RELAXED,                  FXTRAN_clause_expr,     NULL),
  C (RELEASE,                  FXTRAN_clause_expr,     NULL),
  C (REPLAYABLE,               FXTRAN_clause_expr,     NULL),
  C (REVERSE_OFFLOAD,          FXTRAN_clause_expr,     NULL),
  C (SAFELEN,                  FXTRAN_clause_expr,     NULL),
  C (SAFESYNC,                 FXTRAN_clause_expr,     NULL),
  C (SCHEDULE,                 FXTRAN_clause_schedule, NULL),
  C (SELF_MAPS,                FXTRAN_clause_expr,     NULL),
  C (SEQ_CST,                  FXTRAN_clause_expr,     NULL),
  C (SEVERITY,                 FXTRAN_clause_type,     NULL),
  C (SHARED,                   omp_list,               NULL),
  C (SIMD,                     FXTRAN_clause_expr,     NULL),
  C (SIMDLEN,                  FXTRAN_clause_expr,     NULL),
  C (SIZES,                    omp_expr_list,          NULL),
  C (TASK_REDUCTION,           omp_reduction,          NULL),
  C (THREADS,                  FXTRAN_clause_expr,     NULL),
  C (THREADSET,                FXTRAN_clause_type,     NULL),
  C (THREAD_LIMIT,             FXTRAN_clause_expr,     NULL),
  C (TO,                       omp_expr_list,          NULL),
  C (TRANSPARENT,              FXTRAN_clause_expr,     NULL),
  C (UNIFIED_ADDRESS,          FXTRAN_clause_expr,     NULL),
  C (UNIFIED_SHARED_MEMORY,    FXTRAN_clause_expr,     NULL),
  C (UNIFORM,                  omp_list,               NULL),
  C (UNTIED,                   FXTRAN_clause_expr,     NULL),
  C (UPDATE,                   FXTRAN_clause_expr,     NULL),
  C (USE,                      FXTRAN_clause_expr,     NULL),
  C (USES_ALLOCATORS,          omp_list,               NULL),
  C (USE_DEVICE_ADDR,          omp_list,               NULL),
  C (USE_DEVICE_PTR,           omp_list,               NULL),
  C (WEAK,                     FXTRAN_clause_expr,     NULL),
  C (WRITE,                    FXTRAN_clause_expr,     NULL),
  { NULL }
};

#undef C

const FXTRAN_directive_lang FXTRAN_omp_target_lang =
{
  "OpenMP Target", "$omp", FXTRAN_OTD, _T(_S(BROKEN) H _S(OPENMP)), directives, clauses, NULL
};

