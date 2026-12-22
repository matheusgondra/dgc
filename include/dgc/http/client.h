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
    HTTP_ERR_UNKNOWN
} http_error_t;

typedef struct {
    uint16_t status_code;
    char *body;
    size_t body_length;
    char *headers;
    size_t headers_length;
} http_response_t;

http_error_t http_client_new(http_client_t **client);
void http_client_free(http_client_t *client);

[[nodiscard]]
http_error_t http_client_get(http_client_t *client, const char *url, http_response_t *response);

[[nodiscard]]
http_error_t http_client_post(http_client_t *client, const char *url, const char *body, http_response_t *response);

void http_response_free(http_response_t *response);