/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */

/* Statements : syntax shared by several statements (names, lists, arguments, types, attributes, entities) */

#include <string.h>

#include "FXTRAN_STMT_PRIV.h"
#include "FXTRAN_MISC.h"
#include "FXTRAN_EXPR.h"
#include "FXTRAN_ERROR.h"
#include "FXTRAN_ALPHA.h"
#include "FXTRAN_CTYPE.h"


int stmt_unit_name (const char * t, const FXTRAN_char_info * ci, 
                    const char * T, const char * N, FXTRAN_xmlctx * ctx)
{
  int k1 = strlen (T);
  int k2;
 
  if (k1 > strlen (t))
    return 0;

  k2 = FXTRAN_eat_word (&t[k1]);

  XAD (k1);
  XST (N);
  XNT (_T(_S(NAME)), k2);
  XAD (k2);
  XET ();

  return k1+k2;
}

/* TODO : add a tag for named labels; eg : _T(_S(NAMED) H _S(LABEL)) */

int stmt_eos_named_label (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  int k = FXTRAN_eat_word (t);

  if (k == 0)
    return 0;

  XSP();

  XNT (_T(_S(NAME)), k);

  return k+1;
}

int stmt_bos_named_label (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  int k = FXTRAN_eat_word (t);

  if (k == 0)
    return 0;

  if (t[k] == ':')
    {
      XNT (_T(_S(NAME)), k);
      return k+1;
    }

  return 0;
}

int stmt_endunit_name (const char * t, const FXTRAN_char_info * ci, 
                       const char * s, const char * N, FXTRAN_xmlctx * ctx)
{
  int k;
  const char * T = t;

  if (zstrcmp (s, t))
    {
      int len = strlen (s);
      XAD(len);
    }
  else
    {
      return 0;
    }

  k = strlen (t);
  if (k == 0)
    return 0;

  XST (N);
  XNT (_T(_S(NAME)), k);
  XAD (k);
  XET ();

  return t - T;
}


int stmt_unit_dummy_args (const char * t, const FXTRAN_char_info * ci, 
                          FXTRAN_xmlctx * ctx, FXTRAN_stmt_stack * stack)
{
  int 
    k1 = FXTRAN_str_at_level (t, ci, "(", 0),
    k2 = FXTRAN_str_at_level (t, ci, ")", 0);


  if (k2-k1-1 > 0)
    {
      XAD(k1);
      XST (_T(_S(DUMMY) H _S(ARG) H _S(LIST)));

      while (t[0])
        {
          int k;
	 
          if (t[0] == '*')
            {
              FXTRAN_xml_word_tag (_T(_S(ALT) H _S(RETURN) H _S(SPEC)), ci->offset, ci->offset+1, ctx);
	      XAD(1);
            }
	  else
            {
	      k = FXTRAN_eat_word (t);
	      XST (_T(_S(ARG) H _S(NAME)));
	      XNT (_T(_S(NAME)), k);
	      XAD(k);
	      XET ();
	    }

	  if (t[0] != ',')
            break;

          XAD(1);

        }

      XET ();
    }
  else if (k1 > 0)
    {
      XAD(k1);
      XST (_T(_S(DUMMY) H _S(ARG) H _S(LIST)));
      XET ();
    }

  return k2;
}

#define def_actual_args(n,x,c,t,l,a) \
const stmt_actual_args_parms saap_##n = \
  { _T(x H _S(SPEC)), _T(x), c, t, l, a }

#define def_actual_argsl(n,x,l,c,t,a) \
const stmt_actual_args_parms saap_##n = \
  { _T(l), _T(x), c, t, 1, a }

def_actual_args (  actual,                             _S(ARG), 0, 0, 1, 0);
def_actual_args (allocate,                             _S(ARG), 0, 1, 1, 0);
def_actual_args (    sync,                             _S(ARG), 0, 1, 1, 1);
def_actual_args ( filepos,                  _S(POS) H _S(SPEC), 0, 0, 1, 0);
def_actual_args (   close,                _S(CLOSE) H _S(SPEC), 0, 0, 1, 0);
def_actual_args (    open,              _S(CONNECT) H _S(SPEC), 0, 0, 1, 0);
def_actual_args (   flush,                _S(FLUSH) H _S(SPEC), 0, 0, 1, 0);
def_actual_args ( inquiry,              _S(INQUIRY) H _S(SPEC), 0, 0, 1, 0);
def_actual_args (      io,                _S(IO) H _S(CONTROL), 0, 0, 1, 1);
def_actual_args (    wait,                 _S(WAIT) H _S(SPEC), 0, 0, 1, 0);
static def_actual_args ( kindsel,                 _S(KIND) H _S(SPEC), 0, 0, 0, 0);
static def_actual_args ( charsel,                 _S(CHAR) H _S(SPEC), 1, 0, 0, 1);

static def_actual_argsl (typeparmspec, _S(TYPE) H _S(PARAMETER) H _S(SPEC), 
                  _S(TYPE) H _S(PARAMETER) H _S(SPEC) H _S(LIST), 1, 0, 1);
def_actual_argsl (typeparmname, _S(TYPE) H _S(PARAMETER) H _S(NAME), 
                  _S(TYPE) H _S(PARAMETER) H _S(NAME) H _S(LIST), 0, 0, 0);


#undef def_actual_args

int ts_with_args (const char * t, const FXTRAN_char_info * ci,
                  FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int intrinsic = 0, i;
  int kdn  = FXTRAN_eat_word (t);
  alloc (char, w, kdn+1);
  strncpy (&w[0], t, kdn); w[kdn] = '\0';

  for (i = 0; FXTRAN_types[i]; i++)
    if ((FXTRAN_types_intrinsic[i]) && (0 == strcmp (FXTRAN_types[i], w)))
      {
        intrinsic = 1;
        break;
      }

  if (intrinsic)
    {
      int k = FXTRAN_typespec (t, ci, ctx);
      XAD (k);
    }
  else
    {
      int k = FXTRAN_eat_word (t);
      XST (_T(_S(DERIVED) H _S(TYPE) H _S(SPEC)));
      XST (_T(_S(TYPE) H _S(NAME)));
      XNT (_T(_S(NAME)), k);
      XAD(k);
      if (t[0] == '(')
        {
          k = stmt_actual_args (t, ci, ctx, &saap_typeparmspec);
          XAD (k);
        }
      XET ();
      XET ();
    }
  return t - T;
}

int stmt_actual_args (const char * t, const FXTRAN_char_info * ci, 
                      FXTRAN_xmlctx * ctx, const stmt_actual_args_parms * saap)
{
  const char * T = t;

  if (t[0] != '(')
    return 0;

  XAD(1);

  if (t[0] == ')')
    {
      XST (saap->argl);
      XET ();
      return 2;
    }

  if (saap->typespec)
    {
      int kdc = FXTRAN_str_at_level (t, ci, "::", ci->parens);
      if (kdc)
        {
          int k = ts_with_args (t, ci, ctx);
	  XAD (k);
          if ((t[0] != ':') && (t[1] != ':'))
            FXTRAN_ABORT ("Expected ::");
          XAD(2);
        }
    }

  if (saap->list)
    XST (saap->argl);

  while (t[0])
    {
      if ((t[0] == '*') && ((t[1] == ',') || (t[1] == ')')) && saap->allow_asterix)
        {
          XST (saap->argn);
          XAD (1);
          XET ();
        }
      else if (t[0] == '*') /* Alternate return */
        {
         int k;

          XST (saap->argn);
          XAD (1);

          XST (_T(_S(LABEL)));

          for (k = 0; FXTRAN_isdigit (t[k]); k++);

          if (k == 0)
            FXTRAN_ABORT ("Expected label", ctx);

          XAD(k);
          XET ();
          
          XET ();

          if ((t[0] != ')') && (t[0] != ','))
            FXTRAN_ABORT ("Expected `,' or `)'", ctx);

        }
      else
        {
          int kn = FXTRAN_eat_word (t);
          int kc;
          int kp = FXTRAN_str_at_level (t, ci, ")", ci->parens-1);

          kc = FXTRAN_str_at_level_ir (t, ci, ",", ci->parens, kp);

          if (!kc)
            kc = kp;

          XST (saap->argn);

          if (kn && (t[kn] == '=') && (t[kn+1] != '='))
            {
              XNW (_T(_S(ARG) H _S(NAME)), kn);
              XAD(kn+1); 
              kc = kc - (kn+1);
            }

          if ((! saap->allow_column) || (t[0] != ':'))
            {
              FXTRAN_expr (t, ci, kc-1, ctx);
            }

          XAD(kc-1);

          XET ();
        }

      if (t[0] == ')')
        break;

      XAD(1);
      
    }

  if (saap->list)
    XET ();

  return t - T + 1;
}

int FXTRAN_actual_args (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  return stmt_actual_args (t, ci, ctx, &saap_actual);
}

int FXTRAN_process_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, const char * sep, 
		         const char * lstn, int kmax, 
		         int (*process_list_elt)(const char *, const FXTRAN_char_info *, FXTRAN_xmlctx *, int, void *),
			 void * data)
{
  int lev = ci->parens;
  const char * T = t;
  int i;
  int k;

  XST (lstn);

  while (t[0] && (t - T < kmax))
    {
      k = FXTRAN_str_at_level (t, ci, sep, lev);
      if (k == 0)
        k = strlen (t);
      else
	k = k - 1;
      for (i = 0; i < k; i++)
        if ((ci[i].parens < lev) || (&t[i] - T >= kmax))
          {
            k = i;
	    break;
	  }
      if (k == 0)
        {
          if (t[0] == ',')
            FXTRAN_THROW ("Expected a list element before `,'");
          goto done;
        }
      if (process_list_elt (t, ci, ctx, k, data) < 0)
        {
          if ((t - T > 0) && (t[-1] == ','))
            XAD(-1);
	  goto done;
        }
      XAD(k);
      if (t[0] == ',')
        {
          XAD(1);
          if ((t[0] == '\0') || (t - T >= kmax) || (ci[0].parens < lev))
            FXTRAN_THROW ("Expected a list element after `,'");
        }
    }
done:

  XET ();

  return t - T;
}

def_process_list_elt_proto (shape_spec)
{
  const char * T = t;
  int k;

  XST (_T(_S(SHAPE) H _S(SPEC)));

  if ((kmax == 2) && (t[0] == '.') && (t[1] == '.'))
    {
      XAD (2);
    }
  else
    {
      k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax);
      if (k)
        {
          if (k > 1)
            {
              XST (_T(_S(LOWER) H _S(BOUND)));
              FXTRAN_expr (t, ci, k-1, ctx);
              XAD(k-1);
              XET ();
            }
          XAD(1);
     
          kmax = kmax - (t - T);
        }
     
      if (kmax)
        {
          XST (_T(_S(UPPER) H _S(BOUND)));
          FXTRAN_expr (t, ci, kmax, ctx);
          XAD(kmax);
          XET ();
        }
    }

  XET ();
  return 1;
}

def_process_list_elt_proto (coshape_spec)
{
  const char * T = t;
  int k;

  XST (_T(_S(SHAPE) H _S(SPEC)));

  k = FXTRAN_str_at_level_ir (t, ci, ":", ci[0].parens, kmax);

  if (k)
    {
      if (k > 1)
        {
          XST (_T(_S(LOWER) H _S(COBOUND)));
          FXTRAN_expr (t, ci, k-1, ctx);
          XAD(k-1);
          XET ();
        }
      XAD(1);

      kmax = kmax - (t - T);
    }

  if (kmax)
    {
      XST (_T(_S(UPPER) H _S(COBOUND)));
      FXTRAN_expr (t, ci, kmax, ctx);
      XAD(kmax);
      XET ();
    }

  XET ();
  return 1;
}


static int coarray_spec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx *ctx)
{
  const char * T = t;
  int lev = ci[0].parens;
  int k;

  if (t[0] == '[')
    {
      XST (_T(_S(COARRAY) H _S(SPEC)));
      XAD(1);
      if ((k = FXTRAN_str_at_level (t, ci, "]", lev)))
        {

          FXTRAN_process_list (t, ci, ctx, ",", _T(_S(COSHAPE) H _S(SPEC) H _S(LIST)), k,
			       coshape_spec, NULL);
	  XAD(k-1);
          XAD(1);
          XET ();
        }
       
    }

  return t - T;
}

static int array_spec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx *ctx)
{
  const char * T = t;
  int lev = ci[0].parens;
  int k;

  if (t[0] == '(')
    {
      XST (_T(_S(ARRAY) H _S(SPEC)));
      XAD(1);
      if ((k = FXTRAN_str_at_level (t, ci, ")", lev)))
        {

          FXTRAN_process_list (t, ci, ctx, ",", _T(_S(SHAPE) H _S(SPEC) H _S(LIST)), k,
			       shape_spec, NULL);
	  XAD(k-1);
          XAD(1);
          XET ();
        }
       
    }

  return t - T;
}

static int stmt_old_cl (const char * t , const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  if (t[0] == '*')
    {
      XST (_T(_S(CHAR) H _S(SELECTOR)));
      XAD(1);
      if (t[0] == '(')
        {
          int k = FXTRAN_str_at_level (t, ci, ")", ci->parens);
          XAD(1);
          if ((t[0] == ':') && (t[1] == ')')) /* Parse *(:) */
            {
              XAD (2);
            }
          else
            {
	      k = k - 1;
	      FXTRAN_expr (t, ci, k-1, ctx);
	      XAD(k);
            }
	}
      else if (FXTRAN_isdigit (t[0]))
        {
          int k;
	  XST (_T(_S(LITERAL) H _S(EXPR)));

          for (k = 0; FXTRAN_isdigit (t[k]); k++);

          xml_mark_lit (ci->offset, ci[k-1].offset+1, ctx);
          XAD(k);

          XET ();
        }

      XET ();
    }
  else
    {
      return 0;
    }
  return t - T;
}

static int FXTRAN_stmt_init_expr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int lev = ci[0].parens;
  int k;

  if ((t[0] == '=') && (t[1] == '>'))
    XAD(2);
  else if (t[0] == '=')
    XAD(1);
  else
    return 0;

  if ((k = FXTRAN_str_at_level (t, ci, ",", lev)) == 0)
    k = lev == 0 ? strlen (t) : FXTRAN_str_at_level (t, ci, ")", lev-1)-1;
  else
    k = k - 1;

  XST (_T(_S(INIT) H _S(EXPR)));

  FXTRAN_expr (t, ci, k, ctx);

  XAD(k);

  XET ();

  return t - T;
}


const stmt_entity_decl_parms seda_entity = 
{
  _T(_S(ENTITY) H _S(DECL) H _S(LIST)),
  _T(_S(ENTITY) H _S(DECL)),
  _T(_S(ENTITY) H _S(NAME))
};

const stmt_entity_decl_parms seda_common = 
{
  _T(_S(COMMON) H _S(BLOCK) H _S(OBJECT) H _S(LIST)),
  _T(_S(COMMON) H _S(BLOCK) H _S(OBJECT)),
  _T(_S(COMMON) H _S(BLOCK) H _S(OBJECT) H _S(NAME))
};

const stmt_entity_decl_parms seda_namelist = 
{
  _T(_S(NAMELIST) H _S(GROUP) H _S(OBJECT) H _S(LIST)),
  _T(_S(NAMELIST) H _S(GROUP) H _S(OBJECT)),
  _T(_S(NAMELIST) H _S(GROUP) H _S(OBJECT) H _S(NAME))
};

const stmt_entity_decl_parms seda_enumerator = 
{
  _T(_S(ENUMERATOR) H _S(LIST)),
  _T(_S(ENUMERATOR)),
  _T(_S(NAMED) H _S(CONSTANT))
};

static int stmt_entity (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int no_allow_data_init,
		        int allow_common, const stmt_entity_decl_parms * seda, FXTRAN_stmt_stack * stack)
{
  int k;
  const char * T;
  int common = 0;

  T = t;

  if (t[0] == 0)
    return 0;

  common = allow_common && (t[0] == '/');

  if (common)
    {
      XAD (1);
      XST (_T(_S(COMMON) H _S(BLOCK) H _S(NAME)));
      k = FXTRAN_eat_word (t);
      XNT (_T(_S(NAME)), k);
      XAD(k);
      XET ();
      if (t[0] != '/')
        FXTRAN_ABORT ("Expected '/'");
      XAD(1);
    }
  else
    {
      XST (seda->lste);

      k = FXTRAN_eat_word (t);

      XST (seda->lsten);
     
      XNT (_T(_S(NAME)), k);
      XAD(k);
      XET ();

      if (t[0] == '\0')
        {
          XET ();
          return t - T;
        }

      k = array_spec (t, ci, ctx);
      XAD(k);
     
      k = coarray_spec (t, ci, ctx);
      XAD(k);
     
      k = stmt_old_cl (t, ci, ctx);
      XAD(k);
     
      if ((k = FXTRAN_stmt_init_expr (t, ci, ctx)))
        {
          XAD(k);
        }
      else if ((t[0] == '/') && (! no_allow_data_init))
        {
          /* This is not legal, but all compilers accept it : real  sin36(2) /2*0.587785252292473/ */
          int k;
          XAD (1);
          k = FXTRAN_str_at_level (t, ci, "/", 0);
          if (k == 0)
            FXTRAN_THROW ("Expected `/'");
          FXTRAN_process_list (t, ci, ctx, ",", 
            	           _T(_S(DATA) H _S(STMT) H _S(VALUE) H _S(LIST)), 
            		   k-1, data_stmt_value, NULL);
      
          XAD(k);
        }
     
      XET ();
    }

  return t - T;
}

void stmt_entity_list (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int no_allow_data_init,
                       int allow_common, const stmt_entity_decl_parms * seda, FXTRAN_stmt_stack * stack)
{
  int k;

  if (t[0] == 0)
    return;

  XST (seda->lst);
  while (t[0] && (k = stmt_entity (t, ci, ctx, no_allow_data_init, allow_common, seda, stack)))
    {
      XAD(k);
      if (t[0] == ',')
        XAD(1);
      else
        break;
    }

  XET ();

  return;
}


int FXTRAN_generic_spec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int k;

  if (zstrcmp ("OPERATOR(", t))
    {
      XAD(9);
      k = FXTRAN_str_at_level (t, ci, ")", 0);

      XNO (_T(_S(OPERATOR)), k-1);
      XAD(k);
    }
  else if (zstrcmp ("READ(", t) || zstrcmp ("WRITE(", t))
    {
      k = FXTRAN_eat_word (t);
      XST (_T(_S(DTIO) H _S(SPEC) H _S(NAME)));
      XAD(k);
      XET ();
      XAD(1);
      k = FXTRAN_str_at_level (t, ci, ")", 0);


      XST (_T(_S(DTIO) H _S(SPEC) H _S(FORMAT)));
      XAD(k-1);
      XET ();
      XAD(1);
    }
  else if (zstrcmp ("ASSIGNMENT(=)", t))
    {
      XAD(11);
      XST (_T(_S(ASSIGNMENT)));
      XAD(1);
      XET ();
      XAD(1);
    }
  else if ((k = FXTRAN_eat_word (t)))
    {
      XNT (_T(_S(NAME)), k);
      XAD(k);
    }

  return t - T;
}

static int clkd_of_type (const char * t, const FXTRAN_char_info * ci, 
                         FXTRAN_xmlctx * ctx, const char * spn,
                         const stmt_actual_args_parms * saap)
{
  const char * T = t;
  int i;
  int k = 0;

  if ((t[0] == '*') && (FXTRAN_isdigit (t[1])))
    {
      for (i = 1; t[i]; i++)
        if (!FXTRAN_isdigit (t[i]))
          {
	    XST (spn);
	    XAD(1);
            k = i-1;

            xml_mark_lit (ci->offset, ci[k-1].offset+1, ctx);
	    XST (_T(_S(LITERAL) H _S(EXPR)));
            XAD(k);
	    XET ();

            XET ();
            goto end;
          }
    }

  if ((t[0] == '(') || zstrcmp ("*(", t))
    {
      int k;

      XST (spn);
      if (t[0] == '*')
        XAD(1);

      k = stmt_actual_args (t, ci, ctx, saap);
      XAD(k);
      XET ();
      goto end;
    }

end:
  return t - T;
}

static int leng_of_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  return clkd_of_type (t, ci, ctx, _T(_S(CHAR) H _S(SELECTOR)), &saap_charsel); /* TODO : be more restrictive */
}

static int kind_of_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  return clkd_of_type (t, ci, ctx, _T(_S(KIND) H _S(SELECTOR)), &saap_kindsel); /* TODO : be more restrictive */
}

static int parm_of_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int ktype)
{
  const char * T = t;
  int k;

  if (t[0] != '(')
    return 0;

  XAD(1);
  if ((t[0] == '*') && (t[1] == ')'))
    {
      k = 1;
      XST (_T(_S(TYPE) H _S(NAME)));
      XAD(k);
      XET ();
    }
  else
    {
      if ((FXTRAN_types_with_name[ktype] != 2) || (t[0] != ')'))
        {
          k = FXTRAN_eat_word (t);
          XST (_T(_S(TYPE) H _S(NAME)));
          XNT (_T(_S(NAME)), k);
          XAD(k);
          XET ();
        }
    }

  if (t[0] == '(')
    {
      k = stmt_actual_args (t, ci, ctx, &saap_typeparmspec);
      XAD(k);
    }

  if (t[0] != ')')
    FXTRAN_THROW ("Expected closing `)'"); 

  XAD(1);

  return t - T;
}

static int name_of_type (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx, int ktype)
{
  return parm_of_type (t, ci, ctx, ktype); /* TODO : be more restrictive */
}

int typespec_ext (const char * t, const FXTRAN_char_info * ci, 
                  FXTRAN_xmlctx * ctx, const int ktype)
{
  if (FXTRAN_types_with_kind[ktype])
    return kind_of_type (t, ci, ctx);
  else if (FXTRAN_types_with_leng[ktype])
    return leng_of_type (t, ci, ctx);
  else if (FXTRAN_types_with_name[ktype])
    return name_of_type (t, ci, ctx, ktype);
  else if (FXTRAN_types_with_parm[ktype])
    return parm_of_type (t, ci, ctx, ktype);
  return 0;
}

static int FXTRAN_procedure_typespec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int i;
  int k;
  XST (_T(_S(PROCEDURE) H _S(TYPE) H _S(SPEC)));
  XAD (9);
  if (t[0] == '(')
    {
      XAD (1);
      if (t[0] != ')')
        {
          k = FXTRAN_eat_word (t);
          if (t[k] == ')')
            {
              alloc (char, w, k+1);
              strncpy (&w[0], &t[0], k); w[k] = '\0';
              for (i = 0; FXTRAN_types[i]; i++)
                if ((strcmp (FXTRAN_types[i], w) == 0) && FXTRAN_types_intrinsic[i])
	          {
                    
                    k = FXTRAN_typespec (t, ci, ctx);
                    XAD (k);
                    goto end_parens;
	          }
              XST (_T(_S(PROCEDURE) H _S(NAME)));
              XNT (_T(_S(NAME)), k);
              XAD (k);
              XET ();
            }
          else
            {
              k = FXTRAN_typespec (t, ci, ctx);
              XAD (k);
            }
end_parens:
          if (t[0] != ')')
            FXTRAN_ABORT ("Expected ')'");
        }
      XAD (1);
    }
  XET ();
  return t - T;
}

int FXTRAN_typespec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  int i;
  int k;

  for (i = 0; FXTRAN_types[i]; i++)
    {
      int intrinsic_typ = 0; /* Handle the TYPE(INTEGER|REAL|...) case */
      int len = strlen (FXTRAN_types[i]);
      if (strncmp (FXTRAN_types[i], t, len) == 0)
        {
          if (FXTRAN_types_intrinsic[i])
            {
              XST (_T(_S(INTRINSIC) H _S(TYPE) H _S(SPEC)));
              XST (_T(_S(TYPE) H _S(NAME)));
	      XAD(len);
	      XET ();
	    }
          else if (zstrcmp ("PROCEDURE", FXTRAN_types[i]))
            {
              k = FXTRAN_procedure_typespec (t, ci, ctx);
	      XAD (k);
              goto end;
            }
	  else
            {
              int intrinsic_len = 0;
              
              /* Starts with TYPE(, but maybe this is a TYPE(INTEGER) */
              if (zstrcmp ("TYPE(", t))
                {
                  int j, k;
                  for (j = 0; FXTRAN_types[j]; j++)
                    {
                      intrinsic_len = strlen (FXTRAN_types[j]);
                      if (FXTRAN_types_intrinsic[j])
                        {
                          if (strncmp (FXTRAN_types[j], t + 5, intrinsic_len) == 0)
                            {
                              k = FXTRAN_eat_word (t + 5);
                              if (k == intrinsic_len) 
                                {
                                  intrinsic_typ = 1;
                                  goto stop;
                                }
                            }
                        }
                     }
stop:
                   {}
                }

              if (intrinsic_typ)
                {
                  XST (_T(_S(INTRINSIC) H _S(TYPE) H _S(SPEC)));
                  XAD (5);
                  XST (_T(_S(TYPE) H _S(NAME)));
	          XAD(intrinsic_len);
	          XET ();
                }
              else
                {
                  XST (_T(_S(DERIVED) H _S(TYPE) H _S(SPEC)));
	          XAD(len);
                }
	    }

          int itype = intrinsic_typ ? intrinsic_typ : i;

          k = typespec_ext (t, ci, ctx, itype);

	  XAD(k);

          if (intrinsic_typ)
            {
              if (t[0] != ')')
                FXTRAN_THROW ("Malformed type spec");
              XAD (1);
            }

	  XET ();
	  break;
        }
    }

end:
  return t - T;
}

static int bind_spec (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  const char * T = t;
  if (zstrcmp ("C)", t))
    {
      XAD(2);
    }
  else if (zstrcmp ("C,NAME=", t))
    {
      int k;
      XAD(7);
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      XST (_T(_S(NAME)));
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k);
      XET ();
    }
  else if (zstrcmp ("C,", t))
    {
      int k;
      XAD(2);
      k = FXTRAN_str_at_level (t, ci, ")", 0);
      XST (_T(_S(NAME)));
      FXTRAN_expr (t, ci, k-1, ctx);
      XAD(k);
      XET ();
    }
  return t - T;
}

int FXTRAN_attr0 (const char * t, const FXTRAN_char_info * ci, 
                   FXTRAN_xmlctx * ctx, const char * attr)
{
  const char * T = t;
  int k;
  int an = attr == NULL;

  if (an)
    {
      int i;
      k = -1;

      if (!FXTRAN_isalpha (t[0]))
        return 0;


      for (i = 0; FXTRAN_stmt_attr[i] >= 0; i++)
        if (FXTRAN_stmt_attr[i])
          if (zstrcmp (FXTRAN_stmt_name[i], t))
            k = strlen (FXTRAN_stmt_name[i]);

      if (k < 0)
        for (i = 0; FXTRAN_attr_name[i]; i++)
          if (zstrcmp (FXTRAN_attr_name[i], t))
            k = strlen (FXTRAN_attr_name[i]);

      if (k < 0)
        return 0;
    }
  else
    {
      k = strlen (attr);
    }

  if (an)
    XST (_T(_S(ATTRIBUTE)));


  if (t[k] == '[')
    {
      if (zstrcmp ("CODIMENSION", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(11);
          if (an) XET ();
          k = coarray_spec (t, ci, ctx);
          XAD(k);
        }
    }
  else if (t[k] != '(')
    {
      if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
      XAD(k);
      if (an) XET ();
    }
  else if ((k = FXTRAN_str_at_level (t, ci, ")", 0)))
    {
      if (zstrcmp ("DIMENSION", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(9);
          if (an) XET ();
          k = array_spec (t, ci, ctx);
          XAD(k);
        }
      else if (zstrcmp ("BIND", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(4);
          if (an) XET ();
          XAD(1);
          k = bind_spec (t, ci, ctx);
          XAD(k);
        }
      else if (zstrcmp ("EXTENDS", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(7);
          if (an) XET ();
          XAD(1);
          XNT (_T(_S(NAME)), k-9);
          XAD(k-8);
        }
      else if (zstrcmp ("PASS", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(4);
          if (an) XET ();
          XAD(1);
          XNT (_T(_S(NAME)), k-6);
          XAD(k-5);
        }
      else if (zstrcmp ("INTENT", T))
        {
          if (an) XST (_T(_S(ATTRIBUTE) H _S(NAME)));
          XAD(6);
          if (an) XET ();
          XAD(1);
          k = FXTRAN_eat_word (t);
          XST (_T(_S(INTENT) H _S(SPEC)));
          XAD(k);
          XET ();
          XAD(1);
        }
    }
    

  if (attr == NULL)
    XET ();
      
  return t - T;
}

int FXTRAN_attr (const char * t, const FXTRAN_char_info * ci, FXTRAN_xmlctx * ctx)
{
  return FXTRAN_attr0 (t, ci, ctx, NULL);
}
