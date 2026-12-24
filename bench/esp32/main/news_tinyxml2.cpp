#include <string.h>

#include <memory>
#include <tinyxml2.h>

#include "news.h"

using tinyxml2::XMLDocument;
using tinyxml2::XMLElement;
using tinyxml2::XMLNode;

static void read_item(const XMLElement* parent, Item* item) {
  for (const XMLElement* e = parent->FirstChildElement(); e; e = e->NextSiblingElement()) {
    std::string* field = news_field(item, e->Name());
    if (!field) continue;
    for (const XMLNode* n = e->FirstChild(); n; n = n->NextSibling()) {
      if (n->ToText()) news_append(field, n->Value(), strlen(n->Value()));
    }
  }
}

bool news_tinyxml2(ReadFunc read, void* arg, Feed* feed) {
  // The parser needs the whole document
  std::string xml;
  char buf[kReadSize];
  size_t n;
  while ((n = read(arg, buf, sizeof(buf))) > 0) xml.append(buf, n);

  std::unique_ptr<XMLDocument> doc(new XMLDocument);  // Large for a task's stack
  if (doc->Parse(xml.data(), xml.size()) != tinyxml2::XML_SUCCESS) return false;
  if (!feed) return true;
  std::string().swap(xml);

  const XMLElement* channel = doc->RootElement()->FirstChildElement("channel");
  if (!channel) return false;
  read_item(channel, &feed->channel);
  // Inside the channel in RSS 2.0, next to it in RSS 1.0
  const XMLElement* item = channel->FirstChildElement("item");
  if (!item) item = channel->NextSiblingElement("item");
  for (; item && feed->items.size() < kMaxItems; item = item->NextSiblingElement("item")) {
    feed->items.push_back(Item());
    read_item(item, &feed->items.back());
  }
  news_trim(feed);
  return true;
}
