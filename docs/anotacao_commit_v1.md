# Anotação das alterações preparadas para o commit V1

## Objetivo

Este conjunto de alterações adiciona o formato experimental V1 ao compressor AMBTC para a Categoria B. O V1 procura melhorar a reconstrução mantendo o limite físico de 1 bpp por imagem, escolhendo a representação mais vantajosa para cada macrobloco 8×8.

## Principais mudanças

- Criado o formato V1, identificado pela versão 4 do cabeçalho binário.
- Criado o módulo de interpolação de mapas binários 4×4 para 8×8.
- Adicionada a opção `--formato v1` ao encoder.
- Integrado o decoder para reconhecer V1 automaticamente pelo cabeçalho, sem uma opção extra na linha de comando.
- Mantidos os formatos anteriores A0, A1 e V0.
- Adicionada uma suíte de testes específica para V1.
- Atualizados o Makefile, o README e a documentação de arquitetura.

## Seleção de candidatos

Para cada macrobloco 8×8, o encoder avalia:

1. um único tom uniforme;
2. um mapa binário 4×4 interpolado para 8×8;
3. um mapa binário completo 8×8;
4. quatro blocos AMBTC 4×4 detalhados.

Cada candidato é reconstruído e comparado pelo erro quadrático acumulado. A seleção considera o custo em bits e rejeita uma alternativa de mapa quando ela não traz ganho em relação ao detalhamento AMBTC equivalente. O orçamento global é verificado usando o tamanho físico completo do arquivo, incluindo cabeçalho e padding.

## Codificação e decodificação

O V1 usa um prefixo compatível com o custo do V0. O decoder identifica o formato pela versão do cabeçalho e reproduz a mesma regra de interpolação inteira usada pelo encoder. No modo interpolado, os valores da grade 4×4 são calculados para a grade 8×8 e o limiar de 0,5 decide cada bit final. O modo completo transmite os 64 bits do mapa.

As alterações em `src/formato_interno.h`, `src/formato_v0.c`, `src/formato_a0.c` e `src/formato_a1.c` permitem ler o cabeçalho V1 e encaminhar a decodificação sem alterar o comportamento dos formatos legados.

## Arquivos novos

- `include/formato_v1.h`
- `include/interpolacao_mapa.h`
- `src/formato_v1.c`
- `src/interpolacao_mapa.c`
- `tests/test_v1.c`

## Arquivos ajustados

- `apps/encoder.c`
- `Makefile`
- `README.md`
- `docs/arquitetura.md`
- `src/formato_a0.c`
- `src/formato_a1.c`
- `src/formato_interno.h`
- `src/formato_v0.c`

## Validação realizada

A compilação foi feita com GCC usando:

```text
-Wall -Wextra -pedantic -std=c11 -Iinclude
```

A suíte `tests/test_v1.c` foi executada com **184 verificações e 0 falhas**. A execução oficial também percorreu as 39 imagens, concluindo encoder, decoder e avaliador sem falhas. Nessa rodada, a média medida foi de **31,896791 dB de PSNR** e **0,976297 bpp**.

Os arquivos gerados pelo lote (`.bin`, `.pgm` e `resultados.csv`) foram removidos posteriormente da pasta `saidas/v1`, conforme solicitado. Portanto, eles não fazem parte do conjunto de alterações deste commit; permanecem apenas o código, os testes e a documentação do V1.

## Revisão manual

Foram conferidos o contrato do cabeçalho, a simetria encoder/decoder, os limites de dimensões, o cálculo do custo dos candidatos e a preservação dos formatos anteriores. A implementação não adiciona dependências externas à biblioteca padrão C, usando `-lm` somente onde já era necessário para as métricas.
