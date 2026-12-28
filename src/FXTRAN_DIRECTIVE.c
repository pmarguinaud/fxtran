/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include <string.h>
#include <strings.h>

#include "FXTRAN_DIRECTIVE.h"
#include "FXTRAN_MASK.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_CHARINFO.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"

#define fc_isspace(c) (((c) == ' ') || ((c) == '\t'))

/* Directives of the user; the name of the sentinel and the tag depend on the option */
static const FXTRAN_directive_lang custom_lang =
{
  "custom", NULL, FXTRAN_DDD, _T(_S(BROKEN) H _S(STMT)), NULL, NULL, NULL
};

/* The first language which accepts a sentinel is used */
static const FXTRAN_directive_lang * const langs[] =
{
  &FXTRAN_omp_target_lang, &FXTRAN_omp_lang, &FXTRAN_acc_lang, &custom_lang
};

static const int nlangs = sizeof (langs) / sizeof (langs[0]);

static int is_enabled (const FXTRAN_directive_lang * lang, const FXTRAN_opts * opts)
{
  switch (lang->mask)
    {
      case FXTRAN_OTD: return opts->openmp_target;
      case FXTRAN_OMD: return opts->openmp;
      case FXTRAN_ACC: return opts->openacc;
      case FXTRAN_DDD: return opts->directive != NULL;
    }
  return 0;
}

/* The sentinel is followed by a blank; & is accepted in the continuation of a directive. In fixed form,
 * the next character is in column 6 : 0 is the same as a blank, and any character marks a continuation. */
static int is_followed (char c, int fixed, int in)
{
  if (fc_isspace (c))
    return 1;
  if (fixed)
    return in || (c == '0');
  return in && (c == '&');
}

int FXTRAN_handle_sentinel (FXTRAN_xmlctx * ctx, const char * text, FXTRAN_char_info * ci, int i,
                            int fixed, FXTRAN_sentinel_state * state)
{
  int j, k, len = 0;
  char mask = FXTRAN_NON;

  if (text[i+1] != '$')
    return 0;

  /* Nothing but blanks before the sentinel */
  for (j = i-1; (j >= 0) && (text[j] != '\n'); j--)
    if (! fc_isspace (text[j]))
      return 0;

  for (k = 0; k < nlangs; k++)
    {
      const FXTRAN_directive_lang * lang = langs[k];
      int in = state->in & (1 << k);
      const char * sentinel;
      int n;

      if (! is_enabled (lang, &ctx->opts))
        continue;

      /* directive_st ends with a space */
      sentinel = lang->sentinel ? lang->sentinel : ctx->opts.directive_st;
      n = lang->sentinel ? strlen (sentinel) : ctx->opts.directive_ln-1;

      if ((strncasecmp (&text[i+1], sentinel, n) == 0) && is_followed (text[i+1+n], fixed, in))
        {
          mask = lang->mask;
          len = n+1;
        }
      else if ((lang->mask == FXTRAN_OMD) && /* conditional compilation */
               (fc_isspace (text[i+2]) || ((! fixed) && in && (text[i+2] == '&'))))
        {
          mask = FXTRAN_OMC;
          len = 2;
        }

      if (len)
        break;
    }

  if (len == 0)
    return 0;

  for (j = 0; j < len; j++)
    ci[i+j].mask = mask;

  state->in |= 1 << k;

  return len;
}

const FXTRAN_directive_lang * FXTRAN_check_directive (const char * t, const FXTRAN_char_info * ci, int i1, int i2,
                                                      FXTRAN_xmlctx * ctx)
{
  const FXTRAN_directive_lang * lang = NULL;
  int i, k, code;
  char mask;

/* Find beginning of line */
  for (i = i1; i; i--)
    if (t[i-1] == '\n')
      break;

/* Goto first non white-space char */
  for (; fc_isspace (t[i]); i++);

  mask = ci[i].mask;
  code = mask == FXTRAN_OMC;

  for (k = 0; k < nlangs; k++)
    if (mask == langs[k]->mask)
      lang = langs[k];

  if ((lang == NULL) && (! code))
    return NULL;

  for (; i < i2+1; i++)
    if (ci[i].column == 0)
      {
        char mask1;
        int seencode = 0;

        /* Goto first non white-space char */
        for (; fc_isspace (t[i]); i++);

        mask1 = ci[i].mask;

        for (; i < i2+1; i++)
          if (t[i] == '\n')
            break;
          else if ((ci[i].mask == FXTRAN_COD) || (ci[i].mask == FXTRAN_STR))
            seencode = 1;

        if (seencode && (mask1 != mask))
          {
            if (code)
              FXTRAN_THROW ("Malformed OpenMP statement");
            else
              FXTRAN_THROW ("Malformed %s directive", lang->sentinel ? lang->name : ctx->opts.directive);
          }
      }

  return lang;
}

/* The tables of the language are searched first, then the tables of the languages which follow (next); a longer
 * keyword always wins */
static const FXTRAN_directive * find_directive (const char * t, const FXTRAN_directive_lang * lang)
{
  const FXTRAN_directive * d, * found = NULL;

  for (; lang; lang = lang->next)
    for (d = lang->directives; d->keyword; d++)
      if ((strncmp (d->keyword, t, d->len) == 0) && ((found == NULL) || (d->len > found->len)))
        found = d;

  return found;
}

static const FXTRAN_clause * find_clause (const char * t, const FXTRAN_directive_lang * lang)
{
  const FXTRAN_clause * c, * found = NULL;

  for (; lang; lang = lang->next)
    for (c = lang->clauses; c->keyword; c++)
      if ((strncmp (c->keyword, t, c->len) == 0) && ((found == NULL) || (c->len > found->len)))
        found = c;

  return found;
}

void FXTRAN_dump_directive (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang)
{
  if (ctx->in_stmt)
    FXTRAN_ABORT ("Expected ctx->in_stmt == 0");

  if (lang->directives)
    {
      const FXTRAN_directive * d = find_directive (t, lang);

      XST (d ? d->tag : lang->broken);

      ctx->in_stmt = 1;

      if (d && d->args)
        d->args (t + d->len, ci + d->len, ctx, lang);
    }
  else
    {
      alloc (char, tag, ctx->opts.directive_ln+15);

      strcpy (tag, ctx->opts.directive);
      strcat (tag, "-directive");

      XST (tag);

      ctx->in_stmt = 1;
    }

  XAD (strlen (t));

  XET ();

  ctx->in_stmt = 0;
}

int FXTRAN_directive_nested (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                             const FXTRAN_directive_lang * lang, int len, int clauses)
{
  /* The functions for the tables read the text until its end, and expect that it is not inside parentheses.
   * Keep the character before the text, as the end of a tag is computed with ci[-1] */
  int i, level = ci->parens;
  alloc (char, text, len+1);
  alloc (FXTRAN_char_info, cinfo, len+2);

  strncpy (text, t, len);
  text[len] = '\0';

  cinfo[0] = ci[-1];
  cinfo[len+1] = ci[len];
  for (i = 0; i < len; i++)
    {
      cinfo[i+1] = ci[i];
      cinfo[i+1].parens -= level;
    }

  if (clauses)
    {
      FXTRAN_directive_clauses (text, &cinfo[1], ctx, lang);
    }
  else
    {
      const FXTRAN_directive * d = find_directive (text, lang);
      const char * t = text;
      const FXTRAN_char_info * ci = &cinfo[1];

      XST (d ? d->tag : lang->broken);
      if (d && d->args)
        d->args (t + d->len, ci + d->len, ctx, lang);
      XAD (len);
      XET ();
    }

  return len;
}

void FXTRAN_directive_clauses (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  /* A comma is allowed between the directive and the first clause */
  if (t[0] == ',')
    XAD (1);

  while (t[0])
    {
      const FXTRAN_clause * c = find_clause (t, lang);

      if (c == NULL)
        FXTRAN_THROW ("Unknown %s clause", lang->name);

      XST (_T(_S(CLAUSE)));
      XST (_T(_S(NAME)));
      XAD (c->len);
      XET ();

      if (c->args)
        XAD (c->args (t, ci, ctx, lang, c));

      XET ();

      if (t[0] == ',')
        XAD (1);
    }
}

int FXTRAN_clause_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                        const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;

  if (t[0] == '(')
    {
      int k = FXTRAN_str_at_level (t, ci, ")", 0);
      XAD (1);
      FXTRAN_expr (t, ci, k-2, ctx);
      XAD (k-1);
    }

  return t - T;
}

int FXTRAN_clause_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                        const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');

  k = FXTRAN_eat_word (t);

  if (k == 0)
    FXTRAN_THROW ("Malformed %s clause", lang->name);

  XST (_T(_S(TYPE)));
  XAD (k);
  XET ();

  FXTRAN_EXPECT (')');

  return t - T;
}

int FXTRAN_clause_schedule (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const FXTRAN_clause * clause)
{
  const char * T = t;
  int k;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_prefixes (t, ci, ctx, lang));

  k = FXTRAN_eat_word (t);

  if (k == 0)
    FXTRAN_THROW ("Malformed %s clause", lang->name);

  XST (_T(_S(TYPE)));
  XAD (k);
  XET ();

  if (t[0] == ',')
    {
      XAD (1);
      XST (_T(_S(CHUNK) H _S(SIZE)));
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD (k-1);
      XET ();
    }

  FXTRAN_EXPECT (')');

  return t - T;
}

int FXTRAN_directive_common (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int k;

  XST (_T(_S(COMMON) H _S(BLOCK)));
  XAD (1);
  k = FXTRAN_eat_word (t);
  if (k == 0)
    FXTRAN_THROW ("Expected common block name");
  XNT (_T(_S(COMMON) H _S(BLOCK) H _S(NAME)), k);
  XAD (k);
  if (t[0] != '/')
    FXTRAN_THROW ("Expected common block name");
  XAD (1);
  XET ();

  return t - T;
}

/* Length of what precedes a character, or the ) which closes the current parentheses */
static int directive_item (const char * t, const FXTRAN_char_info * ci, const char * sep)
{
  int kp = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);
  int k = FXTRAN_str_at_level_ir (t, ci, sep, ci->parens, kp);
  return (k ? k : kp)-1;
}

int FXTRAN_directive_exprs (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang)
{
  const char * T = t;

  while (t[0] != ')')
    {
      if (t[0] == '/')
        {
          XAD (FXTRAN_directive_common (t, ci, ctx));
        }
      else
        {
          int k = directive_item (t, ci, ",");
          FXTRAN_expr (t, ci, k, ctx);
          XAD (k);
        }

      if (t[0] == ',')
        XAD (1);
      else if (t[0] != ')')
        FXTRAN_THROW ("Malformed %s clause", lang->name);
    }

  return t - T;
}

/* The arguments of these modifiers are not expressions */
static int is_raw_prefix (const char * t, int k)
{
  return ((k ==  8) && (strncmp (t, "ITERATOR",     8) == 0)) ||
         ((k == 11) && (strncmp (t, "PREFER_TYPE", 11) == 0));
}

int FXTRAN_directive_prefixes (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang)
{
  const char * T = t;
  int k;

  /* Nothing between the parentheses, or no colon */
  if ((t[0] == ')') || (t[directive_item (t, ci, ":")] != ':'))
    return 0;

  while (t[0] != ':')
    {
      int kc = directive_item (t, ci, ":");
      int n = directive_item (t, ci, ",");

      if (kc < n)
        n = kc;

      if (n == 0)
        FXTRAN_THROW ("Malformed %s clause; expected a word", lang->name);

      k = FXTRAN_eat_word (t);

      XST (_T(_S(PREFIX)));
      if ((k == n) || is_raw_prefix (t, k))
        {
          XAD (n);
        }
      else if (k && (t[k] == '(') && (FXTRAN_str_at_level (t, ci, ")", ci->parens) == n))
        {
          XAD (k+1);
          XAD (FXTRAN_directive_exprs (t, ci, ctx, lang));
          XAD (1);
        }
      else
        {
          FXTRAN_expr (t, ci, n, ctx);
          XAD (n);
        }
      XET ();

      if (t[0] == ',')
        XAD (1);
    }

  XAD (1);

  return t - T;
}

/* Until ) or : */
int FXTRAN_directive_names (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                            const FXTRAN_directive_lang * lang, const char * list_tag, const char * tag)
{
  const char * T = t;
  int k;

  XST (list_tag);

  while ((t[0] != ')') && (t[0] != ':'))
    {
      if (t[0] == '/')
        {
          XAD (FXTRAN_directive_common (t, ci, ctx));
        }
      else
        {
          k = FXTRAN_eat_word (t);
          if (k == 0)
            FXTRAN_THROW ("Malformed %s clause; expected a name", lang->name);
          if ((t[k] == '(') || (t[k] == '%'))  /* part of a variable */
            {
              int kc = directive_item (t, ci, ":");
              k = directive_item (t, ci, ",");
              if (kc < k)
                k = kc;
              FXTRAN_expr (t, ci, k, ctx);
            }
          else
            {
              XNT (tag, k);
            }
          XAD (k);
        }
      if (t[0] == ',')
        XAD (1);
      else if ((t[0] != ')') && (t[0] != ':'))
        FXTRAN_THROW ("Malformed %s clause", lang->name);
    }

  XET ();

  return t - T;
}

int FXTRAN_directive_names_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                                 const FXTRAN_directive_lang * lang, const char * list_tag, const char * tag)
{
  const char * T = t;

  FXTRAN_EXPECT ('(');
  XAD (FXTRAN_directive_names (t, ci, ctx, lang, list_tag, tag));
  FXTRAN_EXPECT (')');

  return t - T;
}

int FXTRAN_directive_operator (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                               const FXTRAN_directive_lang * lang, const char * word_tag)
{
  const char * T = t;
  int k, kn, kc;

  /* Modifiers : inscan, original (shared), step (1)... */
  while (((kc = directive_item (t, ci, ",")) < directive_item (t, ci, ":")) && (t[kc] == ','))
    {
      if (FXTRAN_eat_word (t) == kc)
        {
          XNT (_T(_S(MODIFIER) H _S(NAME)), kc);
        }
      else
        {
          XST (_T(_S(MODIFIER)));
          FXTRAN_expr (t, ci, kc, ctx);
          XET ();
        }
      XAD (kc+1);
    }

  k = directive_item (t, ci, ":")+1;
  kn = FXTRAN_eat_word (t);

  if ((k <= 1) || (t[k-1] != ':'))
    FXTRAN_THROW ("Malformed %s clause; expected `:'", lang->name);

  if (kn)
    {
      XNT (word_tag, kn);
      XAD (kn);
    }
  else
    {
      XNO (_T(_S(OPERATOR)), k-1);
      XAD (k-1);
    }

  FXTRAN_EXPECT (':');

  return t - T;
}
