#include <stdio.h>
#include <sno.h>

int main() {
	printf("Hello this is SnoUser\n");

	sno_State* state = sno_create_state();
	sno_run_file(state, sno_string_comma_length("test.sno"));
	//sno_run_test_thing(state);
	sno_free_state(state);

	return 0;
}
