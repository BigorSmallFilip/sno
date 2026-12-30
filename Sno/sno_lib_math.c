#include "sno_state.h"
#include "sno_value.h"
#include "sno_math.h"

#define MATH_FUNC(name, func)                                           \
static uint8_t lib_math_##name(sno_State* state, uint8_t argc) {	    \
	sno_assert_ptr(state);											    \
	sno_check_argc(state, argc, 1, 1);									\
	set_number(state->stack_base[0], func(sno_get_number_arg(state, 1))); \
	set_retc(1);													    \
}

static uint8_t lib_math_radians(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	set_number(state->stack_base[0], sno_get_number_arg(state, 1) / M_PI * 180.0);
	set_retc(1);
}
static uint8_t lib_math_degrees(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	set_number(state->stack_base[0], sno_get_number_arg(state, 1) * M_PI / 180.0);
	set_retc(1);
}
MATH_FUNC(sin, sin)
MATH_FUNC(cos, cos)
MATH_FUNC(tan, tan)
MATH_FUNC(sinh, sinh)
MATH_FUNC(cosh, cosh)
MATH_FUNC(tanh, tanh)
MATH_FUNC(asin, asin)
MATH_FUNC(acos, acos)
MATH_FUNC(atan, atan)
MATH_FUNC(asinh, asinh)
MATH_FUNC(acosh, acosh)
MATH_FUNC(atanh, atanh)

static uint8_t lib_math_sqrt(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	sno_Number n = sno_get_number_arg(state, 1);
	if (n < 0) {
		sno_throw_runtime_error(state, "Sqrt of a negative number %g", n);
	}
	set_number(state->stack_base[0], sqrt(n));
	set_retc(1);
}
MATH_FUNC(exp, exp)
static uint8_t lib_math_log(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	sno_Number n = sno_get_number_arg(state, 1);
	if (n < 0) {
		sno_throw_runtime_error(state, "Log of a negative number %g", n);
	}
	set_number(state->stack_base[0], log(n));
	set_retc(1);
}
static uint8_t lib_math_log2(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	sno_Number n = sno_get_number_arg(state, 1);
	if (n < 0) {
		sno_throw_runtime_error(state, "Log of a negative number %g", n);
	}
	set_number(state->stack_base[0], log2(n));
	set_retc(1);
}

MATH_FUNC(abs, fabs)
static uint8_t lib_math_sign(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	sno_Number n = sno_get_number_arg(state, 1);
	set_number(state->stack_base[0], n > 0 ? 1 : (n < 0 ? -1 : 0));
	set_retc(1);
}
MATH_FUNC(floor, floor)
MATH_FUNC(ceil, ceil)
MATH_FUNC(round, round)
static uint8_t lib_math_fract(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	sno_Number n = sno_get_number_arg(state, 1);
	set_number(state->stack_base[0], n - floor(n));
	set_retc(1);
}
//static uint8_t lib_math_modf(sno_State* state, uint8_t argc) {
//	sno_assert_ptr(state);
//	sno_check_argc(state, argc, 1);
//	sno_Number n = sno_get_number_arg(state, 1);
//	sno_Number fraction = 0;
//	sno_Number integer = modf(n, &fraction);
//	sno_reserve_slots(state, 2); // Should really be "make sure there's space for 2 things on stack"
//	set_number(state->stack_base[1], integer);
//	set_number(state->stack_base[0], fraction);
//	set_retc(2);
//}
static uint8_t lib_math_min(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	set_number(
		state->stack_base[0], 
		fmin(sno_get_number_arg(state, 1), sno_get_number_arg(state, 2))
	);
	set_retc(1);
}
static uint8_t lib_math_max(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	set_number(
		state->stack_base[0],
		fmax(sno_get_number_arg(state, 1), sno_get_number_arg(state, 2))
	);
	set_retc(1);
}
static uint8_t lib_math_clamp(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 3, 3);
	sno_Number n = sno_get_number_arg(state, 1);
	sno_Number min = sno_get_number_arg(state, 2);
	sno_Number max = sno_get_number_arg(state, 3);
	set_number(state->stack_base[0], fmin(fmax(n, min), max));
	set_retc(1);
}
static uint8_t lib_math_lerp(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 3, 3);
	sno_Number a = sno_get_number_arg(state, 1);
	sno_Number b = sno_get_number_arg(state, 2);
	sno_Number t = sno_get_number_arg(state, 3);
	set_number(state->stack_base[0], lerp(a, b, t));
	set_retc(1);
}

static uint8_t lib_math_is_inf(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	set_bool(state->stack_base[0], isinf(sno_get_number_arg(state, 1)));
	set_retc(1);
}
static uint8_t lib_math_is_nan(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	set_bool(state->stack_base[0], isnan(sno_get_number_arg(state, 1)));
	set_retc(1);
}



static uint8_t lib_math_length(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	ValueType t = state->stack_base[1].type;
	if (!(t >= VT_VEC2 && t <= VT_QUAT)) {
		sno_throw_runtime_error(
			state,
			"Cannot take the length of %s",
			get_value_type_noun_phrase(t)
		);
	}
	sno_Number* components = linalg_components(state->stack_base[1].u.linalg);
	int count = sno_min(t - VT_VEC2 + 2, 4);
	sno_Number r = 0;
	for (int i = 0; i < count; i++) {
		r += components[i] * components[i];
	}
	r = sqrt(r);
	set_number(state->stack_base[0], r);
	set_retc(1);
}

static uint8_t lib_math_distance(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	ValueType lhst = state->stack_base[1].type;
	ValueType rhst = state->stack_base[2].type;
	if (lhst != rhst) {
		sno_throw_runtime_error(
			state,
			"Cannot take the distance of two different types. (%s and %s)",
			get_value_type_name(lhst),
			get_value_type_name(rhst)
		);
	}
	if (!(lhst >= VT_VEC2 && lhst <= VT_VEC4)) {
		sno_throw_runtime_error(
			state,
			"Cannot take the distance of %s",
			get_value_type_noun_phrase(lhst)
		);
	}
	sno_Number* lhs = linalg_components(state->stack_base[1].u.linalg);
	sno_Number* rhs = linalg_components(state->stack_base[2].u.linalg);
	int count = lhst - VT_VEC2 + 2;
	sno_Number r = vecn_distance(lhs, rhs, count);
	set_number(state->stack_base[0], r);
	set_retc(1);
}

static uint8_t lib_math_dot(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	ValueType lhst = state->stack_base[1].type;
	ValueType rhst = state->stack_base[2].type;
	if (lhst != rhst) {
		sno_throw_runtime_error(
			state,
			"Cannot take the dot product of two different types (%s and %s)",
			get_value_type_name(lhst),
			get_value_type_name(rhst)
		);
	}
	if (!(lhst >= VT_VEC2 && lhst <= VT_QUAT)) {
		sno_throw_runtime_error(
			state,
			"Cannot take the dot product of %s",
			get_value_type_noun_phrase(lhst)
		);
	}
	sno_Number* lhs = linalg_components(state->stack_base[1].u.linalg);
	sno_Number* rhs = linalg_components(state->stack_base[2].u.linalg);
	int count = sno_min(lhst - VT_VEC2 + 2, 4);
	sno_Number r = dot_prod_n(lhs, rhs, count);
	set_number(state->stack_base[0], r);
	set_retc(1);
}

static uint8_t lib_math_cross(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 2, 2);
	ValueType lhst = state->stack_base[1].type;
	ValueType rhst = state->stack_base[2].type;
	if (lhst != rhst) {
		sno_throw_runtime_error(
			state,
			"Cannot take the cross product of two different types (%s and %s)",
			get_value_type_name(lhst),
			get_value_type_name(rhst)
		);
	}
	if (!value_type_is_vec(lhst)) {
		sno_throw_runtime_error(
			state,
			"Cannot take the cross product of %s",
			get_value_type_noun_phrase(lhst)
		);
	}
	sno_Number* lhs = linalg_components(state->stack_base[1].u.linalg);
	sno_Number* rhs = linalg_components(state->stack_base[2].u.linalg);
	int length = lhst - VT_VEC2 + 2;
	sno_Number r = dot_prod_n(lhs, rhs, length);
	set_number(state->stack_base[0], r);
	set_retc(1);
}



static uint8_t lib_math_inverse(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 1, 1);
	ValueType t = state->stack_base[1].type;
	if (!value_type_is_mat(t)) {
		sno_throw_runtime_error(
			state,
			"Cannot take the inverse of %s",
			get_value_type_noun_phrase(t)
		);
	}
	sno_Number* components = linalg_components(state->stack_base[1].u.linalg);
	sno_Number temp[16];
	switch (t) {
	case VT_MAT2: mat2_inverse(temp, components); break;
	case VT_MAT3: mat3_inverse(temp, components); break;
	case VT_MAT4: mat4_inverse(temp, components); break;
	default: sno_unreachable; break;
	}
	int length = t - VT_MAT2 + 2;
	memcpy(components, temp, length * length * sizeof(sno_Number));
	state->stack_base[0] = state->stack_base[1];
	set_retc(1);
}



static uint8_t lib_math_random(sno_State* state, uint8_t argc) {
	sno_assert_ptr(state);
	sno_check_argc(state, argc, 0, 2);
	sno_Number range_min = 0;
	sno_Number range_max = 1;
	if (argc == 1) {
		range_max = sno_get_number_arg(state, 1);
	} else if (argc == 2) {
		range_min = sno_get_number_arg(state, 1);
		range_max = sno_get_number_arg(state, 2);
	}
	set_number(
		state->stack_base[0],
		lerp(range_min, range_max, random_number(state))
	);
	set_retc(1);
}

const sno_Library lib_math[] = {
	sno_Fn(math, radians),
	sno_Fn(math, degrees),
	sno_Fn(math, sin),
	sno_Fn(math, cos),
	sno_Fn(math, tan),
	sno_Fn(math, sinh),
	sno_Fn(math, cosh),
	sno_Fn(math, tanh),
	sno_Fn(math, asin),
	sno_Fn(math, acos),
	sno_Fn(math, atan),
	sno_Fn(math, asinh),
	sno_Fn(math, acosh),
	sno_Fn(math, atanh),
	sno_Fn(math, sqrt),
	sno_Fn(math, exp),
	sno_Fn(math, log),
	sno_Fn(math, log2),
	sno_Fn(math, abs),
	sno_Fn(math, sign),
	sno_Fn(math, floor),
	sno_Fn(math, ceil),
	sno_Fn(math, round),
	sno_Fn(math, fract),
	//sno_Fn(math, modf),
	sno_Fn(math, min),
	sno_Fn(math, max),
	sno_Fn(math, clamp),
	sno_Fn(math, lerp),
	sno_Fn(math, is_inf),
	sno_Fn(math, is_nan),

	sno_Fn(math, length),
	sno_Fn(math, distance),
	sno_Fn(math, dot),
	sno_Fn(math, cross),
	sno_Fn(math, inverse),

	sno_Fn(math, random),
	sno_FnEnd(),
};
