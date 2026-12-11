// MyAstroDisplay - HTTP requests off the UI loop: one FreeRTOS task, one request at a time.
#include "http_worker.h"

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "log.h"

namespace mad {
namespace {

constexpr const char* kTag = "http_worker";
constexpr uint32_t kStackBytes = 12 * 1024;  // TLS handshakes need room.
// The idle task's own: HTTPClient busy-waits on a stalled chunked answer (Stream::timedRead, up
// to the 10 s read timeout, no yield). Above idle, IDLE0 then misses the 5 s task watchdog and the
// chip restarts; at the same priority, time slicing lets it run every other tick.
constexpr UBaseType_t kPriority = tskIDLE_PRIORITY;
constexpr BaseType_t kCore = 0;  // With the Wi-Fi stack; loop() and LVGL run on core 1.

struct Job {
    ServerUrl server;
    HttpRequest request;
    uint32_t tag = 0;
};

struct Result {
    HttpResponse response;
    uint32_t tag = 0;
};

QueueHandle_t g_jobs = nullptr;     // Job*, one at most.
QueueHandle_t g_results = nullptr;  // Result*, one at most.
bool g_in_flight = false;           // Touched by loop() only.

void run(void*) {
    for (;;) {
        Job* job = nullptr;
        if (xQueueReceive(g_jobs, &job, portMAX_DELAY) != pdTRUE || job == nullptr) {
            continue;
        }
        auto* result = new Result();
        result->tag = job->tag;
        result->response = http_send(job->server, job->request);
        delete job;
        xQueueSend(g_results, &result, portMAX_DELAY);
    }
}

}  // namespace

void http_worker_begin() {
    g_jobs = xQueueCreate(1, sizeof(Job*));
    g_results = xQueueCreate(1, sizeof(Result*));
    if (g_jobs == nullptr || g_results == nullptr ||
        xTaskCreatePinnedToCore(run, "http", kStackBytes, nullptr, kPriority, nullptr, kCore) !=
            pdPASS) {
        MAD_LOGE(kTag, "cannot start the HTTP task");
    }
}

bool http_worker_submit(const ServerUrl& server, const HttpRequest& request, uint32_t tag) {
    if (g_in_flight || g_jobs == nullptr) {
        return false;
    }
    auto* job = new Job{server, request, tag};
    if (xQueueSend(g_jobs, &job, 0) != pdTRUE) {
        delete job;
        return false;
    }
    g_in_flight = true;
    return true;
}

bool http_worker_take(HttpResponse& response, uint32_t& tag) {
    Result* result = nullptr;
    if (!g_in_flight || xQueueReceive(g_results, &result, 0) != pdTRUE || result == nullptr) {
        return false;
    }
    response = std::move(result->response);
    tag = result->tag;
    delete result;
    g_in_flight = false;
    return true;
}

}  // namespace mad
