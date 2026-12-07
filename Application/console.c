#include <stdio.h>
/* Keep middleware diagnostics observable without semihosting or payload fields. */
char diagnostic_text[512];
volatile unsigned diagnostic_count;
int fputc(int ch, FILE *stream) {
  (void)stream;
  diagnostic_text[diagnostic_count++ % sizeof(diagnostic_text)]=(char)ch;
  return ch;
}
