# Arquitetura Runtime 1.0

`docs/SPEC-1.0.md` continua sendo a autoridade. O runtime foi separado dos
experimentos 0.7.x e do vertical slice monolítico `codec08.c`.

```
include/runtime/{comum,codificador,decodificador}/
src/runtime/comum/inteiros.c
src/runtime/codificador/{main,estado,seletor,bit_writer,uleb128_writer,codificador}.c
src/runtime/codificador/modos/{raw,const,ap,delta}_encode.c
src/runtime/decodificador/{main,estado,bit_reader,uleb128_reader,decodificador}.c
src/runtime/decodificador/modos/{raw,const,ap,delta}_decode.c
tests/runtime/{unit,reference,conformance,integration,negative,regression,deep}/
```

```
+------------------+       +------------------+
|   CODIFICADOR    | ----> |      COMUM       |
+------------------+       +------------------+
                              ^
+------------------+          |
|  DECODIFICADOR   | ---------+
+------------------+
```

Não há ligação codificador→decodificador ou decodificador→codificador. `comum`
contém apenas constantes, bits inteiros e ZigZag neutro. Writer, ULEB writer,
seletor e encode ficam no lado encoder; reader, ULEB reader, validação e decode
ficam no lado decoder.

O estado é global, controlado e exclusivamente escalar, com reset explícito por
stream. O encoder lê até quatro valores, planeja custos, decide PATH/modo,
escreve e finaliza padding. O decoder reseta, lê ULEB/PATH/modo, valida,
reconstrói e exige padding zero e EOF. Uma futura SPEC 1.1 pode repetir esse
fluxo por blocos `x0..x3`, descartando cada bloco, sem armazenamento proporcional
a N.
