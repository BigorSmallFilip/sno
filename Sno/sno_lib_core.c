#include "sno_state.h"
#include "sno_value.h"

#include <stdio.h>
#include <stdlib.h>

#include "sno_compiler.h"



static uint8_t lib_core_print(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	for (size_t i = 0; i < argc; i++) {
		print_value(state->stack_base[i + 1]);
	}
	putchar('\n');
	set_retc(0);
}

static uint8_t lib_core_printnl(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	for (size_t i = 0; i < argc; i++) {
		print_value(state->stack_base[i + 1]);
	}
	set_retc(0);
}

static uint8_t lib_core_to_string(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	ByteDynArray buffer = { 0 };
	for (size_t i = 0; i < argc; i++) {
		value_to_buffer_string(state, &buffer, state->stack_base[i + 1], 4);
	}
	set_string(
		state->stack_base[0],
		create_istring(state, (const char* const)buffer.buffer, buffer.count)
	);
	byte_dyn_array_clear(state, &buffer);
	set_retc(1);
}

static uint8_t lib_core_to_number(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 2);
	check_arg_type(state, 1, VT_STRING);
	sno_Number base = 10;
	if (argc == 2) {
		base = sno_get_number_arg(state, 2);
	}
	IString* input = state->stack_base[1].u.string;
	sno_Number n = istring_to_number(input, base);
	set_number(state->stack_base[0], n);
	set_retc(1);
}

static uint8_t lib_core_print_bytecode(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 1, VT_BYTECODE);
	print_bytecode(state->stack_base[1].u.bytecode);
	set_retc(0);
}

static uint8_t lib_core_print_globals(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 0);
	for (size_t i = 0; i < state->globals->capacity_mask + 1; i++) {
		const TableEntry* entry = &state->globals->entries[i];
		if (entry->key_type >= 0) {
			sno_assert(entry->key_type == VT_STRING);
			IString* name = entry->key_union.string;
			Value value;
			value.type = entry->value_type;
			value.u = entry->value_union;
			printf(
				"%s %.*s = ",
				entry->is_const ? "const" : "var",
				(unsigned int)name->length,
				istring_chars(name)
			);
			print_value(value);
			putchar('\n');
		}
	}
	set_retc(0);
}

static uint8_t lib_core_input(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	for (size_t i = 0; i < argc; i++) {
		print_value(state->stack_base[i + 1]);
	}
	char inp_str[sno_STACK_BUFFER_LENGTH] = { 0 };
	if (!fgets(inp_str, sno_STACK_BUFFER_LENGTH - 1, stdin)) {
		set_string(state->stack_base[0], create_istring(state, "", 0));
		set_retc(1);
	}
	size_t inp_len = strlen(inp_str);
	if (inp_str[inp_len - 1] == '\n') { // TODO: Is this the right behavior?
		inp_len--;
	}
	set_string(state->stack_base[0], create_istring(state, inp_str, inp_len));
	set_retc(1);
}

static uint8_t lib_core_ord(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 1, VT_STRING);
	IString* string = state->stack_base[1].u.string;
	if (string->length != 1) {
		sno_throw_runtime_error(
			state,
			"Expected argument to be a single character"
		);
	}
	set_number(state->stack_base[0], (sno_Number)istring_chars(string)[0]);
	set_retc(1);
}

static uint8_t lib_core_chr(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 1, VT_NUMBER);
	sno_Number n = state->stack_base[1].u.number;
	if (!sno_number_is_valid_u8(n)) {
		sno_throw_runtime_error(
			state,
			"Expected argument to be a valid byte"
		);
	}
	uint8_t b = (uint8_t)n;
	const char* const buf = (char*)&b;
	set_string(state->stack_base[0], create_istring(state, buf, 1));
	set_retc(1);
}

static uint8_t lib_core_typename(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	Value v = state->stack_base[1];
	const char* const name = get_value_type_name(v.type);
	set_string(state->stack_base[0], create_istring(state, name, strlen(name)));
	set_retc(1);
}

static uint8_t lib_core_perftimer(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 0);
	set_number(state->stack_base[0], perftimer());
	set_retc(1);
}

static uint8_t lib_core_assert(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 2);
	if (value_to_bool(state->stack_base[1])) {
		set_retc(0);
	} else {
		sno_throw_runtime_error(
			state,
			"Assertion failed!"
		);
	}
}

const sno_Library lib_core[] = {
	sno_Fn(core, print),
	sno_Fn(core, printnl),
	sno_Fn(core, to_string),
	sno_Fn(core, to_number),
	sno_Fn(core, print_bytecode),
	sno_Fn(core, print_globals),
	sno_Fn(core, input),
	sno_Fn(core, ord),
	sno_Fn(core, chr),
	sno_Fn(core, typename),
	sno_Fn(core, perftimer),
	sno_Fn(core, assert),
	sno_FnEnd(),
};
