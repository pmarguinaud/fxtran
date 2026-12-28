/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : declarations */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"

static void FXTRAN_stmt_attr_extra (const char * t, const FXTRAN_char_info * ci, 
		                    FXTRAN_xmlctx * ctx, const char * attr, FXTRAN_stmt_stack * stack)
{
  int k = FXTRAN_attr0 (t, ci, ctx, attr);
  XAD(k);

  skip_dc ();
    
  stmt_entity_list (t, ci, ctx, 1, 0, &seda_entity, stack);
}

#define def_attr_extra_func(T) \
def_extra_proto(T)                                          \
{                                                           \
  return FXTRAN_stmt_attr_extra (t, ci, ctx, #T, stack);    \
}

def_attr_extra_func(ASYNCHRONOUS);
def_attr_extra_func(ALLOCATABLE);
def_attr_extra_func(FINAL);
def_attr_extra_func(TARGET);
def_attr_extra_func(POINTER);
def_attr_extra_func(EXTERNAL);
def_attr_extra_func(CONTIGUOUS);
def_attr_extra_func(INTRINSIC);
def_attr_extra_func(OPTIONAL);
def_attr_extra_func(PROTECTED);

def_attr_extra_func(VOLATILE);
def_attr_extra_func(VALUE);

#undef def_attr_extra_func

def_extra_proto (CRAYPOINTER)
{

  XAD(7);

  XST (_T(_S(CRAY) H _S(POINTER) H _S(ASSOCIATION)  H _S(LIST)));

  while (1)
    {
      int k, kp;

      XST (_T(_S(CRAY) H _S(POINTER) H _S(ASSOCIATION)));
      if (t[0] != '(')
        FXTRAN_THROW ("Expected `('");
     
      XAD(1);
      k = FXTRAN_eat_word (t);
      XST (_T(_S(CRAY) H _S(POINTER)));
      XNT (_T(_S(NAME)), k); 
      XAD(k);
      XET ();

      if (t[0] != ',')
        FXTRAN_THROW ("Expected `,'");
      XAD(1);
      
      XST (_T(_S(CRAY) H _S(POINTEE)));
      kp = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);

      FXTRAN_expr (t, ci, kp-1, ctx);
      XAD(kp-1);
      XET ();

      if (t[0] != ')')
        FXTRAN_THROW ("Expected `)'");
      XAD(1);
      
      XET ();

      switch (t[0])
        {
          case ',':
            XAD (1);
            break;
          case '\0':
            goto end;
          default:
            break;
        }
    }
end:

  XET ();

}

def_process_list_elt_proto (pupr_entity)
{
  int k;
  XST (_T(_S(ENTITY)));
  k = FXTRAN_generic_spec (t, ci, ctx);
  if (k != kmax)
    FXTRAN_THROW ("Malformed generic spec");
  XAD(k);
  XET ();
  return 1;
}

static void stmt_pupr_extra (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  if (t[0] == '\0') 
    return;

  skip_dc ();
    
  FXTRAN_process_list (t, ci, ctx, ",", _T(_S(ENTITY) H _S(LIST)), strlen (t),
		        pupr_entity, NULL);
  
}

def_extra_proto (PUBLIC)
{
  XAD(6);
  return stmt_pupr_extra (t, ci, ctx);
}

def_extra_proto (PRIVATE)
{
  XAD(7);
  return stmt_pupr_extra (t, ci, ctx);
}


def_process_list_elt_proto(saved_entity) 
{
  int seen_slash = 0;
  int k;
  XST (_T(_S(SAVED) H _S(ENTITY)));
  if (t[0] == '/')
    {
      seen_slash = 1;
      XAD(1);
    }
  k = FXTRAN_eat_word (t);

  XST (_T(_S(ENTITY) H _S(NAME)));
  XNT (_T(_S(NAME)), k);
  XAD(k);
  XET ();

  if (seen_slash)
    {
      if (t[0] == '/')
        XAD(1);
      else
        FXTRAN_THROW ("Expected closing '/'"); 
    }
  
  XET ();

  return 1;
}


def_extra_proto (SAVE)
{
  XAD(4);

  if (t[0] == '\0') 
    return;

  skip_dc ();
    
  FXTRAN_process_list (t, ci, ctx, ",", _T(_S(SAVED) H _S(ENTITY) H _S(LIST)), strlen (t),
		        saved_entity, NULL);
}

def_extra_proto (CODIMENSION)
{
  int k = FXTRAN_attr0 (t, ci, ctx, "CODIMENSION");

  XAD(k);

  skip_dc ();

  stmt_entity_list (t, ci, ctx, 1, 0, &seda_entity, stack);
}

def_extra_proto (DIMENSION)
{
  int k = FXTRAN_attr0 (t, ci, ctx, "DIMENSION");

  XAD(k);

  skip_dc ();

  stmt_entity_list (t, ci, ctx, 1, 0, &seda_entity, stack);
}

def_extra_proto (INTENT)
{
  int k = FXTRAN_attr0 (t, ci, ctx, "INTENT");

  XAD(k);

  k = FXTRAN_str_at_level (t, ci, ")", 0);

  if (k)
    XAD(k);

  skip_dc ();

  stmt_entity_list (t, ci, ctx, 1, 0, &seda_entity, stack);
}

def_extra_proto (BIND)
{
  /* entities, identifiers */
  int k = FXTRAN_attr0 (t, ci, ctx, "BIND");

  XAD(k);

  skip_dc ();

  stmt_entity_list (t, ci, ctx, 1, 1, &seda_entity, stack);
}

static void stmt_clty_extra (const char * t, const FXTRAN_char_info * ci, 
                             FXTRAN_xmlctx * ctx, const char * T, const char * N)
{
  XAD(strlen (T));

  while (t[0] == ',')
    {
      int k;
      XAD(1);
      k = FXTRAN_attr (t, ci, ctx);
      if (k == 0)
        FXTRAN_THROW ("Cannot parse type attribute");
      XAD(k);
    }

  skip_dc ();

  XAD (stmt_unit_name (t, ci, "", N, ctx));

  if (t[0] == '(')
    {
      int k;
      k = stmt_actual_args (t, ci, ctx, &saap_typeparmname);
      XAD (k);
    }
}

def_extra_proto (TYPE)
{
  return stmt_clty_extra (t, ci, ctx, "TYPE", _T(_S(TYPE) H _S(NAME)));
}

def_extra_proto (CLASS)
{
  return stmt_clty_extra (t, ci, ctx, "CLASS", _T(_S(CLASS) H _S(NAME)));
}

def_extra_proto (ENDTYPE)
{
  XAD(7);
  if (t[0])
    stmt_unit_name (t, ci, "", _T(_S(TYPE) H _S(NAME)), ctx);
}

def_extra_proto (ENDCLASS)
{
  XAD(8);
  if (t[0])
    stmt_unit_name (t, ci, "", _T(_S(CLASS) H _S(NAME)), ctx);
}


def_extra_proto (TYPEDECL)
{
  int k;
  int nattr = 0;
  int isoldchar = zstrcmp ("CHARACTER*", t);
  int seen_dc = 0;


  XSA (_T(_S(TYPE) H _S(SPEC)));
  k = FXTRAN_typespec (t, ci, ctx);
  if (k == 0)
    FXTRAN_THROW ("Expected a type");
  XAD(k);
  XEA ();

  if (t[0] == 0)
    return;

  while (t[0] == ',')
    {
      XAD(1);
      k = FXTRAN_attr (t, ci, ctx);
      if ((nattr == 0) && (k == 0) && isoldchar)  /* May be a CHARACTER*8, C */
        break;
      XAD(k);
      nattr++;
    }

  seen_dc = t[0] == ':';

  skip_dc ();

  stmt_entity_list (t, ci, ctx, seen_dc, 0, &seda_entity, stack);

}

/* TODO : parse binding name expr */
def_process_list_elt_proto(binding_name) 
{
  XST (_T(_S(BINDING) H _S(NAME)));
  XNT (_T(_S(NAME)), kmax);
  XAD (kmax);
  XET ();
  return 1;
}


def_extra_proto (GENERIC)
{
  int k;
  XAD(7);

  while (t[0] == ',')
    {
      XAD(1);
      k = FXTRAN_attr (t, ci, ctx);
      XAD(k);
    }

  skip_dc ();

  XST (_T(_S(GENERIC) H _S(SPEC)));
  k = FXTRAN_generic_spec (t, ci, ctx);
  XAD(k);
  XET ();
  
  if ((t[0] == '=') && (t[1] == '>'))
    {
      XAD(2);
    }
  else
    FXTRAN_THROW ("Expected `=>'"); 
  
  FXTRAN_process_list (t, ci, ctx, ",", _T(_S(BINDING) H _S(NAME) H _S(LIST)), strlen (t),
	        	binding_name, NULL);
  

  return;
}

def_extra_proto (COMPONENTDECL)
{
  return stmt_TYPEDECL_extra (t, ci, stack, ctx);
}


def_extra_proto (PARAMETER)
{

  XAD(10);
  
  stmt_entity_list (t, ci, ctx, 0, 0, &seda_entity, stack);
}

def_extra_proto (ENUM)
{
  XAD(4);
  if (zstrcmp (",BIND(C)", t))
    {
      XAD(1);
      XST(_T(_S(BIND) H _S(SPEC)));
      XAD(7);
      XET ();
    }
}

def_extra_proto (ENUMERATOR)
{
  XAD(10);
  skip_dc ();

  stmt_entity_list (t, ci, ctx, 0, 0, &seda_enumerator, stack);
}

def_process_list_elt_proto (equivalence_object)
{
  XST (_T(_S(EQUIVALENCE) H _S(OBJECT)));
  FXTRAN_expr (t, ci, kmax, ctx);
  XAD(kmax);
  XET ();
  return 1;
}

def_process_list_elt_proto (equivalence_set)
{
  int k;
  XST (_T(_S(EQUIVALENCE) H _S(SET)));
  if (t[0] != '(')
    FXTRAN_THROW ("Expected `('");
  XAD(1);
  k = FXTRAN_str_at_level (t, ci, ")", 0);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(EQUIVALENCE) H _S(OBJECT) H _S(LIST)), k,
		       equivalence_object, NULL);
  XAD(k);
  XET ();
  return 1;
}

def_extra_proto (EQUIVALENCE)
{
  XAD(11);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(EQUIVALENCE) H _S(SET) H _S(LIST)), strlen (t),
		       equivalence_set, NULL);
}

def_process_list_elt_proto (data_stmt_object)
{
  XST (_T(_S(DATA) H _S(STMT) H _S(OBJECT)));
  FXTRAN_expr (t, ci, kmax, ctx);
  XAD(kmax);
  XET ();
  return 1;
}

int data_stmt_value (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int kmax, void * data)
{
  int i;
  XST (_T(_S(DATA) H _S(STMT) H _S(VALUE)));

  for (i = 0; t[i] && (i < kmax); i++)
    if (!FXTRAN_isalnum (t[i]) && (t[i] != '_'))
      break;
  if (t[i] == '*')
    {
      XST (_T(_S(DATA) H _S(STMT) H _S(REPEAT)));
      FXTRAN_expr (t, ci, i, ctx);
      XAD(i);
      XET ();
      XAD(1);
      kmax = kmax - i - 1;
    }

  XST (_T(_S(DATA) H _S(STMT) H _S(CONSTANT)));

  FXTRAN_expr (t, ci, kmax, ctx);

  XAD(kmax);
  XET ();
  XET ();

  return 1;
}

def_extra_proto (DATA)
{
  int k;
  XAD(4);

  while (t[0])
    {
      k = FXTRAN_str_at_level (t, ci, "/", 0);

      if (k == 0)
        FXTRAN_THROW ("Expected `/'");

      XST (_T(_S(DATA) H _S(STMT) H _S(SET)));
      FXTRAN_process_list (t, ci, ctx, ",", _T(_S(DATA) H _S(STMT) H _S(OBJECT) H _S(LIST)), 
		           k-1, data_stmt_object, NULL);

      XAD(k);

      k = FXTRAN_str_at_level (t, ci, "/", 0);

      if (k == 0)
        FXTRAN_THROW ("Expected `/'");

      FXTRAN_process_list (t, ci, ctx, ",", 
		           _T(_S(DATA) H _S(STMT) H _S(VALUE) H _S(LIST)), 
			   k-1, data_stmt_value, NULL);

      XAD(k);

      XET ();

      if (t[0] == ',') /* optional comma */
        XAD(1);
    }
  
}

static void stmt_comnml_extra (const char * t, const FXTRAN_char_info * ci, 
		               FXTRAN_xmlctx * ctx, const stmt_entity_decl_parms * seda, 
			       const char * name, FXTRAN_stmt_stack * stack)
{
  int k;

again:

  if (t[0] == '/')
    {
      XAD(1);
      if (t[0] == '/') /* Blank common */
        {
          XAD(1);
        }
      else
        {
          k = FXTRAN_eat_word (t);
          XNT (name, k);
          XAD(k);
          if (t[0] != '/')
            FXTRAN_THROW ("Expected `/'");
          XAD(1);
        }
    }

  k = FXTRAN_str_at_level (t, ci, "/", 0);
  if (k == 0)
    k = strlen (t);
  else
    {
      k = k - 1;
      if (t[k-1] == ',')
        k--;
    }

  {
    alloc (char, t1, k+1);
    alloc (FXTRAN_char_info, ci1, k+1);
    FXTRAN_char_info_init (ci1, k);
    FXTRAN_restrict_tci (t1, ci1, t, ci, k);
    stmt_entity_list (t1, ci1, ctx, 1, 0, seda, stack);
    XAD(k);
  }

  if (t[0] == ',')
    XAD(1);

  if (t[0] == '/')
    goto again;
}

def_extra_proto (COMMON)
{
  XAD(6);
  stmt_comnml_extra (t, ci, ctx, &seda_common, _T(_S(COMMON) H _S(BLOCK) H _S(NAME)), stack);
}

def_extra_proto (NAMELIST)
{
  XAD(8);
  stmt_comnml_extra (t, ci, ctx, &seda_namelist, _T(_S(NAMELIST) H _S(GROUP) H _S(NAME)), stack);
}

def_process_list_elt_proto (letter_spec)
{

  FXTRAN_xml_word_tag (_T(_S(LETTER) H _S(SPEC)), ci->offset, ci[kmax-1].offset+1, ctx);

  return 1;
}

def_process_list_elt_proto (implicit_spec)
{
  int i;
  int k;
  const char * T = t;


  for (i = 0; FXTRAN_types[i]; i++)
    if (zstrcmp (FXTRAN_types[i], t))
      break;

  if (FXTRAN_types[i] == NULL)
    FXTRAN_THROW ("Unknown type"); 

  XST (_T(_S(IMPLICIT) H _S(SPEC)));
  XST (_T(_S(TYPE) H _S(SPEC)));
  k = strlen (FXTRAN_types[i]);
  XAD(k);

  if (t[0] == '(')
    {
      k = FXTRAN_str_at_level (t, ci, ")", ci[0].parens);
      if (&t[k] - T >= kmax)
        goto letter_spec;
    }

  k = typespec_ext (t, ci, ctx, i);

  XAD(k);


letter_spec:
  XET ();

  if (t[0] != '(')
    FXTRAN_THROW ("Expected `('"); 

  XAD(1);

  k = FXTRAN_str_at_level (t, ci, ")", ci[0].parens-1);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(LETTER) H _S(SPEC) H _S(LIST)), 
		       k-1, letter_spec, NULL);

  XAD(k);
  XET ();

  return 1;
}

def_extra_proto (IMPLICIT)
{
  int k;
  XAD(8);
  k = strlen (t);
  FXTRAN_process_list (t, ci, ctx, ",",
	               _T(_S(IMPLICIT) H _S(SPEC) H _S(LIST)), 
		       k, implicit_spec, NULL);
  
}

def_extra_proto (IMPLICITNONE)
{
  int k;
  XAD(8);
  XSP();
  XAD(4);

  if (t[0] == '\0')
    return;

  if (t[0] != '(')
    FXTRAN_ABORT ("Expected '('");

  XAD (1);

  XST (_T(_S(IMPLICIT) H _S(NONE) H _S(SPEC) H _S(LIST)));
  while (1)
    {
      if (t[0] == ')') /* List might be empty */
        break;
      k = FXTRAN_eat_word (t);
      if (k == 0)
        FXTRAN_ABORT ("Expected spec");

      XST (_T(_S(IMPLICIT) H _S(NONE) H _S(SPEC)));
      XAD (k);
      XET ();
      if (t[0] == ')')
        break;
      if (t[0] != ',')
        FXTRAN_ABORT ("Expected ','");
      XAD (1);
    }
  XET ();
}

def_stmt_empty (SEQUENCE)
def_stmt_empty (ENDENUM)
