# SparseXML

[![CI](https://github.com/ikegam/sparsexml/actions/workflows/c-cpp.yml/badge.svg)](https://github.com/ikegam/sparsexml/actions/workflows/c-cpp.yml)
[![License: BSD-4-Clause](https://img.shields.io/badge/license-BSD--4--Clause-blue.svg)](LICENSE)

A small SAX-style parser for XML and [EXI](https://www.w3.org/TR/exi/) (binary XML) in plain C,
made for microcontrollers. It needs about 1.2KB of RAM and 3KB of code for XML on an ESP32,
no heap while parsing, and no other libraries.

## Install
Copy `sparsexml.h`, `sparsexml-priv.h` and `sparsexml.c` into your project.
Define `SXML_NO_EXI` if you only need XML.

## Parse XML
```c
#include <stdio.h>
#include "sparsexml.h"

static unsigned char on_tag(SXMLExplorer* ex, char* name) {
    printf("Tag: %s\n", name);
    return SXMLExplorerContinue;        // or SXMLExplorerStop
}

static unsigned char on_content(SXMLExplorer* ex, char* text) {
    printf("Content: %s\n", text);
    return SXMLExplorerContinue;
}

int main(void) {
    SXMLExplorer* ex = sxml_make_explorer();
    sxml_register_func(ex, on_tag, on_content, NULL, NULL);
    sxml_enable_entity_processing(ex, 1);

    // Feed the document in pieces of any size, as they arrive
    sxml_run_explorer(ex, "<root>Hello &am");
    sxml_run_explorer(ex, "p; World<br/></root>");
    // Tag: root, Content: Hello & World, Tag: br, Tag: /br, Tag: /root

    if (sxml_finish(ex) != SXMLExplorerComplete) {
        printf("The document was cut off\n");
    }
    sxml_destroy_explorer(ex);
    return 0;
}
```

- The last two arguments of `sxml_register_func()` are callbacks for attribute names and values.
  `sxml_register_comment_func()` adds one for comments.
- `text` is only valid during the callback. Data over 1023 bytes is cut, which
  `sxml_is_truncated(ex)` reports.
- Keep your own state with `sxml_set_user_data(ex, &state)` and `sxml_get_user_data(ex)`.
- Call `sxml_reset_explorer(ex)` before the next document.
- After a callback stopped the parser, continue at `xml + sxml_get_consumed(ex)`.

| Option | Effect |
|--------|--------|
| `sxml_enable_entity_processing(ex, 1)` | `&lt;` `&amp;` ... |
| `sxml_enable_numeric_entities(ex, 1)` | `&#65;` `&#x41;`, as UTF-8 |
| `sxml_enable_extended_entities(ex, 1)` | `&copy;` `&euro;` ..., as ASCII |
| `sxml_enable_namespace_processing(ex, 1)` | `ns:tag` is reported as `tag` |

SparseXML does not validate: `<a></b>` is reported as it is. Check documents and schemas on the
development machine instead ([FUTURE.md](FUTURE.md)).

## Parse EXI
EXI uses the same callbacks, but another explorer, and needs the whole message in memory:
```c
SXMLExplorer* ex = sxml_make_exi_explorer();
sxml_register_func(ex, on_tag, on_content, NULL, NULL);
unsigned char result = sxml_run_explorer_exi(ex, data, size);
```

SparseXML only decodes. To make EXI files on your PC, use
[EXIficient](https://github.com/EXIficient), which needs Java:
```sh
make -C test-data jars      # once: downloads EXIficient, needs curl
java -cp 'test-data/exificient/*' com.siemens.ct.exi.main.cmd.EXIficientCMD \
     -encode -noSchema -i message.xml -o message.exi
```

### EXI with a schema
With an XML Schema, messages get much smaller: a sensor report of 439 bytes takes 245 bytes as
EXI and 52 bytes with its schema. Java is needed once, on the PC, to turn the schema into C tables.
The device and your firmware build do not need it.

1. Generate `peer_schema.c` and `peer_schema.h`, and again whenever the schema changes:
   ```sh
   java -cp 'test-data/exificient/*' tools/SchemaToC.java peer.xsd peer_schema
   ```
2. Add both files and `sparsexml-schema.h` to your project, and define `SXML_EXI_SCHEMA` for the
   whole build.
3. Select the schema before decoding:
   ```c
   #include "peer_schema.h"

   sxml_set_exi_schema(ex, &peer_schema);
   sxml_set_exi_options(ex, SXML_EXI_STRICT);    // if the encoder used -strict
   ```

To encode a test message, replace `-noSchema` above with `-schema peer.xsd -strict`.

**Both sides must use the same version of the schema.** A different one is not detected and can
give wrong values. Numbers arrive as text; floats look like `215E-1`, which `strtod()` reads.

### Encoder options
A stream does not tell how it was encoded. Pass the options of the encoder to
`sxml_set_exi_options()`, combined with `|`:

| Flag | EXIficient option |
|------|-------------------|
| `SXML_EXI_STRICT` | `-strict`, only with a schema |
| `SXML_EXI_BYTE_ALIGNED` | `-bytePacked` |
| `SXML_EXI_PRESERVE_COMMENTS`, `_PIS`, `_DTD`, `_PREFIXES`, `_LEXICAL_VALUES` | `-preserveComments`, `-preservePIs`, `-preserveDTDs`, `-preservePrefixes`, `-preserveLexicalValues`; only without a schema |

Not supported: compression, options in the EXI header, and with a schema, `xs:pattern`, wildcards,
`xsi:type` and `xsi:nil`.

## Results
| `sxml_run_explorer()`, `sxml_run_explorer_exi()` | Meaning |
|--------------|---------|
| `SXMLExplorerComplete` | All input was read |
| `SXMLExplorerInterrupted` | A callback returned `SXMLExplorerStop` |
| `SXMLExplorerErrorInvalidEntity` | Unknown or invalid entity |
| `SXMLExplorerErrorMalformedXML` | Invalid or cut off EXI, or no input |
| `SXMLExplorerErrorBufferOverflow` | EXI workspace too small, or nested too deeply |
| `SXMLExplorerErrorUnsupported` | Unsupported EXI feature, or the wrong kind of explorer |

## Examples
| `examples/` | Shows |
|-------------|-------|
| [`simple.c`](examples/simple.c) | Read one value from XML that arrives in pieces |
| [`events.c`](examples/events.c) | Print every event of a file, with the position of errors |
| [`rss.c`](examples/rss.c) | Collect the fields of a list and stop early |
| [`no-heap.c`](examples/no-heap.c) | Reuse one parser in static memory for many messages |
| [`exi.c`](examples/exi.c) | Decode EXI with a schema |

## Without a heap
Place the explorer and the EXI workspace in your own memory:
```c
static void* memory[1280 / sizeof(void*)];
static void* workspace[8192 / sizeof(void*)];

SXMLExplorer* ex = sxml_init_exi_explorer(memory, sizeof(memory));    // XML: sxml_init_explorer()
sxml_set_exi_workspace(ex, workspace, sizeof(workspace));             // EXI only
```
`sxml_init_*()` returns `NULL` if the memory is too small. Without
`sxml_set_exi_workspace()`, 32KB are allocated while decoding. The sensor report above needs 2.3KB
on an ESP32, or 0.3KB with its schema.

Buffer sizes and limits can be changed at compile time, see the top of [`sparsexml.h`](sparsexml.h).

## Development
```sh
make test                 # needs CUnit
make                      # also builds examples/ and bench/, needs expat and TinyXML-2
make -C test-data check   # verifies the EXI test data, needs Java and curl
make pdf                  # paper_en.pdf and paper.pdf, needs pandoc and XeLaTeX
```
Design and evaluation: [paper_en.md](paper_en.md), [paper.md](paper.md) (Japanese).
Comparison with other parsers on an ESP32: [bench/esp32](bench/esp32).

## License
BSD 4-Clause, see [LICENSE](LICENSE). Its clause 3 requires an acknowledgement in advertising
material that mentions this software.
