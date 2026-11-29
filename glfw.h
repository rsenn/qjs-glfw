#ifndef QJS_GLFW_MAIN_H
#define QJS_GLFW_MAIN_H 1

// Include the Emscripten library only if targetting WebAssembly
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define GLFW_INCLUDE_ES3
#endif
// Android (Termux) has no desktop GL headers: glfw3.h includes the GLES3 ones instead
#ifdef __ANDROID__
#define GLFW_INCLUDE_ES3
#endif
// vulkan headers are optional (absent in e.g. the i686 MinGW sysroot): without them
// glfw3.h declares the few Vk* types it needs itself
#if defined(__has_include)
#if __has_include(<vulkan/vulkan.h>)
#define GLFW_INCLUDE_VULKAN
#endif
#else
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>
#ifndef VK_SUCCESS
#define VK_SUCCESS 0
#endif
#include <quickjs-compat.h>
#include <cutils.h>
#include <stdio.h>
#include <stdlib.h>

#define countof(x) (sizeof(x) / sizeof((x)[0]))

#ifndef JS_SHARED_LIBRARY
#define js_init_module js_init_module_glfw
#endif

#if defined(_WIN32) || defined(__MINGW32__)
#define VISIBLE __declspec(dllexport)
#define HIDDEN
#else
#define VISIBLE __attribute__((visibility("default")))
#define HIDDEN __attribute__((visibility("hidden")))
#endif

#ifdef _Thread_local
#define thread_local
#elif defined(__GNUC__) || defined(__INTEL_COMPILER) || defined(__SUNPRO_CC) || defined(__IBMCPP__)
#define thread_local __thread
#elif defined(_WIN32)
#define thread_local __declspec(thread)
#else
#define thread_local 
#warning No TLS implementation found.
#endif

#define JS_CGETSET_ENUMERABLE_DEF(prop_name, fgetter, fsetter) \
  { \
    .name = prop_name, .prop_flags = JS_PROP_ENUMERABLE | JS_PROP_CONFIGURABLE, .def_type = JS_DEF_CGETSET, .u = {.getset = {.get = {.getter = fgetter}, .set = {.setter = fsetter}} } \
  }

#define JS_CGETSET_ENUMERABLE_MAGIC_DEF(prop_name, fgetter, fsetter, magic_num) \
  { \
    .name = prop_name, .prop_flags = JS_PROP_ENUMERABLE | JS_PROP_CONFIGURABLE, .def_type = JS_DEF_CGETSET_MAGIC, .magic = magic_num, .u = { \
      .getset = {.get = {.getter_magic = fgetter}, .set = {.setter_magic = fsetter}} \
    } \
  }

static inline JSAtom
js_iterator_atom(JSContext* ctx) {

  JSValue global_obj = JS_GetGlobalObject(ctx);
  JSValue symbol_constructor = JS_GetPropertyStr(ctx, global_obj, "Symbol");
  JSValue symbol_iterator = JS_GetPropertyStr(ctx, symbol_constructor, "iterator");
  JSAtom atom = JS_ValueToAtom(ctx, symbol_iterator);

  JS_FreeValue(ctx, global_obj);
  JS_FreeValue(ctx, symbol_constructor);
  JS_FreeValue(ctx, symbol_iterator);
  return atom;
}

static inline JSValue
js_newptr(JSContext* ctx, void* ptr) {
  if(ptr != NULL) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%p", ptr);
    return JS_NewString(ctx, buf);
  }

  return JS_NULL;
}

static inline void*
js_getptr(JSContext* ctx, JSValueConst value) {

  if(!JS_IsNull(value)) {
    const char* str = JS_ToCString(ctx, value);
    void* ptr = 0;
    sscanf(str, "%p", &ptr);
    return ptr;
  }

  return NULL;
}

#define GLFW_THROW() glfw_throw(ctx, __func__)

extern BOOL glfw_initialized;

VISIBLE JSModuleDef* js_init_module(JSContext* ctx, const char* module_name);

JSValue glfw_throw(JSContext* ctx, const char* func);
BOOL glfw_initialize(JSContext*);
int glfw_init(JSContext*, JSModuleDef*);
int glfw_export(JSContext*, JSModuleDef*);

#endif
