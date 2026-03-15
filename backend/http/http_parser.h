#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#define MAX_PATH_LEN    512
#define MAX_BODY_LEN   8192   /* 8 KB body buffer */
#define MAX_QUERY_LEN   512

typedef struct {
    char method[16];               /* GET, POST, PUT, DELETE, OPTIONS */
    char path[MAX_PATH_LEN];       /* /api/students                   */
    char query[MAX_QUERY_LEN];     /* ?search=alice&year=2            */
    char body[MAX_BODY_LEN];       /* JSON request body               */
    int  content_length;
} HttpRequest;

int  parse_http_request(const char *raw, HttpRequest *req);

/* Query-string helpers */
void  query_get(const char *query, const char *key, char *dest, int dest_size);
int   query_get_int(const char *query, const char *key, int default_val);

#endif
