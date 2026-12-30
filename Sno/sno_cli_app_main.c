#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "sno.h"

#ifndef sno_BUILD_LIB

static void print_help(void) {
	printf(" === The Sno Scripting Language ===\n");
	printf("Usage:\n");
	printf("   -h   Print this info\n");
	printf("   -i   Enter interactive mode, optionally after running a file\n");
	printf("        Run a file by inputting its path\n");
}

static sno_Bool repl_flag = sno_FALSE;
static sno_Bool help_flag = sno_FALSE;
static char* file_to_run = NULL;

static sno_Bool parse_args(int argc, char** argv) {
	int i = 1; // Skip executable path
	while (i < argc) {
		char* arg = argv[i];
		if (arg[0] == '-') {
			if (strcmp(argv[i], "-h") == 0) {
				help_flag = sno_TRUE;
			} else if (strcmp(argv[i], "-i") == 0) {
				// Interactive REPL
				repl_flag = sno_TRUE;
			} else {
				// Unknown argument
				printf("Unknown command \"%s\"\n", arg);
				print_help();
				return sno_FALSE;
			}
		} else {
			// Input file to run
			if (file_to_run) {
				printf("There were multiple script paths specified.\n");
				printf(
					"To run multiple files, it's better to use "
					"the built-in function 'run_file(path)' in your first file.\n"
				);
			} else {
				file_to_run = arg;
			}
		}
		i++;
	}
	return sno_TRUE;
}

int main(int argc, char** argv) {
	if (argc <= 1) {
		print_help();
		return 0;
	}
	parse_args(argc, argv);
	if (help_flag) {
		print_help();
	}

	sno_State* state = NULL;
	if (file_to_run || repl_flag) {
		state = sno_create_state();
	}

	//sno_run_file(state, sno_string_comma_length("mathtest.sno"));
	//sno_run_file(state, sno_string_comma_length("person.sno"));
	
	if (file_to_run) {
		if (!sno_run_file(state, file_to_run, strlen(file_to_run))) {
			sno_print_error_message(state);
		}
	}
	if (repl_flag) {
		sno_enter_repl(state);
	}

	//sno_run_test_thing(state);

	if (state) {
		sno_free_state(state);
	}

	return 0;
}

#endif
