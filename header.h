#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <string.h>

extern void comment_removal(FILE *ipfp, FILE *opfp);
extern void header_inclusion(FILE *ipfp, FILE *opfp);
extern void macro_substitution(FILE *ipfp, FILE *opfp);

#endif
