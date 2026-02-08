#include "../include/sxjson.h"
#include "../lib/sxfs/sxfs.h"
#include "../lib/sxlist/dynamic_list.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SXJSON *create_json(SXJSONType type) {
  SXJSON *j = malloc(sizeof(SXJSON));
  if (!j)
    return NULL;
  j->type = type;
  memset(&j->data, 0, sizeof(j->data));
  return j;
}

SXJSON *sxjson_null() { return create_json(SXJSON_NULL); }
SXJSON *sxjson_bool(bool val) {
  SXJSON *j = create_json(SXJSON_BOOL);
  if (j)
    j->data.bool_val = val;
  return j;
}
SXJSON *sxjson_number(double val) {
  SXJSON *j = create_json(SXJSON_NUMBER);
  if (j)
    j->data.num_val = val;
  return j;
}
SXJSON *sxjson_string(const char *val) {
  SXJSON *j = create_json(SXJSON_STRING);
  if (j && val)
    j->data.str_val = strdup(val);
  return j;
}
SXJSON *sxjson_array() {
  SXJSON *j = create_json(SXJSON_ARRAY);
  if (j)
    j->data.list_val = list_new();
  return j;
}
SXJSON *sxjson_object() {
  SXJSON *j = create_json(SXJSON_OBJECT);
  if (j)
    j->data.obj_val = list_new();
  return j;
}

void sxjson_free(SXJSON *json);

static void free_entry(void *ptr) {
  SXJSONEntry *entry = (SXJSONEntry *)ptr;
  if (entry) {
    if (entry->key)
      free(entry->key);
    if (entry->value)
      sxjson_free(entry->value);
    free(entry);
  }
}

static void free_item_wrapper(void *ptr) { sxjson_free((SXJSON *)ptr); }

void sxjson_free(SXJSON *json) {
  if (!json)
    return;
  switch (json->type) {
  case SXJSON_STRING:
    if (json->data.str_val)
      free(json->data.str_val);
    break;
  case SXJSON_ARRAY:
    if (json->data.list_val)
      list_free_deep(json->data.list_val, free_item_wrapper);
    break;
  case SXJSON_OBJECT:
    if (json->data.obj_val)
      list_free_deep(json->data.obj_val, free_entry);
    break;
  default:
    break;
  }
  free(json);
}

void sxjson_array_add(SXJSON *array, SXJSON *value) {
  if (array && array->type == SXJSON_ARRAY && array->data.list_val)
    list_add(array->data.list_val, value);
}

SXJSON *sxjson_array_get(SXJSON *array, int index) {
  if (array && array->type == SXJSON_ARRAY && array->data.list_val)
    return (SXJSON *)list_get(array->data.list_val, index);
  return NULL;
}

int sxjson_array_length(SXJSON *array) {
  if (array && array->type == SXJSON_ARRAY && array->data.list_val)
    return list_length(array->data.list_val);
  return 0;
}

void sxjson_object_set(SXJSON *obj, const char *key, SXJSON *value) {
  if (!obj || obj->type != SXJSON_OBJECT || !obj->data.obj_val || !key)
    return;
  list *l = obj->data.obj_val;
  size_t len = list_length(l);
  for (size_t i = 0; i < len; i++) {
    SXJSONEntry *entry = (SXJSONEntry *)list_get(l, i);
    if (entry && strcmp(entry->key, key) == 0) {
      sxjson_free(entry->value);
      entry->value = value;
      return;
    }
  }
  SXJSONEntry *new_entry = malloc(sizeof(SXJSONEntry));
  if (new_entry) {
    new_entry->key = strdup(key);
    new_entry->value = value;
    list_add(l, new_entry);
  }
}

SXJSON *sxjson_object_get(SXJSON *obj, const char *key) {
  if (!obj || obj->type != SXJSON_OBJECT || !obj->data.obj_val || !key)
    return NULL;
  list *l = obj->data.obj_val;
  size_t len = list_length(l);
  for (size_t i = 0; i < len; i++) {
    SXJSONEntry *entry = (SXJSONEntry *)list_get(l, i);
    if (entry && entry->key && strcmp(entry->key, key) == 0)
      return entry->value;
  }
  return NULL;
}

typedef struct {
  char *buffer;
  size_t length;
  size_t capacity;
} StringBuilder;

static void sb_init(StringBuilder *sb) {
  sb->capacity = 256;
  sb->buffer = malloc(sb->capacity);
  sb->length = 0;
  if (sb->buffer)
    sb->buffer[0] = '\0';
}

static void sb_append(StringBuilder *sb, const char *str) {
  if (!sb->buffer || !str)
    return;
  size_t len = strlen(str);
  while (sb->length + len + 1 >= sb->capacity) {
    sb->capacity *= 2;
    sb->buffer = realloc(sb->buffer, sb->capacity);
  }
  strcpy(sb->buffer + sb->length, str);
  sb->length += len;
}

static void sb_escape_string(StringBuilder *sb, const char *str) {
  sb_append(sb, "\"");
  while (*str) {
    if (*str == '\"')
      sb_append(sb, "\\\"");
    else if (*str == '\\')
      sb_append(sb, "\\\\");
    else if (*str == '\n')
      sb_append(sb, "\\n");
    else if (*str == '\t')
      sb_append(sb, "\\t");
    else {
      char temp[2] = {*str, '\0'};
      sb_append(sb, temp);
    }
    str++;
  }
  sb_append(sb, "\"");
}

static void serialize_recursive(StringBuilder *sb, SXJSON *json) {
  if (!json) {
    sb_append(sb, "null");
    return;
  }
  switch (json->type) {
  case SXJSON_NULL:
    sb_append(sb, "null");
    break;
  case SXJSON_BOOL:
    sb_append(sb, json->data.bool_val ? "true" : "false");
    break;
  case SXJSON_NUMBER: {
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", json->data.num_val);
    sb_append(sb, buf);
    break;
  }
  case SXJSON_STRING:
    sb_escape_string(sb, json->data.str_val);
    break;
  case SXJSON_ARRAY: {
    sb_append(sb, "[");
    list *l = json->data.list_val;
    size_t len = list_length(l);
    for (size_t i = 0; i < len; i++) {
      serialize_recursive(sb, (SXJSON *)list_get(l, i));
      if (i < len - 1)
        sb_append(sb, ",");
    }
    sb_append(sb, "]");
    break;
  }
  case SXJSON_OBJECT: {
    sb_append(sb, "{");
    list *l = json->data.obj_val;
    size_t len = list_length(l);
    for (size_t i = 0; i < len; i++) {
      SXJSONEntry *entry = (SXJSONEntry *)list_get(l, i);
      sb_escape_string(sb, entry->key);
      sb_append(sb, ":");
      serialize_recursive(sb, entry->value);
      if (i < len - 1)
        sb_append(sb, ",");
    }
    sb_append(sb, "}");
    break;
  }
  }
}

char *sxjson_dumps(SXJSON *json) {
  StringBuilder sb;
  sb_init(&sb);
  serialize_recursive(&sb, json);
  return sb.buffer;
}

void sxjson_dump(SXJSON *json, const char *filepath) {
  char *str = sxjson_dumps(json);
  if (str) {
    sxfs_write_text(filepath, str);
    free(str);
  }
}

typedef struct {
  const char *ptr;
} ParseState;

static void skip_whitespace(ParseState *s) {
  while (*s->ptr && isspace((unsigned char)*s->ptr))
    s->ptr++;
}

static SXJSON *parse_value(ParseState *s);

static SXJSON *parse_string(ParseState *s) {
  s->ptr++;
  size_t capacity = 256;
  char *buf = malloc(capacity);
  size_t len = 0;
  while (*s->ptr) {
    if (*s->ptr == '\"')
      break;
    char c = *s->ptr;
    if (c == '\\') {
      s->ptr++;
      char esc = *s->ptr;
      if (esc == 'n')
        c = '\n';
      else if (esc == 't')
        c = '\t';
      else if (esc == '\"')
        c = '\"';
      else if (esc == '\\')
        c = '\\';
      else if (esc == 'r')
        c = '\r';
      else if (esc == 'b')
        c = '\b';
      else if (esc == 'f')
        c = '\f';
    }
    if (len + 1 >= capacity) {
      capacity *= 2;
      buf = realloc(buf, capacity);
    }
    buf[len++] = c;
    s->ptr++;
  }
  buf[len] = '\0';
  if (*s->ptr == '\"')
    s->ptr++;
  SXJSON *j = sxjson_string(buf);
  free(buf);
  return j;
}

static SXJSON *parse_number(ParseState *s) {
  char *end;
  double val = strtod(s->ptr, &end);
  s->ptr = end;
  return sxjson_number(val);
}

static SXJSON *parse_bool(ParseState *s) {
  if (strncmp(s->ptr, "true", 4) == 0) {
    s->ptr += 4;
    return sxjson_bool(true);
  }
  if (strncmp(s->ptr, "false", 5) == 0) {
    s->ptr += 5;
    return sxjson_bool(false);
  }
  return sxjson_null();
}

static SXJSON *parse_null(ParseState *s) {
  if (strncmp(s->ptr, "null", 4) == 0) {
    s->ptr += 4;
    return sxjson_null();
  }
  return sxjson_null();
}

static SXJSON *parse_array(ParseState *s) {
  s->ptr++;
  SXJSON *arr = sxjson_array();
  skip_whitespace(s);
  if (*s->ptr == ']') {
    s->ptr++;
    return arr;
  }
  while (*s->ptr) {
    sxjson_array_add(arr, parse_value(s));
    skip_whitespace(s);
    if (*s->ptr == ']') {
      s->ptr++;
      break;
    }
    if (*s->ptr == ',') {
      s->ptr++;
      skip_whitespace(s);
    }
  }
  return arr;
}

static SXJSON *parse_object(ParseState *s) {
  s->ptr++;
  SXJSON *obj = sxjson_object();
  skip_whitespace(s);
  if (*s->ptr == '}') {
    s->ptr++;
    return obj;
  }
  while (*s->ptr) {
    if (*s->ptr != '\"')
      break;
    SXJSON *key_part = parse_string(s);
    char *key = strdup(key_part->data.str_val);
    sxjson_free(key_part);
    skip_whitespace(s);
    if (*s->ptr == ':')
      s->ptr++;
    skip_whitespace(s);
    sxjson_object_set(obj, key, parse_value(s));
    free(key);
    skip_whitespace(s);
    if (*s->ptr == '}') {
      s->ptr++;
      break;
    }
    if (*s->ptr == ',') {
      s->ptr++;
      skip_whitespace(s);
    }
  }
  return obj;
}

static SXJSON *parse_value(ParseState *s) {
  skip_whitespace(s);
  if (*s->ptr == '\"')
    return parse_string(s);
  if (*s->ptr == '[')
    return parse_array(s);
  if (*s->ptr == '{')
    return parse_object(s);
  if (*s->ptr == 't' || *s->ptr == 'f')
    return parse_bool(s);
  if (*s->ptr == 'n')
    return parse_null(s);
  if (*s->ptr == '-' || isdigit(*s->ptr))
    return parse_number(s);
  return sxjson_null();
}

SXJSON *sxjson_loads(const char *json_str) {
  if (!json_str)
    return NULL;
  ParseState s = {.ptr = json_str};
  return parse_value(&s);
}

SXJSON *sxjson_load(const char *filepath) {
  char *content = sxfs_read_text(filepath);
  if (!content)
    return NULL;
  SXJSON *j = sxjson_loads(content);
  free(content);
  return j;
}
