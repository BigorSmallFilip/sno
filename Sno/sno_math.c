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



void vecn_add(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs,
	int n
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	for (int i = 0; i < n; i++) {
		result[i] = lhs[i] + rhs[i];
	}
}

void vecn_mul(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs,
	int n
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	for (int i = 0; i < n; i++) {
		result[i] = lhs[i] * rhs[i];
	}
}

void vecn_add_s(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number rhs,
	int n
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	for (int i = 0; i < n; i++) {
		result[i] = lhs[i] + rhs;
	}
}

void vecn_mul_s(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number rhs,
	int n
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	for (int i = 0; i < n; i++) {
		result[i] = lhs[i] * rhs;
	}
}



sno_Number dot_prod_n(
	sno_Number* lhs,
	sno_Number* rhs,
	int n
) {
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	sno_Number result = 0;
	for (int i = 0; i < n; i++) {
		result += lhs[i] * rhs[i];
	}
	return result;
}

void vec3_cross(
	sno_Number* result,
	sno_Number* lhs,
	sno_Number* rhs
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	/* (u2.v3 - u3.v2, u3.v1 - u1.v3, u1.v2 - u2.v1) */
	result[0] = lhs[1] * rhs[2] - lhs[2] * rhs[1];
	result[1] = lhs[2] * rhs[0] - lhs[0] * rhs[2];
	result[2] = lhs[0] * rhs[1] - lhs[1] * rhs[0];
}

void matrix_mul(
	sno_Number* result,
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
	sno_Number* result_vec3,
	sno_Number* quat,
	sno_Number* vec3
) {
	sno_assert_ptr(result_vec3);
	sno_assert_ptr(quat);
	sno_assert_ptr(vec3);
	sno_Number qv[3]; memcpy(qv, quat, sizeof(sno_Number) * 3);
	sno_Number qw = quat[3];

	sno_Number a[3], b[3], c[3], qv_cross_vec3[3];
	vecn_mul_s(a, qv, dot_prod_n(qv, vec3, 3) * 2, 3);
	vecn_mul_s(b, vec3, qw * qw - dot_prod_n(qv, qv, 3), 3);
	vec3_cross(qv_cross_vec3, qv, vec3);
	vecn_mul_s(c, qv_cross_vec3, 2 * qw, 3);

	vecn_add(result_vec3, a, b, 3);
	vecn_add(result_vec3, result_vec3, c, 3);
	/* Do the math
	vprime = 2.0 * qv_dot_vec3 * qv
		+ (qw * qw - qv_dot_qv) * vec3
		+ 2.0 * qw * cross(qv, vec3); */
}
