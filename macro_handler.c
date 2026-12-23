#include "header.h"
#define MAX_MACROS 2000
#define MAX_NAME 128
#define MAX_VALUE 512
#define MAX_LINE 4096
#define MAX_PARAMS 16
#define MAX_EXPAND_DEPTH 20
typedef struct
{
	char name[MAX_NAME];
	char value[MAX_VALUE];
	char parameters[MAX_PARAMS][MAX_NAME];
	int param_count;
	int is_function;
} Macro;
int is_space_char(char ch)
{
	return ch == ' ' || ch == '\t';
}

int is_identifier_start(char ch)
{
	return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
}

int is_identifier_char(char ch)
{
	return is_identifier_start(ch) || (ch >= '0' && ch <= '9');
}

int find_macro(Macro macros[], int macro_count, char word[])
{
	int i;

	for (i = 0; i < macro_count; i++)
	{
		if (strcmp(macros[i].name, word) == 0)
			return i;
	}
	return -1;
}

int store_macro(char line[], Macro macros[], int *macro_count)
{
	int i = 0;
	int j;
	int name_start;
	int name_length;
	int parameter_start;
	int parameter_length = 0;
	int value_start;
	int value_length;
	int position;
	int is_function = 0;
	char macro_name[MAX_NAME];
	char macro_parameters[MAX_PARAMS][MAX_NAME];
	int param_count = 0;

	while (is_space_char(line[i]))
	{
	i++;
	}

	if (line[i] != '#')
	{
	return 0;
	}

	i++;

	while (is_space_char(line[i]))
	{
	i++;
	}

	if (strncmp(&line[i], "define", 6) != 0)
	{
	return 0;
	}

	i += 6;

	if (!is_space_char(line[i]))
	{
	return 0;
	}

	while (is_space_char(line[i]))
	{
	i++;
	}

	if (!is_identifier_start(line[i]))
	{
	return 0;
	}

	name_start = i;

	while (is_identifier_char(line[i]))
	{
	i++;
	}

	name_length = i - name_start;

	if (name_length >= MAX_NAME)
	{
	fprintf(stderr, "Macro name is too long\n");
	return 1;
	}

	for (j = 0; j < name_length; j++)
	{
	macro_name[j] = line[name_start + j];
	}

	macro_name[name_length] = '\0';

	if (line[i] == '(')
	{
		is_function = 1;
		i++;

		while (is_space_char(line[i]))
			i++;

		if (line[i] != ')')
		{
			while (1)
			{
				while (is_space_char(line[i]))
					i++;

				if (!is_identifier_start(line[i]))
					return 0;

				parameter_start = i;

				while (is_identifier_char(line[i]))
					i++;

				parameter_length = i - parameter_start;

				if (parameter_length >= MAX_NAME)
				{
					fprintf(stderr, "Macro parameter is too long\n");
					return 1;
				}

				if (param_count >= MAX_PARAMS)
				{
					fprintf(stderr, "Too many macro parameters\n");
					return 1;
				}

				for (j = 0; j < parameter_length; j++)
					macro_parameters[param_count][j] = line[parameter_start + j];

				macro_parameters[param_count][parameter_length] = '\0';
				param_count++;

				while (is_space_char(line[i]))
					i++;

				if (line[i] == ',')
				{
					i++;
					continue;
				}

				if (line[i] == ')')
					break;

				return 0;
			}
		}

		i++;
	}

	while (is_space_char(line[i]))
		i++;

	value_start = i;

	while (line[i] != '\0' && line[i] != '\n' && line[i] != '\r')
		i++;

	value_length = i - value_start;

	if (value_length >= MAX_VALUE)
	{
		fprintf(stderr, "Macro value is too long\n");
		return 1;
	}

	position = find_macro(macros, *macro_count, macro_name);

	if (position == -1)
	{
		if (*macro_count >= MAX_MACROS)
		{
			fprintf(stderr, "Maximum macro limit reached\n");
			return 1;
		}

		position = *macro_count;
		(*macro_count)++;
	}

	strcpy(macros[position].name, macro_name);
	macros[position].param_count = param_count;

	for (j = 0; j < param_count; j++)
		strcpy(macros[position].parameters[j], macro_parameters[j]);

	macros[position].is_function = is_function;

	for (j = 0; j < value_length; j++)
		macros[position].value[j] = line[value_start + j];

	macros[position].value[value_length] = '\0';

	return 1;
}


void write_function_macro(FILE *opfp, const Macro *macro, char arguments[][MAX_VALUE], int arg_count)
{
	int i = 0;
	int start;
	int length;
	int p;
	int matched;
	int in_string = 0;
	int in_char = 0;
	char word[MAX_NAME];

	while (macro->value[i] != '\0')
	{
		if (in_string == 1)
		{
			fputc(macro->value[i], opfp);
			if (macro->value[i] == '\\' && macro->value[i + 1] != '\0')
			{
				i++;
				fputc(macro->value[i], opfp);
			}
			else if (macro->value[i] == '"')
				in_string = 0;
			i++;
			continue;
		}

		if (in_char == 1)
		{
			fputc(macro->value[i], opfp);
			if (macro->value[i] == '\\' && macro->value[i + 1] != '\0')
			{
				i++;
				fputc(macro->value[i], opfp);
			}
			else if (macro->value[i] == '\'')
				in_char = 0;
			i++;
			continue;
		}

		if (macro->value[i] == '"')
		{
			fputc(macro->value[i], opfp);
			in_string = 1;
			i++;
			continue;
		}

		if (macro->value[i] == '\'')
		{
			fputc(macro->value[i], opfp);
			in_char = 1;
			i++;
			continue;
		}

		if (is_identifier_start(macro->value[i]))
		{
			start = i;

			while (is_identifier_char(macro->value[i]))
				i++;

			length = i - start;

			if (length >= MAX_NAME)
			{
				fwrite(&macro->value[start], 1, length, opfp);
				continue;
			}

			strncpy(word, &macro->value[start], length);
			word[length] = '\0';

			matched = 0;
			for (p = 0; p < macro->param_count && p < arg_count; p++)
			{
				if (strcmp(word, macro->parameters[p]) == 0)
				{
					fputs(arguments[p], opfp);
					matched = 1;
					break;
				}
			}

			if (!matched)
				fputs(word, opfp);

			continue;
		}

		fputc(macro->value[i], opfp);
		i++;
	}
}

void replace_macros_in_line(char line[], FILE *opfp, Macro macros[], int macro_count, int depth)
{
	int i = 0;
	int j;
	int word_start;
	int word_length;
	int macro_position;
	int in_string = 0;
	int in_char = 0;
	char word[MAX_NAME];

	if (depth >= MAX_EXPAND_DEPTH)
	{
		fputs(line, opfp);
		return;
	}

	while (line[i] != '\0')
	{
		if (in_string == 1)
		{
			fputc(line[i], opfp);

			if (line[i] == '\\' && line[i + 1] != '\0')
			{
				i++;
				fputc(line[i], opfp);
			}
			else if (line[i] == '"')
				in_string = 0;

			i++;
			continue;
		}

		if (in_char == 1)
		{
			fputc(line[i], opfp);

			if (line[i] == '\\' && line[i + 1] != '\0')
			{
				i++;
				fputc(line[i], opfp);
			}
			else if (line[i] == '\'')
				in_char = 0;

			i++;
			continue;
		}

		if (line[i] == '"')
		{
			fputc(line[i], opfp);
			in_string = 1;
			i++;
			continue;
		}

		if (line[i] == '\'')
		{
			fputc(line[i], opfp);
			in_char = 1;
			i++;
			continue;
		}

		if (is_identifier_start(line[i]))
		{
			word_start = i;

			while (is_identifier_char(line[i]))
				i++;

			word_length = i - word_start;

			if (word_length >= MAX_NAME)
			{
				fwrite(&line[word_start], 1, word_length, opfp);
				continue;
			}

			for (j = 0; j < word_length; j++)
				word[j] = line[word_start + j];

			word[word_length] = '\0';

			macro_position = find_macro(macros, macro_count, word);

			if (macro_position == -1)
				fputs(word, opfp);
			else if (macros[macro_position].is_function == 0)
			{
				if (strcmp(macros[macro_position].value, word) == 0)
					fputs(word, opfp);
				else
					replace_macros_in_line(macros[macro_position].value, opfp, macros, macro_count, depth + 1);
			}
			else
			{
				int k = i;
				int argument_start;
				int argument_end;
				int argument_length;
				int bracket_count = 1;
				int arg_count = 0;
				int parse_ok = 1;
				char arguments[MAX_PARAMS][MAX_VALUE];

				while (is_space_char(line[k]))
					k++;

				if (line[k] != '(')
				{
					fputs(word, opfp);
					continue;
				}

				k++;

				while (is_space_char(line[k]))
					k++;

				if (line[k] == ')')
				{
					bracket_count = 0;
				}
				else
				{
					int arg_in_string = 0;
					int arg_in_char = 0;

					argument_start = k;

					while (line[k] != '\0' && bracket_count > 0)
					{
						if (arg_in_string)
						{
							if (line[k] == '\\' && line[k + 1] != '\0')
								k++;
							else if (line[k] == '"')
								arg_in_string = 0;
							k++;
							continue;
						}

						if (arg_in_char)
						{
							if (line[k] == '\\' && line[k + 1] != '\0')
								k++;
							else if (line[k] == '\'')
								arg_in_char = 0;
							k++;
							continue;
						}

						if (line[k] == '"')
						{
							arg_in_string = 1;
							k++;
							continue;
						}

						if (line[k] == '\'')
						{
							arg_in_char = 1;
							k++;
							continue;
						}

						if (line[k] == '(')
							bracket_count++;
						else if (line[k] == ')')
							bracket_count--;

						if ((line[k] == ',' && bracket_count == 1) || bracket_count == 0)
						{
							argument_end = k;

							while (argument_start < argument_end && is_space_char(line[argument_start]))
								argument_start++;
							while (argument_end > argument_start && is_space_char(line[argument_end - 1]))
								argument_end--;

							argument_length = argument_end - argument_start;

							if (arg_count >= MAX_PARAMS || argument_length >= MAX_VALUE)
							{
								parse_ok = 0;
								break;
							}

							strncpy(arguments[arg_count], &line[argument_start], argument_length);
							arguments[arg_count][argument_length] = '\0';
							arg_count++;

							if (bracket_count == 1)
							{
								k++;
								argument_start = k;
								continue;
							}

							break;
						}

						k++;
					}
				}

				if (!parse_ok || line[k] != ')' || arg_count != macros[macro_position].param_count)
				{
					fputs(word, opfp);
					continue;
				}

				{
					FILE *tmp = tmpfile();

					if (tmp != NULL)
					{
						char expanded[MAX_LINE];
						size_t n;

						write_function_macro(tmp, &macros[macro_position], arguments, arg_count);
						rewind(tmp);
						n = fread(expanded, 1, sizeof(expanded) - 1, tmp);
						expanded[n] = '\0';
						fclose(tmp);

						replace_macros_in_line(expanded, opfp, macros, macro_count, depth + 1);
					}
					else
					{
						write_function_macro(opfp, &macros[macro_position], arguments, arg_count);
					}
				}

				i = k + 1;
			}

			continue;
		}

		fputc(line[i], opfp);
		i++;
	}
}


void macro_substitution(FILE *ipfp, FILE *opfp)
{
    static Macro macros[MAX_MACROS];
    int macro_count = 0;
    char line[MAX_LINE];
    int i;

    while (fgets(line, sizeof(line), ipfp) != NULL)
    {
        i = 0;

        while (line[i] == ' ' || line[i] == '\t')
        {
            i++;
        }

        /*
         * Keep every preprocessor directive unchanged.
         * This protects #ifndef, #define, #if, #endif, etc.
         */
        if (line[i] == '#')
        {
            /* Store #define macros and omit them from output;
             * keep other directives (#ifndef, #if, #endif, etc.) unchanged. */
            if (!store_macro(line, macros, &macro_count))
            {
                fputs(line, opfp);
            }
        }
        else
        {
            /* Replace macros only in normal C-code lines */
            replace_macros_in_line(line, opfp, macros, macro_count, 0);
        }
    }
}
