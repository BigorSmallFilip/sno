#ifndef sno_STRING_H
#define sno_STRING_H

#include "sno.h"
#include "sno_mem.h"
#include "sno_value.h"

// Non null terminated string
typedef struct String {
	char* string;
	size_t length;
} String;

// Interned string
typedef struct IString {
	gc_object_header;
	uint8_t swizzle_max : 3;
	uint8_t swizzle_repeats : 1;
	uint8_t swizzles;
	Hash hash;
	size_t length;
} IString;

#define istring_chars(istring) ((const char* const)((istring) + 1))

DECLARE_GENERIC_DYN_ARRAY(IString*, IString, istring);

// Maybe, since the string set only removes entries during GC, it doesn't
// actually need to use tombstones? It just resizes the table every GC...?
#define STRING_SET_TOMBSTONE ((uintptr_t)1)
#define STRING_SET_MIN_CAPACITY (8)
#define STRING_SET_MAX_CAPACITY ((UINT32_MAX >> 1) + 1)
#define STRING_SET_RESIZE_LOAD_PERCENT (75)

typedef struct StringInterningSet {
	IString** strings;
	uint32_t num_strings;
	uint32_t capacity_mask; // Capacity - 1 since it is mainly used like a bitmask
} StringInterningSet;

void init_string_interning_set(struct sno_State* state, uint32_t capacity);
void resize_string_interning_set(struct sno_State* state, uint32_t new_capacity);
void free_string_interning_set(struct sno_State* state);
void print_string_interning_set(const struct sno_State* state);

IString* create_istring(
	sno_State* state,
	const char* const string,
	size_t length
);
IString* get_index_istring(sno_State* state, IString* string, size_t index);
IString* set_index_istring(
	sno_State* state,
	IString* string,
	size_t index,
	char c
);
IString* istring_to_upper(sno_State* state, IString* string);
IString* istring_to_lower(sno_State* state, IString* string);

IString* istring_trim(sno_State* state, IString* string);
Array* istring_split(sno_State* state, IString* string, IString* delimiter);

IString* interpolate_istring(
	sno_State* state,
	const Value* values,
	uint8_t count
);

IString* load_istring_from_file(
	struct sno_State* state,
	const char* const path,
	size_t path_length
);

sno_Number istring_to_number(const IString* string, sno_Number base);

#endif
