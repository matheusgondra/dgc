#pragma once

#include <stdint.h>

typedef struct http_client http_client_t;

typedef enum : uint8_t {
    HTTP_OK = 0,
    HTTP_ERR_INIT,
    HTTP_ERR_ALLOC,
    HTTP_ERR_NETWORK,
    HTTP_ERR_TIMEOUT,
    HTTP_ERR_INVALID_ARG,
    HTTP_ERR_METHOD_NOT_SUPPORTED,
    HTTP_ERR_UNKNOWN
} http_error_t;

typedef enum : uint8_t {
    HTTP_METHOD_GET = 0,
    HTTP_METHOD_POST,
    HTTP_METHOD_PUT,
    HTTP_METHOD_PATCH,
    HTTP_METHOD_DELETE,
    HTTP_METHOD_QUERY
} http_method_t;

typedef struct {
  const char *name;
  const char *value;
} http_header_t;

typedef struct {
    uint16_t status_code;
    char *body;
    size_t body_length;
    char *headers;
    size_t headers_length;
} http_response_t;

typedef struct {
    http_method_t method;
    const char *url;
    const char *body;
    const char *content_type;
    const http_header_t *headers;
    size_t headers_count;
    bool verbose;
} http_request_t;

http_error_t http_client_new(http_client_t **client);
void http_client_free(http_client_t *client);

[[nodiscard]]
http_error_t http_client_send(http_client_t *client, const http_request_t *request, http_response_t *response);

void http_response_free(http_response_t *response);

[[nodiscard]]
const char *http_error_to_string(http_error_t error);