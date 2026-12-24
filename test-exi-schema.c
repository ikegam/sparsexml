#include <CUnit/CUnit.h>
#include <CUnit/Basic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sparsexml.h"
#include "test-log.h"
#include "test-data/schema_sensor.h"
#include "test-data/schema_types.h"

/*
 * Schema-informed EXI tests
 *
 * test-data/Makefile encodes schema-<name>.xml with EXIficient and generates
 * schema_<name>.c from schema-<name>.xsd. Decoding must give the same events
 * as parsing the XML, whose values are written the way the decoder prints
 * them (floats as "215E-1", attributes sorted by name).
 */

static TestLog xml_log, exi_log;

static const struct {
  const char* name;
  unsigned char options;
} variants[] = {
  {"strict", SXML_EXI_STRICT},
  {"loose", 0},
  {"strict-aligned", SXML_EXI_STRICT | SXML_EXI_BYTE_ALIGNED},
  {"loose-aligned", SXML_EXI_BYTE_ALIGNED}
};
#define VARIANTS (sizeof(variants) / sizeof(variants[0]))

static unsigned char* read_exi(const char* name, const char* variant, unsigned int* size) {
  char filename[128];
  unsigned char* exi;
  snprintf(filename, sizeof(filename), "test-data/schema-%s-%s.exi", name, variant);
  exi = (unsigned char*)test_read_file(filename, size);
  CU_ASSERT_PTR_NOT_NULL_FATAL(exi);
  return exi;
}

static void check_schema(const char* name, const SXMLExiSchema* schema) {
  char filename[128];
  char* xml;
  SXMLExplorer* explorer = sxml_make_explorer();
  unsigned int v, i, size;

  snprintf(filename, sizeof(filename), "test-data/schema-%s.xml", name);
  xml = test_read_file(filename, NULL);
  CU_ASSERT_PTR_NOT_NULL_FATAL(xml);
  sxml_enable_entity_processing(explorer, 1);
  test_log_attach(explorer, &xml_log, TEST_LOG_CANONICAL);
  CU_ASSERT_EQUAL(sxml_run_explorer(explorer, xml), SXMLExplorerComplete);
  CU_ASSERT(xml_log.count > 0 && xml_log.count < TEST_LOG_EVENTS);
  sxml_destroy_explorer(explorer);
  free(xml);

  for (v = 0; v < VARIANTS; v++) {
    unsigned char* exi = read_exi(name, variants[v].name, &size);
    explorer = sxml_make_exi_explorer();
    test_log_attach(explorer, &exi_log, TEST_LOG_CANONICAL);
    sxml_set_exi_schema(explorer, schema);
    sxml_set_exi_options(explorer, variants[v].options);
    CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, exi, size), SXMLExplorerComplete);
    CU_ASSERT_EQUAL(sxml_get_consumed(explorer), size);
    CU_ASSERT_EQUAL(exi_log.count, xml_log.count);
    for (i = 0; i < xml_log.count && i < exi_log.count; i++) {
      if (strcmp(xml_log.events[i], exi_log.events[i]) != 0) {
        printf("\n  %s, event %u differs: XML '%s' EXI '%s'\n", variants[v].name, i,
               xml_log.events[i], exi_log.events[i]);
        CU_FAIL("EXI events differ from XML events");
        break;
      }
    }
    sxml_destroy_explorer(explorer);
    free(exi);
  }
}

void test_schema_sensor(void) {
  check_schema("sensor", &schema_sensor);
  CU_ASSERT(test_log_find(&exi_log, "V[celsius]") >= 0);
  CU_ASSERT(test_log_find(&exi_log, "C[2026-12-25T09:30:15.05+09:00]") >= 0);
}

void test_schema_types(void) {
  check_schema("types", &schema_types);
  CU_ASSERT(test_log_find(&exi_log, "C[18446744073709551615]") >= 0);
  CU_ASSERT(test_log_find(&exi_log, "C[-INF]") >= 0);
}

// Every truncated stream must be reported, never read past the end
void test_schema_truncated(void) {
  unsigned int v, len, size;

  for (v = 0; v < VARIANTS; v++) {
    unsigned char* exi = read_exi("types", variants[v].name, &size);
    SXMLExplorer* explorer = sxml_make_exi_explorer();
    sxml_set_exi_schema(explorer, &schema_types);
    sxml_set_exi_options(explorer, variants[v].options);
    for (len = 1; len < size; len++) {
      unsigned char* cut = malloc(len);  // Exact size, for the sanitizer
      memcpy(cut, exi, len);
      CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, cut, len), SXMLExplorerErrorMalformedXML);
      free(cut);
    }
    sxml_destroy_explorer(explorer);
    free(exi);
  }
}

// A value that does not follow the schema is refused, not misread
void test_schema_unsupported(void) {
  unsigned int size;
  unsigned char* exi = read_exi("deviation", "loose", &size);
  SXMLExplorer* explorer = sxml_make_exi_explorer();

  test_log_attach(explorer, &exi_log, 0);
  sxml_set_exi_schema(explorer, &schema_sensor);
  CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, exi, size), SXMLExplorerErrorUnsupported);
  CU_ASSERT_STRING_EQUAL(test_log_string(&exi_log), "T[report]K[device]V[node-7]T[time]");
  sxml_set_exi_options(explorer, SXML_EXI_PRESERVE_COMMENTS);
  CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, exi, size), SXMLExplorerErrorUnsupported);
  sxml_destroy_explorer(explorer);
  free(exi);
}

// Without grammars and names in RAM, a small workspace is enough
void test_schema_small_workspace(void) {
  static void* workspace[1024 / sizeof(void*)];
  unsigned int size;
  unsigned char* exi = read_exi("sensor", "strict", &size);
  SXMLExplorer* explorer = sxml_make_exi_explorer();

  sxml_set_exi_schema(explorer, &schema_sensor);
  sxml_set_exi_options(explorer, SXML_EXI_STRICT);
  sxml_set_exi_workspace(explorer, workspace, sizeof(workspace));
  CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, exi, size), SXMLExplorerComplete);
  sxml_set_exi_workspace(explorer, workspace, 128);
  CU_ASSERT_EQUAL(sxml_run_explorer_exi(explorer, exi, size), SXMLExplorerErrorBufferOverflow);
  sxml_destroy_explorer(explorer);
  free(exi);
}

void add_exi_schema_tests(CU_pSuite* suite) {
  CU_add_test(*suite, "Sensor report matches XML", test_schema_sensor);
  CU_add_test(*suite, "Every datatype matches XML", test_schema_types);
  CU_add_test(*suite, "Truncated streams", test_schema_truncated);
  CU_add_test(*suite, "Deviation from the schema refused", test_schema_unsupported);
  CU_add_test(*suite, "Small workspace", test_schema_small_workspace);
}
