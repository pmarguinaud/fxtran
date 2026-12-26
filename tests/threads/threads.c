/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 *
 * Parse files, and long statements, in several threads with a small stack; the results must be the
 * same as in the main thread.
 *
 * Usage: threads.x file...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "FXTRAN/RUN.h"

#define NTHREADS 8
#define STACK (512 * 1024)

typedef struct
{
  const char * name;
  const char * opt;    /* additional option, or NULL */
  char * text;         /* NULL: read the file, with the preprocessor */
  char * xml, * err;   /* result in the main thread */
} test;

static test * tests;
static int ntests = 0;

static void run (const test * t, char ** xml, char ** err)
{
  char * argv[8];
  int argc = 0;

  *xml = *err = NULL;

  argv[argc++] = "fxtran";
  argv[argc++] = "-construct-tag";
  argv[argc++] = "-no-include";
  if (t->opt)
    argv[argc++] = (char *)t->opt;
  argv[argc++] = t->text ? "_.F90" : (char *)t->name;
  argv[argc] = NULL;

  FXTRAN_RUN (argc, argv, t->text, xml, err);
}

/* The identifiers of macros are addresses: they are ignored */
static int same (const char * a, const char * b)
{
  if ((a == NULL) || (b == NULL))
    return a == b;

  while (*a && (*a == *b))
    {
      if ((a[0] == '0') && (a[1] == 'x') && (b[1] == 'x'))
        {
          a += 2 + strspn (a + 2, "0123456789abcdef");
          b += 2 + strspn (b + 2, "0123456789abcdef");
        }
      else
        {
          a++;
          b++;
        }
    }

  return *a == *b;
}

static void * work (void * arg)
{
  int first = *(int *)arg, i;
  size_t failed = 0;

  /* Threads begin with different files */
  for (i = 0; i < ntests; i++)
    {
      const test * t = &tests[(first + i) % ntests];
      char * xml, * err;

      run (t, &xml, &err);

      /* Errors quote the beginning of the output, with addresses of any length */
      if ((! same (xml, t->xml)) || ((err == NULL) != (t->err == NULL)))
        {
          printf ("FAILED : %s%s in a thread\n", t->name, t->text ? " (string)" : "");
          failed++;
        }

      free (xml);
      free (err);
    }

  return (void *)failed;
}

static void add (const char * name, const char * opt, char * text)
{
  test * t = &tests[ntests++];
  t->name = name;
  t->opt  = opt;
  t->text = text;
  run (t, &t->xml, &t->err);
}

static char * slurp (const char * name)
{
  FILE * fp = fopen (name, "r");
  char * text;
  long size;

  if (fp == NULL)
    {
      perror (name);
      exit (1);
    }

  fseek (fp, 0, SEEK_END);
  size = ftell (fp);
  rewind (fp);
  text = (char *)malloc (size + 1);
  text[fread (text, 1, size, fp)] = '\0';
  fclose (fp);

  return text;
}

/* X = first, then n times next, eight per line, and last */
static char * statement (const char * first, const char * next, int n, const char * last)
{
  size_t len = strlen (next);
  char * text = (char *)malloc (strlen (first) + n * (len + 2) + strlen (last) + 16), * p = text;
  int i;

  p += sprintf (p, "X = %s", first);
  for (i = 0; i < n; i++)
    p += sprintf (p, "%s%s", i && (i % 8 == 0) ? "&\n" : "", next);
  sprintf (p, "%s\nEND\n", last);

  return text;
}

static void must_parse (void)
{
  const test * t = &tests[ntests-1];
  if (t->err)
    {
      printf ("FAILED : %s: %s\n", t->name, t->err);
      exit (1);
    }
}

int main (int argc, char * argv[])
{
  pthread_t thread[NTHREADS];
  pthread_attr_t attr;
  int first[NTHREADS], i;
  size_t failed = 0;

  tests = (test *)calloc (2 * argc + 16, sizeof (test));

  for (i = 1; i < argc; i++)
    {
      add (argv[i], NULL, NULL);
      add (argv[i], NULL, slurp (argv[i]));
    }

  /* The stack must not depend on the length of statements */
  add ("long array constructor", NULL, statement ("[1", ",1234567", 50000, "]"));
  must_parse ();
  add ("long sum", "-flat-expr", statement ("A", "+B", 50000, ""));
  must_parse ();
  add ("long difference", "-flat-expr", statement ("A", "-B", 50000, ""));
  must_parse ();

  /* Nested as deeply as possible, then too deeply: this is an error */
  add ("nested sum", NULL, statement ("A", "+B", 1000, ""));
  must_parse ();
  add ("nested parentheses", NULL, statement ("", "(", 900, "A"));
  add ("nested functions", NULL, statement ("", "F(", 5000, "A"));

  pthread_attr_init (&attr);
  if (pthread_attr_setstacksize (&attr, STACK) != 0)
    {
      printf ("FAILED : cannot set the size of the stack\n");
      return 1;
    }

  for (i = 0; i < NTHREADS; i++)
    {
      first[i] = i * ntests / NTHREADS;
      if (pthread_create (&thread[i], &attr, work, &first[i]) != 0)
        {
          printf ("FAILED : cannot create a thread\n");
          return 1;
        }
    }

  for (i = 0; i < NTHREADS; i++)
    {
      void * ret;
      pthread_join (thread[i], &ret);
      failed += (size_t)ret;
    }

  for (i = 0; i < ntests; i++)
    {
      free (tests[i].text);
      free (tests[i].xml);
      free (tests[i].err);
    }
  free (tests);

  if (failed == 0)
    printf ("ok     : %d texts parsed by %d threads\n", ntests, NTHREADS);

  return failed != 0;
}
