/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#ifndef _FXTRAN_STMT_PRIV_H
#define _FXTRAN_STMT_PRIV_H

/* What the files FXTRAN_STMT*.c share. Other modules should include FXTRAN_STMT.h only */

#include "FXTRAN_STMT.h"
#include "FXTRAN_CHARINFO.h"
#include "FXTRAN_XML.h"

/* t begins with x */
#define zstrcmp(x,y) \
  (!strncmp (x,y,strlen(x)))

/* Skip `::' */
#define skip_dc() \
do {                                       \
  if (t[0] == ':')                         \
    {                                      \
      if (t[1] == ':')                     \
        {                                  \
          XAD(2);                          \
        }                                  \
      else                                 \
        {                                  \
          FXTRAN_THROW ("Expected `::'");  \
          return;                          \
        }                                  \
    }                                      \
} while (0)

/* Function which processes the content of statement T */
#define def_extra_proto(T) \
void stmt_##T##_extra (const char * t, const FXTRAN_char_info * ci, \
                       FXTRAN_stmt_stack * stack, FXTRAN_xmlctx *ctx)

/* Statements without anything to process */
#define def_stmt_empty(T) \
def_extra_proto (T) { }

/* Tags to close (ctu) and open (otu) before (1) and after (2) a statement */
typedef struct xml_tu 
{
  int xml_ctu1;
  const char * xml_otu1[20];
  int xml_ctu2;
  const char * xml_otu2[20];
} xml_tu;

typedef struct stmt_actual_args_parms
{
  const char * argl;
  const char * argn;
  int allow_column;
  int typespec;
  int list;
  int allow_asterix;
} 
stmt_actual_args_parms;

typedef struct stmt_entity_decl_parms
{
  const char * lst;
  const char * lste;
  const char * lsten;
} 
stmt_entity_decl_parms;

/* These symbols are not exported by the library */
#pragma GCC visibility push(hidden)

/* FXTRAN_STMT.c */
const char * stmt_as_str (FXTRAN_stmt_type type);
void stmt_report (FXTRAN_xmlctx *, int, const char *, ...);

/* FXTRAN_STMT_TYPE.c */
FXTRAN_stmt_type get_FXTRAN_stmt_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_stmt_stack * stack,
                                       FXTRAN_xmlctx * ctx, int * pexpect_pu, xml_tu * tu);

/* FXTRAN_STMT_BLOCK.c */
void stmt_block_handle (const char * t, FXTRAN_stmt_type Type, int expect_pu, int label,
                        FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx, xml_tu * tu);
FXTRAN_stmt_type stmt_end_unit (FXTRAN_stmt_stack * stack, FXTRAN_xmlctx * ctx);
int seen_contains (FXTRAN_stmt_stack * stack);

/* FXTRAN_STMT_UTIL.c */
extern const stmt_actual_args_parms saap_actual, saap_allocate, saap_sync, saap_filepos, saap_close,
  saap_open, saap_flush, saap_inquiry, saap_io, saap_wait,
  saap_typeparmname;
extern const stmt_entity_decl_parms seda_entity, seda_common, seda_namelist, seda_enumerator;

int stmt_unit_name (const char * t, const FXTRAN_char_info * ci, const char * T, const char * N,
                    FXTRAN_xmlctx * ctx);
int stmt_eos_named_label (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx);
int stmt_bos_named_label (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx);
int stmt_endunit_name (const char * t, const FXTRAN_char_info * ci, const char * s, const char * N,
                       FXTRAN_xmlctx * ctx);
int stmt_unit_dummy_args (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                          FXTRAN_stmt_stack * stack);
int ts_with_args (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx);
int stmt_actual_args (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                      const stmt_actual_args_parms * saap);
void stmt_entity_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx,
                       int no_allow_data_init, int allow_common, const stmt_entity_decl_parms * seda,
                       FXTRAN_stmt_stack * stack);
int FXTRAN_generic_spec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx);
int typespec_ext (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, const int ktype);
int FXTRAN_attr0 (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, const char * attr);
int FXTRAN_attr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx);

/* FXTRAN_STMT_DECL.c */
int data_stmt_value (const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *, int, void *);

/* FXTRAN_STMT_{DECL,UNIT,CTRL,EXEC,IO}.c : stmt_ASSIGNMENT_extra, etc. */
#define macro_proto(t,x,nn,isatt,keywords) def_extra_proto (t);
FXTRAN_statement_list(macro_proto)
#undef macro_proto

#pragma GCC visibility pop

#endif
