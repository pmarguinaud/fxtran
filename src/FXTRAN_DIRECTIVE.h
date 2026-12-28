/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_DIRECTIVE_H
#define _FXTRAN_DIRECTIVE_H

#include "FXTRAN_MASK.h"
#include "FXTRAN_XML.h"
#include "FXTRAN_CHARINFO.h"

/*
 * Code shared by all the languages of directives : OpenMP, OpenMP Target, OpenACC, and the directives
 * of the user (-directive). A language is described by a FXTRAN_directive_lang structure.
 */

typedef struct FXTRAN_directive_lang FXTRAN_directive_lang;
typedef struct FXTRAN_directive      FXTRAN_directive;
typedef struct FXTRAN_clause         FXTRAN_clause;

/* Parse what follows the keyword of a clause; return the number of characters which were read */
typedef int (*FXTRAN_clause_args) (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                                   const FXTRAN_directive_lang *, const FXTRAN_clause *);

/* Parse what follows the keyword of a directive */
typedef void (*FXTRAN_directive_args) (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                                       const FXTRAN_directive_lang *);

/* In the tables of directives and clauses, the longest keyword wins : their order does not matter */
struct FXTRAN_directive
{
  const char * keyword;        /* Upper case, without spaces */
  int len;
  const char * tag;
  FXTRAN_directive_args args;  /* NULL : what follows the keyword is not parsed */
};

struct FXTRAN_clause
{
  const char * keyword;
  int len;
  FXTRAN_clause_args args;     /* NULL : keyword alone */
  const char * list_tag;       /* Tag of the list of arguments, for the functions which use it */
};

struct FXTRAN_directive_lang
{
  const char * name;           /* For messages */
  const char * sentinel;       /* Lower case, with $; NULL : defined by -directive */
  char mask;                   /* Mask of the characters of the sentinel */
  const char * broken;         /* Tag of the directives which are not recognized */
  const FXTRAN_directive * directives; /* Ends with { NULL }; NULL : the content is not parsed */
  const FXTRAN_clause * clauses;       /* Ends with { NULL } */
  const FXTRAN_directive_lang * next;  /* Its tables are searched too, if not NULL */
};

#define FXTRAN_DIRECTIVE_ROW(keyword, tag, args) { #keyword, sizeof (#keyword)-1, tag, args }
#define FXTRAN_CLAUSE_ROW(keyword, args, list_tag) { #keyword, sizeof (#keyword)-1, args, list_tag }

/* Masks of the characters of the sentinels */
#define FXTRAN_is_directive_mask(m) \
  (((m) == FXTRAN_OMD) || ((m) == FXTRAN_ACC) || ((m) == FXTRAN_OTD) || ((m) == FXTRAN_DDD))

#define FXTRAN_is_sentinel_mask(m) \
  (FXTRAN_is_directive_mask (m) || ((m) == FXTRAN_OMC))

/* Languages found by FXTRAN_FREE_decode and FXTRAN_FIXED_decode */
typedef struct FXTRAN_sentinel_state
{
  int in;     /* Languages (one bit for each) of the current directive or statement */
  int line;   /* True if the current line starts with a sentinel */
} FXTRAN_sentinel_state;

/* If there is a sentinel at position i (a !), set its mask, update the state and return its length; otherwise return 0 */
int FXTRAN_handle_sentinel (FXTRAN_xmlctx *, const char *, FXTRAN_char_info *, int, int, FXTRAN_sentinel_state *);

/* Language of the directive between two positions, or NULL; check that all the lines have the same sentinel */
const FXTRAN_directive_lang * FXTRAN_check_directive (const char *, const FXTRAN_char_info *, int, int, FXTRAN_xmlctx *);

void FXTRAN_dump_directive (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *, const FXTRAN_directive_lang *);

/* Functions for the tables */

void FXTRAN_directive_clauses (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                               const FXTRAN_directive_lang *);

/* (expr), may be missing */
int FXTRAN_clause_expr (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                        const FXTRAN_directive_lang *, const FXTRAN_clause *);

/* (word) */
int FXTRAN_clause_type (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                        const FXTRAN_directive_lang *, const FXTRAN_clause *);

/* ([modifier, ... :] type [, chunk]) */
int FXTRAN_clause_schedule (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                            const FXTRAN_directive_lang *, const FXTRAN_clause *);

/* Functions for the languages; they also return the number of characters which were read */

/* Parse a number of characters, inside the parentheses of a clause, as a directive (last argument : 0),
 * or as a list of clauses (1) */
int FXTRAN_directive_nested (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                             const FXTRAN_directive_lang *, int, int);

/* Modifiers and the colon which follows, if there is one : always, tofrom : or mapper (id), to : */
int FXTRAN_directive_prefixes (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                               const FXTRAN_directive_lang *);

/* /c/ */
int FXTRAN_directive_common (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *);

/* a, b(1:n), c%x, /c/ : until ) */
int FXTRAN_directive_exprs (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                            const FXTRAN_directive_lang *);

/* a, b(1:n), /c/ : until ) or : ; list tag, tag of the elements which are names */
int FXTRAN_directive_names (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                            const FXTRAN_directive_lang *, const char *, const char *);

/* (a, b(1:n), /c/) */
int FXTRAN_directive_names_list (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                                 const FXTRAN_directive_lang *, const char *, const char *);

/* Modifiers and operator of a reduction, and the : which follows; tag of the operator when it is a word */
int FXTRAN_directive_operator (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *,
                               const FXTRAN_directive_lang *, const char *);

/* Read a character which must be there; expects lang and ctx */
#define FXTRAN_EXPECT(c) \
  do {                                                                          \
    if (t[0] != (c))                                                            \
      FXTRAN_THROW ("Malformed %s clause; expected `%c'", lang->name, c);       \
    XAD (1);                                                                    \
  } while (0)

/* Languages */

extern const FXTRAN_directive_lang FXTRAN_omp_lang;
extern const FXTRAN_directive_lang FXTRAN_omp_target_lang;
extern const FXTRAN_directive_lang FXTRAN_acc_lang;

#endif
