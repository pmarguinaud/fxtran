/*
 * FXTRAN -- Philippe Marguinaud -- pmarguinaud@hotmail.com
 * Distributed under the GNU General Public License
 *
 * Read files again with the fuzz target; libFuzzer is not needed.
 *
 * Usage: FXTRAN_FUZZ_MODE=mode replay file...
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int LLVMFuzzerTestOneInput (const uint8_t * data, size_t size);

int main (int argc, char * argv[])
{
  int i;

  for (i = 1; i < argc; i++)
    {
      FILE * fp = fopen (argv[i], "rb");
      uint8_t * data;
      long size;

      if (fp == NULL)
        {
          perror (argv[i]);
          return 1;
        }

      fseek (fp, 0, SEEK_END);
      size = ftell (fp);
      rewind (fp);
      data = (uint8_t *)malloc (size + 1);
      size = fread (data, 1, size, fp);
      fclose (fp);

      /* If it crashes, this is the last file */
      printf ("%s\n", argv[i]);
      fflush (stdout);

      LLVMFuzzerTestOneInput (data, size);
      free (data);
    }

  return 0;
}
