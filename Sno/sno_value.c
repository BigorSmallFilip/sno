#include "sno_value.h"

#include "sno_state.h"
#include "sno_vm.h"

#include <stdio.h>

DEFINE_GENERIC_DYN_ARRAY(Value, Value, value);



static void print_number(sno_Number number) {
	if (sno_number_is_valid_i64(number)) {
		printf("%lli", (long long int)number);
	} else {
		printf("%g", number);
	}
}

static void print_array(Array* arr) {
	sno_assert_ptr(arr);
	printf("%s[", arr->is_const ? "const" : "");
	for (size_t i = 0; i < arr->values.count; i++) {
		print_value(arr->values.buffer[i]);
		if (i < arr->values.count - 1) {
			printf(", ");
		}
	}
	printf("]");
}

static void print_table(Table* table) {
	sno_assert_ptr(table);
	sno_Bool first_entry = sno_TRUE;
	printf("%s{", table->is_const ? "const" : "");
	if (table->capacity_mask > 0) {
		for (uint32_t i = 0; i < table->capacity_mask + 1; i++) {
			TableEntry* entry = &table->entries[i];
			if (entry->key_type < 0) {
				continue;
			}
			if (first_entry) {
				first_entry = sno_FALSE;
			} else {
				printf(", ");
			}
			Value entry_key;
			Value entry_value;
			entry_key.type = entry->key_type;
			entry_key.u = entry->key_union;
			entry_value.type = entry->value_type;
			entry_value.u = entry->value_union;
			print_value(entry_key);
			printf(": ");
			print_value(entry_value);
		}
	}
	printf("}");
}



const char* const value_type_names[] = {
	"none",
	"bool",
	"number",
	"string",
	"array",
	"table",
	"bytecode",
	"foreign function",
	"vec2",
	"vec3",
	"vec4",
	"quat",
	"mat2",
	"mat3",
	"mat4",
};

const char* const get_value_type_name(ValueType type) {
	sno_assert(type < NUM_VALUE_TYPES);
	return value_type_names[type];
}

const char* const value_type_noun_phrases[] = {
	"none",
	"a bool",
	"a number",
	"a string",
	"an array",
	"a table",
	"a bytecode function",
	"a foreign function",
	"a vec2",
	"a vec3",
	"a vec4",
	"a quat",
	"a mat2",
	"a mat3",
	"a mat4",
};

const char* const get_value_type_noun_phrase(ValueType type) {
	sno_assert(type < NUM_VALUE_TYPES);
	return value_type_noun_phrases[type];
}

static sno_Bool linalg_eq(ValueType type, const LinAlg* a, const LinAlg* b) {
	sno_assert_ptr(a);
	sno_assert_ptr(b);
	sno_assert_ptr(a->gc_type >= OT_VEC2 && a->gc_type <= OT_MAT4);
	sno_assert_ptr(b->gc_type >= OT_VEC2 && b->gc_type <= OT_MAT4);
	sno_assert_ptr(a->gc_type == b->gc_type);
	sno_assert(value_type_is_linalg(type));
	sno_assert(a->gc_type - OT_VEC2 + VT_VEC2 == type);
	for (int i = 0; i < linalg_length[type - VT_VEC2]; i++) {
		if (linalg_components(a)[i] != linalg_components(b)[i]) {
			return sno_FALSE;
		}
	}
	return sno_TRUE;
}

sno_Bool value_eq(Value a, Value b) {
	if (a.type != b.type) return sno_FALSE;
	if (a.type == VT_NONE) return sno_TRUE;
	if (a.type == VT_NUMBER) return a.u.number == b.u.number;
	if (a.type >= VT_VEC2 && a.type <= VT_MAT4) {
		return linalg_eq(a.type, a.u.linalg, b.u.linalg);
	}
	return a.u.i == b.u.i;
}

sno_Bool value_to_bool(Value value) {
	if (value.type == VT_NUMBER) {
		return value.u.number != 0.0;
	} else {
		return value.u.i != 0;
	}
}

void number_to_buffer_string(
	sno_State* state,
	ByteDynArray* buffer,
	sno_Number number
) {
	sno_assert_ptr(state);
	sno_assert_ptr(buffer);
	char buf[128];
	int len;
	if (sno_number_is_valid_i64(number)) {
		len = snprintf(buf, 127, "%lli", (long long int)number);
	} else {
		len = snprintf(buf, 127, "%g", number);
	}
	byte_dyn_array_push_n(state, buffer,
		(uint8_t*)buf, (size_t)len
	);
}

void value_to_buffer_string(
	sno_State* state,
	ByteDynArray* buffer,
	Value value,
	size_t recursion_depth
) {
	sno_assert_ptr(state);
	sno_assert_ptr(buffer);
	sno_assert(value_type_is_valid(value.type));
	switch (value.type) {
	case VT_NONE:
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("none")
		);
		return;
	case VT_BOOL:
		if (value.u.number != 0) {
			byte_dyn_array_push_n(state, buffer,
				(uint8_t*)sno_string_comma_length("true")
			);
		} else {
			byte_dyn_array_push_n(state, buffer,
				(uint8_t*)sno_string_comma_length("false")
			);
		}
		return;
	case VT_NUMBER: {
		number_to_buffer_string(state, buffer, value.u.number);
		return;
	}
	case VT_VEC2:
	case VT_VEC3:
	case VT_VEC4:
	case VT_QUAT:
	case VT_MAT2:
	case VT_MAT3:
	case VT_MAT4: {
		sno_assert(strlen(get_value_type_name(value.type)) == 4); // lol
		byte_dyn_array_push_n(state, buffer,
			(const uint8_t*)get_value_type_name(value.type),
			4
		);
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("(")
		);
		int component_count = linalg_length[value.type - VT_VEC2];
		for (int i = 0; i < component_count; i++) {
			number_to_buffer_string(state, buffer,
				linalg_components(value.u.linalg)[i]
			);
			if (i + 1 < component_count) {
				byte_dyn_array_push_n(state, buffer,
					(uint8_t*)sno_string_comma_length(", ")
				);
			}
		}
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length(")")
		);
		return;
	}
	case VT_STRING:
		if (value.u.string->length > 0) {
			byte_dyn_array_push_n(state, buffer,
				(uint8_t*)istring_chars(value.u.string),
				(unsigned int)value.u.string->length
			);
		}
		return;
	case VT_ARRAY: {
		Array* arr = value.u.arr;
		if (recursion_depth == 0) {
			byte_dyn_array_push_n(state, buffer,
				(uint8_t*)sno_string_comma_length("[...]")
			);
		} else {
			byte_dyn_array_push(state, buffer, (uint8_t*)"[");
			for (size_t i = 0; i < arr->values.count; i++) {
				value_to_buffer_string(state, buffer,
					arr->values.buffer[i],
					recursion_depth - 1
				);
				if (i != arr->values.count - 1) {
					byte_dyn_array_push_n(state, buffer,
						(uint8_t*)sno_string_comma_length(", ")
					);
				}
			}
			byte_dyn_array_push(state, buffer, (uint8_t*)"]");
		}
	} return;
	case VT_TABLE: {
		Table* table = value.u.table;
		if (recursion_depth == 0) {
			byte_dyn_array_push_n(state, buffer,
				(uint8_t*)sno_string_comma_length("{...}")
			);
		} else {
			byte_dyn_array_push(state, buffer, (uint8_t*)"{");
			sno_Bool first = sno_TRUE;
			for (size_t i = 0; i < table->capacity_mask + 1; i++) {
				const TableEntry* entry = &table->entries[i];
				if (entry->key_type >= 0) {
					if (first) {
						first = sno_FALSE;
					} else {
						byte_dyn_array_push_n(state, buffer,
							(uint8_t*)sno_string_comma_length(", ")
						);
					}
					Value k;
					k.type = entry->key_type;
					k.u = entry->key_union;
					Value v;
					v.type = entry->value_type;
					v.u = entry->value_union;
					value_to_buffer_string(state, buffer, k, recursion_depth - 1);
					byte_dyn_array_push_n(state, buffer,
						(uint8_t*)sno_string_comma_length(": ")
					);
					value_to_buffer_string(state, buffer, v, recursion_depth - 1);
				}
			}
			byte_dyn_array_push(state, buffer, (uint8_t*)"}");
		}
	} return;
	case VT_BYTECODE: {
		IString* name = value.u.bytecode->name;
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("<Sno function \"")
		);
		byte_dyn_array_push_n(state, buffer,
			(const uint8_t*)istring_chars(name), name->length
		);
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("\">")
		);
		return;
	}
	case VT_FOREIGN_FUNCTION: {
		IString* name = value.u.foreign_function->name;
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("<Foreign function \"")
		);
		byte_dyn_array_push_n(state, buffer,
			(const uint8_t*)istring_chars(name), name->length
		);
		byte_dyn_array_push_n(state, buffer,
			(uint8_t*)sno_string_comma_length("\">")
		);
		return;
	}
	default:
		sno_not_implemented;
		break;
	}
}

void print_value(Value value) {
	sno_assert(value_type_is_valid(value.type));
	switch (value.type) {
	case VT_NONE: printf("none"); return;
	case VT_BOOL: printf(
		"%s",
		value.u.number != 0.0 ? "true" : "false"
	); return;
	case VT_NUMBER: print_number(value.u.number); return;
	case VT_VEC2:
	case VT_VEC3:
	case VT_VEC4:
	case VT_QUAT:
	case VT_MAT2:
	case VT_MAT3:
	case VT_MAT4: {
		printf("%s(", get_value_type_name(value.type));
		int component_count = linalg_length[value.type - VT_VEC2];
		for (int i = 0; i < component_count; i++) {
			print_number(linalg_components(value.u.linalg)[i]);
			if (i + 1 < component_count) {
				printf(", ");
			}
		}
		printf(")");
		return;
	}
	case VT_STRING: printf(
		"%.*s",
		(unsigned int)value.u.string->length,
		istring_chars(value.u.string)
	); return;
	case VT_ARRAY: print_array(value.u.arr); return;
	case VT_TABLE: print_table(value.u.table); return;
	case VT_BYTECODE: {
		IString* name = value.u.bytecode->name;
		printf(
			"<Sno function \"%.*s\">",
			(unsigned int)name->length,
			istring_chars(name)
		);
		return;
	}
	case VT_FOREIGN_FUNCTION: {
		IString* name = value.u.foreign_function->name;
		printf(
			"<Foreign function \"%.*s\">",
			(unsigned int)name->length,
			istring_chars(name)
		);
		return;
	}
	default:
		sno_not_implemented;
		break;
	}
}



const int8_t linalg_length[] = {
	2, 3, 4, 4, 4, 9, 16,
};

const int8_t linalg_rows[] = {
	2, 3, 4, 4, 2, 3, 4,
};

const int8_t linalg_columns[] = {
	1, 1, 1, 1, 2, 3, 4,
};

LinAlg* create_linalg(sno_State* state, ValueType type) {
	sno_assert(value_type_is_linalg(type));
	LinAlg* linalg = state_alloc(
		state,
		sizeof(LinAlg) +
		linalg_length[type - VT_VEC2] * sizeof(sno_Number)
	);
	linalg->gc_type = (GCObjectType)(OT_VEC2 + type - VT_VEC2);
	return linalg;
}

void copy_linalg(sno_State* state, Value* linalg) {
	sno_assert_ptr(state);
	sno_assert(value_type_is_linalg(linalg->type));
	LinAlg* original = linalg->u.linalg;
	linalg->u.linalg = create_linalg(state, linalg->type);
	memcpy(
		linalg_components(linalg->u.linalg),
		linalg_components(original),
		linalg_length[linalg->type - VT_VEC2] * sizeof(sno_Number)
	);
}



Array* create_array(sno_State* state) {
	sno_assert_ptr(state);
	Array* arr = state_alloc(state, sizeof(Array));
	memset(arr, 0, sizeof(Array));
	return arr;
}

void array_push(sno_State* state, Array* arr, Value item) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	value_dyn_array_push(state, &arr->values, &item);
}

void array_push_n(
	struct sno_State* state,
	Array* arr,
	Value* items,
	size_t count
) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	sno_assert_ptr(items);
	value_dyn_array_push_n(state, &arr->values, items, count);
}

Value array_pop(sno_State* state, Array* arr) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	if (arr->values.count == 0) {
		sno_throw_runtime_error(
			state,
			"Tried to pop from an empty array"
		);
	}
	return arr->values.buffer[--arr->values.count];
}

Value array_get(sno_State* state, Array* arr, size_t idx) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	sno_assert(idx < arr->values.count);
	Value out;
	out = arr->values.buffer[idx];
	return out;
}

void array_set(sno_State* state, Array* arr, size_t idx, Value item) {
	sno_assert_ptr(state);
	sno_assert_ptr(arr);
	sno_assert(idx < arr->values.count);
	arr->values.buffer[idx] = item;
}

sno_ISize array_index_of(const Array* arr, Value v) {
	sno_assert_ptr(arr);
	sno_assert(arr->values.count < PTRDIFF_MAX);
	for (sno_ISize i = 0; i < (sno_ISize)arr->values.count; i++) {
		if (value_eq(arr->values.buffer[i], v)) {
			return i;
		}
	}
	return -1;
}



static inline Hash hash_bits(uint64_t hash) {
	// From Wren's hashBits() which in turn cites:
	// From v8's ComputeLongHash() which in turn cites:
	// Thomas Wang, Integer Hash Functions.
	// http://www.concentric.net/~Ttwang/tech/inthash.htm
	hash = ~hash + (hash << 18);  // hash = (hash << 18) - hash - 1;
	hash = hash ^ (hash >> 31);
	hash = hash * 21;  // hash = (hash + (hash << 2)) + (hash << 4);
	hash = hash ^ (hash >> 11);
	hash = hash + (hash << 6);
	hash = hash ^ (hash >> 22);
	return (Hash)(hash & 0x3fffffff);
}

static inline Hash hash_number(sno_Number number) {
	// Hash the raw bits of the value.
	return hash_bits(*(uint64_t*)&number);
}

static Hash hash_value(Value value) {
	switch (value.type) {
	case VT_NONE: return 0;
	case VT_BOOL: value.u.number ? 1 : 2;
	case VT_NUMBER: return hash_number(value.u.number);
	case VT_STRING: return value.u.string->hash;
	case VT_ARRAY:
	case VT_TABLE:
	case VT_BYTECODE:
	case VT_FOREIGN_FUNCTION: return hash_bits((uint64_t)value.u.ptr);
	default:
		sno_unreachable;
	}
#ifdef sno_USE_ASSERT
	sno_unreachable;
	return sno_FALSE;
#endif
}

static sno_Bool value_union_equals(ValueUnion a, ValueUnion b, ValueType type) {
	switch (type) {
	case VT_NONE: return sno_TRUE;
	case VT_BOOL:
	case VT_NUMBER: return a.number == b.number;
	case VT_STRING:;
	case VT_ARRAY:
	case VT_TABLE:
	case VT_BYTECODE:
	case VT_FOREIGN_FUNCTION: return a.ptr == b.ptr;
	default:
		sno_unreachable;
	}
#ifdef sno_USE_ASSERT
	sno_unreachable;
	return sno_FALSE;
#endif
}

Table* create_table(sno_State* state) {
	sno_assert_ptr(state);
	Table* table = state_alloc(state, sizeof(Table));
	memset(table, 0, sizeof(Table));
	return table;
}

sno_Bool table_find_entry(Table* table, Value key, TableEntry** out_entry) {
	sno_assert_ptr(table);
	sno_assert(sno_is_power_of_2(table->capacity_mask + 1));
	sno_assert(table->capacity_mask + 1 >= TABLE_MIN_CAPACITY);
	sno_assert(table->capacity_mask + 1 <= TABLE_MAX_CAPACITY);
	sno_assert(value_type_is_valid(key.type));
	sno_assert_ptr(out_entry);

	Hash hash = hash_value(key);
	uint32_t start_index = hash & table->capacity_mask;
	uint32_t index = start_index;
	TableEntry* first_tombstone = NULL;
	while (1) {
		TableEntry* entry = &table->entries[index];
		if (entry->key_type == key.type) {
			if (value_union_equals(entry->key_union, key.u, entry->key_type)) {
				*out_entry = entry;
				return sno_TRUE;
			}
		} else if (entry->key_type == VT_UNDEFINED) {
			if (first_tombstone) {
				*out_entry = first_tombstone;
			} else {
				*out_entry = entry;
			}
			return sno_FALSE;
		} else if (entry->key_type != VT_TOMBSTONE) {
			if (first_tombstone == NULL) {
				first_tombstone = entry;
			}
		}
		index++;
		index &= table->capacity_mask;
		if (index == start_index) {
			break;
		}
	}
	// Table was all tombstones
	sno_assert_ptr(first_tombstone);
	*out_entry = first_tombstone;
	return sno_FALSE;
}

static sno_Bool table_insert_entry(
	Table* table, Value key, Value value, sno_Bool is_const
) {
	sno_assert_ptr(table);
	sno_assert(sno_is_power_of_2(table->capacity_mask + 1));
	sno_assert(table->capacity_mask + 1 >= TABLE_MIN_CAPACITY);
	sno_assert(table->capacity_mask + 1 <= TABLE_MAX_CAPACITY);
	sno_assert(value_type_is_valid(key.type));
	sno_assert(value_type_is_valid(value.type));

	TableEntry* entry = NULL;
	if (table_find_entry(table, key, &entry)) {
		// Key already exists, overwrite value
		entry->value_type = value.type;
		entry->value_union = value.u;
		entry->is_const = is_const;
		return sno_TRUE;
	} else {
		entry->key_type = key.type;
		entry->key_union = key.u;
		entry->value_type = value.type;
		entry->value_union = value.u;
		entry->is_const = is_const;
		return sno_FALSE;
	}
}

static void resize_table(
	sno_State* state,
	Table* table,
	uint32_t new_capacity
) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	sno_assert_ptr(sno_is_power_of_2(new_capacity));
	sno_assert_ptr(new_capacity >= TABLE_MIN_CAPACITY);
	sno_assert(new_capacity <= TABLE_MAX_CAPACITY);
	// Create the new empty hash table.
	TableEntry* new_entries = state_alloc(
		state,
		new_capacity * sizeof(TableEntry)
	);
	for (uint32_t i = 0; i < new_capacity; i++) {
		new_entries[i].key_type = VT_UNDEFINED;
	}

	TableEntry* old_entries = table->entries;
	uint32_t old_capacity = table->capacity_mask + 1;
	uint32_t old_count = table->count;
	table->entries = new_entries;
	table->capacity_mask = new_capacity - 1;
	table->count = old_count;
	
	// Re-add the existing entries
	uint32_t count_found = 0;
	if (old_count > 0) {
		for (uint32_t i = 0; i < old_capacity; i++) {
			TableEntry* entry = &old_entries[i];
			// Don't copy empty entries or tombstones
			if (entry->key_type < 0) {
				continue;
			}
			count_found++;
			Value entry_key;
			Value entry_value;
			entry_key.type = entry->key_type;
			entry_key.u = entry->key_union;
			entry_value.type = entry->value_type;
			entry_value.u = entry->value_union;
			table_insert_entry(table, entry_key, entry_value, entry->is_const);
		}
	}
	sno_assert(old_count == count_found);
	sno_assert(old_count == table->count);
	if (old_entries) {
		state_free(
			state,
			(old_capacity + 1) * sizeof(TableEntry),
			old_entries
		);
	}
}

sno_Bool table_set_key(
	sno_State* state, Table* table, Value key, Value value
) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	if (table->count == 0) {
		return sno_FALSE;
	}
	TableEntry* entry = NULL;
	if (table_find_entry(table, key, &entry)) {
		// Key already exists, overwrite value
		entry->value_type = value.type;
		entry->value_union = value.u;
		return sno_TRUE;
	} else {
		return sno_FALSE;
	}
}

void table_consider_increasing_capacity(sno_State* state, Table* table) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	if (
		(size_t)table->count + 1 >
		(size_t)(table->capacity_mask + 1) * TABLE_RESIZE_LOAD_PERCENT / 100
	) {
		uint32_t new_capacity = sno_max(
			(table->capacity_mask + 1) *
			TABLE_GROWTH_FACTOR,
			TABLE_MIN_CAPACITY
		);
		if (new_capacity > TABLE_MAX_CAPACITY) {
			sno_throw_runtime_error(state, "Table too big");
		}
		resize_table(state, table, new_capacity);
	}
}

sno_Bool table_set_or_add_key(
	sno_State* state, Table* table, Value key, Value value
) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	table_consider_increasing_capacity(state, table);
	if (!table_insert_entry(table, key, value, sno_FALSE)) {
		table->count++;
		return sno_FALSE;
	}
	return sno_TRUE;
}

sno_Bool table_get_key(
	sno_State* state, Table* table, Value key, Value* out_value
) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	sno_assert_ptr(out_value);
	if (table->count == 0) {
		return sno_FALSE;
	}
	TableEntry* entry = NULL;
	if (table_find_entry(table, key, &entry)) {
		(*out_value).type = entry->value_type;
		(*out_value).u = entry->value_union;
		return sno_TRUE;
	}
	return sno_FALSE;
}

sno_Bool table_has_key(Table* table, Value key) {
	TableEntry* unused;
	return table_find_entry(table, key, &unused);
}

sno_Bool table_remove_key(sno_State* state, Table* table, Value key) {
	sno_assert_ptr(state);
	sno_assert_ptr(table);
	if (table->count == 0) {
		return sno_FALSE;
	}
	TableEntry* entry = NULL;
	if (table_find_entry(table, key, &entry)) {
		entry->key_type = VT_TOMBSTONE;
		table->count--;
	} else {
		return sno_FALSE;
	}
	if (
		table->capacity_mask + 1 >= TABLE_MIN_CAPACITY &&
		table->count < (table->capacity_mask + 1) / TABLE_GROWTH_FACTOR *
		TABLE_RESIZE_LOAD_PERCENT / 100
	) {
		uint32_t new_capacity = sno_max(
			(table->capacity_mask + 1) /
			TABLE_GROWTH_FACTOR,
			TABLE_MIN_CAPACITY
		);
		resize_table(state, table, new_capacity);
	}
	return sno_TRUE;
}
