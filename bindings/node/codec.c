// SPDX-License-Identifier: MIT
#include <node_api.h>
#include <stdlib.h>
#include <xcmplib.h>

#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      napi_throw_error(env, NULL, "Invalid XPXL argument or packet");          \
      return NULL;                                                             \
    }                                                                          \
  } while (0)
static int number(napi_env env, napi_value v, unsigned *out) {
  double d;
  if (napi_get_value_double(env, v, &d) != napi_ok ||
      !(d >= 0 && d <= UINT32_MAX) || d != (unsigned)d)
    return 0;
  *out = (unsigned)d;
  return 1;
}
static int bytes(napi_env env, napi_value v, const uint8_t **ptr, size_t *len) {
  napi_typedarray_type type;
  void *data;
  if (napi_get_typedarray_info(env, v, &type, len, &data, NULL, NULL) !=
          napi_ok ||
      type != napi_uint8_array)
    return 0;
  *ptr = data;
  return 1;
}
static napi_value encode(napi_env env, napi_callback_info cb) {
  napi_value args[7], result;
  size_t argc = 7, n;
  unsigned engine;
  const uint8_t *pixels;
  xcmp_image im = {0};
  CHECK(napi_get_cb_info(env, cb, &argc, args, NULL, NULL) == napi_ok &&
        argc == 7);
  CHECK(number(env, args[0], &im.width) && number(env, args[1], &im.height) &&
        number(env, args[2], &im.channels));
  CHECK(bytes(env, args[3], &pixels, &n) &&
        bytes(env, args[4], &im.exif, &im.exif_size) &&
        bytes(env, args[5], &im.icc, &im.icc_size) &&
        number(env, args[6], &engine));
  size_t cap = xcmp_xpxl_bound(&im);
  CHECK(cap && n == (size_t)im.width * im.height * im.channels);
  uint8_t *out = malloc(cap);
  CHECK(out);
  size_t size = xcmp_xpxl_encode(&im, pixels, n, engine, out, cap);
  int ok =
      size && napi_create_buffer_copy(env, size, out, NULL, &result) == napi_ok;
  free(out);
  CHECK(ok);
  return result;
}
static napi_value decode(napi_env env, napi_callback_info cb) {
  napi_value args[2], result, value;
  size_t argc = 2, n;
  unsigned limit;
  const uint8_t *packet;
  xcmp_image im;
  CHECK(napi_get_cb_info(env, cb, &argc, args, NULL, NULL) == napi_ok &&
        argc == 2);
  CHECK(bytes(env, args[0], &packet, &n) && number(env, args[1], &limit));
  size_t size = xcmp_xpxl_info(packet, n, &im);
  CHECK(size && size <= limit);
  uint8_t *pixels;
  CHECK(napi_create_object(env, &result) == napi_ok);
  CHECK(napi_create_buffer(env, size, (void **)&pixels, &value) == napi_ok);
  CHECK(xcmp_xpxl_decode(packet, n, pixels, size));
  CHECK(napi_set_named_property(env, result, "pixels", value) == napi_ok);
  const char *keys[] = {"width", "height", "channels", "exif", "icc"};
  unsigned dims[] = {im.width, im.height, im.channels};
  for (int i = 0; i < 5; i++) {
    if (i < 3) {
      CHECK(napi_create_uint32(env, dims[i], &value) == napi_ok);
    } else {
      size_t len = i == 3 ? im.exif_size : im.icc_size;
      const uint8_t *data = i == 3 ? im.exif : im.icc;
      CHECK(napi_create_buffer_copy(env, len, len ? data : (const uint8_t *)"",
                                    NULL, &value) == napi_ok);
    }
    CHECK(napi_set_named_property(env, result, keys[i], value) == napi_ok);
  }
  return result;
}
NAPI_MODULE_INIT() {
  napi_property_descriptor methods[] = {
      {.utf8name = "encode", .method = encode},
      {.utf8name = "decode", .method = decode}};
  CHECK(napi_define_properties(env, exports, 2, methods) == napi_ok);
  return exports;
}
