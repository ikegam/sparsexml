#include <string.h>

#include "news.h"
#include "sparsexml.h"

static unsigned char on_tag(SXMLExplorer* explorer, char* name) {
  FeedBuilder* builder = (FeedBuilder*)sxml_get_user_data(explorer);
  if (name[0] != '/') {
    builder->open(name);
  } else if (!builder->close()) {
    return SXMLExplorerStop;
  }
  return SXMLExplorerContinue;
}

static unsigned char on_text(SXMLExplorer* explorer, char* text) {
  ((FeedBuilder*)sxml_get_user_data(explorer))->text(text, strlen(text));
  return SXMLExplorerContinue;
}

bool news_sparsexml(ReadFunc read, void* arg, Feed* feed) {
  FeedBuilder builder(feed);
  SXMLExplorer* explorer = sxml_make_explorer();
  if (!explorer) return false;
  sxml_register_func(explorer, on_tag, on_text, NULL, NULL);
  sxml_enable_entity_processing(explorer, 1);
  sxml_enable_numeric_entities(explorer, 1);
  sxml_set_user_data(explorer, &builder);

  char buf[kReadSize + 1];
  unsigned char result = SXMLExplorerComplete;
  size_t n;
  while (result == SXMLExplorerComplete && (n = read(arg, buf, kReadSize)) > 0) {
    buf[n] = '\0';
    result = sxml_run_explorer(explorer, buf);
  }
  if (result == SXMLExplorerComplete) result = sxml_finish(explorer);
  sxml_destroy_explorer(explorer);
  news_trim(feed);
  return result == SXMLExplorerComplete || result == SXMLExplorerInterrupted;
}
