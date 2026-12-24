// The feed reader of a news app, written once per XML parser. A feed arrives
// in pieces of up to 1 KB and becomes a list of items.
#ifndef NEWS_H_
#define NEWS_H_

#include <stddef.h>
#include <string>
#include <vector>

struct Item {
  std::string title, link, description, date;
};

struct Feed {
  Item channel;
  std::vector<Item> items;
};

// Fills buf and returns the number of bytes, 0 at the end
typedef size_t (*ReadFunc)(void* arg, char* buf, size_t size);

// Each returns false if the feed is malformed. Without a feed they only parse.
bool news_sparsexml(ReadFunc read, void* arg, Feed* feed);
bool news_expat(ReadFunc read, void* arg, Feed* feed);
bool news_tinyxml2(ReadFunc read, void* arg, Feed* feed);

enum { kReadSize = 1024, kMaxItems = 60 };

// The field of an item that an element holds, or NULL
std::string* news_field(Item* item, const char* element);
// Appends text with runs of whitespace reduced to one space
void news_append(std::string* dest, const char* text, size_t len);
// Removes trailing whitespace
void news_trim(Feed* feed);

// Builds a feed from the events of a SAX parser
class FeedBuilder {
 public:
  explicit FeedBuilder(Feed* feed) : feed_(feed), item_(NULL), text_(NULL), depth_(0), item_depth_(0) {}
  void open(const char* name);
  bool close();  // False when there are enough items
  void text(const char* s, size_t len) { if (text_) news_append(text_, s, len); }

 private:
  Feed* feed_;
  Item* item_;         // Channel or item whose children are read
  std::string* text_;  // Field that is open
  int depth_, item_depth_;
};

#endif
