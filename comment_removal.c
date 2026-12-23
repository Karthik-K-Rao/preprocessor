#include "header.h"

void comment_removal(FILE *ipfp, FILE *opfp)
{
	int ch;
	int next;
	int previous;
	int in_string = 0;
	int in_char = 0;

	while ((ch = fgetc(ipfp)) != EOF)
	{
		if (in_string == 1)
		{
			fputc(ch, opfp);
			if (ch == '\\')
			{
				ch = fgetc(ipfp);

				if (ch != EOF)
					fputc(ch, opfp);
				continue;
			}
			if (ch == '"')
				in_string = 0;
			continue;
		}

		if (in_char == 1)
		{
			fputc(ch, opfp);

			if (ch == '\\')
			{
				ch = fgetc(ipfp);

				if (ch != EOF)
					fputc(ch, opfp);
				continue;
			}

			if (ch == '\'')
				in_char = 0;

			continue;
		}

		if (ch == '"')
		{
			fputc(ch, opfp);
			in_string = 1;
			continue;
		}

		if (ch == '\'')
		{
			fputc(ch, opfp);
			in_char = 1;
			continue;
		}

		if (ch == '/')
		{
			next = fgetc(ipfp);

			// SINGLE LINE COMMENTS
			if (next == '/')
			{
				previous = 0;

				while ((ch = fgetc(ipfp)) != EOF)
				{
					if (ch == '\n')
					{
						fputc('\n', opfp);
						if (previous != '\\')
							break;
					}
					if (ch != '\r')
						previous = ch;
				}
			}
			// MULTI LINE COMMENTS
			else if (next == '*')
			{
				int had_newline = 0;
				int closed = 0;

				previous = 0;

				while ((ch = fgetc(ipfp)) != EOF)
				{
					if (ch == '\n')
					{
						fputc('\n', opfp);
						had_newline = 1;
					}

					if (previous == '*' && ch == '/')
					{
						if (!had_newline)
							fputc(' ', opfp);
						closed = 1;
						break;
					}

					previous = ch;
				}

				if (!closed)
					fprintf(stderr, "Warning: unterminated block comment\n");
			}
			// A NORMAL '/'
			else
			{
				fputc('/', opfp);

				if (next != EOF)
					ungetc(next, ipfp);
			}
		}
		// ORDINARY CHARACTERS
		else
		{
			fputc(ch, opfp);
		}
	}
}
