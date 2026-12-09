#include "web/web_route.h"

#include <new>
#include <string.h>
#include <utility>
#include <esp_heap_caps.h>

#include "hardware/sd_logger.h"

// The handler and the path it matches, in one PSRAM block. WebServer deletes
// handlers through the base pointer when the server itself is destroyed, so
// operator delete returns that block to the heap it came from.

class PsramRoute : public RequestHandler {
 public:
  PsramRoute(WebServer::THandlerFunction fn, WebServer::THandlerFunction upload,
             const char* path, HTTPMethod method)
      : fn_(std::move(fn)), upload_(std::move(upload)), path_(path), method_(method) {}

  static void operator delete(void* p) { heap_caps_free(p); }
  static void operator delete(void* p, size_t) { heap_caps_free(p); }

  bool canHandle(HTTPMethod method, const String& uri) override {
    return matches(method, uri);
  }
  bool canHandle(WebServer&, HTTPMethod method, const String& uri) override {
    return matches(method, uri);
  }
  bool canUpload(WebServer&, const String& uri) override {
    return (bool)upload_ && matches(HTTP_POST, uri);
  }
  bool canRaw(WebServer&, const String& uri) override {
    return (bool)upload_ && method_ != HTTP_GET && matches(method_, uri);
  }
  bool handle(WebServer&, HTTPMethod method, const String& uri) override {
    if (!matches(method, uri)) return false;
    fn_();
    return true;
  }
  void upload(WebServer&, const String& uri, HTTPUpload&) override {
    if ((bool)upload_ && matches(HTTP_POST, uri)) upload_();
  }
  void raw(WebServer&, const String& uri, HTTPRaw&) override {
    if ((bool)upload_ && method_ != HTTP_GET && matches(method_, uri)) upload_();
  }

 private:
  bool matches(HTTPMethod method, const String& uri) const {
    if (method_ != HTTP_ANY && method_ != method) return false;
    return uri == path_;
  }

  WebServer::THandlerFunction fn_;
  WebServer::THandlerFunction upload_;
  const char* path_;
  HTTPMethod method_;
};

void webRouteAdd(WebServer& srv, const char* path, HTTPMethod method,
                 WebServer::THandlerFunction fn,
                 WebServer::THandlerFunction upload) {
  if (!path || !path[0]) {
    logSD("Web: route with no path, not registered");
    return;
  }
  const size_t path_bytes = strlen(path) + 1;
  uint8_t* mem = (uint8_t*)heap_caps_malloc(sizeof(PsramRoute) + path_bytes,
                                            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!mem) {
    logSDf("Web: no PSRAM for route %s, it is not registered", path);
    return;
  }
  char* stored = (char*)mem + sizeof(PsramRoute);
  memcpy(stored, path, path_bytes);
  srv.addHandler(new (mem) PsramRoute(std::move(fn), std::move(upload), stored, method));
}
