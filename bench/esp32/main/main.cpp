// Compares SparseXML with expat and TinyXML-2 on an ESP32 (see README.md).
#include <stdio.h>
#include <string.h>

#include <new>

#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "news.h"
#include "schema_sensor.h"
#include "sparsexml.h"

#define EMBEDDED(symbol) \
  extern const uint8_t symbol##_start[] asm("_binary_" #symbol "_start"); \
  extern const uint8_t symbol##_end[] asm("_binary_" #symbol "_end")
EMBEDDED(feed_xml);
EMBEDDED(schema_sensor_xml);
EMBEDDED(schema_sensor_none_exi);
EMBEDDED(schema_sensor_strict_exi);
#define SIZE(symbol) ((size_t)(symbol##_end - symbol##_start))

static unsigned result;  // Of the last run, to compare what the parsers saw

// The news app, or only its parser
struct Download {
  const char* data;
  size_t left;
};

static size_t read_download(void* arg, char* buf, size_t size) {
  Download* d = (Download*)arg;
  if (size > d->left) size = d->left;
  memcpy(buf, d->data, size);
  d->data += size;
  d->left -= size;
  return size;
}

static size_t feed_memory;  // Heap held by the finished list

template <bool (*parse)(ReadFunc, void*, Feed*), bool kList>
static bool news() {
  Download download = {(const char*)feed_xml_start, SIZE(feed_xml) - 1};
  size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  Feed feed;
  bool ok;
  try {
    ok = parse(read_download, &download, kList ? &feed : NULL);
  } catch (const std::bad_alloc&) {
    ok = false;
  }
  feed_memory = before - heap_caps_get_free_size(MALLOC_CAP_8BIT);
  result = 2166136261u;
  for (const Item& item : feed.items) {
    for (const std::string* s : {&item.title, &item.link, &item.description, &item.date}) {
      for (size_t i = 0; i <= s->size(); i++) result = (result ^ (uint8_t)s->c_str()[i]) * 16777619u;
    }
  }
  return ok && feed.items.empty() != kList;
}

#ifdef NEWS_ONLY
// The size without a parser: cmake -DNEWS_ONLY=no_parser
bool no_parser(ReadFunc read, void* arg, Feed* feed) {
  char buf[kReadSize];
  size_t n;
  while ((n = read(arg, buf, sizeof(buf))) > 0 && feed) news_append(&feed->channel.title, buf, n);
  return true;
}
#else
// A sensor report as XML, EXI, and EXI with a schema
static unsigned char on_event(SXMLExplorer*, char*) {
  result++;
  return SXMLExplorerContinue;
}

static bool sensor_xml() {
  SXMLExplorer* explorer = sxml_make_explorer();
  result = 0;
  sxml_register_func(explorer, on_event, on_event, on_event, on_event);
  bool ok = sxml_run_explorer(explorer, (const char*)schema_sensor_xml_start) == SXMLExplorerComplete &&
            sxml_finish(explorer) == SXMLExplorerComplete;
  sxml_destroy_explorer(explorer);
  return ok;
}

static size_t workspace_size;

static unsigned char run_exi(const uint8_t* exi, size_t size, const SXMLExiSchema* schema) {
  SXMLExplorer* explorer = sxml_make_exi_explorer();
  void* workspace = malloc(workspace_size);
  result = 0;
  sxml_register_func(explorer, on_event, on_event, on_event, on_event);
  sxml_set_exi_schema(explorer, schema);
  sxml_set_exi_options(explorer, schema ? SXML_EXI_STRICT : 0);
  sxml_set_exi_workspace(explorer, workspace, workspace_size);
  unsigned char status = sxml_run_explorer_exi(explorer, exi, size);
  free(workspace);
  sxml_destroy_explorer(explorer);
  return status;
}

static unsigned char exi_plain() {
  return run_exi(schema_sensor_none_exi_start, SIZE(schema_sensor_none_exi), NULL);
}

static unsigned char exi_schema() {
  return run_exi(schema_sensor_strict_exi_start, SIZE(schema_sensor_strict_exi), &schema_sensor);
}

template <unsigned char (*run)()>
static bool complete() { return run() == SXMLExplorerComplete; }
#endif

// Runs a job in a task of its own, to measure the stack as well
struct Job {
  const char* name;
  bool (*run)();
  TaskHandle_t done;
};

static void task(void* arg) {
  const Job& job = *(const Job*)arg;
  size_t stack = uxTaskGetStackHighWaterMark(NULL);
  bool ok = job.run();  // Also fills the flash cache
  stack -= uxTaskGetStackHighWaterMark(NULL);

  size_t before = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  heap_caps_monitor_local_minimum_free_size_start();
  ok = job.run() && ok;
  size_t peak = before - heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT);
  heap_caps_monitor_local_minimum_free_size_stop();

  double best = 1e9;  // Fastest of 5 rounds of at least 200 ms
  for (int round = 0; round < 5; round++) {
    int64_t start = esp_timer_get_time(), elapsed;
    unsigned n = 0;
    do {
      ok = job.run() && ok;
      n++;
    } while ((elapsed = esp_timer_get_time() - start) < 200000);
    if ((double)elapsed / n < best) best = (double)elapsed / n;
    vTaskDelay(1);
  }
  printf("RESULT,%s,%s,%08x,%.1f,%u,%u\n", job.name, ok ? "ok" : "FAILED", result, best, (unsigned)peak,
         (unsigned)stack);
  xTaskNotifyGive(job.done);
  vTaskDelete(NULL);
}

static void bench(const char* name, bool (*run)()) {
  Job job = {name, run, xTaskGetCurrentTaskHandle()};
  if (xTaskCreatePinnedToCore(task, "bench", 16384, &job, 5, NULL, 1) == pdPASS) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  }
  vTaskDelay(10);  // Lets the idle task free the stack
}

#ifndef NEWS_ONLY
// Uses the smallest workspace that decodes the document
static void bench_exi(const char* name, unsigned char (*run)(), bool (*job)()) {
  workspace_size = 0;
  do {
    workspace_size += 16;
  } while (workspace_size < 32768 && run() == SXMLExplorerErrorBufferOverflow);
  printf("RESULT,workspace,%u\n", (unsigned)workspace_size);
  bench(name, job);
}
#endif

extern "C" void app_main(void) {
  // Keeps an M5Paper powered on battery
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
  gpio_set_level(GPIO_NUM_2, 1);

  for (;;) {
#ifdef NEWS_ONLY  // Firmware with one parser, to compare the sizes
    bench("news", news<NEWS_ONLY, true>);
#else
    printf("RESULT,free heap,%u,feed,%u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
           (unsigned)SIZE(feed_xml) - 1);
    printf("RESULT,name,status,result,us,peak heap,stack\n");
    bench("parse SparseXML", news<news_sparsexml, false>);
    bench("parse expat", news<news_expat, false>);
    bench("parse TinyXML-2", news<news_tinyxml2, false>);
    bench("news SparseXML", news<news_sparsexml, true>);
    printf("RESULT,list,%u\n", (unsigned)feed_memory);
    bench("news expat", news<news_expat, true>);
    bench("news TinyXML-2", news<news_tinyxml2, true>);
    bench("sensor XML", sensor_xml);
    bench_exi("sensor EXI", exi_plain, complete<exi_plain>);
    bench_exi("sensor EXI schema", exi_schema, complete<exi_schema>);
    printf("RESULT,done\n");
#endif
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}
