#ifndef sno_VALUE_H
#define sno_VALUE_H

#include "sno.h"
#include "sno_mem.h"

enum {
	VT_NONE,
	VT_BOOL,
	VT_NUMBER,
	VT_STRING,
	VT_ARRAY,
	VT_TABLE,
	VT_BYTECODE,
	VT_FOREIGN_FUNCTION,
	VT_VEC2,
	VT_VEC3,
	VT_VEC4,
	VT_QUAT,
	VT_MAT2,
	VT_MAT3,
	VT_MAT4,
	NUM_VALUE_TYPES,
	VT_UNDEFINED = -1,
	VT_TOMBSTONE = -2,
};
typedef int8_t ValueType;

#define value_type_is_valid(type) \
	((type) >= VT_NONE && (type) < NUM_VALUE_TYPES)

#define value_type_is_linalg(type) \
	((type) >= VT_VEC2 && (type) <= VT_MAT4)
#define value_type_is_vec(type) \
	((type) >= VT_VEC2 && (type) <= VT_VEC4)
#define value_type_is_mat(type) \
	((type) >= VT_MAT2 && (type) <= VT_MAT4)

#define NUMBER_FALSE ((sno_Number)0)
#define NUMBER_TRUE ((sno_Number)1)

typedef union ValueUnion {
	uint64_t i;
	void* ptr;
	sno_Number number;
	struct LinAlg* linalg;
	struct IString* string;
	struct Array* arr;
	struct Table* table;
	struct Bytecode* bytecode;
	struct ForeignFunction* foreign_function;
} ValueUnion;

typedef struct Value {
	ValueType type;
	ValueUnion u;
} Value;

#define set_none(v) (v).type = VT_NONE
#define set_false(v) (v).type = VT_BOOL; (v).u.number = NUMBER_FALSE
#define set_true(v) (v).type = VT_BOOL; (v).u.number = NUMBER_TRUE
#define set_bool(v, b) \
	(v).type = VT_BOOL; (v).u.number = ((b) ? NUMBER_TRUE : NUMBER_FALSE)
#define set_number(v, n) (v).type = VT_NUMBER; (v).u.number = (n)
#define set_string(v, s) (v).type = VT_STRING; (v).u.string = (s)
#define set_array(v, a) (v).type = VT_ARRAY; (v).u.arr = (a)
#define set_table(v, t) (v).type = VT_TABLE; (v).u.table = (t)
#define set_bytecode(v, b) (v).type = VT_BYTECODE; (v).u.bytecode = b

const char* const get_value_type_name(ValueType type);
const char* const get_value_type_noun_phrase(ValueType type);
sno_Bool value_eq(Value a, Value b);
sno_Bool value_to_bool(Value value);



// Maybe this would be better?
typedef struct StringValue {
	gc_object_header;
	sno_Bool interned;
	union {
		struct IString* istring;
		ByteDynArray dynarray;
	} u;
} StringValue;

void number_to_buffer_string(
	sno_State* state,
	ByteDynArray* buffer,
	sno_Number number
);
void value_to_buffer_string(
	sno_State* state,
	ByteDynArray* buffer,
	Value value,
	size_t recursion_depth
);

void print_value(Value value);



typedef struct LinAlg {
	gc_object_header;
} LinAlg;

extern const int8_t linalg_length[];
extern const int8_t linalg_rows[];
extern const int8_t linalg_columns[];

#define linalg_components(linalg) ((sno_Number*)((linalg) + 1))

LinAlg* create_linalg(struct sno_State* state, ValueType type);
void copy_linalg(struct sno_State* state, Value* linalg);

DECLARE_GENERIC_DYN_ARRAY(Value, Value, value);

typedef struct Array {
	gc_object_header;
	sno_Bool is_const;
	ValueDynArray values;
} Array;

Array* create_array(struct sno_State* state);
void array_push(struct sno_State* state, Array* arr, Value item);
void array_push_n(
	struct sno_State* state,
	Array* arr,
	Value* items,
	size_t count
);
Value array_pop(struct sno_State* state, Array* arr);
Value array_get(struct sno_State* state, Array* arr, size_t idx);
void array_set(struct sno_State* state, Array* arr, size_t idx, Value item);
sno_ISize array_index_of(const Array* arr, Value v);


typedef struct TableEntry {
	ValueType key_type;
	ValueType value_type;
	sno_Bool is_const; // Only used in the global variables table
	ValueUnion key_union;
	ValueUnion value_union;
} TableEntry;

#define TABLE_MIN_CAPACITY 8
#define TABLE_MAX_CAPACITY ((UINT32_MAX >> 1) + 1)
#define TABLE_GROWTH_FACTOR 2
#define TABLE_RESIZE_LOAD_PERCENT 75

typedef struct Table {
	gc_object_header;
	sno_Bool is_const;
	uint32_t capacity_mask; // Capacity - 1 to be used as a bit mask
	uint32_t count;
	struct Table* prototype;
	TableEntry* entries;
} Table;

Table* create_table(struct sno_State* state);
sno_Bool table_find_entry(Table* table, Value key, TableEntry** out_entry);
sno_Bool table_set_key(
	struct sno_State* state, Table* table, Value key, Value value
);
void table_consider_increasing_capacity(sno_State* state, Table* table);
sno_Bool table_set_or_add_key(
	struct sno_State* state, Table* table, Value key, Value value
);
sno_Bool table_get_key(
	struct sno_State* state, Table* table, Value key, Value* out_value
);
sno_Bool table_has_key(Table* table, Value key);
sno_Bool table_remove_key(struct sno_State* state, Table* table, Value key);

typedef struct ForeignFunction {
	struct IString* name;
	sno_ForeignFunction* fn_ptr;
} ForeignFunction;

#endif
