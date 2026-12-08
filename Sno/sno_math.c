#include "sno_math.h"

#include "sno_state.h"

sno_Number lerp(sno_Number a, sno_Number b, sno_Number t) {
	return a + (b - a) * t;
} 

uint32_t random_u32(sno_State* state) {
	sno_assert_ptr(state);
	uint64_t oldseed = state->random_seed;
	state->random_seed = oldseed * 0x5851F42D4C957F2Dull + 0xDA3E39CB94B95BDBull;
	uint32_t xorshifted = (uint32_t)(((oldseed >> 18) ^ oldseed) >> 27);
	uint32_t rot = (uint32_t)(oldseed >> 59);
	return (xorshifted >> rot) | (xorshifted << ((~rot + 1) & 31));
}

sno_Number random_number(sno_State* state) {
	sno_assert_ptr(state);
	uint32_t i = random_u32(state);
	sno_Number n = (sno_Number)i / (sno_Number)UINT32_MAX;
	return n;
}

void dot_prod_n(
	sno_Number* sno_restrict result,
	sno_Number* lhs,
	sno_Number* rhs,
	int n
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	for (size_t i = 0; i < n; i++) {
		result[i] = lhs[i] * rhs[i];
	}
}

void matrix_mul(
	sno_Number* sno_restrict result,
	sno_Number* lhs,
	sno_Number* rhs,
	size_t lhs_rows,
	size_t lhs_columns,
	size_t rhs_rows,
	size_t rhs_columns
) {
	sno_assert(lhs_columns == rhs_rows);
	for (size_t j = 0; j < rhs_columns; j++) {
		for (size_t i = 0; i < lhs_rows; i++) {
			result[i + j * lhs_rows] = 0;
			for (size_t k = 0; k < lhs_columns; k++) {
				result[i + j * lhs_rows] +=
					lhs[i + k * lhs_rows] * rhs[k + j * rhs_rows];
			}
		}
	}
}

void quat_mul_vec3(
	sno_Number* sno_restrict result_vec3,
	sno_Number* quat,
	sno_Number* vec3
) {
	sno_assert_ptr(result_vec3);
	sno_assert_ptr(quat);
	sno_assert_ptr(vec3);
	sno_Number qv[3] = { quat[0], quat[1], quat[2] };
	sno_Number qw = quat[3];
	
	sno_Number 
	// Do the math
	vprime = 2.0f * dot(qv, v) * qv
		+ (s * s - dot(qv, qv)) * v
		+ 2.0f * s * cross(qv, v);
}
