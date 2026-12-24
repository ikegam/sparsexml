#include <expat.h>

#include "news.h"

struct Reader {
  FeedBuilder builder;
  XML_Parser parser;
};

static void on_start(void* data, const char* name, const char**) {
  ((Reader*)data)->builder.open(name);
}

static void on_end(void* data, const char*) {
  Reader* reader = (Reader*)data;
  if (!reader->builder.close()) XML_StopParser(reader->parser, XML_FALSE);
}

static void on_text(void* data, const char* text, int len) {
  ((Reader*)data)->builder.text(text, len);
}

bool news_expat(ReadFunc read, void* arg, Feed* feed) {
  Reader reader = {FeedBuilder(feed), XML_ParserCreate(NULL)};
  if (!reader.parser) return false;
  XML_SetUserData(reader.parser, &reader);
  XML_SetElementHandler(reader.parser, on_start, on_end);
  XML_SetCharacterDataHandler(reader.parser, on_text);

  char buf[kReadSize];
  size_t n;
  XML_Status status;
  do {
    n = read(arg, buf, sizeof(buf));
    status = XML_Parse(reader.parser, buf, n, n == 0);
  } while (n > 0 && status == XML_STATUS_OK);
  bool ok = status == XML_STATUS_OK || XML_GetErrorCode(reader.parser) == XML_ERROR_ABORTED;
  XML_ParserFree(reader.parser);
  news_trim(feed);
  return ok;
}
