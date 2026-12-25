// Prints the values of a sensor report in EXI, encoded with its schema.
// The tables in schema_sensor.c were generated from schema-sensor.xsd:
//   java -cp 'test-data/exificient/*' tools/SchemaToC.java schema-sensor.xsd schema_sensor
// Build with SXML_EXI_SCHEMA. Usage: exi test-data/schema-sensor-strict.exi
#include <stdio.h>
#include <string.h>
#include "sparsexml.h"
#include "test-data/schema_sensor.h"

// The decoder needs the whole message in memory
static unsigned char message[512];
static void* workspace[1024 / sizeof(void*)];

static unsigned char on_tag(SXMLExplorer* explorer, char* name) {
    char* element = sxml_get_user_data(explorer);
    snprintf(element, 32, "%s", name);
    return SXMLExplorerContinue;
}

static unsigned char on_content(SXMLExplorer* explorer, char* text) {
    const char* element = sxml_get_user_data(explorer);
    printf("%s = %s\n", element, text);  // Numbers and dates arrive as text, too
    return SXMLExplorerContinue;
}

int main(int argc, char** argv) {
    char element[32] = "";
    FILE* file = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (!file) {
        fprintf(stderr, "Usage: %s message.exi\n", argv[0]);
        return 1;
    }
    size_t size = fread(message, 1, sizeof(message), file);
    int too_large = fgetc(file) != EOF;
    fclose(file);
    if (too_large) {
        fprintf(stderr, "The message is too large\n");
        return 1;
    }

    SXMLExplorer* explorer = sxml_make_exi_explorer();
    if (!explorer) return 1;
    sxml_register_func(explorer, on_tag, on_content, NULL, NULL);
    sxml_set_user_data(explorer, element);
    sxml_set_exi_workspace(explorer, workspace, sizeof(workspace));
    // Both must match the encoder: a mismatch can give wrong values without an
    // error. Leave them out for EXI without a schema.
    sxml_set_exi_schema(explorer, &schema_sensor);
    sxml_set_exi_options(explorer, SXML_EXI_STRICT);

    unsigned char result = sxml_run_explorer_exi(explorer, message, (unsigned int)size);
    sxml_destroy_explorer(explorer);
    if (result != SXMLExplorerComplete) {
        fprintf(stderr, "Cannot decode the message (result %d)\n", result);
        return 1;
    }
    return 0;
}
