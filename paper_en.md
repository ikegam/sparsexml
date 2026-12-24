# SparseXML: Evaluation of a Lightweight XML Parser for Embedded Systems

## Abstract
This paper examines the features and performance of SparseXML, a lightweight XML parser for embedded systems, and compares it with existing XML libraries. SparseXML keeps memory use to a minimum with a fixed 1KB buffer and provides an event-driven, SAX-style interface. XML can be fed incrementally, split at any position. For the W3C format EXI (Efficient XML Interchange), it includes a decoder that supports both schema-less and schema-informed streams. We survey related work and evaluate SparseXML with its test suite and with a news app on the M5Paper.

## 1. Introduction
With the spread of IoT and embedded devices, there is a growing need to handle XML data in environments with tight resource constraints. Full-featured XML parsers such as libxml2 [21] use much memory and code, which makes them hard to use on small devices such as 8-bit microcontrollers. SparseXML was developed to address this problem: it keeps features to a minimum, but includes those that are needed in practice, such as comments and entity processing [6].

This paper describes the design policy and main features of SparseXML and shows its usefulness through a comparison with related work. We also use the provided test suite to check its correctness and the behavior of its extended features, and evaluate its usability in embedded environments.

## 2. Related Work
SparseXML sits where IoT communication and XML meet. We group related work into three categories by its relation to SparseXML.

### 2.1 XML and EXI in IoT Communication Standards
Many IoT communication standards represent messages in XML or EXI. These are what SparseXML parses on the device.

- **SenML (RFC 8428)** [12]: An IETF format for sensor measurements. A common data model can be represented in JSON, CBOR, XML and EXI.
- **IEEE 2030.5 (Smart Energy Profile 2.0)** [13]: A RESTful protocol for energy devices that encodes messages in XML or EXI (`application/sep+xml`, `application/sep-exi`).
- **IoT extensions of XMPP**: XEP-0323 to XEP-0326 define sensor data and control, and XEP-0322 defines compression with EXI [14]. XEP-0322 is currently Deferred, however.
- **ISO 15118 and DIN 70121**: Communication standards between electric vehicles and chargers that use schema-informed EXI. OpenV2G [10] and cbExiGen [11] generate codecs specific to these schemas.

In all of these standards, a schema defines the message format. SparseXML leaves validation to the host and concentrates on reading messages of a known format on the device (Section 6.4). This design assumes such uses.

### 2.2 EXI Processing on Constrained Devices
Some research regards textual XML as too heavy for devices and turns to EXI. It addresses the same problem as SparseXML from the EXI side.

- **Käbisch et al. (WEBIST 2012)** [15]: State that textual XML cannot be used on microcontrollers because of its parsing cost and memory consumption, and present a method that filters EXI data with XPath subscriptions. The target device has a 24MHz Cortex-M3, 8KB of RAM and 128KB of flash.
- **Kyusakov et al. (ACM Transactions on the Web, 2014)** [16]: Present EXIP [9], an EXI implementation for embedded use, as a framework for developing Web services on embedded devices.
- **Peintner (doctoral thesis, 2014)** [17]: The author of EXIficient [8] discusses techniques that limit the run-time memory use of EXI on embedded devices and make its growth predictable.
- **W3C, "EXI Profile for limiting usage of dynamic memory" (Recommendation, 2014)** [18]: Defines a profile that limits the use of dynamic memory by EXI on low-memory devices such as sensors and microcontrollers. SparseXML avoids the heap out of the same concern.
- **Sato, Doi and Teramoto (IPSJ Transactions on Consumer Devices & Systems, 2012)** [19]: Propose "XML-Less EXI", which handles EXI directly without going through XML, and build and evaluate a communication adapter for home appliances that supports the data format of ZigBee SEP 2.0.

These studies assume that handling textual XML on devices is difficult. SparseXML shows on an ESP32 that textual XML can also be parsed with about 1.2KB of RAM and about 3KB of code (Section 5), and it handles EXI through the same interface.

### 2.3 XML Parsers for Embedded Use
The following lightweight parsers for embedded use are directly comparable with SparseXML.

- **TinyXML [2] and TinyXML-2 [7]**: Small, but they build a DOM tree, so memory use is proportional to the size of the document.
- **Mini-XML** [3]: Its design depends on nothing beyond the standard C library, but it is DOM-based and consumes memory in proportion to the amount of data.
- **libexpat** [1]: A streaming implementation with good memory efficiency, but relatively large code.
- **saxml** [20]: A SAX-style parser for microcontrollers such as the ESP32. It takes the document one character at a time and does not keep it on the heap.

SparseXML is event-driven in the SAX style and builds no DOM tree, so it uses very little memory. It differs from other libraries in that it does not use the heap, which is often scarce in embedded systems, and does all processing in fixed-size buffers. `sxml_init_explorer()` places the parser in memory supplied by the caller, and `sxml_set_exi_workspace()` accepts a static buffer as the EXI workspace. SparseXML can therefore be used on systems without a heap and in embedded environments that must avoid dynamic memory allocation.

## 3. Design
Each of the libraries in the related work has strengths and weaknesses, and none can be used in embedded projects entirely "as is". TinyXML and Mini-XML are flexible because they are DOM-based, but they consume heap in proportion to the amount of data, and their sources are large for copying into a project. libexpat is fast and reliable, but its code takes tens of kilobytes, and its build and dependency setup is cumbersome.

To solve these problems, SparseXML follows these design policies.

1. **Simple source code**: The library consists of only three files including `sparsexml.h` and avoids external dependencies as far as possible. It can be copied into a project as is.
2. **Fixed 1KB buffer**: Parsing uses only a fixed-length buffer inside a structure, without dynamic memory allocation. It therefore works on microcontrollers without a heap, and its memory use is predictable.
3. **SAX-style, event-driven**: No DOM tree is built. Data is handled in callbacks as it arrives, which minimizes the memory footprint.
4. **Selected features**: The library is limited to basic features: comments, CDATA, entities, namespaces and simple DOCTYPE handling. DTD validation and advanced namespace URI resolution are left out. Schema validation is done in the development environment (host), not on the device (Section 6.4).
5. **EXI (Efficient XML Interchange) support**: SparseXML supports the W3C standard binary XML format [4][5]. It implements the built-in grammars, grammar learning and string tables, and delivers streams made with EXIficient to the same callbacks as XML. Schema-informed EXI is decoded with grammar tables that the host generates from the schema. EXI documents are decoded with the whole document in memory, and truncated data is reported as an error.

With this design, embedded projects can take in the source code directly and use it in a minimal configuration.

### Feature Comparison
The following table shows the main differences in features between SparseXML and existing libraries. Features were left out of SparseXML in view of the memory constraints of embedded environments and the size of the implementation.

| Feature | libexpat | TinyXML | Mini-XML | SparseXML | Reason for omission or remarks |
|------------------|:-------:|:-------:|:-------:|:-------:|------------------------|
| DOM construction | × | ○ | ○ | × | To limit memory use |
| SAX style | ○ | × | × | ○ | - |
| Comments | ○ | ○ | ○ | ○ | - |
| CDATA | ○ | ○ | ○ | ○ | - |
| Standard entities | ○ | ○ | ○ | ○ | - |
| Numeric character references | ○ | △ | △ | ○ | - |
| Extended HTML entities | × | × | × | ○ | Only a minimal set of characters |
| Namespaces | ○ | △ | △ | ○ | Without advanced features such as URI resolution |
| DOCTYPE parsing | ○ | × | △ | ○ | Without validation |
| EXI (binary XML) | × | × | × | ○ | - |
| Partial input (XML) | △ | × | × | ○ | Input can be split at any position |
| DTD validation | ○ | × | × | × | Done on the host, not on the device |

○: supported, △: partly supported, ×: not supported

## 4. Implementation
As shown in `examples/simple.c`, the user of SparseXML registers callback functions. The main API is as follows.

```c
SXMLExplorer* sxml_make_explorer(void);
void sxml_destroy_explorer(SXMLExplorer* explorer);
// Callbacks receive the explorer that reports the event, and the text
typedef unsigned char (*SXMLCallback)(SXMLExplorer* explorer, char* text);
void sxml_register_func(SXMLExplorer* explorer,
                       SXMLCallback tag_func,
                       SXMLCallback content_func,
                       SXMLCallback attribute_key_func,
                       SXMLCallback attribute_value_func);
void sxml_set_user_data(SXMLExplorer* explorer, void* user_data);
void* sxml_get_user_data(SXMLExplorer* explorer);
unsigned char sxml_run_explorer(SXMLExplorer* explorer, const char* xml);
unsigned char sxml_finish(SXMLExplorer* explorer);        // Was the document cut off?
unsigned char sxml_is_truncated(SXMLExplorer* explorer);  // Was the value cut?

// API for EXI (used with an explorer made for EXI)
SXMLExplorer* sxml_make_exi_explorer(void);
void sxml_set_exi_schema(SXMLExplorer* explorer, const SXMLExiSchema* schema);
void sxml_set_exi_options(SXMLExplorer* explorer, unsigned char options);
void sxml_set_exi_workspace(SXMLExplorer* explorer, void* buf, unsigned int size);
unsigned char sxml_run_explorer_exi(SXMLExplorer* explorer,
                                   const unsigned char* exi,
                                   unsigned int len);
```

Entity and namespace processing are options, so features can be limited to what an application needs. The API is described in the `README.md` of the repository [6].
The repository contains many files for benchmarks and tests, but the library itself consists of only three files: `sparsexml.h`, `sparsexml-priv.h` and `sparsexml.c`. `sparsexml.h` is the only public interface that users need to read.

## 5. Evaluation
### 5.1 Test Environment
We used the automated test suite included in the repository. `make test` runs 78 tests, which check features such as comments, CDATA, entity processing, namespaces, split input and EXI. The EXI tests check that decoding `.exi` files made with EXIficient [8] gives the same events as parsing the original `.xml` files. All tests passed.

Performance was measured on an M5Paper and in an x86-64 environment.

| | M5Paper | x86-64 |
|---|---|---|
| CPU | ESP32 (Xtensa LX6, 240MHz) | Intel Core i7-6600U (2.6GHz) |
| Compiler | gcc 14.2.0 (ESP-IDF 5.5.1), `-O2` | gcc 16.2.1, `-O2` |
| libexpat | 2.11.0 | 2.8.4 |
| TinyXML-2 | 11.0.0 | 11.0.0 |

### 5.2 Memory Structure and Use
SparseXML allocates no heap while parsing XML and does all processing in the fixed-length buffer inside the SXMLExplorer structure. The structure takes about 1.2KB on both the ESP32 and x86-64, and can be placed in memory supplied by the caller.

```
SXMLExplorer structure (about 1.2KB):
├── Parser state
├── Fixed buffer (1KB)
└── Callback function pointers
```

Typical DOM parsers consume memory in proportion to the size of the XML document. SparseXML can discard data as soon as an event has been handled, so its memory use is constant regardless of the document size. Decoding EXI additionally uses a workspace that holds the string tables and the learned grammars.

On the ESP32 (`-Os`), the code takes 3.0KB for XML only, 7.2KB with EXI, and 9.9KB with schema-informed EXI. On x86-64 (`-Os`), XML only takes about 4.5KB.

### 5.3 Comparison with a News App
We have implemented a news reader for the M5Paper that uses SparseXML. It receives an RSS feed over WiFi, parses the pieces as they arrive, and shows a list of the articles on the electronic paper display.

We implemented one part of this app, which receives the RSS feed in pieces of 1KB and builds the list of articles, with SparseXML, libexpat and TinyXML-2, and compared them on the M5Paper (`bench/esp32`). The input is an RSS feed that is actually being published (41,466 bytes, 60 articles), placed in flash to keep the conditions equal. Communication and display are not included. The lists built by the three implementations were identical.

| | SparseXML | libexpat | TinyXML-2 |
|---|---:|---:|---:|
| Time, parsing only | 18.1ms | 47.5ms | 12.9ms |
| Time until the list is complete | 46.1ms | 86.5ms | 44.9ms |
| Peak heap, parsing only | 1,244 bytes | 12,244 bytes | 158,224 bytes |
| Peak heap including the list | 58,360 bytes | 67,268 bytes | 158,508 bytes |
| Increase in firmware size | 5.4KB | 91.9KB | 35.0KB |
| Code written for each parser | 36 lines | 34 lines | 39 lines |

Times are the minimum of five measurements. The heap use of TinyXML-2 includes the receive buffer that holds the whole document. The increase in firmware size is the difference from the same app without a parser.

TinyXML-2 parsed the feed fastest. However, it cannot start parsing until the whole document has been received, and it uses about 127 times as much heap as SparseXML. In the time until the list is complete, it differs from SparseXML by only about 1ms. libexpat can process pieces like SparseXML, but took about 1.9 times as long and increased the firmware size about 17 times as much.

The difference in heap use matters in the actual app. In the news reader, which uses WiFi and TLS, free internal RAM fell to a minimum of about 100KB even when parsing with SparseXML. Replacing it with TinyXML-2 would raise the peak by about another 100KB, which by calculation would use up almost all of the internal RAM. The M5Paper has external PSRAM, but an ESP32 without it would have no margin.

### 5.4 Processing Speed on x86-64
We parsed short documents repeatedly with `bench/bench` and measured the total time. The values are medians of three runs.

| Benchmark | Iterations | SparseXML | libexpat | TinyXML-2 |
|---|---:|---:|---:|---:|
| Basic XML (71 bytes) | 100,000 | 0.037s | 0.257s | 0.112s |
| Mixed content | 50,000 | 0.437s | 1.372s | 0.636s |
| Unicode text | 30,000 | 0.202s | 0.613s | 0.246s |
| 3 levels × 5 elements | 10,000 | 0.056s | 0.168s | 0.106s |
| 5 levels × 8 elements | 5,000 | 0.095s | 0.253s | 0.116s |
| 7 levels × 10 elements | 2,000 | 0.070s | 0.209s | 0.095s |

SparseXML was 2.7 to 7.0 times as fast as libexpat and 1.2 to 3.1 times as fast as TinyXML-2. For the RSS feed in Section 5.3, TinyXML-2 was faster, so the ranking depends on the content of the document and the environment.

### 5.5 Effect of Schema-Informed EXI
We prepared one message with sensor measurements as XML, schema-less EXI and schema-informed EXI (strict), and decoded it on the M5Paper.

| | XML | EXI | Schema-informed EXI |
|---|---:|---:|---:|
| Data | 439 bytes | 245 bytes | 52 bytes |
| EXI workspace | none | 2,336 bytes | 288 bytes |
| Peak heap | 1,244 bytes | 3,616 bytes | 1,472 bytes |
| Time | 0.21ms | 0.61ms | 0.23ms |

With schema-informed EXI, the data shrank to about one eighth of the XML, and the workspace to about one eighth of that for schema-less EXI. Element names and grammars are placed in flash as tables generated on the host. The tables for this message take 650 bytes. The time is almost the same as for XML, so the advantage lies in the small amount of data to transfer.

Times on the M5Paper sometimes varied by about 20% between firmware builds for the same processing, so we do not regard differences of this size as significant.

## 6. Discussion
The greatest advantages of SparseXML are its small memory footprint and few dependencies. Because it is event-driven, users can process only the information they need as it arrives, without holding unnecessary data.

### 6.1 Choosing a Parser
Speed does not decide the choice of a parser. Each of the parsers finishes parsing the 41KB RSS feed within 50ms, whereas receiving the same feed over a 115,200bps serial line takes about 3.6 seconds. On embedded devices, the differences lie in RAM, heap and code size.

- SparseXML: suits devices that receive messages of a known format and need to save RAM, heap and code size.
- libexpat: suits cases that need broad coverage of the XML specification, such as well-formedness checks and namespace URI resolution.
- TinyXML-2: suits cases with enough RAM where documents are to be accessed and modified freely.

### 6.2 Comparison with EXI Implementations
EXI implementations are either general but large, or small but specific to certain schemas.

- EXIficient [8]: Implements the whole specification, but is written in Java and does not run on microcontrollers. SparseXML uses EXIficient to generate its test data and grammar tables.
- EXIP [9]: A C implementation for embedded use that also supports schema-informed EXI. However, it was last updated in 2014 and is still an alpha version.
- OpenV2G [10] and cbExiGen [11]: Generate the code of dedicated codecs from the schemas of ISO 15118 and DIN 70121.

What SparseXML generates from a schema is tables, not code. The decoder is shared, so additional schemas only add tables. Applications receive XML and EXI through the same callbacks.

### 6.3 Implementation Optimizations
The XML state machine works one character at a time and needs no lookahead to find the end of comments and CDATA sections, so the sequence of events is the same wherever the input is split. XML and EXI explorers are both structures that begin with a common part (callbacks, options and the buffer for events), so the same functions handle both. All parsing state is inside the explorer, and callbacks reach the user's data by passing the explorer they receive to `sxml_get_user_data()`, so no global variables are needed. Unused features can be removed at build time: defining `SXML_NO_EXI` gives an XML-only parser, and schema-informed EXI is only included when `SXML_EXI_SCHEMA` is defined.

### 6.4 Limitations and Future Work
SparseXML does not support complex XML specifications, which limits its range of use. The main limitations are as follows.

- Validation: DTDs, schemas and matching tags are not checked. The message format of the peer is known when the firmware is built, so validation is meant to be done in the development environment (host) (`FUTURE.md`).
- Long values: Values over 1,023 bytes are truncated. `sxml_is_truncated()` reports this, and the limit can be changed at build time with `SXMLElementLength`.
- EXI: The whole stream must be in memory. Compression, options in the header, `xsi:type` and schema wildcards are not supported, and there is no encoder.
- Schema changes: If the sender and the receiver use different versions of a schema, this is not detected and can lead to wrong values.

The evaluation on real hardware covers only one ESP32 device, and measurements on other microcontrollers remain future work. Making the buffer size variable as an option and improving streaming performance should allow a wider range of applications.

## 7. Conclusion
This paper presented SparseXML, a lightweight XML parser for embedded use, and reported its features, a comparison with related work, and the results of an evaluation with tests and on real hardware. SparseXML parses XML with only a 1KB buffer and has practical features such as comments and entity processing. It also handles the W3C standard EXI through the same interface, with or without a schema.

In the comparison with a news app on the M5Paper, it parsed a 41KB RSS feed with about 1.2KB of RAM and 5.4KB of code. It is not always the fastest, but it needed the least RAM and code of the three parsers compared, which makes it a strong option for embedded devices that handle messages of a known format.

## 8. References
1. Clark, J., & Expat project. "Expat XML Parser." 1998. https://libexpat.github.io/
2. Thomason, L. "TinyXML." 2000. http://www.grinninglizard.com/tinyxml/
3. Sweet, M. R. "Mini-XML." 2003. https://www.msweet.org/mxml/
4. Schneider, J., Kamiya, T., Peintner, D., & Kyusakov, R. (Eds.). "Efficient XML Interchange (EXI) Format 1.0 (Second Edition)." W3C Recommendation, 11 February 2014. https://www.w3.org/TR/exi/
5. Peintner, D., & Pericas-Geertsen, S. (Eds.). "Efficient XML Interchange (EXI) Primer." W3C Working Draft, 24 April 2014. https://www.w3.org/TR/exi-primer/
6. Ikegami, H. "SparseXML: Minimal XML and EXI parser for microcontrollers." Git repository, 2013–. https://github.com/ikegam/sparsexml
7. Thomason, L. "TinyXML-2." https://github.com/leethomason/tinyxml2
8. Peintner, D. "EXIficient." https://github.com/EXIficient
9. Kyusakov, R. "EXIP: Embeddable EXI Processor in C." https://exip.sourceforge.net/
10. Siemens AG. "OpenV2G." ISO/IEC 15118 and DIN 70121 implementation in C. https://sourceforge.net/projects/openv2g/
11. chargebyte GmbH / EVerest. "cbExiGen." https://github.com/EVerest/cbexigen
12. Jennings, C., Shelby, Z., Arkko, J., Keränen, A., & Bormann, C. "Sensor Measurement Lists (SenML)." RFC 8428, IETF, 2018. https://doi.org/10.17487/RFC8428
13. IEEE. "IEEE Standard for Smart Energy Profile Application Protocol." IEEE Std 2030.5-2018 (superseded by IEEE Std 2030.5-2023). https://standards.ieee.org/ieee/2030.5/11216/
14. XMPP Standards Foundation. "XEP-0322: Efficient XML Interchange (EXI) Format." Version 0.6.0, 2018. https://xmpp.org/extensions/xep-0322.html
15. Käbisch, S., Kuntschke, R., Heuer, J., & Kosch, H. "Efficient Filtering of Binary XML in Resource Restricted Embedded Networks." Proc. WEBIST 2012, pp. 174–182, 2012. https://doi.org/10.5220/0003939001740182
16. Kyusakov, R., Puñal Pereira, P., Eliasson, J., & Delsing, J. "EXIP: A Framework for Embedded Web Development." ACM Transactions on the Web, 8(4), 2014. https://exip.sourceforge.net/publications.html
17. Peintner, D. "Efficient Exchange and Processing of Semi-structured Data in the Embedded Domain." Doctoral thesis, University of Passau, 2014. https://opus4.kobv.de/opus4-uni-passau/files/241/Peintner_Daniel.pdf
18. Fablet, Y., & Peintner, D. (Eds.). "Efficient XML Interchange (EXI) Profile for limiting usage of dynamic memory." W3C Recommendation, 9 September 2014. https://www.w3.org/TR/exi-profile/
19. Sato, Y., Doi, Y., & Teramoto, K. "XML-Less EXIを搭載した家電用通信アダプタの試作および評価" [Prototype and evaluation of a communication adapter for home appliances with XML-Less EXI]. IPSJ Transactions on Consumer Devices & Systems, 2(2), pp. 54–62, 2012 (in Japanese). https://ipsj.ixsq.nii.ac.jp/record/87776/files/IPSJ-TCDS0202007.pdf
20. zorxx. "saxml." ESP-IDF component, https://components.espressif.com/components/zorxx/saxml
21. Veillard, D., et al. "libxml2." https://gitlab.gnome.org/GNOME/libxml2
