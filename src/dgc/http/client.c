#include "dgc/http/client.h"
#include <curl/curl.h>
#include <curl/easy.h>
#include <stdlib.h>
#include <string.h>

typedef struct http_client {
  CURL *curl;
} http_client_t;

static size_t body_write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
  size_t total_size = size * nmemb;
  http_response_t *response = (http_response_t *)userp;

  const size_t FAILURE = 0;

  auto body = (char *)realloc(response->body, response->body_length + total_size + 1);
  if (!body) {
    return FAILURE;
  }
  response->body = body;

  memcpy(response->body + response->body_length, contents, total_size);
  response->body_length += total_size;
  response->body[response->body_length] = '\0';

  return total_size;
}

static size_t header_write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
  size_t total_size = size * nmemb;
  http_response_t *response = (http_response_t *)userp;

  const size_t FAILURE = 0;

  auto headers = (char *)realloc(response->headers, response->headers_length + total_size + 1);
  if (!headers) {
    return FAILURE;
  }
  response->headers = headers;

  memcpy(response->headers + response->headers_length, contents, total_size);
  response->headers_length += total_size;
  response->headers[response->headers_length] = '\0';

  return total_size;
}

static http_error_t map_curl_error(CURLcode code) {
  switch (code) {
    case CURLE_OK:
      return HTTP_OK;
    case CURLE_OPERATION_TIMEDOUT:
      return HTTP_ERR_TIMEOUT;
    case CURLE_OUT_OF_MEMORY:
    case CURLE_WRITE_ERROR:
      return HTTP_ERR_ALLOC;
    case CURLE_COULDNT_RESOLVE_HOST:
    case CURLE_COULDNT_CONNECT:
    case CURLE_SEND_ERROR:
    case CURLE_RECV_ERROR:
      return HTTP_ERR_NETWORK;
    default:
      return HTTP_ERR_UNKNOWN;
  }
}

static void set_common_options(http_client_t *client, const http_request_t *request, http_response_t *response) {
  curl_easy_setopt(client->curl, CURLOPT_USERAGENT, "dgc/" PROJECT_VERSION);
  curl_easy_setopt(client->curl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(client->curl, CURLOPT_URL, request->url);
  curl_easy_setopt(client->curl, CURLOPT_WRITEFUNCTION, body_write_callback);
  curl_easy_setopt(client->curl, CURLOPT_WRITEDATA, response);
  curl_easy_setopt(client->curl, CURLOPT_HEADERFUNCTION, header_write_callback);
  curl_easy_setopt(client->curl, CURLOPT_HEADERDATA, response);

  if (request->verbose) {
    curl_easy_setopt(client->curl, CURLOPT_VERBOSE, 1L);
  }
}

static uint16_t get_status_code(http_client_t *client) {
  if (!client || !client->curl) {
    return 0;
  }

  long status_code = 0;
  curl_easy_getinfo(client->curl, CURLINFO_RESPONSE_CODE, &status_code);

  return (uint16_t)status_code;
}

static http_error_t append_header(struct curl_slist **list, const char *name, const char *value) {
  if (!name || !value) {
    return HTTP_ERR_INVALID_ARG;
  }

  int len = snprintf(nullptr, 0, "%s: %s", name, value);
  if (len < 0) {
    return HTTP_ERR_INVALID_ARG;
  }

  char *line = (char *)malloc((size_t)len + 1);
  if (!line) {
    return HTTP_ERR_ALLOC;
  }

  snprintf(line, (size_t)len + 1, "%s: %s", name, value);

  struct curl_slist *updated = curl_slist_append(*list, line);
  free(line);

  if (!updated) {
    return HTTP_ERR_ALLOC;
  }

  *list = updated;
  return HTTP_OK;
}

static http_error_t build_headers(const http_request_t *request, struct curl_slist **out_headers) {
  struct curl_slist *list = nullptr;

  if (request->content_type) {
    http_error_t err = append_header(&list, "Content-Type", request->content_type);
    if (err != HTTP_OK) {
      curl_slist_free_all(list);
      return err;
    }
  }

  if (request->headers_count > 0 && !request->headers) {
    curl_slist_free_all(list);
    return HTTP_ERR_INVALID_ARG;
  }

  for (size_t i = 0; i < request->headers_count; ++i) {
    http_error_t err = append_header(&list, request->headers[i].name, request->headers[i].value);
    if (err != HTTP_OK) {
      curl_slist_free_all(list);
      return err;
    }
  }

  *out_headers = list;
  return HTTP_OK;
}

http_error_t http_client_new(http_client_t **client) {
  if (!client) {
    return HTTP_ERR_INVALID_ARG;
  }

  auto instance = (http_client_t *)malloc(sizeof(http_client_t));
  if (!instance) {
    return HTTP_ERR_ALLOC;
  }

  instance->curl = curl_easy_init();
  if (!instance->curl) {
    free(instance);
    return HTTP_ERR_INIT;
  }

  *client = instance;

  return HTTP_OK;
}

void http_client_free(http_client_t *client) {
  if (!client) {
    return;
  }

  if (!client->curl) {
    free(client);
    return;
  }

  curl_easy_cleanup(client->curl);

  client->curl = nullptr;

  free(client);
}

[[nodiscard]]
http_error_t http_client_send(http_client_t *client, const http_request_t *request, http_response_t *response) {
  if (!client || !request || !request->url || !response) {
    return HTTP_ERR_INVALID_ARG;
  }

  *response = (http_response_t){};

  curl_easy_reset(client->curl);
  set_common_options(client, request, response);

  struct curl_slist *headers = nullptr;
  http_error_t header_err = build_headers(request, &headers);
  if (header_err != HTTP_OK) {
    return header_err;
  }

  if (headers) {
    curl_easy_setopt(client->curl, CURLOPT_HTTPHEADER, headers);
  }

  auto body = request->body ? request->body : "";

  switch (request->method) {
    case HTTP_METHOD_GET:
      curl_easy_setopt(client->curl, CURLOPT_HTTPGET, 1L);
      break;
    case HTTP_METHOD_POST:
      curl_easy_setopt(client->curl, CURLOPT_POST, 1L);
      curl_easy_setopt(client->curl, CURLOPT_POSTFIELDS, body);
      break;
    case HTTP_METHOD_PUT:
      curl_easy_setopt(client->curl, CURLOPT_CUSTOMREQUEST, "PUT");
      curl_easy_setopt(client->curl, CURLOPT_POSTFIELDS, body);
      break;
    case HTTP_METHOD_PATCH:
      curl_easy_setopt(client->curl, CURLOPT_CUSTOMREQUEST, "PATCH");
      curl_easy_setopt(client->curl, CURLOPT_POSTFIELDS, body);
      break;
    case HTTP_METHOD_DELETE:
      curl_easy_setopt(client->curl, CURLOPT_CUSTOMREQUEST, "DELETE");
      break;
    case HTTP_METHOD_QUERY:
      curl_easy_setopt(client->curl, CURLOPT_CUSTOMREQUEST, "QUERY");
      curl_easy_setopt(client->curl, CURLOPT_POSTFIELDS, body);
      break;
    default:
      curl_slist_free_all(headers);
      return HTTP_ERR_METHOD_NOT_SUPPORTED;
  }

  CURLcode res = curl_easy_perform(client->curl);
  curl_slist_free_all(headers);

  if (res != CURLE_OK) {
    free(response->body);
    free(response->headers);
    *response = (http_response_t){};
    return map_curl_error(res);
  }

  response->status_code = get_status_code(client);

  return HTTP_OK;
}

void http_response_free(http_response_t *response) {
  if (!response) {
    return;
  }

  free(response->body);
  free(response->headers);
  *response = (http_response_t){};
}

[[nodiscard]]
const char *http_error_to_string(http_error_t error) {
  switch (error) {
    case HTTP_OK:
      return "[HTTP_OK] Operation completed successfully";
    case HTTP_ERR_INIT:
      return "[HTTP_ERR_INIT] Failed to initialize the HTTP client";
    case HTTP_ERR_ALLOC:
      return "[HTTP_ERR_ALLOC] Failed to allocate memory";
    case HTTP_ERR_NETWORK:
      return "[HTTP_ERR_NETWORK] Network error occurred";
    case HTTP_ERR_TIMEOUT:
      return "[HTTP_ERR_TIMEOUT] Request timed out";
    case HTTP_ERR_INVALID_ARG:
      return "[HTTP_ERR_INVALID_ARG] Invalid argument provided";
    case HTTP_ERR_METHOD_NOT_SUPPORTED:
      return "[HTTP_ERR_METHOD_NOT_SUPPORTED] HTTP method not supported";
    case HTTP_ERR_UNKNOWN:
      return "[HTTP_ERR_UNKNOWN] Unknown error occurred";
    default:
      return "[Error] Unknown error code";
  }
}