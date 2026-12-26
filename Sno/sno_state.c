#include "sno_state.h"

#include "sno_compiler.h"
#include "sno_math.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

DEFINE_GENERIC_DYN_ARRAY(CallInfo, CallInfo, call_info);



static void init_stack(sno_State* state);
static Table* load_library_into_table(sno_State* state, const sno_Library* library);
static void load_builtin_consts(sno_State* state);

sno_API sno_State* sno_create_state(void) {
	sno_State* state = malloc(sizeof(sno_State));
	if (!state) {
		return NULL;
	}
	memset(state, 0, sizeof(sno_State));
	if (!state) {
		return NULL;
	}
	state->mem_allocated = 0;
	state->num_allocations = 0;
	init_string_interning_set(state, STRING_SET_MIN_CAPACITY);
	init_stack(state);
	state->globals = create_table(state);
	sno_load_library_into_global_scope(state, lib_core);
	sno_load_library_into_global_scope(state, lib_io);
	sno_load_library_into_global_scope(state, lib_math);
	state->string_prototype = load_library_into_table(state, lib_string);
	state->array_prototype = load_library_into_table(state, lib_array);
	state->table_prototype = load_library_into_table(state, lib_table);
	state->count_builtin_string = create_istring(
		state, sno_string_comma_length("count")
	);
	load_builtin_consts(state);
	state->random_seed = 0;
	
	return state;
}

sno_API void sno_free_state(sno_State* state) {
	sno_assert_ptr(state);
	free(state);
}



static void init_stack(sno_State* state) {
	sno_assert_ptr(state);
	state->stack = state_alloc(state, sizeof(Value) * sno_MIN_STACK);
	state->stack_base = state->stack;
	state->stack_top = state->stack;
	state->stack_capacity = sno_MIN_STACK;
}

static void resize_stack(sno_State* state, uint32_t new_capacity) {
	sno_assert_ptr(state);
	sno_assert(sno_is_power_of_2(new_capacity));
	sno_assert(new_capacity >= sno_MIN_STACK && new_capacity < sno_MAX_STACK);
	sno_assert(new_capacity > state->stack_capacity);
	uint32_t stack_base_idx = (uint32_t)(state->stack_base - state->stack);
	uint32_t stack_top_idx = (uint32_t)(state->stack_top - state->stack);
	state->stack = state_realloc(
		state,
		sizeof(Value) * state->stack_capacity,
		state->stack,
		sizeof(Value) * new_capacity
	);
	state->stack_base = state->stack + stack_base_idx;
	state->stack_top = state->stack + stack_top_idx;
	state->stack_capacity = new_capacity;
}

void ensure_stack_capacity(sno_State* state, uint32_t free_slots) {
	sno_assert_ptr(state);
	uint32_t used_slots = (uint32_t)(state->stack_base - state->stack);
	uint32_t unused_slots = state->stack_capacity - used_slots;
	if (unused_slots < free_slots) {
		uint32_t capacity_needed = used_slots + free_slots;
		sno_assert(capacity_needed > state->stack_capacity);
		resize_stack(state, (uint32_t)pow2_ge(capacity_needed));
	}
}

sno_API void sno_reserve_slots(sno_State* state, unsigned int slots) {
	sno_assert_ptr(state);
	unsigned int current_reserved_slots =
		(unsigned int)(state->stack_top - state->stack_base);
	if (slots == current_reserved_slots) {
		return;
	}
	if (slots < current_reserved_slots) { // Shrink
		state->stack_top = state->stack_base + slots;
		return;
	}
	// Stack top needs to increase
	unsigned int capacity_needed =
		(unsigned int)(state->stack_base - state->stack) + slots;
	if (capacity_needed >= sno_MAX_STACK) {
		sno_throw_runtime_error(
			state,
			sno_string_comma_length(
				"API stack too big. Likely due to recursion"
			)
		);
	}
	if (capacity_needed > state->stack_capacity) {
		resize_stack(state, (uint32_t)pow2_ge((uint32_t)capacity_needed));
	}
	state->stack_top = state->stack_base + slots;
	sno_assert(state->stack_top - state->stack <= state->stack_capacity);
}

sno_API void sno_copy(sno_State* state, uint32_t idx_from, uint32_t idx_to) {
	sno_assert_ptr(state);
	sno_assert(idx_from < state->stack_top - state->stack_base);
	sno_assert(idx_to < state->stack_top - state->stack_base);
	sno_assert(idx_from != idx_to);
	state->stack_base[idx_to] = state->stack_base[idx_from];
}

sno_API void sno_set_none(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	state->stack_base[slot].type = VT_NONE;
}

sno_API void sno_set_bool(sno_State* state, unsigned int slot, sno_Bool b) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	state->stack_base[slot].type = VT_BOOL;
	state->stack_base[slot].u.number = b ? NUMBER_TRUE : NUMBER_FALSE;
}

sno_API void sno_set_number(sno_State* state, unsigned int slot, sno_Number n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	state->stack_base[slot].type = VT_NUMBER;
	state->stack_base[slot].u.number = n;
}

sno_API void sno_set_vec2(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_VEC2;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_VEC2);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 2
	);
}

sno_API void sno_set_vec3(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_VEC3;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_VEC3);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 3
	);
}

sno_API void sno_set_vec4(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_VEC4;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_VEC4);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 4
	);
}

sno_API void sno_set_quat(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_QUAT;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_QUAT);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 4
	);
}

sno_API void sno_set_mat2(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_MAT2;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_MAT2);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 4
	);
}

sno_API void sno_set_mat3(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_MAT3;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_MAT3);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 9
	);
}

sno_API void sno_set_mat4(sno_State* state, unsigned int slot, sno_Number* n) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(n);
	state->stack_base[slot].type = VT_MAT4;
	state->stack_base[slot].u.linalg = create_linalg(state, VT_MAT4);
	memcpy(
		linalg_components(state->stack_base[slot].u.linalg),
		n, sizeof(sno_Number) * 16
	);
}

sno_API sno_Bool sno_get_bool(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_BOOL);
	return state->stack_top->u.number != 0;
}

sno_API sno_Number sno_get_number(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_NUMBER);
	return state->stack_top->u.number;
}

sno_API void sno_get_vec2(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_VEC2);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 2
	);
}

sno_API void sno_get_vec3(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_VEC3);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 3
	);
}

sno_API void sno_get_vec4(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_VEC4);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 4
	);
}

sno_API void sno_get_quat(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_QUAT);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 4
	);
}

sno_API void sno_get_mat2(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_MAT2);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 4
	);
}

sno_API void sno_get_mat3(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_MAT3);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 9
	);
}

sno_API void sno_get_mat4(sno_State* state, unsigned int slot, sno_Number* out) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_top[slot].type == VT_MAT4);
	memcpy(
		out,
		linalg_components(state->stack_base[slot].u.linalg),
		sizeof(sno_Number) * 16
	);
}



sno_API void sno_create_string(
	sno_State* state,
	unsigned int slot,
	const char* const string,
	size_t length
) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	state->stack_base[slot].type = VT_STRING;
	state->stack_base[slot].u.string = create_istring(
		state,
		string,
		length
	);
}

sno_API sno_Bool sno_load_string_from_file(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert(state->stack_base[slot].type == VT_STRING);
	IString* path = state->stack_base[slot].u.string;
	IString* string = load_istring_from_file(
		state,
		istring_chars(path),
		path->length
	);
	if (!string) {
		sno_set_none(state, slot);
		return sno_FALSE;
	} else {
		state->stack_base[slot].u.string = string;
		return sno_TRUE;
	}
}

sno_API sno_Bool sno_check_string(
	sno_State* state,
	unsigned int slot,
	const char* const string,
	size_t length
) {
	sno_assert_ptr(state);
	assert_valid_slot(slot);
	sno_assert_ptr(string);
	Value v = state->stack_base[slot];
	sno_assert(v.type == VT_STRING);
	IString* vstr = v.u.string;
	if (vstr->length != length) {
		return sno_FALSE;
	}
	return memcmp(string, istring_chars(vstr), length) == 0;
}



sno_API size_t sno_array_count(sno_State* state, unsigned int array_slot) {
	sno_assert_ptr(state);
	assert_valid_slot(array_slot);
	sno_assert(state->stack_base[array_slot].type == VT_ARRAY);
	return state->stack_base[array_slot].u.arr->values.count;
}

sno_API void sno_array_get(
	sno_State* state,
	unsigned int array_slot,
	unsigned int result_slot,
	size_t idx
) {
	sno_assert_ptr(state);
	assert_valid_slot(array_slot);
	assert_valid_slot(result_slot);
	sno_assert(state->stack_base[array_slot].type == VT_ARRAY);
	Array* arr = state->stack_base[array_slot].u.arr;
	sno_assert(idx < arr->values.count);
	state->stack_base[result_slot] = array_get(state, arr, idx);
}

sno_API void sno_array_set(
	sno_State* state,
	unsigned int array_slot,
	unsigned int item_slot,
	size_t idx
) {
	sno_assert_ptr(state);
	assert_valid_slot(array_slot);
	assert_valid_slot(item_slot);
	sno_assert(state->stack_base[array_slot].type == VT_ARRAY);
	Array* arr = state->stack_base[array_slot].u.arr;
	sno_assert(idx < arr->values.count);
	array_set(state, arr, idx, state->stack_base[item_slot]);
}

sno_API size_t sno_table_count(sno_State* state, unsigned int table_slot) {
	sno_assert_ptr(state);
	assert_valid_slot(table_slot);
	sno_assert(state->stack_base[table_slot].type == VT_TABLE);
	return state->stack_base[table_slot].u.arr->values.count;
}

sno_API sno_Bool sno_table_has(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot
) {
	sno_assert_ptr(state);
	assert_valid_slot(table_slot);
	assert_valid_slot(key_slot);
	sno_assert(state->stack_base[table_slot].type == VT_TABLE);
	Table* table = state->stack_base[table_slot].u.table;
	return table_has_key(
		table,
		state->stack_base[key_slot]
	);
}

sno_API sno_Bool sno_table_get(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot,
	unsigned int result_slot
) {
	sno_assert_ptr(state);
	assert_valid_slot(table_slot);
	assert_valid_slot(key_slot);
	assert_valid_slot(result_slot);
	sno_assert(state->stack_base[table_slot].type == VT_TABLE);
	Table* table = state->stack_base[table_slot].u.table;
	if (table_get_key(
		state,
		table,
		state->stack_base[key_slot],
		&state->stack_base[result_slot]
	)) {
		return sno_TRUE;
	} else {
		set_none(state->stack_base[result_slot]);
		return sno_FALSE;
	}
}

sno_API sno_Bool sno_table_set(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot,
	unsigned int value_slot
) {
	sno_assert_ptr(state);
	assert_valid_slot(table_slot);
	assert_valid_slot(key_slot);
	assert_valid_slot(value_slot);
	sno_assert(state->stack_base[table_slot].type == VT_TABLE);
	Table* table = state->stack_base[table_slot].u.table;
	return table_set_or_add_key(
		state,
		table,
		state->stack_base[key_slot],
		state->stack_base[value_slot]
	);
}

sno_API void sno_check_argc(sno_State* state, uint8_t argc, uint8_t expected) {
	sno_assert_ptr(state);
	if (argc != expected) {
		sno_throw_runtime_error(
			state,
			"Call expected %i argument%s but recieved %i",
			(int)expected,
			expected == 1 ? "" : "s",
			(int)argc
		);
	}
}

sno_API void sno_check_argc_range(
	sno_State* state,
	uint8_t argc,
	uint8_t min_expected,
	uint8_t max_expected
) {
	sno_assert_ptr(state);
	if (!(argc >= min_expected && argc <= max_expected)) {
		sno_throw_runtime_error(
			state,
			"Call expected between %i and %i arguments but recieved %i",
			(int)min_expected,
			(int)max_expected,
			(int)argc
		);
	}
}

sno_API sno_Number sno_get_number_arg(sno_State* state, uint32_t idx) {
	sno_assert_ptr(state);
	sno_assert(idx < state->stack_top - state->stack_base);
	check_arg_type(state, idx, VT_NUMBER);
	return state->stack_base[idx].u.number;
}

void check_arg_type(sno_State* state, uint32_t idx, ValueType type) {
	sno_assert_ptr(state);
	sno_assert(idx < state->stack_top - state->stack_base);
	if (state->stack_base[idx].type != type) {
		if (idx == 0) {
			sno_throw_runtime_error(
				state,
				"Expected 'self' argument to be %s, but it was %s",
				get_value_type_noun_phrase(type),
				get_value_type_noun_phrase(state->stack_base[idx].type)
			);
		} else {
			sno_throw_runtime_error(
				state,
				"Expected argument %i to be %s, but it was %s",
				idx,
				get_value_type_noun_phrase(type),
				get_value_type_noun_phrase(state->stack_base[idx].type)
			);
		}
	}
}

void create_new_global(sno_State* state, Value name, Value value) {
	sno_assert_ptr(state);
	sno_assert(name.type == VT_STRING);
	if (table_set_or_add_key(state, state->globals, name, value)) {
		sno_throw_runtime_error(
			state,
			"A global variable named \"%.*s\" already exists",
			(unsigned int)name.u.string->length,
			istring_chars(name.u.string)
		);
	}
}

void print_stack(sno_State* state) {
	sno_assert_ptr(state);
	printf("THE STACK AT THIS TIME:\n");
	for (size_t i = 0; i < (size_t)(state->stack_top - state->stack); i++) {
		printf("%i ", (int)i);
		if (value_type_is_valid(state->stack[i].type)) {
			print_value(state->stack[i]);
			putchar('\n');
		} else {
			printf(
				"<invalid, type = %i, data = %p>\n",
				(int)state->stack[i].type,
				state->stack[i].u.ptr
			);
		}
	}
}



int sprint_call_stack(
	char* buffer,
	int buffer_length,
	sno_State* state
) {
	sno_assert_ptr(buffer);
	sno_assert_ptr(state);
	int length = 0;

	for (long i = 0; i < (long)state->call_stack.count; i++) {
		const CallInfo* ci = &state->call_stack.buffer[i];
		IString* name;
		if (ci->is_foreign_function) {
			name = ci->function.foreign->name;
			length += snprintf(
				buffer + length,
				sno_max(0, buffer_length - length),
				"calls \"%.*s\"\n",
				(unsigned int)name->length,
				istring_chars(name)
			);
		} else {
			name = ci->function.bytecode->name;
			if (ci->function.bytecode->is_file_scope) {
				length += snprintf(
					buffer + length,
					sno_max(0, buffer_length - length),
					"While running the global scope of \"%.*s\"\n",
					(unsigned int)name->length,
					istring_chars(name)
				);
			} else {
				length += snprintf(
					buffer + length,
					sno_max(0, buffer_length - length),
					"calls \"%.*s\"\n",
					(unsigned int)name->length,
					istring_chars(name)
				);
			}
		}

		if (!ci->is_foreign_function) {
			if (i + 1 < (long)state->call_stack.count) {
				// Check the next ci for the PC of the call
				const CallInfo* next_ci = &state->call_stack.buffer[i + 1];
				if (next_ci->pc) {
					sno_assert_ptr(next_ci->pc); // It has to exist
					Bytecode* bytecode = ci->function.bytecode;
					length += (int)sprint_source_code_context(
						buffer + length,
						sno_max(0, buffer_length - length),
						bytecode->source_code,
						pc_to_pos(bytecode, (uint8_t*)next_ci->pc)
					);
					length += snprintf(
						buffer + length,
						sno_max(0, buffer_length - length),
						"\n"
					);
				} else {
					length += snprintf(
						buffer + length,
						sno_max(0, buffer_length - length),
						"Oh no what is going on???\n"
					);
				}
			}
		}
		state->stack_base = state->stack + ci->caller_base_idx;
	}
	return length;
}



sno_no_return void state_throw(
	sno_State* state,
	ExceptionType type,
	const char* const message,
	size_t message_length
) {
	sno_assert_ptr(state);
	sno_assert_ptr(message);
	sno_assert_ptr(type != EXCEPTION_NONE);
	sno_assert_ptr(type < NUM_EXCEPTION_TYPES);

	state->exception_type = type;
	state->exception_message = create_istring(state, message, message_length);
	if (state->exception_jump) {
		longjmp(state->exception_jump->buf, type);
	} else {
		fprintf(
			stderr,
			sno_ANSI_RED "Uncaught Sno exception\n%.*s" sno_ANSI_NORMAL,
			(unsigned int)message_length,
			message
		);
		exit(EXIT_FAILURE);
	}
}



sno_API sno_no_return void sno_throw_runtime_error(
	sno_State* state,
	const char* const format,
	...
) {
	sno_assert_ptr(state);
	sno_assert_ptr(format);
	char msg[sno_STACK_BUFFER_LENGTH];
	int length = 0;

	length += snprintf(
		msg + length,
		sno_STACK_BUFFER_LENGTH - length,
		sno_ANSI_RED "Runtime exception!\n"
	);

	//print_stack(state);
	length += sprint_call_stack(msg + length, sno_STACK_BUFFER_LENGTH - length, state);

	length += snprintf(
		msg + length,
		sno_STACK_BUFFER_LENGTH - length,
		" > "
	);

	va_list args;
	va_start(args, format);
	length += vsnprintf(
		msg + length,
		sno_STACK_BUFFER_LENGTH - length,
		format,
		args
	);
	va_end(args);

	length += snprintf(
		msg + length,
		sno_STACK_BUFFER_LENGTH - length,
		sno_ANSI_NORMAL
	);
	state_throw(state, EXCEPTION_RUNTIME_ERROR, msg, length);
}

sno_API void sno_print_error_message(const sno_State* state) {
	sno_assert_ptr(state);
	if (state->exception_type == EXCEPTION_NONE) {
		fprintf(stderr, "No exception\n");
	} else {
		fprintf(
			stderr,
			"%.*s\n",
			(unsigned int)state->exception_message->length,
			istring_chars(state->exception_message)
		);
	}
}

sno_API void sno_clear_error(sno_State* state) {
	sno_assert_ptr(state);
	sno_assert(state->exception_type != EXCEPTION_NONE);
	state->exception_message = NULL;
	state->exception_type = EXCEPTION_NONE;
}

sno_API sno_Bool sno_compile(sno_State* state) {
	sno_assert_ptr(state);
	sno_assert_msg(
		state->stack_top - state->stack >= 2,
		"Too many arguments underflowing the stack"
	);
	// Two string args
	sno_assert(state->stack_top[-1].type == VT_STRING);
	sno_assert(state->stack_top[-2].type == VT_STRING);
	Bytecode* bytecode = compile_source_code(
		state,
		state->stack_top[-2].u.string,
		state->stack_top[-1].u.string,
		sno_FALSE
	);
	// Remove two string args, push one return value
	state->stack_top += (-2) + (1);
	if (!bytecode) {
		sno_set_none(state, 0);
		return sno_FALSE;
	}
	state->stack_top[-1].type = VT_BYTECODE;
	state->stack_top[-1].u.bytecode = bytecode;
	return sno_TRUE;
}

sno_API sno_Bool sno_run_file(
	sno_State* state,
	const char* const path,
	size_t path_length
) {
	sno_assert_ptr(state);
	sno_assert_ptr(path);
	IString* source_code = load_istring_from_file(state, path, path_length);
	if (!source_code) {
		sno_throw_runtime_error(
			state,
			"Couldn't open file \"%.*s\"\n",
			(unsigned int)path_length,
			path
		);
	}
	Bytecode* bytecode = compile_source_code(
		state,
		create_istring(state, path, path_length),
		source_code,
		sno_FALSE
	);
	if (!bytecode) {
		return sno_FALSE;
	} else {
		sno_reserve_slots(state, 2);
		set_bytecode(state->stack_base[0], bytecode);
		set_none(state->stack_base[1]);
		uint8_t unused = 0;
		if (!sno_call_protected(state, 0, 0, &unused)) {
			return sno_FALSE;
		}
	}
	return sno_TRUE;
}

sno_API sno_Bool sno_run_string(
	sno_State* state, sno_Bool repl_mode,
	const char* const name, size_t name_length,
	const char* const code, size_t code_length
) {
	sno_assert_ptr(state);
	sno_assert_ptr(name);
	sno_assert_ptr(code);
	Bytecode* bytecode = compile_source_code(
		state,
		create_istring(state, name, name_length),
		create_istring(state, code, code_length),
		repl_mode
	);
	if (!bytecode) {
		return sno_FALSE;
	} else {
		sno_reserve_slots(state, 2);
		set_bytecode(state->stack_base[0], bytecode);
		set_none(state->stack_base[1]);
		uint8_t unused = 0;
		if (!sno_call_protected(state, 0, 0, &unused)) {
			return sno_FALSE;
		}
	}
	return sno_TRUE;
}



sno_API uint8_t sno_call(
	sno_State* state,
	uint8_t argc, uint8_t retc
) {
	sno_assert_ptr(state);
	sno_assert(argc <= MAX_EXPR_PER_STMT);
	sno_assert_msg(
		state->stack_top - state->stack >= argc + 2,
		"Too many arguments underflowing the stack"
	);
	return state_call(state, argc, retc, NULL);
}

sno_API sno_Bool sno_call_protected(
	sno_State* state,
	uint8_t argc, uint8_t retc, uint8_t* out_retc
) {
	sno_assert_ptr(state);
	sno_assert_ptr(out_retc);
	
	unsigned int saved_stack_top =
		(unsigned int)(state->stack_top - state->stack);
	unsigned int saved_stack_base =
		(unsigned int)(state->stack_base - state->stack);
	size_t saved_call_stack_idx = state->call_stack.count;
	sno_Bool success = sno_TRUE;
	ExceptionJump exception_jump;
	exception_jump.prev = state->exception_jump;
	state->exception_jump = &exception_jump;
	if (setjmp(exception_jump.buf) == 0) {
		*out_retc = sno_call(state, argc, retc);
	} else {
		success = sno_FALSE;
		// Restore stack and call stack
		state->stack_top = state->stack + saved_stack_top;
		state->stack_base = state->stack + saved_stack_base;
		sno_assert_msg(
			state->call_stack.count >= saved_call_stack_idx,
			"This should never be able to increase the number of calls"
		);
		state->call_stack.count = saved_call_stack_idx;
	}
	state->exception_jump = state->exception_jump->prev;
	return success;
}

uint8_t state_call(sno_State* state, uint8_t argc, uint8_t retc, uint8_t* pc) {
	sno_assert_ptr(state);
	sno_assert(argc <= MAX_EXPR_PER_STMT);
	sno_assert_msg(
		state->stack_top - state->stack >= argc + 2,
		"Too many arguments underflowing the stack"
	);
	if (state->call_stack.count >= sno_MAX_RECURSION) {
		sno_throw_runtime_error(
			state,
			"Too many nested calls. The limit is set to %u",
			sno_MAX_RECURSION // The stringify macro isn't working why???
		);
	}
	Value* func_value = state->stack_top - (argc + 2);
	sno_assert_msg(
		func_value->type == VT_BYTECODE ||
		func_value->type == VT_FOREIGN_FUNCTION,
		"Tried to call something which wasn't a function"
	);
	CallInfo call_info;
	Value* return_values;
	uint8_t return_values_recieved;
	uint32_t caller_results_idx = (uint32_t)(func_value - state->stack);
	call_info.caller_base_idx = (uint32_t)(state->stack_base - state->stack);
	call_info.pc = pc;
	// Move the stack_base to the slot after the function being called
	state->stack_base = state->stack_top - (argc + 2) + 1;
	call_info.argc = argc;
	if (func_value->type == VT_BYTECODE) {
		call_info.is_foreign_function = sno_FALSE;
		call_info.function.bytecode = func_value->u.bytecode;
		call_info_dyn_array_push(state, &state->call_stack, &call_info);
		return_values_recieved = execute_bytecode(state, argc);
	} else {
		call_info.is_foreign_function = sno_TRUE;
		call_info.function.foreign = func_value->u.foreign_function;
		call_info_dyn_array_push(state, &state->call_stack, &call_info);
		ForeignFunction* ff = func_value->u.foreign_function;
		return_values_recieved = ff->fn_ptr(state, argc);
	}
	return_values = state->stack_top - return_values_recieved;
	state->stack_top = state->stack + caller_results_idx + retc;
	Value* return_values_dst = state->stack_top - retc;
	for (size_t i = 0; i < retc; i++) {
		if (i >= return_values_recieved) {
			return_values_dst[i].type = VT_NONE;
		} else {
			return_values_dst[i] = return_values[i];
		}
	}
	state->stack_base = state->stack + call_info.caller_base_idx;
	state->call_stack.count--; // Pop the call info
	return return_values_recieved;
}




static sno_Bool add_str_key_str_value(
	sno_State* state,
	Table* table,
	const char* const key,
	const char* const value
) {
	Value vk;
	Value vv;
	vk.type = VT_STRING;
	vk.u.string = create_istring(state, key, strlen(key));
	vv.type = VT_STRING;
	vv.u.string = create_istring(state, value, strlen(value));
	return table_set_or_add_key(state, table, vk, vv);
}

static sno_Bool remove_str_key(
	sno_State* state,
	Table* table,
	const char* const key
) {
	Value vk;
	vk.type = VT_STRING;
	vk.u.string = create_istring(state, key, strlen(key));
	return table_remove_key(state, table, vk);
}

static void test_tables(sno_State* state) {
	Table* table = create_table(state);
	Value table_value;
	table_value.type = VT_TABLE;
	table_value.u.table = table;
	add_str_key_str_value(state, table, "name1", "Alice");
	add_str_key_str_value(state, table, "name2", "Bob");
	add_str_key_str_value(state, table, "name3", "Corn");
	add_str_key_str_value(state, table, "name4", "Dale");
	add_str_key_str_value(state, table, "name5", "Eagle");
	add_str_key_str_value(state, table, "name6", "Falcone");
	add_str_key_str_value(state, table, "name7", "Group");
	add_str_key_str_value(state, table, "name8", "Ham");
	add_str_key_str_value(state, table, "name9", "Insides");
	//print_value(table_value); putchar('\n');
	remove_str_key(state, table, "name1");
	//print_value(table_value); putchar('\n');

	size_t final_count_expected = table->count;
	for (size_t j = 0; j < 100; j++) {
		for (size_t i = 0; i < 1000; i++) {
			char key[128];
			snprintf(key, 128, "%i", (int)i);
			add_str_key_str_value(state, table, key, key);
		}
		Value nk = { .type = VT_NUMBER };
		nk.u.number = (sno_Number)j;
		final_count_expected++;
		table_set_or_add_key(state, table, nk, nk);
		for (size_t i = 0; i < 1000; i++) {
			char key[128];
			snprintf(key, 128, "%i", (int)i);
			remove_str_key(state, table, key);
		}
		//print_value(table_value); putchar('\n');
	}
	sno_assert(table->count == final_count_expected);
}



static Value create_foreign_function(
	sno_State* state,
	const sno_Library* lib_func,
	IString* name
) {
	sno_assert_ptr(state);
	sno_assert_ptr(lib_func);
	Value v;
	v.type = VT_FOREIGN_FUNCTION;
	v.u.foreign_function = state_alloc(state, sizeof(ForeignFunction));
	v.u.foreign_function->fn_ptr = lib_func->foreign_function;
	v.u.foreign_function->name = name;
	return v;
}

sno_API void sno_load_library_into_global_scope(
	sno_State* state,
	const sno_Library* library
) {
	sno_assert_ptr(state);
	sno_assert_ptr(library);
	int i = 0;
	while (1) {
		const sno_Library* lib_func = &library[i];
		if (!lib_func->foreign_function) {
			break;
		}
		IString* name = create_istring(
			state,
			lib_func->name,
			lib_func->name_length
		);
		Value key;
		key.type = VT_STRING;
		key.u.string = name;
		Value v = create_foreign_function(state, lib_func, name);
		create_new_global(state, key, v);
		i++;
	}
	return;
}

static Table* load_library_into_table(sno_State* state, const sno_Library* library) {
	sno_assert_ptr(state);
	sno_assert_ptr(library);
	int i = 0;
	Table* table = create_table(state);
	while (1) {
		const sno_Library* lib_func = &library[i];
		if (!lib_func->foreign_function) {
			break;
		}
		IString* name = create_istring(
			state,
			lib_func->name,
			lib_func->name_length
		);
		Value key;
		key.type = VT_STRING;
		key.u.string = name;
		Value v = create_foreign_function(state, lib_func, name);
		if (table_set_or_add_key(state, table, key, v)) {
			sno_throw_runtime_error(
				state,
				"Library defines \"%.*s\" twice",
				(unsigned int)lib_func->name_length,
				lib_func->name
			);
		}
		i++;
	}
	return table;
}

sno_API void sno_load_library_into_table(sno_State* state, const sno_Library* library) {
	sno_assert_ptr(state);
	sno_assert_ptr(library);
	Table* table = load_library_into_table(state, library);
	sno_reserve_slots(state, 1);
	state->stack_top[-1].type = VT_TABLE;
	state->stack_top[-1].u.table = table;
}

static void load_builtin_consts(sno_State* state) {
	sno_assert_ptr(state);
	Value name;
	name.type = VT_STRING;
	name.u.string = create_istring(state, sno_string_comma_length("PI"));
	Value value;
	value.type = VT_NUMBER;
	value.u.number = M_PI;
	create_new_global(state, name, value);
}





static void test_string_set(sno_State* state) {
	for (size_t i = 0; i < 1600; i++) {
		char str[128];
		size_t length = rand() % 20;
		for (size_t c = 0; c < length; c++) {
			str[c] = 'a' + (rand() % 26);
		}
		create_istring(state, str, length);
	}
}

sno_API void sno_run_test_thing(sno_State* state) {
	sno_assert_ptr(state);

	(void)create_istring(state, sno_string_comma_length("What"));
	(void)create_istring(state, sno_string_comma_length("Is"));
	(void)create_istring(state, sno_string_comma_length("Even"));
	(void)create_istring(state, sno_string_comma_length("Going"));
	(void)create_istring(state, sno_string_comma_length("On?"));
	(void)create_istring(state, sno_string_comma_length("xyz"));

	IString* path = create_istring(state, sno_string_comma_length("test.sno"));
	IString* source_code = load_istring_from_file(
		state,
		istring_chars(path),
		path->length
	);
	if (!source_code) {
		return;
	}

	Bytecode* bytecode = compile_source_code(
		state, path, source_code, sno_FALSE
	);
	if (!bytecode) {
		sno_print_error_message(state);
		sno_clear_error(state);
	}

	(void)print_source_code_tokens(state, path, source_code);

	test_string_set(state);
	//test_tables(state);
	print_string_interning_set(state);
}



#ifdef sno_WINDOWS

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
double perftimer(void) {
	uint64_t time = 0;
	QueryPerformanceCounter((LARGE_INTEGER*)&time);
	return (double)time / 10000000.0;
}

#else

#include <time.h>
double perftimer(void) {
	return (double)clock() / 1000.0;
}

#endif