// Generated from schema-sensor.xsd by tools/SchemaToC.java, do not edit
#include "sparsexml-schema.h"

static const SXMLExiState states[] = {
  {0, 2, 0},  // 0
  {2, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 1
  {3, 1, 0},  // 2
  {4, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 3
  {5, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 4
  {6, 2, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(2)},  // 5
  {8, 1, SXML_EXI_ESCAPE_NON_STRICT},  // 6
  {9, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 7
  {10, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(2)},  // 8
  {11, 2, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 9
  {13, 3, SXML_EXI_ESCAPE_NON_STRICT},  // 10
  {16, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 11
  {17, 3, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 12
  {20, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 13
  {21, 1, SXML_EXI_ESCAPE_NON_STRICT},  // 14
  {22, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_STRICT | SXML_EXI_ESCAPE_END(3)},  // 15
  {23, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(2)},  // 16
  {24, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 17
  {25, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_STRICT | SXML_EXI_ESCAPE_END(3)},  // 18
  {26, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_END(3)},  // 19
  {27, 2, SXML_EXI_ESCAPE_NON_STRICT},  // 20
  {29, 1, SXML_EXI_ESCAPE_NON_STRICT | SXML_EXI_ESCAPE_STRICT | SXML_EXI_ESCAPE_END(3)},  // 21
  {30, 1, SXML_EXI_ESCAPE_NON_STRICT},  // 22
};

static const SXMLExiEvent events[] = {
  {SXML_EXI_EVENT_SE, 0, 0, 1, 2},
  {SXML_EXI_EVENT_UNSUPPORTED, 0, 0, 0, 0},
  {SXML_EXI_EVENT_AT, 0, 1, 0, 3},
  {SXML_EXI_EVENT_ED, 0, 0, 0, 0},
  {SXML_EXI_EVENT_SE, 0, 2, 4, 5},
  {SXML_EXI_EVENT_CH, 1, 0, 0, 6},
  {SXML_EXI_EVENT_SE, 0, 3, 7, 8},
  {SXML_EXI_EVENT_SE, 0, 4, 9, 10},
  {SXML_EXI_EVENT_EE, 0, 0, 0, 0},
  {SXML_EXI_EVENT_CH, 2, 0, 0, 6},
  {SXML_EXI_EVENT_SE, 0, 4, 9, 10},
  {SXML_EXI_EVENT_AT, 3, 5, 0, 11},
  {SXML_EXI_EVENT_AT, 4, 6, 0, 12},
  {SXML_EXI_EVENT_SE, 0, 4, 9, 10},
  {SXML_EXI_EVENT_SE, 0, 7, 13, 14},
  {SXML_EXI_EVENT_EE, 0, 0, 0, 0},
  {SXML_EXI_EVENT_AT, 4, 6, 0, 12},
  {SXML_EXI_EVENT_SE, 0, 8, 15, 16},
  {SXML_EXI_EVENT_SE, 0, 9, 17, 16},
  {SXML_EXI_EVENT_SE, 0, 10, 18, 16},
  {SXML_EXI_EVENT_CH, 5, 0, 0, 6},
  {SXML_EXI_EVENT_EE, 0, 0, 0, 0},
  {SXML_EXI_EVENT_CH, 6, 0, 0, 6},
  {SXML_EXI_EVENT_SE, 0, 11, 19, 20},
  {SXML_EXI_EVENT_CH, 7, 0, 0, 6},
  {SXML_EXI_EVENT_CH, 8, 0, 0, 6},
  {SXML_EXI_EVENT_CH, 9, 0, 0, 6},
  {SXML_EXI_EVENT_SE, 0, 12, 21, 22},
  {SXML_EXI_EVENT_EE, 0, 0, 0, 0},
  {SXML_EXI_EVENT_CH, 0, 0, 0, 6},
  {SXML_EXI_EVENT_EE, 0, 0, 0, 0},
};

static const SXMLExiType types[] = {
  {SXML_EXI_TYPE_STRING, 0, 0, 0, 0},
  {SXML_EXI_TYPE_DATETIME, 15, 0, 0, 0},
  {SXML_EXI_TYPE_NBIT, 7, 0, 0, 0},
  {SXML_EXI_TYPE_UNSIGNED, 0, 0, 0, 0},
  {SXML_EXI_TYPE_ENUM, 2, 0, 3, 0},
  {SXML_EXI_TYPE_HEX, 0, 0, 0, 0},
  {SXML_EXI_TYPE_DECIMAL, 0, 0, 0, 0},
  {SXML_EXI_TYPE_FLOAT, 0, 0, 0, 0},
  {SXML_EXI_TYPE_INTEGER, 0, 0, 0, 0},
  {SXML_EXI_TYPE_BOOLEAN, 0, 0, 0, 0},
};

static const char* const names[] = {
  "report",
  "device",
  "time",
  "battery",
  "reading",
  "id",
  "unit",
  "raw",
  "decimal",
  "float",
  "count",
  "ok",
  "note",
};

static const char* const strings[] = {
  "celsius",
  "percent",
  "pascal",
  0
};

const SXMLExiSchema schema_sensor = {states, events, types, names, strings, 13};
