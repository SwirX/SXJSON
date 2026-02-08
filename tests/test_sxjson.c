#include "../include/sxjson.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
  const char *json = "{\"msg\": \"Hello\\nWorld\", \"val\": 123}";
  SXJSON *root = sxjson_loads(json);
  assert(root != NULL);

  SXJSON *msg = sxjson_object_get(root, "msg");
  assert(strcmp(msg->data.str_val, "Hello\nWorld") == 0);

  SXJSON *val = sxjson_object_get(root, "val");
  assert(val->data.num_val == 123);

  sxjson_free(root);
  printf("Tests passed.\n");
  return 0;
}
