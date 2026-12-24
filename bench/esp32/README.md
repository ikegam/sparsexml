# News app benchmark for the ESP32

Reads an RSS feed in pieces of 1 KB and builds a list of its items, with
SparseXML, expat and TinyXML-2. It prints the time, the peak heap use and the
stack use of each, and does the same for a sensor report as XML and EXI.
Made for an M5Paper; other ESP32 boards work as well (GPIO 2, which keeps the
M5Paper powered, is set high).

Needs ESP-IDF 5.5 and a checkout of [TinyXML-2](https://github.com/leethomason/tinyxml2).

```sh
export TINYXML2_DIR=/path/to/tinyxml2
export FEED_XML=/path/to/feed.xml     # optional, default: test-data/test-rss.xml
idf.py build flash monitor
```

Flashing replaces the application on the board.

`RESULT` lines have the name, status, a hash or count of the output, the time
in µs (fastest of 5 rounds), the peak heap and the stack in bytes. `parse` is
the parser alone, `news` includes building the list. `workspace` is the
smallest EXI workspace that works for the next line.

To compare the firmware size, build with one parser:

```sh
idf.py -DNEWS_ONLY=news_sparsexml build   # or news_expat, news_tinyxml2, no_parser
idf.py -DNEWS_ONLY= build                 # back to all
```
