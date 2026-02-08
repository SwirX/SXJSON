#include "../include/sxjson.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
  printf("Creating some JSON...\n");

  SXJSON *root = sxjson_object();
  sxjson_object_set(root, "name", sxjson_string("SwirX"));
  sxjson_object_set(root, "age", sxjson_number(18));
  sxjson_object_set(root, "cool", sxjson_bool(true));

  SXJSON *skills = sxjson_array();
  sxjson_array_add(skills, sxjson_string("C"));
  sxjson_array_add(skills, sxjson_string("Python"));
  sxjson_object_set(root, "skills", skills);

  char *json_str = sxjson_dumps(root);
  printf("JSON: %s\n", json_str);

  sxjson_dump(root, "output.json");
  SXJSON *loaded = sxjson_load("output.json");

  if (loaded) {
    SXJSON *name = sxjson_object_get(loaded, "name");
    if (name)
      printf("Loaded Name: %s\n", name->data.str_val);
    sxjson_free(loaded);
  }

  free(json_str);
  sxjson_free(root);
  return 0;
}
