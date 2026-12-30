#ifndef sno_H
#define sno_H



#ifdef _DEBUG
#define sno_DEBUG
#endif



#ifdef _MSC_VER
#define sno_MSVC
#endif

#ifdef __EMSCRIPTEN__
#define sno_EMSCRIPTEN
#endif

#ifdef __GNUC__
#define sno_GNUC
#endif



// During development
#ifdef sno_MSVC

//#define sno_BUILD_LIB

//#define sno_WINDOWS
#define sno_USE_DEBUG_BREAK
#define sno_USE_ANSI_COLOR
//#define sno_USE_32BIT_FLOAT_NUMBERS
//#define sno_LINALG_QUAT_XYZW
//#define sno_LINALG_RIGHT_HANDED

#ifdef sno_DEBUG
#define sno_USE_ASSERT
#else
#define sno_USE_ASSUME
#endif

#endif

#ifdef sno_DEBUG
#ifdef sno_USE_DEBUG_BREAK
#define sno_DEBUG_BREAK __debugbreak()
#else
#define sno_DEBUG_BREAK exit(EXIT_FAILURE)
#endif
#else
#define sno_DEBUG_BREAK
#endif

#ifdef sno_USE_ANSI_COLOR
#define sno_ANSI_NORMAL "\x1B[0m"
#define sno_ANSI_RED "\x1B[0;91m"
#define sno_ANSI_BLUE "\x1B[0;94m"
#define sno_ANSI_GREEN "\x1B[0;92m"
#define sno_ANSI_YELLOW "\x1B[0;93m"
#define sno_ANSI_PURPLE "\x1B[0;95m"
#define sno_ANSI_CYAN "\x1B[0;96m"
#else
#define sno_ANSI_NORMAL ""
#define sno_ANSI_RED ""
#define sno_ANSI_BLUE ""
#define sno_ANSI_GREEN ""
#define sno_ANSI_YELLOW ""
#define sno_ANSI_PURPLE ""
#define sno_ANSI_CYAN ""
#endif



#ifdef sno_USE_ASSERT

#include <stdio.h>

#define sno_stringify(x) sno_stringify2(x)
#define sno_stringify2(x) #x
#define sno_location_macro " | " __FILE__ " | " __FUNCTION__ "() | Line " sno_stringify(__LINE__)

#define sno_assert(expr) if (!(expr)) { \
	fputs(sno_ANSI_RED "Assertion failed!" sno_location_macro "\n" \
	"Expression: " #expr sno_ANSI_NORMAL "\n", stderr); sno_DEBUG_BREAK; \
}
#define sno_assert_ptr(ptr) if (!(ptr)) { \
	fputs(sno_ANSI_RED "Assertion failed!" sno_location_macro "\n" \
	"Pointer \"" #ptr "\" was null" sno_ANSI_NORMAL "\n", stderr); sno_DEBUG_BREAK; \
}
#define sno_assert_msg(expr, msg) if (!(expr)) { \
	fputs(sno_ANSI_RED "Assertion failed!" sno_location_macro "\n" \
	"Expression: " #expr " | " msg sno_ANSI_NORMAL "\n", stderr); sno_DEBUG_BREAK; \
}
#define sno_unreachable { \
	fputs(sno_ANSI_RED "Unreachable code!" sno_location_macro sno_ANSI_NORMAL "\n", stderr); sno_DEBUG_BREAK; \
}
#define sno_not_implemented { \
	fputs(sno_ANSI_RED "Not implemented!" sno_location_macro sno_ANSI_NORMAL "\n", stderr); sno_DEBUG_BREAK; \
}

#else
#ifdef sno_USE_ASSUME

#define sno_assert(expr) __assume(expr)
#define sno_assert_ptr(ptr) __assume(ptr)
#define sno_assert_msg(expr, msg) __assume(expr)
#define sno_unreachable __assume(0)
#define sno_not_implemented __assume(0)

#else

#define sno_assert(expr)
#define sno_assert_ptr(ptr)
#define sno_assert_msg(expr, msg)
#define sno_unreachable
#define sno_not_implemented

#endif
#endif



#ifdef sno_MSVC
#define sno_likely(expr) (expr)
#define sno_unlikely(expr) (expr)
#define sno_inline __inline
#define sno_no_inline __declspec(noinline)
#define sno_restrict __restrict
#define sno_no_return __declspec(noreturn)
#else
#define sno_likely(expr) (expr)
#define sno_unlikely(expr) (expr)
#define sno_inline
#define sno_no_inline
#define sno_restrict
#define sno_no_return
#endif



#ifdef sno_BUILD_LIB
#ifdef sno_EMSCRIPTEN
#include <emscripten/emscripten.h>
#define sno_API extern EMSCRIPTEN_KEEPALIVE
#else
#define sno_API __declspec(dllexport)
#endif
#else
#define sno_API extern
#endif



#define __STDC_LIMIT_MACROS
#include <stdint.h>
#include <stddef.h>

#ifndef NULL
#define NULL ((void*)0)
#endif

// String buffers on the stack
#define sno_STACK_BUFFER_LENGTH 4096

#include <stdbool.h>
#ifdef sno_MSVC
typedef _Bool sno_Bool;
#else
#include <stdbool.h>
#define sno_Bool bool
#endif
#define sno_FALSE false
#define sno_TRUE true



#ifndef sno_USE_32BIT_FLOAT_NUMBERS
typedef double sno_Number;
typedef int32_t sno_NumberInt;
typedef ptrdiff_t sno_ISize;
#define sno_floor floor
#define sno_ceil ceil
#define sno_round round
#define sno_idiv(l, r) \
	((sno_Number)(((sno_NumberInt)(l)) / ((sno_NumberInt)(r))))
#define sno_mod fmod
#define sno_pow pow
#else
typedef float sno_Number;
typedef int32_t sno_NumberInt;
#define sno_floor floorf
#define sno_ceil ceilf
#define sno_round roundf
#define sno_idiv(l, r) \
	((sno_Number)(((sno_NumberInt)(l)) / ((sno_NumberInt)(r))))
#define sno_mod fmodf
#define sno_pow powf
#endif



#define sno_number_is_valid_u8(n) \
	(((uint8_t)(n)  == (n)) && ((n) >= 0) && ((n) <= UINT8_MAX))
#define sno_number_is_valid_i8(n) \
	(((int8_t)(n)   == (n)) && ((n) >= INT8_MIN) && ((n) <= INT8_MAX))
#define sno_number_is_valid_u16(n) \
	(((uint16_t)(n) == (n)) && ((n) >= 0) && ((n) <= UINT16_MAX))
#define sno_number_is_valid_i16(n) \
	(((int16_t)(n)  == (n)) && ((n) >= INT16_MIN) && ((n) <= INT16_MAX))
#define sno_number_is_valid_u32(n) \
	(((uint32_t)(n) == (n)) && ((n) >= 0) && ((n) <= UINT32_MAX))
#define sno_number_is_valid_i32(n) \
	(((int32_t)(n)  == (n)) && ((n) >= INT32_MIN) && ((n) <= INT32_MAX))
#define sno_number_is_valid_u64(n) \
	(((uint64_t)(n) == (n)) && ((n) >= 0) && ((n) <= UINT64_MAX))
#define sno_number_is_valid_i64(n) \
	(((int64_t)(n)  == (n)) && ((n) >= INT64_MIN) && ((n) <= INT64_MAX))

#define sno_is_power_of_2(n) (((n) & ((n) - 1)) == 0)

#define sno_min(a, b) ((a) < (b) ? (a) : (b))
#define sno_max(a, b) ((a) > (b) ? (a) : (b))

#define sno_string_comma_length(string) (string), (sizeof(string) - 1)



typedef struct sno_State sno_State;

#define sno_MIN_STACK 4
#define sno_MAX_STACK 65536
#define sno_MAX_RECURSION 20

sno_API sno_State* sno_create_state(void);
sno_API void sno_free_state(sno_State* state);

sno_API void sno_reserve_slots(sno_State* state, unsigned int slots);

sno_API void sno_copy(
	sno_State* state,
	unsigned int slot_from,
	unsigned int slot_to
);

sno_API void sno_set_none(sno_State* state, unsigned int slot);
sno_API void sno_set_bool(sno_State* state, unsigned int slot, sno_Bool b);
sno_API void sno_set_number(sno_State* state, unsigned int slot, sno_Number n);
sno_API void sno_set_vec2(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_vec3(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_vec4(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_quat(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_mat2(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_mat3(sno_State* state, unsigned int slot, sno_Number* n);
sno_API void sno_set_mat4(sno_State* state, unsigned int slot, sno_Number* n);

sno_API sno_Bool sno_get_bool(sno_State* state, unsigned int slot);
sno_API sno_Number sno_get_number(sno_State* state, unsigned int slot);
sno_API void sno_get_vec2(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_vec3(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_vec4(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_quat(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_mat2(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_mat3(sno_State* state, unsigned int slot, sno_Number* out);
sno_API void sno_get_mat4(sno_State* state, unsigned int slot, sno_Number* out);

sno_API void sno_set_string(
	sno_State* state,
	unsigned int slot,
	const char* const string,
	size_t length
);
sno_API size_t sno_get_string_length(sno_State* state, unsigned int slot);
sno_API size_t sno_get_string(
	sno_State* state,
	unsigned int slot,
	char* buffer,
	size_t buffer_length
);
sno_API sno_Bool sno_string_eq(
	sno_State* state,
	unsigned int slot,
	const char* const string,
	size_t length
);

sno_API sno_Bool sno_array_is_const(sno_State* state, unsigned int slot);
sno_API size_t sno_array_length(sno_State* state, unsigned int slot);
sno_API void sno_array_get(
	sno_State* state,
	unsigned int array_slot,
	unsigned int result_slot,
	size_t idx
);
sno_API void sno_array_set(
	sno_State* state,
	unsigned int array_slot,
	unsigned int item_slot,
	size_t idx
);

sno_API sno_Bool sno_table_is_const(sno_State* state, unsigned int slot);
sno_API size_t sno_table_length(sno_State* state, unsigned int slot);
sno_API sno_Bool sno_table_has(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot
);
sno_API sno_Bool sno_table_get(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot,
	unsigned int result_slot
);
sno_API sno_Bool sno_table_set(
	sno_State* state,
	unsigned int table_slot,
	unsigned int key_slot,
	unsigned int value_slot
);

sno_API void sno_check_argc(
	sno_State* state,
	uint8_t argc,
	uint8_t min_expected,
	uint8_t max_expected
);
sno_API sno_Number sno_get_number_arg(sno_State* state, uint32_t idx);

sno_API sno_no_return void sno_throw_runtime_error(
	sno_State* state,
	const char* const format,
	...
);
sno_API void sno_print_error_message(
	const sno_State* state
);
sno_API void sno_clear_error(sno_State* state);

sno_API sno_Bool sno_compile(sno_State* state);
sno_API sno_Bool sno_run_file(
	sno_State* state,
	const char* const path,
	size_t path_length
);
sno_API sno_Bool sno_run_string(
	sno_State* state, sno_Bool repl_mode,
	const char* const name, size_t name_length,
	const char* const code, size_t code_length
);

sno_API uint8_t sno_call(
	sno_State* state,
	uint8_t argc, uint8_t retc
);
sno_API sno_Bool sno_call_protected(
	sno_State* state,
	uint8_t argc, uint8_t retc, uint8_t* out_retc
);

sno_API void sno_enter_repl(sno_State* state);
//sno_API void sno_init_repl(sno_State* state);
//sno_API sno_Bool sno_repl_line(
//	sno_State* state,
//	const char* const string,
//	size_t length
//);



typedef uint8_t(sno_ForeignFunction)(sno_State*, uint8_t);

typedef struct sno_Library {
	const char* const name;
	size_t name_length;
	sno_ForeignFunction* foreign_function;
} sno_Library;

#define sno_Fn(lib_name, name) \
	{ sno_string_comma_length(#name), lib_##lib_name##_##name }
#define sno_FnEnd() { 0 }

sno_API void sno_load_library_into_global_scope(
	sno_State* state,
	const sno_Library* library
);

sno_API void sno_load_library_into_table(
	sno_State* state,
	const sno_Library* library
);

#endif
