import com.siemens.ct.exi.core.FidelityOptions;
import com.siemens.ct.exi.core.context.QNameContext;
import com.siemens.ct.exi.core.datatype.*;
import com.siemens.ct.exi.core.grammars.Grammars;
import com.siemens.ct.exi.core.grammars.event.*;
import com.siemens.ct.exi.core.grammars.grammar.*;
import com.siemens.ct.exi.core.grammars.production.Production;
import com.siemens.ct.exi.grammars.GrammarFactory;
import java.io.IOException;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/**
 * Generates the tables of sparsexml-schema.h from an XML Schema:
 *
 *   java -cp exificient-jars SchemaToC.java peer.xsd out/peer_exi
 *
 * writes out/peer_exi.c and out/peer_exi.h, which define the SXMLExiSchema
 * "peer_exi". EXIficient interprets the schema and builds the EXI grammars;
 * this program only numbers and prints them. What the decoder does not
 * support is rejected here, not on the device.
 */
public class SchemaToC {
  static final int MAX_INDEX = 0xFFFF;

  // The options the decoder assumes without SXML_EXI_STRICT
  final FidelityOptions nonStrict = FidelityOptions.createDefault();
  final FidelityOptions strict = FidelityOptions.createStrict();

  final Map<Grammar, Integer> states = new IdentityHashMap<>();
  final List<Grammar> grammars = new ArrayList<>();
  final Map<QNameContext, Integer> names = new LinkedHashMap<>();
  final Map<String, Integer> types = new LinkedHashMap<>();
  final List<String> strings = new ArrayList<>();
  final Set<String> warnings = new LinkedHashSet<>();

  static class Unsupported extends RuntimeException {
    Unsupported(String message) { super(message); }
  }

  int state(Grammar g) {
    Integer id = states.get(g);
    if (id == null) {
      id = grammars.size();
      states.put(g, id);
      grammars.add(g);
    }
    return id;
  }

  int name(QNameContext q) {
    return names.computeIfAbsent(q, k -> names.size());
  }

  int type(Datatype dt) {
    String row = typeRow(dt);
    Integer id = types.get(row);
    if (id == null) {
      id = types.size();
      types.put(row, id);
    }
    return id;
  }

  static String row(String kind, int bits, int first, int count, BigInteger lower) {
    return String.format("{SXML_EXI_TYPE_%s, %d, %d, %d, %s}", kind, bits, first, count, lower);
  }

  static String row(String kind) {
    return row(kind, 0, 0, 0, BigInteger.ZERO);
  }

  final Map<Datatype, Integer> enums = new IdentityHashMap<>();

  String typeRow(Datatype dt) {
    switch (dt.getBuiltInType()) {
      case STRING: return row("STRING");
      case BOOLEAN: return row("BOOLEAN");
      case BOOLEAN_FACET: return row("BOOLEAN_FACET");
      case UNSIGNED_INTEGER: return row("UNSIGNED");
      case INTEGER: return row("INTEGER");
      case DECIMAL: return row("DECIMAL");
      case FLOAT: return row("FLOAT");
      case BINARY_HEX: return row("HEX");
      case BINARY_BASE64: return row("BASE64");
      case NBIT_UNSIGNED_INTEGER: {
        NBitUnsignedIntegerDatatype n = (NBitUnsignedIntegerDatatype) dt;
        BigInteger lower = new BigInteger(n.getLowerBound().toString());
        if (lower.bitLength() > 30) throw new Unsupported("integer range starting at " + lower);
        return row("NBIT", n.getNumberOfBits(), 0, 0, lower);
      }
      case ENUMERATION: {
        EnumerationDatatype e = (EnumerationDatatype) dt;
        Integer first = enums.get(dt);
        if (first == null) {
          first = strings.size();
          enums.put(dt, first);
          for (int i = 0; i < e.getEnumerationSize(); i++) strings.add(e.getEnumValue(i).toString());
        }
        return row("ENUM", e.getCodingLength(), first, e.getEnumerationSize(), BigInteger.ZERO);
      }
      case LIST: {
        Datatype item = ((ListDatatype) dt).getListDatatype();
        if (typeRow(item).matches("\\{SXML_EXI_TYPE_(NBIT|ENUM), 0,.*")) {
          // Items without a single bit: a few bytes could claim billions of them
          throw new Unsupported("list of a type with only one value");
        }
        return row("LIST", 0, type(item), 0, BigInteger.ZERO);
      }
      case DATETIME: {
        int parts;
        switch (((DatetimeDatatype) dt).getDatetimeType()) {
          case gYear: parts = 1; break;
          case gYearMonth: parts = 3; break;
          case date: parts = 7; break;
          case dateTime: parts = 15; break;
          case gMonth: parts = 2; break;
          case gMonthDay: parts = 6; break;
          case gDay: parts = 4; break;
          case time: parts = 8; break;
          default: throw new Unsupported("date type " + dt);
        }
        return row("DATETIME", parts, 0, 0, BigInteger.ZERO);
      }
      default:
        throw new Unsupported("datatype " + dt.getBuiltInType() + " (" + dt.getSchemaType() + ")");
    }
  }

  String event(Production p) {
    Event e = p.getEvent();
    Grammar nextGrammar = p.getNextGrammar();
    switch (e.getEventType()) {
      case START_ELEMENT: {
        StartElement se = (StartElement) e;
        return eventRow("SE", 0, name(se.getQNameContext()), state(se.getGrammar()), state(nextGrammar));
      }
      case ATTRIBUTE: {
        Attribute at = (Attribute) e;
        try {
          return eventRow("AT", type(at.getDatatype()), name(at.getQNameContext()), 0, state(nextGrammar));
        } catch (Unsupported u) {
          throw new Unsupported("attribute " + at.getQName() + ": " + u.getMessage());
        }
      }
      case CHARACTERS:
        return eventRow("CH", type(((DatatypeEvent) e).getDatatype()), 0, 0, state(nextGrammar));
      case END_ELEMENT:
        return eventRow("EE", 0, 0, 0, 0);
      case END_DOCUMENT:
        return eventRow("ED", 0, 0, 0, 0);
      default:
        // Decoding stops only if a message really uses it
        warnings.add(e.getEventType() + " is not supported");
        return eventRow("UNSUPPORTED", 0, 0, 0, 0);
    }
  }

  static String eventRow(String kind, int type, int name, int child, int next) {
    if (type > 0xFF || name > MAX_INDEX || child > MAX_INDEX || next > MAX_INDEX) {
      throw new Unsupported("schema with this many types, names or states");
    }
    return String.format("{SXML_EXI_EVENT_%s, %d, %d, %d, %d}", kind, type, name, child, next);
  }

  static int bitsFor(int n) {
    return n <= 1 ? 0 : 32 - Integer.numberOfLeadingZeros(n - 1);
  }

  static String literal(String s) {
    StringBuilder out = new StringBuilder("\"");
    for (byte b : s.getBytes(StandardCharsets.UTF_8)) {
      if (b >= 0x20 && b < 0x7F && b != '"' && b != '\\' && b != '?') out.append((char) b);
      else out.append(String.format("\\%03o", b & 0xFF));
    }
    return out.append('"').toString();
  }

  String generate(Grammars g, String id, String source) {
    StringBuilder stateRows = new StringBuilder();
    StringBuilder eventRows = new StringBuilder();
    int eventCount = 0;

    state(g.getDocumentGrammar().getProduction(0).getNextGrammar());  // After SD
    for (int i = 0; i < grammars.size(); i++) {  // Grows while printing
      Grammar grammar = grammars.get(i);
      int n = grammar.getNumberOfEvents();
      GrammarType kind = grammar.getGrammarType();
      String escape = "SXML_EXI_ESCAPE_NON_STRICT";
      if (kind == GrammarType.DOCUMENT || kind == GrammarType.SCHEMA_INFORMED_DOC_CONTENT ||
          kind == GrammarType.DOC_END) {
        escape = "0";
      } else if (grammar instanceof SchemaInformedFirstStartTagGrammar) {
        SchemaInformedFirstStartTagGrammar first = (SchemaInformedFirstStartTagGrammar) grammar;
        if (first.isTypeCastable() || first.isNillable()) {
          escape += " | SXML_EXI_ESCAPE_STRICT";
        }
      }
      if (!escape.equals("0") && nonStrict.get2ndLevelEventCode(EventType.END_ELEMENT_UNDECLARED, grammar) == 0) {
        // Non-strict encoders use it for empty elements
        escape += " | SXML_EXI_ESCAPE_END(" + bitsFor(nonStrict.get2ndLevelCharacteristics(grammar)) + ")";
      }
      // The decoder computes the length of event codes from these flags
      if (nonStrict.get1stLevelEventCodeLength(grammar) != bitsFor(n + (escape.contains("NON_STRICT") ? 1 : 0)) ||
          strict.get1stLevelEventCodeLength(grammar) != bitsFor(n + (escape.contains("ESCAPE_STRICT") ? 1 : 0))) {
        throw new Unsupported("event codes of " + grammar);
      }
      if (n > 0xFF || eventCount > MAX_INDEX) throw new Unsupported("schema with this many events");
      stateRows.append(String.format("  {%d, %d, %s},  // %d\n", eventCount, n, escape, i));
      for (int code = 0; code < n; code++) {
        eventRows.append("  ").append(event(grammar.getProduction(code))).append(",\n");
        eventCount++;
      }
    }

    StringBuilder out = new StringBuilder();
    out.append("// Generated from ").append(source).append(" by tools/SchemaToC.java, do not edit\n");
    out.append("#include \"sparsexml-schema.h\"\n\n");
    out.append("static const SXMLExiState states[] = {\n").append(stateRows).append("};\n\n");
    out.append("static const SXMLExiEvent events[] = {\n").append(eventRows).append("};\n\n");
    out.append("static const SXMLExiType types[] = {\n");
    if (types.isEmpty()) out.append("  ").append(row("STRING")).append(",\n");
    for (String t : types.keySet()) out.append("  ").append(t).append(",\n");
    out.append("};\n\nstatic const char* const names[] = {\n");
    for (QNameContext q : names.keySet()) out.append("  ").append(literal(q.getLocalName())).append(",\n");
    out.append("};\n\nstatic const char* const strings[] = {\n");
    for (String s : strings) out.append("  ").append(literal(s)).append(",\n");
    out.append("  0\n};\n\n");
    out.append("const SXMLExiSchema ").append(id)
       .append(" = {states, events, types, names, strings, ").append(names.size()).append("};\n");
    return out.toString();
  }

  public static void main(String[] args) throws Exception {
    if (args.length != 2) {
      System.err.println("usage: SchemaToC schema.xsd output-name");
      System.exit(2);
    }
    Path base = Paths.get(args[1]);
    String id = base.getFileName().toString();
    if (!id.matches("[A-Za-z_][A-Za-z0-9_]*")) {
      System.err.println("error: '" + id + "' is not a C identifier");
      System.exit(2);
    }
    SchemaToC generator = new SchemaToC();
    try {
      Grammars g = GrammarFactory.newInstance().createGrammars(args[0]);
      String code = generator.generate(g, id, Paths.get(args[0]).getFileName().toString());
      Files.write(Paths.get(args[1] + ".c"), code.getBytes(StandardCharsets.UTF_8));
      String guard = id.toUpperCase(Locale.ROOT) + "_H";
      Files.write(Paths.get(args[1] + ".h"), (
          "// Generated by tools/SchemaToC.java, do not edit\n#ifndef " + guard + "\n#define " + guard +
          "\n\n#include \"sparsexml.h\"\n\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n" +
          "extern const SXMLExiSchema " + id +
          ";\n\n#ifdef __cplusplus\n}\n#endif\n\n#endif\n").getBytes(StandardCharsets.UTF_8));
    } catch (Unsupported u) {
      System.err.println("error: not supported: " + u.getMessage());
      System.exit(1);
    }
    for (String w : generator.warnings) System.err.println("warning: " + w);
  }
}
