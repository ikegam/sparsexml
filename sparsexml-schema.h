#ifndef __SXMLExplorerSCHEMA__
#define __SXMLExplorerSCHEMA__

#include <stdint.h>

#include "sparsexml.h"

// Tables of a schema for schema-informed EXI. They are generated on the host
// by tools/SchemaToC.java; the decoder only walks them. Nothing here needs to
// be written by hand.

enum { // SXMLExiEvent.kind
  SXML_EXI_EVENT_SE,           // Start element: name, child, next
  SXML_EXI_EVENT_AT,           // Attribute: name, type, next
  SXML_EXI_EVENT_CH,           // Typed characters: type, next
  SXML_EXI_EVENT_EE,           // End element
  SXML_EXI_EVENT_ED,           // End of document
  SXML_EXI_EVENT_UNSUPPORTED   // Wildcards and mixed content
};

enum { // SXMLExiType.kind
  SXML_EXI_TYPE_STRING,
  SXML_EXI_TYPE_BOOLEAN,
  SXML_EXI_TYPE_BOOLEAN_FACET, // Boolean with a pattern: false, 0, true, 1
  SXML_EXI_TYPE_NBIT,          // bits, lower: integer in a small range
  SXML_EXI_TYPE_UNSIGNED,
  SXML_EXI_TYPE_INTEGER,
  SXML_EXI_TYPE_DECIMAL,
  SXML_EXI_TYPE_FLOAT,
  SXML_EXI_TYPE_ENUM,          // bits, first and count of strings
  SXML_EXI_TYPE_HEX,
  SXML_EXI_TYPE_BASE64,
  SXML_EXI_TYPE_LIST,          // first: type of the items
  SXML_EXI_TYPE_DATETIME       // bits: SXML_EXI_DATE_* parts
};

#define SXML_EXI_DATE_YEAR 0x01
#define SXML_EXI_DATE_MONTH 0x02
#define SXML_EXI_DATE_DAY 0x04
#define SXML_EXI_DATE_TIME 0x08

typedef struct {
  unsigned char kind;
  unsigned char bits;
  uint16_t first;
  uint16_t count;
  int32_t lower;
} SXMLExiType;

typedef struct {
  unsigned char kind;
  unsigned char type;
  uint16_t name;
  uint16_t child;              // State at the start of the element
  uint16_t next;               // State after this event
} SXMLExiEvent;

// Whether a state has an extra event code for deviations from the schema
#define SXML_EXI_ESCAPE_STRICT 0x01
#define SXML_EXI_ESCAPE_NON_STRICT 0x02
// In non-strict streams, 0 in the given number of bits after the extra code
// ends the element, although the schema expects content (e.g. <hex/>)
#define SXML_EXI_ESCAPE_END(bits) ((bits) << 4)

typedef struct {
  uint16_t first;              // The event code is the index from here
  unsigned char count;
  unsigned char escape;
} SXMLExiState;

struct __SXMLExiSchema {
  const SXMLExiState* states;  // states[0] is the start of the document
  const SXMLExiEvent* events;
  const SXMLExiType* types;
  const char* const* names;
  const char* const* strings;  // Enumeration values
  uint16_t name_count;
};

#endif
