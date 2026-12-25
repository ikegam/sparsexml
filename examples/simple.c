// Reads one value from an XML message that arrives in pieces.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sparsexml.h"

typedef struct {
    int in_temperature;
    int found;
    double temperature;
} Reading;

static unsigned char on_tag(SXMLExplorer* explorer, char* name) {
    Reading* reading = sxml_get_user_data(explorer);
    reading->in_temperature = strcmp(name, "temperature") == 0;  // The end tag is "/temperature"
    return SXMLExplorerContinue;
}

static unsigned char on_content(SXMLExplorer* explorer, char* text) {
    Reading* reading = sxml_get_user_data(explorer);
    if (reading->in_temperature) {
        reading->temperature = strtod(text, NULL);
        reading->found = 1;
    }
    return SXMLExplorerContinue;
}

int main(void) {
    // Split anywhere, as a network connection would
    const char* pieces[] = {
        "<?xml version=\"1.0\"?><report><humidity>40</humidity><tempera",
        "ture>21.5</temperature></report>"
    };
    Reading reading = {0};
    unsigned char result = SXMLExplorerComplete;

    SXMLExplorer* explorer = sxml_make_explorer();
    if (!explorer) return 1;
    sxml_register_func(explorer, on_tag, on_content, NULL, NULL);
    sxml_set_user_data(explorer, &reading);

    for (size_t i = 0; i < sizeof(pieces) / sizeof(pieces[0]) && result == SXMLExplorerComplete; i++) {
        result = sxml_run_explorer(explorer, pieces[i]);
    }
    if (result == SXMLExplorerComplete) result = sxml_finish(explorer);  // Was it cut off?
    sxml_destroy_explorer(explorer);

    if (result != SXMLExplorerComplete || !reading.found) {
        fprintf(stderr, "No temperature (result %d)\n", result);
        return 1;
    }
    printf("Temperature: %.1f\n", reading.temperature);
    return 0;
}
