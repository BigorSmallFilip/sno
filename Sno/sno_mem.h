#ifndef sno_MEM_H
#define sno_MEM_H

#include "sno.h"

#include <string.h>



typedef uint32_t Hash;

// Smallest power of 2 greater than or equal to n
size_t pow2_ge(size_t n);

void* state_alloc(sno_State* state, size_t size);
void* state_realloc(
	sno_State* state,
	size_t old_size,
	void* block,
	size_t new_size
);
void state_free(sno_State* state, size_t size, void* block);



#define DECLARE_GENERIC_DYN_ARRAY(type, name, snake_case) \
typedef struct name##DynArray{							  \
	type* buffer;										  \
	size_t count;										  \
	size_t capacity;									  \
} name##DynArray;										  \
														  \
void snake_case##_dyn_array_init(			              \
	name##DynArray* dyn_array							  \
);														  \
void snake_case##_dyn_array_clear(			              \
	sno_State* state,									  \
	name##DynArray* dyn_array							  \
);														  \
void snake_case##_dyn_array_push_n(			              \
	sno_State* state,									  \
	name##DynArray* dyn_array,							  \
	const type* item,									  \
	size_t num_items									  \
);														  \
void snake_case##_dyn_array_push(			              \
	sno_State* state,									  \
	name##DynArray* dyn_array,							  \
	const type* item									  \
)


#define DEFINE_GENERIC_DYN_ARRAY(type, name, snake_case)				 \
void snake_case##_dyn_array_init(										 \
	name##DynArray* dyn_array											 \
) {																		 \
	sno_assert_ptr(dyn_array);											 \
	dyn_array->buffer = NULL;											 \
	dyn_array->count = 0;												 \
	dyn_array->capacity = 0;											 \
}																		 \
																		 \
void snake_case##_dyn_array_clear(										 \
	sno_State* state,													 \
	name##DynArray* dyn_array											 \
) {																		 \
	sno_assert_ptr(state);		      									 \
	sno_assert_ptr(dyn_array);											 \
	if (!dyn_array->buffer) { return; }									 \
	state_free(															 \
		state,      													 \
		sizeof(type) * dyn_array->capacity,								 \
		dyn_array->buffer												 \
	);										 							 \
	snake_case##_dyn_array_init(dyn_array);								 \
}																		 \
																		 \
void snake_case##_dyn_array_push_n(										 \
	sno_State* state,									     		     \
	name##DynArray* dyn_array,											 \
	const type* items,													 \
	size_t num_items													 \
) {																		 \
	sno_assert_ptr(state);												 \
	sno_assert_ptr(items);												 \
	sno_assert_ptr(num_items > 0);										 \
	sno_assert_ptr(dyn_array);											 \
	if (dyn_array->buffer == NULL) {									 \
		sno_assert(dyn_array->count == 0);								 \
		sno_assert(dyn_array->capacity == 0);							 \
		dyn_array->capacity = sno_max(pow2_ge(num_items), 8);            \
		dyn_array->buffer = state_alloc(								 \
			state,                                                       \
			sizeof(type) * dyn_array->capacity							 \
		);                                        	                     \
	} else if (dyn_array->count + num_items > dyn_array->capacity) {	 \
		sno_assert(sno_is_power_of_2(dyn_array->capacity));				 \
		size_t new_capacity = pow2_ge(dyn_array->count + num_items);	 \
		dyn_array->buffer = state_realloc(								 \
			state,			     										 \
			sizeof(type) * dyn_array->capacity,							 \
			dyn_array->buffer,											 \
			sizeof(type) * new_capacity									 \
		);																 \
		dyn_array->capacity = new_capacity;								 \
	}																	 \
	memcpy(																 \
		dyn_array->buffer + dyn_array->count,							 \
		items,															 \
		sizeof(type) * num_items										 \
	);																	 \
	dyn_array->count += num_items;                                       \
}																		 \
																		 \
void snake_case##_dyn_array_push(										 \
	sno_State* state,							    					 \
	name##DynArray* dyn_array,											 \
	const type* item													 \
) {																		 \
	sno_assert_ptr(state);												 \
	sno_assert_ptr(item);												 \
	sno_assert_ptr(dyn_array);											 \
	snake_case##_dyn_array_push_n(										 \
		state,														     \
		dyn_array,														 \
		item,															 \
		1																 \
	);																	 \
}

DECLARE_GENERIC_DYN_ARRAY(uint8_t, Byte, byte);
DECLARE_GENERIC_DYN_ARRAY(sno_Number, Number, number);



enum {
	OT_STRING,
	OT_ARRAY,
	OT_TABLE,
	OT_BYTECODE,
	OT_VEC2,
	OT_VEC3,
	OT_VEC4,
	OT_QUAT,
	OT_MAT2,
	OT_MAT3,
	OT_MAT4,
};
typedef uint8_t GCObjectType;

typedef struct GCObject {
	struct GCObject* gc_next;
	uint8_t gc_mark;
	GCObjectType gc_type;
	uint8_t _padding[6];
} GCObject;
#define gc_object_header \
	struct GCObject* gc_next; uint8_t gc_mark; GCObjectType gc_type

void link_object_to_gc(sno_State* state, GCObject* object);

#endif
