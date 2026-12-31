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
	state->builtin_string_length = create_istring(
		state, sno_string_comma_length("length")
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



sno_API void sno_set_string(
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

sno_API size_t sno_get_string_length(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(slot, VT_STRING);
	return state->stack_base[slot].u.string->length;
}

sno_API size_t sno_get_string(
	sno_State* state,
	unsigned int slot,
	char* buffer,
	size_t buffer_length
) {
	sno_assert_ptr(state);
	sno_assert_ptr(buffer);
	assert_valid_slot_and_type(slot, VT_STRING);
	sno_assert(buffer_length > 8);
	IString* string = state->stack_base[slot].u.string;
	size_t length_to_copy = sno_max(string->length, buffer_length - 1);
	memcpy(buffer, istring_chars(string), length_to_copy);
	buffer[length_to_copy] = '\0';
	return string->length;
}

sno_API sno_Bool sno_string_eq(
	sno_State* state,
	unsigned int slot,
	const char* const string,
	size_t length
) {
	sno_assert_ptr(state);
	sno_assert_ptr(string);
	assert_valid_slot_and_type(slot, VT_STRING);
	IString* vstr = state->stack_base[slot].u.string;
	if (vstr->length != length) {
		return sno_FALSE;
	}
	return memcmp(string, istring_chars(vstr), length) == 0;
}



sno_API sno_Bool sno_array_is_const(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(slot, VT_ARRAY);
	return state->stack_base[slot].u.arr->is_const;
}

sno_API size_t sno_array_length(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(slot, VT_ARRAY);
	return state->stack_base[slot].u.arr->values.count;
}

sno_API void sno_array_get(
	sno_State* state,
	unsigned int array_slot,
	unsigned int result_slot,
	size_t idx
) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(array_slot, VT_ARRAY);
	assert_valid_slot(result_slot);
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
	assert_valid_slot_and_type(array_slot, VT_ARRAY);
	assert_valid_slot(item_slot);
	Array* arr = state->stack_base[array_slot].u.arr;
	sno_assert(!arr->is_const);
	sno_assert(idx < arr->values.count);
	array_set(state, arr, idx, state->stack_base[item_slot]);
}



sno_API sno_Bool sno_table_is_const(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(slot, VT_TABLE);
	return state->stack_base[slot].u.table->is_const;
}

sno_API size_t sno_table_length(sno_State* state, unsigned int slot) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(slot, VT_TABLE);
	return state->stack_base[slot].u.arr->values.count;
}

sno_API sno_Bool sno_table_has(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot
) {
	sno_assert_ptr(state);
	assert_valid_slot_and_type(table_slot, VT_TABLE);
	assert_valid_slot(key_slot);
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
	assert_valid_slot_and_type(table_slot, VT_TABLE);
	assert_valid_slot(key_slot);
	assert_valid_slot(result_slot);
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
	assert_valid_slot_and_type(table_slot, VT_TABLE);
	assert_valid_slot(key_slot);
	assert_valid_slot(value_slot);
	Table* table = state->stack_base[table_slot].u.table;
	sno_assert(!table->is_const);
	return table_set_or_add_key(
		state,
		table,
		state->stack_base[key_slot],
		state->stack_base[value_slot]
	);
}

sno_API void sno_check_argc(
	sno_State* state,
	uint8_t argc,
	uint8_t min_expected,
	uint8_t max_expected
) {
	sno_assert_ptr(state);
	if (!(argc >= min_expected && argc <= max_expected)) {
		if (min_expected == max_expected) {
			sno_throw_runtime_error(
				state,
				"Call expected %i argument%s but recieved %i",
				(int)min_expected,
				min_expected == 1 ? "" : "s",
				(int)argc
			);
		} else {
			sno_throw_runtime_error(
				state,
				"Call expected between %i and %i arguments but recieved %i",
				(int)min_expected,
				(int)max_expected,
				(int)argc
			);
		}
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

void check_array_mutable(sno_State* state, Array* arr) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	if (arr->is_const) {
		sno_throw_runtime_error(state, "Expected a mutable array");
	}
}

void check_table_mutable(sno_State* state, Table* table) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	if (table->is_const) {
		sno_throw_runtime_error(state, "Expected a mutable table");
	}
}



sno_Bool create_new_global(
	sno_State* state, IString* name, Value value, sno_Bool is_const
) {
	sno_assert_ptr(state);
	sno_assert_ptr(name);
	table_consider_increasing_capacity(state, state->globals);
	Value key;
	key.type = VT_STRING;
	key.u.string = name;
	TableEntry* entry = NULL;
	if (table_find_entry(state->globals, key, &entry)) {
		// The global already existed!
		return sno_FALSE;
	} else {
		state->globals->count++;
		entry->key_type = key.type;
		entry->key_union = key.u;
		entry->value_type = value.type;
		entry->value_union = value.u;
		entry->is_const = is_const;
		return sno_TRUE;
	}
}

int set_global(sno_State* state, IString* name, Value value) {
	sno_assert_ptr(state);
	sno_assert_ptr(name);
	Value key;
	key.type = VT_STRING;
	key.u.string = name;
	TableEntry* entry = NULL;
	if (table_find_entry(state->globals, key, &entry)) {
		// The global exists
		if (entry->is_const) {
			// But it was const!
			return -1;
		}
		sno_assert(entry->key_type == key.type);
		sno_assert(entry->key_type == VT_STRING);
		sno_assert(entry->key_union.string == key.u.string);
		entry->value_type = value.type;
		entry->value_union = value.u;
		return 0;
	} else {
		return -2;
	}
}

int set_or_create_global(
	sno_State* state, IString* name, Value value, sno_Bool is_const
) {
	sno_assert_ptr(state);
	sno_assert_ptr(name);
	table_consider_increasing_capacity(state, state->globals);
	Value key;
	key.type = VT_STRING;
	key.u.string = name;
	TableEntry* entry = NULL;
	if (table_find_entry(state->globals, key, &entry)) {
		// The global exists
		if (entry->is_const) {
			// But it was const!
			return -1;
		}
		sno_assert(entry->key_type == key.type);
		sno_assert(entry->key_type == VT_STRING);
		sno_assert(entry->key_union.string == key.u.string);
		entry->value_type = value.type;
		entry->value_union = value.u;
		return 0;
	} else {
		state->globals->count++;
		entry->key_type = key.type;
		entry->key_union = key.u;
		entry->value_type = value.type;
		entry->value_union = value.u;
		entry->is_const = is_const;
		return 0;
	}
}

sno_Bool get_global(sno_State* state, IString* name, Value* out_value) {
	sno_assert_ptr(state);
	sno_assert_ptr(name);
	sno_assert_ptr(out_value);
	Value key;
	key.type = VT_STRING;
	key.u.string = name;
	return table_get_key(state, state->globals, key, out_value);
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
		Value v = create_foreign_function(state, lib_func, name);
		create_new_global(state, name, v, sno_TRUE);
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
	Value value;
	value.type = VT_NUMBER;
	value.u.number = M_PI;
	create_new_global(
		state,
		create_istring(state, sno_string_comma_length("PI")),
		value,
		sno_TRUE
	);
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