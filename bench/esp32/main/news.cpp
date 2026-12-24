#include "news.h"

#include <string.h>

std::string* news_field(Item* item, const char* element) {
  if (!strcmp(element, "title")) return &item->title;
  if (!strcmp(element, "link")) return &item->link;
  if (!strcmp(element, "description")) return &item->description;
  if (!strcmp(element, "dc:date") || !strcmp(element, "pubDate")) return &item->date;
  return NULL;
}

void news_append(std::string* dest, const char* text, size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (!strchr(" \t\r\n", text[i])) {
      dest->push_back(text[i]);
    } else if (!dest->empty() && dest->back() != ' ') {
      dest->push_back(' ');
    }
  }
}

static void trim(Item* item) {
  for (std::string* s : {&item->title, &item->link, &item->description, &item->date}) {
    if (!s->empty() && s->back() == ' ') s->pop_back();
    s->shrink_to_fit();
  }
}

void news_trim(Feed* feed) {
  if (!feed) return;
  trim(&feed->channel);
  for (Item& item : feed->items) trim(&item);
}

void FeedBuilder::open(const char* name) {
  if (!feed_) return;
  depth_++;
  text_ = NULL;
  if (!strcmp(name, "channel")) {
    item_ = &feed_->channel;
    item_depth_ = depth_;
  } else if (!strcmp(name, "item")) {
    feed_->items.push_back(Item());
    item_ = &feed_->items.back();
    item_depth_ = depth_;
  } else if (item_ && depth_ == item_depth_ + 1) {  // <image> has a <title> too
    text_ = news_field(item_, name);
  }
}

bool FeedBuilder::close() {
  if (!feed_) return true;
  text_ = NULL;
  if (item_ && depth_ == item_depth_) {
    bool channel = item_ == &feed_->channel;
    item_ = channel ? NULL : &feed_->channel;
    item_depth_--;
    if (!channel && feed_->items.size() >= kMaxItems) return false;
  }
  depth_--;
  return true;
}
