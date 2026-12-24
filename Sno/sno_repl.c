#include "sno.h"
#include "sno_state.h"

#include <stdio.h>

sno_API void sno_enter_repl(sno_State* state) {
	sno_assert_ptr(state);
	printf(" === Sno interactive REPL ===\n");
	while (1) {
		printf(" > ");
		(void)fflush(stdout);
		char buffer[sno_STACK_BUFFER_LENGTH];
		fgets(buffer, sno_STACK_BUFFER_LENGTH, stdin);
		if (buffer[0] == '\n') {
			continue;
		}
		size_t length = strlen(buffer);
		if (length == 5) {
			if (memcmp(buffer, "exit\n", 5) == 0) {
				break;
			}
		}
		//printf("%.*s\n", (unsigned int)length, buffer);
		sno_Bool success = sno_run_string_protected(
			state,
			sno_string_comma_length("repl"),
			buffer,
			length
		);
		if (!success) {
			sno_print_error_message(state);
		}
	}
}
