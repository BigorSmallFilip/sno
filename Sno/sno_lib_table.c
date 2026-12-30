#include "sno_state.h"
#include "sno_value.h"

static uint8_t lib_table_insert(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	check_arg_type(state, 0, VT_TABLE);
	Table* table = state->stack_base[0].u.table;
	check_table_mutable(state, table);
	Value key = state->stack_base[1];
	Value value = state->stack_base[2];
	set_bool(state->stack_base[0], table_set_or_add_key(
		state, table, key, value
	));
	set_retc(1);
}

static uint8_t lib_table_has(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 0, VT_TABLE);
	Table* table = state->stack_base[0].u.table;
	Value key = state->stack_base[1];
	set_bool(state->stack_base[0], table_has_key(table, key));
	set_retc(1);
}

static uint8_t lib_table_keys(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 0);
	check_arg_type(state, 0, VT_TABLE);
	Table* table = state->stack_base[0].u.table;
	Array* arr = create_array(state);
	if (table->count > 0) {
		for (size_t i = 0; i < table->capacity_mask + 1; i++) {
			const TableEntry* entry = &table->entries[i];
			if (entry->key_type >= 0) {
				Value key;
				key.type = entry->key_type;
				key.u = entry->key_union;
				array_push(state, arr, key);
			}
		}
	}
	set_array(state->stack_base[0], arr);
	set_retc(1);
}

static uint8_t lib_table_values(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 0);
	check_arg_type(state, 0, VT_TABLE);
	Table* table = state->stack_base[0].u.table;
	Array* arr = create_array(state);
	if (table->count > 0) {
		for (size_t i = 0; i < table->capacity_mask + 1; i++) {
			const TableEntry* entry = &table->entries[i];
			if (entry->key_type >= 0) {
				Value value;
				value.type = entry->value_type;
				value.u = entry->value_union;
				array_push(state, arr, value);
			}
		}
	}
	set_array(state->stack_base[0], arr);
	set_retc(1);
}

static uint8_t lib_table_set_prototype(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	check_arg_type(state, 0, VT_TABLE);
	check_arg_type(state, 1, VT_TABLE);
	Table* table = state->stack_base[0].u.table;
	check_table_mutable(state, table);
	sno_assert_msg(
		table->prototype == NULL,
		"You shouldn't be able to change a table's prototype"
	);
	Table* prototype = state->stack_base[1].u.table;
	table->prototype = prototype;
	set_table(state->stack_base[0], table);
	set_retc(1);
}

const sno_Library lib_table[] = {
	sno_Fn(table, insert),
	sno_Fn(table, has),
	sno_Fn(table, keys),
	sno_Fn(table, values),
	sno_Fn(table, set_prototype),
	sno_FnEnd(),
};
