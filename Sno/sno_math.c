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
	sno_assert(n >= 2 && n <= 4);
	sno_Number result = 0;
	for (int i = 0; i < n; i++) {
		result += lhs[i] * rhs[i];
	}
	return result;
}

sno_Number vec2_length(const sno_Number* v) {
	sno_assert_ptr(v);
	return sqrt(v[0] * v[0] + v[1] * v[1]);
}
sno_Number vec3_length(const sno_Number* v) {
	sno_assert_ptr(v);
	return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
sno_Number vec4_length(const sno_Number* v) {
	sno_assert_ptr(v);
	return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
}

sno_Number vecn_distance(const sno_Number* a, const sno_Number* b, int n) {
	sno_assert_ptr(a);
	sno_assert_ptr(b);
	sno_Number total = 0;
	for (int i = 0; i < n; i++) {
		sno_Number delta = b[i] - a[i];
		total += delta * delta;
	}
	return sqrt(total);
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
	//result[0] = lhs[1] * rhs[2] - lhs[2] * rhs[1];
	//result[1] = lhs[2] * rhs[0] - lhs[0] * rhs[2];
	//result[2] = lhs[0] * rhs[1] - lhs[1] * rhs[0];

	result[0] = lhs[1] * rhs[2] - rhs[1] * lhs[2];
	result[1] = lhs[2] * rhs[0] - rhs[2] * lhs[0];
	result[2] = lhs[0] * rhs[1] - rhs[0] * lhs[1];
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

void mat2_determinant(sno_Number* result, sno_Number* input) {
	sno_assert_ptr(result);
	sno_assert_ptr(input);

}

void matrix_inverse(
	sno_Number* result,
	sno_Number* input,
	int rows,
	int columns
) {

}

void quat_mul_vec3(
	sno_Number* result_vec3,
	sno_Number* quat,
	sno_Number* vec3
) {
	sno_assert_ptr(result_vec3);
	sno_assert_ptr(quat);
	sno_assert_ptr(vec3);
	sno_Number qv[3];
	qv[0] = quat[0];
	qv[1] = quat[1];
	qv[2] = quat[2];
	sno_Number qw = quat[3];

	sno_Number uv[3], uuv[3], a[3];
	vec3_cross(uv, qv, vec3);
	vec3_cross(uuv, qv, uv);
	
	vecn_mul_s(a, uv, qw, 3);
	vecn_add(a, a, uuv, 3);
	vecn_mul_s(a, a, 2, 3);
	vecn_add(result_vec3, vec3, a, 3);
	
	/* Do the math.
	vec<3, T, Q> const QuatVector(q.x, q.y, q.z);
	vec<3, T, Q> const uv(glm::cross(QuatVector, v));
	vec<3, T, Q> const uuv(glm::cross(QuatVector, uv));

	return v + ((uv * q.w) + uuv) * static_cast<T>(2);
	*/
}
