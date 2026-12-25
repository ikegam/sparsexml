// Prints the first titles and links of an RSS feed, then stops reading.
// Usage: rss < feed.xml
#include <stdio.h>
#include <string.h>
#include "sparsexml.h"

#define MAX_ITEMS 5

typedef struct {
    int in_item;
    int items;
    char* field;  // Where the text of the open element goes, or NULL
    char title[200];
    char link[200];
} Feed;

static unsigned char on_tag(SXMLExplorer* explorer, char* name) {
    Feed* feed = sxml_get_user_data(explorer);
    feed->field = NULL;
    if (strcmp(name, "item") == 0) {
        feed->in_item = 1;
        feed->title[0] = feed->link[0] = '\0';
    } else if (strcmp(name, "/item") == 0) {
        feed->in_item = 0;
        printf("%d. %s\n   %s\n", ++feed->items, feed->title, feed->link);
        if (feed->items == MAX_ITEMS) return SXMLExplorerStop;
    } else if (feed->in_item && strcmp(name, "title") == 0) {
        feed->field = feed->title;
    } else if (feed->in_item && strcmp(name, "link") == 0) {
        feed->field = feed->link;
    }
    return SXMLExplorerContinue;
}

// Called several times for one element if it has CDATA sections or comments
static unsigned char on_content(SXMLExplorer* explorer, char* text) {
    Feed* feed = sxml_get_user_data(explorer);
    if (feed->field) {
        strncat(feed->field, text, sizeof(feed->title) - 1 - strlen(feed->field));
    }
    return SXMLExplorerContinue;
}

int main(void) {
    char buf[1025];
    size_t n;
    Feed feed = {0};
    unsigned char result = SXMLExplorerComplete;

    SXMLExplorer* explorer = sxml_make_explorer();
    if (!explorer) return 1;
    sxml_register_func(explorer, on_tag, on_content, NULL, NULL);
    sxml_enable_entity_processing(explorer, 1);  // &amp; in links
    sxml_enable_numeric_entities(explorer, 1);
    sxml_set_user_data(explorer, &feed);

    while (result == SXMLExplorerComplete && (n = fread(buf, 1, sizeof(buf) - 1, stdin)) > 0) {
        buf[n] = '\0';
        result = sxml_run_explorer(explorer, buf);
    }
    if (result == SXMLExplorerComplete) result = sxml_finish(explorer);
    sxml_destroy_explorer(explorer);

    // Interrupted: enough items, the rest of the feed was not needed
    if (result != SXMLExplorerComplete && result != SXMLExplorerInterrupted) {
        fprintf(stderr, "Invalid feed (result %d)\n", result);
        return 1;
    }
    return 0;
}
