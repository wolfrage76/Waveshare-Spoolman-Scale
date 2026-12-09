#pragma once

#include <WebServer.h>

// A route whose handler lives in PSRAM. WebServer::on() builds that handler
// with new, and a block under 4 kB stays in internal RAM: the 133 of them
// are what put the 7 inch board under the Bluetooth floor (09.12.2026).
// The path is copied into the same block. The callable is stored inside it
// too, so it can capture one pointer and no more: every route already does.
// A route that could not be stored is logged and left unregistered.

void webRouteAdd(WebServer& srv, const char* path, HTTPMethod method,
                 WebServer::THandlerFunction fn,
                 WebServer::THandlerFunction upload);

template <typename Fn>
void webRoute(WebServer& srv, const char* path, HTTPMethod method, Fn fn) {
  static_assert(sizeof(Fn) <= sizeof(void*),
                "a route handler is stored in its PSRAM block and can capture one pointer");
  webRouteAdd(srv, path, method, fn, WebServer::THandlerFunction());
}

template <typename Fn, typename Upload>
void webRoute(WebServer& srv, const char* path, HTTPMethod method,
              Fn fn, Upload upload) {
  static_assert(sizeof(Fn) <= sizeof(void*),
                "a route handler is stored in its PSRAM block and can capture one pointer");
  static_assert(sizeof(Upload) <= sizeof(void*),
                "a route upload handler is stored in its PSRAM block and can capture one pointer");
  webRouteAdd(srv, path, method, fn, upload);
}
