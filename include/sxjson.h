#ifndef SXJSON_H
#define SXJSON_H

#include <dynamic_list.h>
#include <stdbool.h>

typedef struct SXJSON SXJSON;

typedef enum {
  SXJSON_NULL,
  SXJSON_BOOL,
  SXJSON_NUMBER,
  SXJSON_STRING,
  SXJSON_ARRAY,
  SXJSON_OBJECT
} SXJSONType;

struct SXJSON {
  SXJSONType type;
  union {
    bool bool_val;
    double num_val;
    char *str_val;
    list *list_val;
    list *obj_val;
  } data;
};

typedef struct {
  char *key;
  SXJSON *value;
} SXJSONEntry;

SXJSON *sxjson_null();
SXJSON *sxjson_bool(bool val);
SXJSON *sxjson_number(double val);
SXJSON *sxjson_string(const char *val);
SXJSON *sxjson_array();
SXJSON *sxjson_object();

void sxjson_free(SXJSON *json);

SXJSON *sxjson_loads(const char *json_str);
SXJSON *sxjson_load(const char *filepath);
char *sxjson_dumps(SXJSON *json);
void sxjson_dump(SXJSON *json, const char *filepath);

void sxjson_array_add(SXJSON *array, SXJSON *value);
SXJSON *sxjson_array_get(SXJSON *array, int index);
int sxjson_array_length(SXJSON *array);

void sxjson_object_set(SXJSON *obj, const char *key, SXJSON *value);
SXJSON *sxjson_object_get(SXJSON *obj, const char *key);

#endif
