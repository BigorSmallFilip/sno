#include "sno_state.h"
#include "sno_value.h"

static uint8_t lib_array_push(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 0, VT_ARRAY);
	Array* arr = state->stack_base[0].u.arr;
	check_array_mutable(state, arr);
	array_push(state, arr, state->stack_base[1]);
	set_number(state->stack_base[0], (sno_Number)arr->values.count);
	set_retc(1);
}

static uint8_t lib_array_pop(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 0);
	check_arg_type(state, 0, VT_ARRAY);
	Array* arr = state->stack_base[0].u.arr;
	check_array_mutable(state, arr);
	state->stack_top = state->stack_base + 1;
	state->stack_base[0] = array_pop(state, arr);
	set_retc(1);
}

static uint8_t lib_array_index_of(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 0, VT_ARRAY);
	Array* arr = state->stack_base[0].u.arr;
	Value v = state->stack_base[1];
	set_number(state->stack_base[0], (sno_Number)array_index_of(arr, v));
	set_retc(1);
}

const sno_Library lib_array[] = {
	sno_Fn(array, push),
	sno_Fn(array, pop),
	sno_Fn(array, index_of),
	sno_FnEnd(),
};
