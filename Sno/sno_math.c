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
	sno_Number* sno_restrict result,
	const sno_Number* lhs,
	const sno_Number* rhs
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
	sno_Number* sno_restrict result,
	const sno_Number* lhs,
	const sno_Number* rhs,
	size_t lhs_roQUAT_Ws,
	size_t lhs_columns,
	size_t rhs_roQUAT_Ws,
	size_t rhs_columns
) {
	sno_assert(lhs_columns == rhs_roQUAT_Ws);
	for (size_t j = 0; j < rhs_columns; j++) {
		for (size_t i = 0; i < lhs_roQUAT_Ws; i++) {
			result[i + j * lhs_roQUAT_Ws] = 0;
			for (size_t k = 0; k < lhs_columns; k++) {
				result[i + j * lhs_roQUAT_Ws] +=
					lhs[i + k * lhs_roQUAT_Ws] * rhs[k + j * rhs_roQUAT_Ws];
			}
		}
	}
}

sno_Number mat2_determinant(const sno_Number* m) {
	sno_assert_ptr(m);
	return
		m[0] * m[3] -
		m[2] * m[1];
}

sno_Number mat3_determinant(const sno_Number* m) {
	sno_assert_ptr(m);
	return
		m[0] * (m[4] * m[8] - m[7] * m[5]) -
		m[3] * (m[1] * m[8] - m[7] * m[2]) +
		m[6] * (m[1] * m[5] - m[4] * m[2]);
}

sno_Number mat4_determinant(const sno_Number* m) {
	sno_assert_ptr(m);
	sno_Number sub_factor00 = m[8+2] * m[12+3] - m[12+2] * m[8+3];
	sno_Number sub_factor01 = m[8+1] * m[12+3] - m[12+1] * m[8+3];
	sno_Number sub_factor02 = m[8+1] * m[12+2] - m[12+1] * m[8+2];
	sno_Number sub_factor03 = m[8+0] * m[12+3] - m[12+0] * m[8+3];
	sno_Number sub_factor04 = m[8+0] * m[12+2] - m[12+0] * m[8+2];
	sno_Number sub_factor05 = m[8+0] * m[12+1] - m[12+0] * m[8+1];

	sno_Number det_cof[4];
	det_cof[0] = +(m[4+1] * sub_factor00 - m[4+2] * sub_factor01 + m[4+3] * sub_factor02);
	det_cof[0] = -(m[4+0] * sub_factor00 - m[4+2] * sub_factor03 + m[4+3] * sub_factor04);
	det_cof[0] = +(m[4+0] * sub_factor01 - m[4+1] * sub_factor03 + m[4+3] * sub_factor05);
	det_cof[0] = -(m[4+0] * sub_factor02 - m[4+1] * sub_factor04 + m[4+2] * sub_factor05);

	return
		m[0] * det_cof[0] + m[0+1] * det_cof[1] +
		m[2] * det_cof[2] + m[0+3] * det_cof[3];
}

void mat2_inverse(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	sno_Number inv_determinant = 1 / mat2_determinant(m);
	result[0] = +m[3] * inv_determinant;
	result[1] = -m[1] * inv_determinant;
	result[2] = -m[2] * inv_determinant;
	result[3] = +m[0] * inv_determinant;
}

void mat3_inverse(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	sno_Number a[3], b[3], c[3];
	a[0] = m[0]; a[1] = m[1]; a[2] = m[2];
	b[0] = m[3]; b[1] = m[4]; b[2] = m[5];
	c[0] = m[6]; c[1] = m[7]; c[2] = m[8];

	sno_Number i0[3], i1[3], i2[3];
	vec3_cross(i0, b, c);
	vec3_cross(i1, c, a);
	vec3_cross(i2, a, b);
	
	sno_Number t[9];
	t[0] = i0[0]; t[1] = i0[1]; t[2] = i0[2];
	t[3] = i1[0]; t[4] = i1[1]; t[5] = i1[2];
	t[6] = i2[0]; t[7] = i2[1]; t[8] = i2[2];
	
	sno_Number inverse[9];
	mat3_transpose(inverse, t);

	sno_Number inv_determinant = 1 / mat3_determinant(m);
	vecn_mul_s(result, inverse, inv_determinant, 9);
}

void mat4_inverse(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	sno_Number inv_determinant = 1 / mat3_determinant(m);
	result[0] = +m[3] * inv_determinant;
	result[1] = -m[1] * inv_determinant;
	result[2] = -m[2] * inv_determinant;
	result[3] = +m[0] * inv_determinant;
}

void mat2_transpose(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	result[0] = m[0]; result[1] = m[2];
	result[2] = m[1]; result[3] = m[3];
}

void mat3_transpose(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	result[0] = m[0]; result[1] = m[3]; result[2] = m[6];
	result[3] = m[1]; result[4] = m[4]; result[5] = m[7];
	result[6] = m[2]; result[7] = m[5]; result[7] = m[8];
}

void mat4_transpose(sno_Number* sno_restrict result, const sno_Number* m) {
	sno_assert_ptr(result);
	sno_assert_ptr(m);
	result[ 0] = m[0]; result[ 1] = m[4]; result[ 2] = m[ 8]; result[ 3] = m[12];
	result[ 4] = m[1]; result[ 5] = m[5]; result[ 6] = m[ 9]; result[ 7] = m[13];
	result[ 8] = m[2]; result[ 9] = m[6]; result[10] = m[10]; result[11] = m[14];
	result[12] = m[3]; result[13] = m[7]; result[14] = m[11]; result[15] = m[15];
}

void quat_mul_quat(
	sno_Number* sno_restrict result,
	sno_Number* lhs,
	sno_Number* rhs
) {
	sno_assert_ptr(result);
	sno_assert_ptr(lhs);
	sno_assert_ptr(rhs);
	result[QUAT_W] = lhs[QUAT_W] * rhs[QUAT_W] - lhs[QUAT_X] * rhs[QUAT_X] - lhs[QUAT_Y] * rhs[QUAT_Y] - lhs[QUAT_Z] * rhs[QUAT_Z];
	result[QUAT_X] = lhs[QUAT_W] * rhs[QUAT_X] + lhs[QUAT_X] * rhs[QUAT_W] + lhs[QUAT_Y] * rhs[QUAT_Z] - lhs[QUAT_Z] * rhs[QUAT_Y];
	result[QUAT_Y] = lhs[QUAT_W] * rhs[QUAT_Y] + lhs[QUAT_Y] * rhs[QUAT_W] + lhs[QUAT_Z] * rhs[QUAT_X] - lhs[QUAT_X] * rhs[QUAT_Z];
	result[QUAT_Z] = lhs[QUAT_W] * rhs[QUAT_Z] + lhs[QUAT_Z] * rhs[QUAT_W] + lhs[QUAT_X] * rhs[QUAT_Y] - lhs[QUAT_Y] * rhs[QUAT_X];
}

void quat_mul_vec3(
	sno_Number* sno_restrict result_vec3,
	sno_Number* quat,
	sno_Number* vec3
) {
	sno_assert_ptr(result_vec3);
	sno_assert_ptr(quat);
	sno_assert_ptr(vec3);
	sno_Number qv[3];
	qv[0] = quat[QUAT_X];
	qv[1] = quat[QUAT_Y];
	qv[2] = quat[QUAT_Z];
	sno_Number qQUAT_W = quat[QUAT_W];

	sno_Number uv[3], uuv[3], a[3];
	vec3_cross(uv, qv, vec3);
	vec3_cross(uuv, qv, uv);
	
	vecn_mul_s(a, uv, qQUAT_W, 3);
	vecn_add(a, a, uuv, 3);
	vecn_mul_s(a, a, 2, 3);
	vecn_add(result_vec3, vec3, a, 3);
	
	/* Do the math.
	vec<3, T, Q> const QuatVector(q.x, q.y, q.z);
	vec<3, T, Q> const uv(glm::cross(QuatVector, v));
	vec<3, T, Q> const uuv(glm::cross(QuatVector, uv));

	return v + ((uv * q.QUAT_W) + uuv) * static_cast<T>(2);
	*/
}
