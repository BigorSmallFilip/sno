#include "sno_mem.h"

#include "sno_state.h"
#include <stdlib.h>
#include <stdio.h>

size_t pow2_ge(size_t n) {
	n += (n == 0);
	n--;
	n |= n >> 1;
	n |= n >> 2;
	n |= n >> 4;
	n |= n >> 8;
	n |= n >> 16;
	n |= n >> 32;
	n++;
	return n;
}

void* state_alloc(sno_State* state, size_t size) {
	sno_assert_ptr(state);
	state->mem_allocated += size;
	state->num_allocations++;
	void* block = malloc(size);
	if (!block) {
		fputs("Allocation failed", stderr);
		exit(-1);
	}
	return block;
}

void* state_realloc(
	sno_State* state,
	size_t old_size,
	void* block,
	size_t new_size
) {
	sno_assert_ptr(state);
	state->mem_allocated -= old_size;
	state->mem_allocated += new_size;
	void* new_block = realloc(block, new_size);
	if (!new_block) {
		fputs(sno_ANSI_RED "Reallocation failed\n" sno_ANSI_NORMAL, stderr);
		exit(-1);
	}
	return new_block;
}

void state_free(sno_State* state, size_t size, void* block) {
	sno_assert_ptr(state);
	sno_assert_ptr(block);
	sno_assert(state->num_allocations > 0);
	sno_assert(state->mem_allocated > 0);
	state->mem_allocated -= size;
	state->num_allocations--;
	free(block);
}



DEFINE_GENERIC_DYN_ARRAY(uint8_t, Byte, byte);
DEFINE_GENERIC_DYN_ARRAY(sno_Number, Number, number);



void link_object_to_gc(sno_State* state, GCObject* object) {
	sno_assert_ptr(state);
	sno_assert_ptr(object);
	object->gc_next = state->gc_list;
	state->gc_list = object;
}
