#include "sno_state.h"
#include "sno_value.h"

static uint8_t lib_io_load_string(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 1, VT_STRING);
	IString* path = state->stack_base[1].u.string;
	IString* file_string = load_istring_from_file(
		state,
		istring_chars(path),
		path->length
	);
	set_string(state->stack_base[0], file_string);
	set_retc(1);
}

const sno_Library lib_io[] = {
	sno_Fn(io, load_string),
	sno_FnEnd(),
};
