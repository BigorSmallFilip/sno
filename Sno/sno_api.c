#include "sno.h"
#include "sno_state.h"



sno_API void sno_copy(sno_State* state,
	unsigned int slot_from,
	unsigned int slot_to
) {
	sno_assert_ptr(state);
	assert_valid_slot(slot_from);
	assert_valid_slot(slot_to);
	sno_assert_msg(slot_from != slot_to, "Redundant copy");
	state->stack_base[slot_to] = state->stack_base[slot_from];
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