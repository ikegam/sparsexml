CC ?= gcc
CFLAGS ?= -Wall -Wextra -g -O0
CXXFLAGS ?= -Wall -Wextra -g -O0
override CPPFLAGS += -I. -DSXML_EXI_SCHEMA
LDFLAGS ?= -Wl,-z,noexecstack

SRC = sparsexml.c
OBJ = $(SRC:.c=.o)

TEST_SRC = test.c test-private.c test-oss-xml.c test-entities.c test-exi.c test-exi-schema.c test-chunked.c test-log.c \
           test-data/schema_sensor.c test-data/schema_types.c
TEST_OBJ = $(TEST_SRC:.c=.o)

EXAMPLES_SRC = $(wildcard examples/*.c)
EXAMPLES = $(EXAMPLES_SRC:.c=)
EXAMPLES_OBJ = $(EXAMPLES_SRC:.c=.o)

BENCH_SRC = bench/bench.c \
            bench/bench_large_mem.c \
            bench/bench_deep_nesting.c \
            bench/bench_many_attrs.c \
            bench/bench_comments.c \
            bench/bench_entities.c \
            bench/bench_mixed_content.c \
            bench/bench_stress_test.c \
            bench/bench_unicode_content.c \
            bench/bench_exi.c \
            bench/main.c
# TinyXML-2 for the comparison, from the system unless given otherwise
TINYXML2_CFLAGS ?=
TINYXML2_LIBS ?= -ltinyxml2
BENCH_OBJ = $(BENCH_SRC:.c=.o) bench/tinyxml_bench.o

# Each benchmark also has a main() of its own unless built as a library
BENCH_LIBRARY_OBJ = $(filter-out bench/tinyxml_bench.o bench/main.o,$(BENCH_OBJ))
$(BENCH_LIBRARY_OBJ): override CPPFLAGS += -DBENCH_LIBRARY

all: test-sparsexml $(EXAMPLES) bench/bench

test: test-sparsexml
	./$<

test-sparsexml: $(OBJ) $(TEST_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ -lcunit

examples/exi: test-data/schema_sensor.o
$(EXAMPLES): %: %.o $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

bench/bench: $(OBJ) $(BENCH_OBJ)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ -lexpat $(TINYXML2_LIBS)

bench/tinyxml_bench.o: bench/tinyxml_bench.cpp bench/tinyxml_bench.h
	$(CXX) $(CPPFLAGS) $(TINYXML2_CFLAGS) $(CXXFLAGS) -c $< -o $@

%.o: %.c sparsexml.h sparsexml-priv.h sparsexml-schema.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TEST_OBJ): test-log.h

# Most callbacks do not need the explorer they receive
$(TEST_OBJ) $(EXAMPLES_OBJ) $(BENCH_OBJ): override CFLAGS += -Wno-unused-parameter

# The papers as PDF, and as TeX for arXiv (compiler: XeLaTeX)
pdf: paper_en.pdf paper.pdf

# "2500 to "25FF: lines and symbols that the Latin fonts do not have
%.tex: %.md
	pandoc -f markdown+autolink_bare_uris+east_asian_line_breaks -s --shift-heading-level-by=-1 -M author="Hiroyuki Ikegami" -V geometry:margin=25mm \
	  -V CJKmainfont=HaranoAjiMincho-Regular.otf \
	  -V CJKoptions=BoldFont=HaranoAjiGothic-Medium.otf -V CJKmonofont=HaranoAjiGothic-Regular.otf \
	  -V header-includes='\xeCJKDeclareCharClass{CJK}{"2500 -> "25FF}' $< -o $@

# Twice, for the table widths and bookmarks
%.pdf: %.tex
	xelatex -interaction=nonstopmode -halt-on-error $< >/dev/null
	xelatex -interaction=nonstopmode -halt-on-error $< >/dev/null

.PRECIOUS: %.tex

clean:
	rm -f paper.pdf paper_en.pdf $(foreach e,tex aux log out,paper.$e paper_en.$e)
	rm -f $(OBJ) $(TEST_OBJ) $(EXAMPLES_OBJ) $(BENCH_OBJ)
	rm -f test-sparsexml $(EXAMPLES) bench/bench

.PHONY: clean all test pdf
