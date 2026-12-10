// MyAstroDisplay - HTTP requests off the UI loop.
//
// A request can take up to the HTTP timeout (10 s) when the server does not answer; sent from
// loop(), it would freeze the screen, the touch and the buttons for that long. The worker task
// sends one request at a time and hands the answer back to loop().
#pragma once

#include <cstdint>

#include "http.h"
#include "server_url.h"

namespace mad {

// Starts the worker task. Call once, from setup().
void http_worker_begin();

// Queues a request; false when one is already in flight. tag comes back with the answer.
bool http_worker_submit(const ServerUrl& server, const HttpRequest& request, uint32_t tag);

// The answer of the request in flight, once it is there.
bool http_worker_take(HttpResponse& response, uint32_t& tag);

}  // namespace mad
