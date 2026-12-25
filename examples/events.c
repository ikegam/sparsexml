// Prints every event of an XML file, to see what the callbacks receive.
// Usage: events < file.xml
#include <stdio.h>
#include "sparsexml.h"

static unsigned char print(SXMLExplorer* explorer, const char* event, const char* text) {
    printf("%-8s [%s]%s\n", event, text, sxml_is_truncated(explorer) ? " (cut)" : "");
    return SXMLExplorerContinue;
}

static unsigned char on_tag(SXMLExplorer* explorer, char* name) { return print(explorer, "tag", name); }
static unsigned char on_content(SXMLExplorer* explorer, char* text) { return print(explorer, "content", text); }
static unsigned char on_key(SXMLExplorer* explorer, char* key) { return print(explorer, "key", key); }
static unsigned char on_value(SXMLExplorer* explorer, char* value) { return print(explorer, "value", value); }
static unsigned char on_comment(SXMLExplorer* explorer, char* text) { return print(explorer, "comment", text); }

int main(void) {
    char buf[257];
    size_t n;
    unsigned long offset = 0;
    unsigned char result = SXMLExplorerComplete;

    SXMLExplorer* explorer = sxml_make_explorer();
    if (!explorer) return 1;
    sxml_register_func(explorer, on_tag, on_content, on_key, on_value);
    sxml_register_comment_func(explorer, on_comment);
    sxml_enable_entity_processing(explorer, 1);
    sxml_enable_numeric_entities(explorer, 1);

    while (result == SXMLExplorerComplete && (n = fread(buf, 1, sizeof(buf) - 1, stdin)) > 0) {
        buf[n] = '\0';  // The parser takes strings
        result = sxml_run_explorer(explorer, buf);
        offset += sxml_get_consumed(explorer);
    }
    if (result == SXMLExplorerComplete) result = sxml_finish(explorer);
    sxml_destroy_explorer(explorer);

    if (result != SXMLExplorerComplete) {
        fprintf(stderr, "Error %d after %lu bytes\n", result, offset);
        return 1;
    }
    return 0;
}
