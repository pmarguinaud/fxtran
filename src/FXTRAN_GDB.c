/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 */
#include "FXTRAN_GDB.h"
#include <stdio.h>

void FXTRAN_save_where (int argc, char * argv[], const char * f, int l)
{
  FILE * fp = fopen ("main.gdb", "w");
  int i;

  if (fp == NULL)
    return;

  fprintf (fp, "start");
  for (i = 1; i < argc; i++)
    fprintf (fp, "  %s", argv[i]);
  fprintf (fp, "\n");
  
  fprintf (fp, "b %s:%d\n", f, l);
  fprintf (fp, "cont\n");
  fprintf (fp, "where\n");

  fclose (fp);
}
