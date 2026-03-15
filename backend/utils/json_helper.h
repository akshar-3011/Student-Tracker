#ifndef JSON_HELPER_H
#define JSON_HELPER_H

/*
 * Safe JSON field extraction helpers.
 * All functions treat the JSON as a flat key-value structure
 * and are robust against embedded quotes and whitespace.
 */

void json_get_str(const char *json, const char *field,
                  char *dest, int dest_size);

int  json_get_int(const char *json, const char *field);

int  json_get_bool(const char *json, const char *field);

/* Extract a string array  e.g.  "subjects": ["Math","Physics"] */
int  json_get_array(const char *json, const char *field,
                    char dest[][64], int max, int item_max);

/* Escape a string for safe embedding inside JSON output */
void json_escape(const char *src, char *dest, int dest_size);

#endif
