#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "sno.h"

#ifndef sno_BUILD_LIB

int main(int argc, char** argv) {
	if (argc != 2) {
		printf("The Sno Scripting Language\n");
		printf("Specify file to run\n");
		return 0;
	}

	sno_State* state = sno_create_state();

	sno_run_file(state, argv[1], strlen(argv[1]));

	//sno_run_test_thing(state);

	sno_free_state(state);

	return 0;
}

#endif
