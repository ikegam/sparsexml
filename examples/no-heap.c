// Handles one message after another without a heap, like a device that
// receives commands over a serial line.
#include <stdio.h>
#include <string.h>
#include "sparsexml.h"

typedef struct {
    char key[16];
    int led;  // -1: not given
} Command;

// void* for the alignment
static void* parser_memory[(SXMLElementLength + 256) / sizeof(void*)];

static unsigned char on_key(SXMLExplorer* explorer, char* key) {
    Command* command = sxml_get_user_data(explorer);
    snprintf(command->key, sizeof(command->key), "%s", key);
    return SXMLExplorerContinue;
}

static unsigned char on_value(SXMLExplorer* explorer, char* value) {
    Command* command = sxml_get_user_data(explorer);
    if (strcmp(command->key, "led") == 0) command->led = strcmp(value, "on") == 0;
    return SXMLExplorerContinue;
}

int main(void) {
    const char* messages[] = {
        "<set led='on'/>",
        "<set led='off'",  // The connection was lost
        "<set led='off'/>"
    };
    Command command;

    SXMLExplorer* explorer = sxml_init_explorer(parser_memory, sizeof(parser_memory));
    if (!explorer) {
        fprintf(stderr, "The parser needs %u bytes\n", sxml_explorer_size());
        return 1;
    }
    sxml_register_func(explorer, NULL, NULL, on_key, on_value);
    sxml_set_user_data(explorer, &command);

    for (size_t i = 0; i < sizeof(messages) / sizeof(messages[0]); i++) {
        command.key[0] = '\0';
        command.led = -1;
        sxml_reset_explorer(explorer);  // Keeps the callbacks and options
        // Act on a message only when it is complete
        if (sxml_run_explorer(explorer, messages[i]) != SXMLExplorerComplete ||
            sxml_finish(explorer) != SXMLExplorerComplete) {
            printf("Message %u: incomplete, ignored\n", (unsigned)i + 1);
        } else if (command.led >= 0) {
            printf("Message %u: LED %s\n", (unsigned)i + 1, command.led ? "on" : "off");
        }
    }
    return 0;  // Nothing to free
}
