# Cauê — auditoria, ideias e experimentos do compressor

> Antes de começar qualquer tarefa ou abrir uma sessão com IA, leia o [SKILL.md](SKILL.md). Depois, consulte o documento do desafio e os arquivos relacionados à tarefa.

Enunciado resumido no [documento do desafio](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/desafio.md). Consulte também a [arquitetura](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md) e o [README](../../README.md).

> **Leitura do histórico:** a auditoria abaixo descreve o commit `acd8095` e preserva as observações da época; caminhos em `legacy/`, estado do `.gitignore` e pendências mencionados nela podem ter mudado. Antes de qualquer tarefa, confira o checkout, o PDF e os commits atuais.

## Auditoria histórica da branch `trabalho-final`

A auditoria parte do commit `acd8095dbfd7f0b0112ff11ae1481986db6c3cd5` (`chore: organiza a estrutura do trabalho final`). O `origin` aponta para `https://github.com/ccauepereira/sensor-data` e `git ls-remote origin refs/heads/trabalho-final` confirmou o mesmo hash. Na revisão do plano de limpeza, o checkout estava alinhado ao remoto. Os dois guias já existiam como arquivos sem rastreamento e os diffs da árvore rastreada e do índice estavam vazios. O arquivo local ignorado `fix_ternary.patch` já existia. As decisões abaixo se apoiam na leitura dos fontes da base. A coluna de testes descreve verificações propostas para o novo compressor.

| Arquivo e função | O que faz hoje | Decisão para o AMBTC | Motivo e evidência | Exemplo de teste |
|---|---|---|---|---|
| [`bit_writer.c`, linhas 3–5](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/codificador/bit_writer.c), `writerResetar`, `writerBits`, `writerFinalizar` | Recebe um `FILE *` no reset e campos `int` de 0 a 16 bits. Escreve MSB primeiro dentro do campo e do byte, completa byte parcial com zeros nos bits baixos e conta bits lógicos e físicos. | **Reaproveitar com adaptação** | Mantenha o acumulador e o padding. Use contexto por arquivo, inteiros sem sinal, larguras explícitas e erro quando o valor não cabe. Hoje largura ou valor negativo e largura acima de 16 sinalizam erro. Bits altos de valor não representável são descartados, pois o laço só visita as posições pedidas. Os globais `encArquivo`, `encWriter*`, `encPadding` e `encPhysical` acoplam o writer ao codec. `fputc` marca erro mas o contador incrementa mesmo assim. O fechamento é do chamador. Propague falhas de escrita e fechamento antes de aceitar o arquivo. Mapas maiores podem ser escritos em partes. | Escreva `101` (3 bits) e `11` (2) e confira `B8` em disco. Rejeite 8 em 3 bits e verifique escrita intercalada em dois contextos. |
| [`bit_reader.c`, linhas 4–6](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/decodificador/bit_reader.c), `readerResetar`, `readerBits`, `readerFinalizar` | Recebe `FILE *` e largura de 0 a 16 bits, devolve o inteiro em ordem MSB ou `-1` em erro. EOF durante um campo vira `CODEC_ERR_EOF`. Finalizar consome os bits restantes do último byte, exige zeros e rejeita qualquer byte extra, inclusive zero. | **Reaproveitar com adaptação** | Mantenha o leitor incremental e as duas verificações finais. Use contexto local e erros próprios. Hoje `decReader*`, `decArquivo` e `decError` são globais. Um erro de E/S se confunde com truncamento durante o campo e pode parecer EOF limpo no fim, pois falta `ferror`. Byte extra pode sobrescrever erro de padding. A API nova precisa distinguir esses casos. | Leia 3 e 2 bits de `B8`. Peça 9 bits de um arquivo de 1 byte. Depois de ler 5 bits, rejeite `B9` por padding e `B8 00` por sobra. |
| [`inteiros.c`, linhas 3–6](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/comum/inteiros.c), `runtimeBitsUnsigned`, `runtimeBitsStates`, `runtimeZigzag`, `runtimeUnzigzag` | As duas primeiras calculam a largura de um valor não negativo e a largura para indexar `states` estados. Zigzag e inversa representam deltas pequenos. São funções puras. O seletor e `decodeAp` usam `runtimeBitsStates`. | **Reaproveitar diretamente** | `runtimeBitsUnsigned` e `runtimeBitsStates` podem entrar com o domínio atual se um modo variável precisar calcular larguras. No AMBTC fixo as larguras são constantes. Zigzag fica como referência para futura predição de tons, com domínio e representação definidos pelo novo contrato. | Confira `runtimeBitsUnsigned(255) == 8` e `runtimeBitsStates(1) == 0`, `(3) == 2`. |
| [`codificador.c`, linha 6](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/codificador/codificador.c), [`decodificador.c`, linhas 7–9](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/decodificador/decodificador.c), [`seletor.c`, linhas 6–10](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/codificador/seletor.c) e [`spec_1_0.h`, linhas 4–21](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/include/runtime/comum/spec_1_0.h) | O runtime recebe de 1 a 4 escalares de 8 bits por `codificadorDefinirEntrada`. Escreve `N` em ULEB128 (um byte nesse perfil), flag de caminho, ID de dois bits no caminho adaptativo e dados do modo. RAW guarda os valores. CONST guarda um. AP guarda o primeiro e a diferença codificada. DELTA guarda o primeiro, largura e deltas. O decoder reconstrói os mesmos escalares no estado global. | **Deixar no legado** | Protocolo sem dimensões, `maxval`, lado de bloco ou mapa de pixels. Os modos e o seletor procuram representar uma sequência sem perdas. O AMBTC representa 16 pixels espaciais por bloco 4×4 com dois tons e bitmap, e o arquivo precisa reconstruir uma imagem inteira. Reaproveite a ideia de separar planejamento e empacotamento. ULEB128 e a seleção por menor custo puro podem ficar fora da referência. | Teste o novo cabeçalho com dimensões e lado do bloco, e o payload com os 16 pixels da Figura 3. |
| [`codec08.c`, linhas 32–81 e 134–169](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/codec08.c), `codecEncode`, `codecDecode` e CLIs [0.8](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/apps/codificador.c) e [1.0](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/runtime/codificador/main.c) | A versão 0.8 grava `N` fixo em 8 bits e depois a flag, ID quando aplicável e modos escalares. Abre e fecha `comprimido.bin` internamente e mantém globais. Ambos os CLIs leem números da entrada padrão no codificador e escrevem números no terminal no decodificador, com nome de arquivo fixo. O Makefile usa os `main.c` do runtime nos executáveis e `codec08.c` em teste próprio. | **Deixar no legado** | O formato completo e as CLIs têm finalidade diferente. Para E/S bit a bit, adapte a versão dedicada do runtime 1.0. Para o Lab, implemente CLIs por caminhos e erros claros e saída PGM para o decoder. | Comprima dois PGMs para saídas distintas e decodifique cada um passando somente o binário e o caminho de saída. |
| [`custos.c`, linhas 46–175](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/custos.c) e [`main.c`, linhas 26–91](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/main.c), `custoRaw`, `custoConst`, `custoAp`, demais custos e `main` | Custos recebem até quatro escalares e devolvem bits estimados ou status de inaplicabilidade/perfil. O simulador aceita `N` e valores 0–255, divide a sequência em grupos de até quatro e imprime custos e mínimo por bloco. | **Usar como referência** | Copie a ideia de precificar alternativas, distinguindo modo válido e inaplicável. As fórmulas, incluindo paleta e RLE do legado, têm o perfil escalar como pressuposto. O novo seletor precisa comparar erro da reconstrução e custo completo dos modos AMBTC sob o orçamento da imagem. | Compare os bits previstos e os efetivamente escritos para cada modo PGM com mapa pequeno e ID conhecido. |
| [`benchmark.c`, linhas 335–367 e 515–552](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/benchmark.c), `process_block`, `runDataset` e `runExaustivo` | Gera corpus determinístico, reinicia o estado do gerador e das tabelas de contagem e soma os menores custos intrínsecos por grupo de 2 a 4 escalares. Reporta redução, BPB em bits por byte de entrada e razão estimada. O custo intrínseco prescinde de cabeçalho, IDs e padding de arquivo. | **Usar como referência** | Vale repetir entradas, registrar parâmetros e usar casos de controle determinísticos. Medir imagem exige executar encoder e decoder, ler os bytes em disco e comparar pixels. | Em um PGM constante, registre MSE, PSNR e bpp calculado pelo tamanho real, incluindo o cabeçalho. |
| [`fase074rb.c`, linhas 278–337](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/src/fase074rb.c), `evalStream`, `trainPrefix`, `reportConfig` e `reportDynamic` | Acumula custo e frequência em globais sobre corpus sintético de treino e holdout. Compara IDs de tamanho fixo ou prefixos, cenários de cabeçalho, escolha de tamanho e bypass. `reportConfig` e `reportDynamic` estimam bits lógicos e arredondam por stream para múltiplo de 8. | **Usar como referência** | Vale discriminar custo de cabeçalho, modo, dados e alinhamento. `STORAGE` vem da simulação e depende das hipóteses de cada cenário. O relatório emite avisos de prefixo acima do limite do próprio programa. | Para um binário de imagem, compare `ceil(bits_logicos / 8)` com os bytes efetivamente gravados. |
| [`test_primitives.c`, linhas 8–22](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/runtime/unit/test_primitives.c) e [`testes_codec08.c`, linhas 4–34](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/testes_codec08.c), `ulebCase`, `crossCase`, `paddingCase`, `testVector` | As primitivas conferem `A5` e bytes ULEB128 exatos, número de bits de padding, ida e volta de campos cruzando bytes e ULEB inválido. `testVector` compara bytes e a sequência reconstruída. `codecBitIoSelfTest` faz ida e volta de campos e lê zeros do padding. | **Usar como referência** | Preserve o padrão de verificar bytes independentes, limites de campo e determinismo. Cada vetor de codec e ULEB tem valores esperados do protocolo anterior. A ida e volta sozinha pode aceitar uma ordem de bits errada compartilhada pelos dois lados. | Compare a escrita de um bloco AMBTC com os quatro bytes calculados abaixo. Teste a leitura desses mesmos bytes montados sem o encoder. |
| [`test_conformance.c`, linhas 10–23](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/runtime/conformance/test_conformance.c), [`test_hostile.c`, linhas 5–21](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/runtime/negative/test_hostile.c), [`test_deep.c`, linha 9](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/runtime/deep/test_deep.c) e [`oracle.c`](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/runtime/reference/oracle.c) | `golden` compara bytes e valores decodificados. A suíte de entradas inválidas monta binários conhecidos, corta bytes, altera padding e insere sobras. Algumas mutações continuam válidas. `deepCase` compara a seleção com `referenceSelect` e reconstrói em memória com `decodificadorReconstruirSemantico`. | **Usar como referência** | Copie a estratégia de oráculo independente, testes de fronteira e entradas construídas diretamente. As suítes profunda e exaustiva do runtime verificam semântica e seleção, com cobertura de disco nos testes de conformidade e nas entradas inválidas. | Monte um cabeçalho AMBTC e varie assinatura, versão, dimensão, modo, fim prematuro e sobra. Confira pixels esperados em cada caso válido. |
| [`testes.c`](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/testes.c), [`testes_adicionais.c`](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/testes_adicionais.c), [`testes_benchmark.c`, linhas 7–101](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/testes_benchmark.c) e [`testes_fase074rb.c`](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/tests/testes_fase074rb.c) | Conferem fórmulas, extremos e domínios de custos. O benchmark testa gerador, reprodutibilidade e contagens. A fase 0.7.4 verifica funções de simulação, paletas e prefixos. | **Usar como referência** | Reutilize o desenho de casos-limite e teste de reprodutibilidade. Os números de referência dessas suítes se aplicam ao modelo de custos de sensores. | Num caso de modo e mapa conhecidos, compare bits previstos e em disco. Rode duas vezes com os mesmos parâmetros e confira o mesmo binário. |
| `pgm.c` de `pgm.zip`, `readPGMImage` (35–87), `writePGMImage` (89–106) | Lê P2 com `fscanf` e P5 com `fread` em um buffer linear. Abre com `r`, testa só o primeiro caractere da assinatura, presume separadores com `fseek` e só trata comentários logo após pular um byte da assinatura. O escritor abre com `wb` e sempre grava P5 com `maxval = 255`. | **Usar como referência** | Vale a estrutura de metadados e buffer, a ordem do raster e a escrita com `fwrite`. Refaça o parser e o controle de erros. As dimensões, a alocação, os retornos de `fscanf`, `fread`, `fprintf`, `fwrite`, `fseek` e `fclose`, o tipo e a faixa das amostras carecem de validação. `ferror` após `fscanf` deixa erros de conversão passarem. O laço de comentário espera LF mesmo em EOF e `char` perde a distinção portátil entre byte e EOF. Use `rb` também na leitura, valide `maxval` e delimite o início do raster sem consumir o primeiro pixel. Libere o buffer. | P2 com comentários entre tokens, P5 iniciado por `23 0A`, comentário antes de EOF, raster curto, `maxval` 0/256, pixel acima do limite e falha de escrita. |
| `LerDiretorio.zip`, `ler.c`, `main` (6–30) e `ttime.c`, `main` (6–34) | `ler.c` imprime entradas de `./images` via `opendir/readdir/closedir`, incluindo entradas que não são imagens. `ttime.c` usa `clock()` em um laço artificial cujo contador esgota na primeira iteração. | **Usar como referência** | A listagem depende de `dirent.h` (POSIX, fora da biblioteca padrão de C). Para lote, use uma lista determinística de nomes no roteiro de avaliação, mantendo as CLIs em C padrão. `clock()` mede CPU e o laço não comprova o limite de tempo por imagem. | Passe um caminho oficial a cada executável e cronometre externamente o tempo decorrido do encoder por imagem. |

### Verificações executadas

Na auditoria inicial, usei cópias temporárias do commit-base obtidas com `git archive HEAD`, no Linux com GCC 13.3.0 e as opções C11 do Makefile.

| Comando | Resultado e artefatos |
|---|---|
| `make -j4 check-all` e `make check-all` | Ambos passaram. A execução serial confirma as suítes sem disputa pelo `comprimido.bin`, nome compartilhado entre `check` e `check-runtime`. Foram 48 testes básicos, 720.966 verificações adicionais, 98 de primitivas, 364.160 de conformidade, 273 de entradas inválidas e 434.832 profundas, sem falhas. Passaram também as verificações de codec08, benchmark, fase074rb e as entradas CLI negativas. A compilação gerou executáveis legados e as suítes gravaram `codec-bit-test.bin`, `runtime-test.bin` e `comprimido.bin`. |
| `make check-xdeep` | 16.777.216 casos sem falha. O teste percorre triplas e usa o oráculo e a reconstrução em memória. |
| `./benchmark > benchmark.txt`, `./fase074rb > fase074rb.txt` e `printf '4 100 101 102 103\n' \| ./simulador > simulador.txt` | Rodaram em diretório inicialmente vazio, com executáveis chamados por caminho absoluto. Surgiram os três relatórios de texto. No primeiro dataset com grupos de 2, `benchmark` estimou 48.000 bits para 12.000 bytes de entrada. `fase074rb` saiu com código 0 e imprimiu duas linhas `BUG;MAX_LENGTH=9`. `trainPrefix` apenas imprime o aviso quando excede 8. Isso limita o uso do relatório como validação de prefixos. |
| `printf '4 100 101 102 103\n' \| ./codificador`, `./decodificador`, `od -An -tx1 comprimido.bin`, `wc -c comprimido.bin` | O runtime gravou **4 bytes** (`04 4C 88 80`), recuperou `100 101 102 103` e reportou modo AP, 26 bits lógicos e 6 de padding. O valor em disco coincide com os 32 bits físicos reportados. |
| `gcc -Wall -Wextra -pedantic -std=c11 pgm.c -o exemplo` e `timeout 1s ./exemplo entrada.pgm saida.pgm` com arquivos de 2×1 | O exemplo compilou com aviso de variável `ch` não usada no escritor. P2 de `maxval = 31` saiu como P5 de `maxval = 255`. O P5 válido preservou `23 0A`. O P5 com um byte a menos retornou 0 e gravou uma imagem de saída, apesar da leitura incompleta. Um comentário sem LF encerrou pelo timeout (124). |

Na revisão do plano de limpeza, repeti `make check-all` em série e `make check-xdeep` em nova cópia temporária do mesmo commit, com GCC 13.3.0. Ambos retornaram 0 e confirmaram as respectivas contagens da tabela. Repeti também a ida e volta do CLI com `4 100 101 102 103` e conferi os mesmos quatro bytes em disco. A evidência cobre o legado de sensores. Os testes de imagem descritos no plano dependem dos módulos PGM e AMBTC.

Após retirar a compilação do legado do alvo padrão, confirmei em uma cópia temporária que `make` só imprime a ajuda. `make check-all` e `make check-xdeep` passaram novamente com as mesmas contagens.

### Anexos verificados

- **Lote oficial.** Conferi os ZIPs com Python (`zipfile.testzip()`, cabeçalhos e comprimento do raster) e comparei `imagens_pgm(1).zip` com `imagens_pgm.zip` byte a byte. São a mesma cópia, com 39 P5 de `maxval = 255`, distribuídos em 14 de 256×256, 22 de 512×512 e 3 de 1024×1024. Há comentários em quatro cabeçalhos. Em `4.2.07.pgm` e `5.2.10.pgm` o primeiro comentário começa na mesma linha de `P5`. Os quatro comentados, incluindo `4.1.05.pgm` e `5.1.14.pgm`, têm um LF extra após os `largura × altura` bytes de raster. Os demais têm comprimento exato. O lote serve de referência oficial.
- **Exemplos com ruído.** Comparei os cinco PGMs de `images.zip` com os respectivos arquivos dentro de `LerDiretorio.zip`, por nome e conteúdo byte a byte. Os cinco pares são iguais. Todos são P5 de `maxval = 255` e têm um LF após o raster. Use esses arquivos como casos adicionais e mantenha a política de bytes finais do PGM separada da validação estrita do bitstream comprimido.
- **Origem e exemplos.** O `README.txt` descreve a origem TIFF, a conversão para cinza de 8 bits com ImageMagick e a inserção manual de comentários. Use o ZIP oficial na avaliação, pois o volume público tem 44 imagens. Nesta rodada, `images.zip` e `LerDiretorio.zip` foram localizados: os cinco pares de PGM têm nomes correspondentes e SHA-256 idêntico; foi extraído apenas `images.zip`. [USC SIPI, volume Miscellaneous](https://sipi.usc.edu/database/database.php?volume=misc)

### Organização local dos dados e teste PGM (6/12/2026)

Os diretórios de dados e saídas não existiam no checkout. Foram criados `dados/oficiais/`, `dados/exemplos/`, `dados/testes/`, `saidas/bitstreams/` e `saidas/reconstruidas/`. Extraí os PGMs de `~/Downloads/imagens_pgm(1).zip` e `images.zip` sem conversão; os nomes, tamanhos e SHA-256 dos membros dos ZIPs conferiram com os arquivos extraídos. Os arquivos originais ZIP não foram editados. O ZIP oficial tem 9.836.330 bytes; os arquivos extraídos somam 9.831.126 bytes. `images.zip` tem 721.906 bytes e seus cinco PGMs somam 721.028 bytes. `LerDiretorio.zip` tem 790.546 bytes, mas seus cinco PGMs são duplicatas byte a byte e não foram extraídos em paralelo.

Comandos executados na raiz:

```sh
make build/test_pgm
make check-pgm
find dados/oficiais dados/exemplos -type f -name '*.pgm' -print0 | sort -z | xargs -0 ./build/test_pgm
```

`make check-pgm` passou com 87 verificações e nenhuma falha. O lote passou com 44 arquivos, 131 verificações no total e zero falhas. Todos foram identificados como P5 com `maxval=255`: 14 oficiais 256×256, 22 oficiais 512×512, 3 oficiais 1024×1024; exemplos: três 256×256 e dois 512×512. Quatro oficiais têm comentários no cabeçalho (`4.1.05.pgm`, `4.2.07.pgm`, `5.1.14.pgm`, `5.2.10.pgm`) e exatamente esses quatro têm um LF adicional após o raster. Os cinco exemplos têm um LF adicional; quatro têm comentários. Em 29 oficiais o pixel máximo é menor que o `maxval` declarado; isso não torna o PGM inválido, pois `maxval` define o limite da amostra e não precisa ser atingido. O teste leu todos sem alteração dos originais.

Para reproduzir, obtenha os dois ZIPs na distribuição da disciplina e extraia apenas `*.pgm` para `dados/oficiais/` e `dados/exemplos/`, respectivamente. Os originais não foram incluídos no Git: o tamanho foi medido, mas não foi possível confirmar uma licença ou um canal público estável para distribuir os PGM preparados. O `.gitignore` deixa os dados locais fora do commit. Os `.gitkeep` mantêm os diretórios; `dados/testes/` continua vazio, pois a suíte PGM existente já cria e remove fixtures pequenas em `build/`. Saídas futuras em `saidas/` e `resultados.csv` continuam visíveis ao Git para a entrega.

No início desta rodada, o único trabalho local não rastreado era `include/ambtc.h` e `src/ambtc.c`, que implementam o núcleo AMBTC 4×4 em andamento. Inspecionei a API e as regras declaradas (ordem de pixels, mapa de 16 bits, classificação pela média e médias dos grupos); não alterei nem compilei esses arquivos para preservar o trabalho do Gemini e evitar interferência enquanto o módulo está em andamento.

### Estado e decisões para a equipe

Os módulos de **bitstream** (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`), **PGM** (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`) e o núcleo **AMBTC de um bloco 4×4** (`include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`) já estão **implementados e testados** via `make check` no [Makefile](../../Makefile) (detalhes em [`docs/bitstream.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/bitstream.md), [`docs/pgm.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md) e [`docs/ambtc.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/ambtc.md)). Os demais módulos (formato binário completo da imagem, executáveis `encoder`, `decoder`, `avaliador`, métricas e testes ponta a ponta) permanecem **pendentes**. Limiar de menor erro, quantização de tons, blocos adaptativos e filtro aprendido por imagem continuam registrados apenas como **ideias futuras** a testar depois da versão básica (sem ganhos de PSNR ou bpp presumidos antes de medições reais).

- **O que entra primeiro.** Feche as interfaces e o contrato binário com assinatura, versão, dimensões, `maxval` ou faixa declarada, tamanho de bloco, ordem de pixels e campos, ordem de bytes, padding, parâmetros e validação de EOF. A ordem proposta para implementar e validar esses módulos está no plano abaixo.
- **O que fica no legado.** Codec08, protocolo e CLIs 1.0, ULEB128 do perfil, modos RAW/CONST/AP/DELTA, simuladores, fórmulas de custo e vetores específicos de sensores. Preserve a comparação de custo e a estratégia de testes como referência.
- **O que precisa ser escrito do zero.** PGM com validações, aritmética AMBTC em blocos inteiros, cabeçalho e representação de imagem, CLIs de encoder/decoder por caminhos, métricas e `resultados.csv`. Para o avaliador, valide dimensões, calcule MSE com acumulador capaz de somar até `1024² × 255²`, trate PSNR infinito com MSE zero e use o tamanho integral do arquivo para bpp. Depois, calcule bpp máximo e PSNR médio do lote e meça tempo do encoder por imagem. Adicione testes unitários, entradas inválidas e integração. Razão de compressão e RMSE são métricas adicionais previstas na arquitetura.
- **Ajustes de contrato diante do PDF.** A arquitetura (§§2.3, 2.6 e 3.1) contempla padding de blocos parciais e troca os nomes dos tons. A §2.3 do enunciado trabalha com imagem quadrada e blocos inteiros compatíveis, e a §2.1 define `a` alto e `b` baixo. Na §2.5, a arquitetura prevê a opção de diretório/lote para o avaliador. O fluxo por imagem e a linha de CSV estão nas §§2.3 e 3.3 do PDF. Use o fluxo por imagem como referência e trate lote, RMSE e razão de compressão como extensões. A §4 da arquitetura sugere estudar um filtro de treino separado sem mudar o bitstream. A proposta do Cauê ajusta por imagem e requer sinalizar o peso no arquivo de uma variante experimental. A nota do README sobre a ausência do PDF é da reorganização inicial. A auditoria já pôde consultá-lo.
- **Validação PGM diante dos anexos.** A §4 do PDF diz que `maxval` deve coincidir com a maior amostra, mas, por exemplo, `house.pgm` declara 255 e chega a 238. Use `maxval` como limite, conforme Netpbm. Para compatibilidade com os quatro arquivos oficiais, proponha aceitar LF final depois de ler o raster completo e validar os demais excedentes conforme decisão da equipe com o professor. `P2` ainda precisa de fixtures próprias. [Especificação PGM do Netpbm](https://netpbm.sourceforge.net/doc/pgm.html)
- **Arquivos de compilação e entrega.** As regras antigas `test_*` e `encoder` também escondiam fontes. A compilação passa a ignorar os executáveis conhecidos na raiz e os futuros binários de teste em `build/`. Os temporários `.bin` seguem ignorados fora de `saidas/bitstreams/`. Bitstreams da entrega, PGMs reconstruídos e `resultados.csv` podem ser incluídos. [`.gitignore`](../../.gitignore)

### Plano de limpeza

O uso restrito de ponteiros e vetores na etapa anterior ajuda a explicar a organização em variáveis escalares e globais. O legado já usa ponteiros `FILE *` para E/S. O limite de quatro valores é também parte do formato de sensores, como mostra `SPEC_PROFILE_N_MAX` em [`spec_1_0.h`](https://github.com/ccauepereira/sensor-data/blob/cdb55d4b073f7179c71b5bc36f2c064049867986/include/runtime/comum/spec_1_0.h). Trocar escalares por vetores em um módulo novo permite percorrer blocos com o tamanho e a geometria da imagem.

1. **Adaptar o escritor e o leitor de bits primeiro.** Use uma `struct` por fluxo para reunir o `FILE *`, o byte parcial, o número de bits usados ou restantes, os contadores e o estado de erro. Receba um ponteiro para essa instância nas operações. Isso substitui dependências em `encWriter*` e `decReader*` e permite intercalar dois arquivos sem misturar estado. Preserve a lógica de deslocamento e preenchimento. Valide a largura e o valor antes de escrever, e trate truncamento, padding, bytes extras e erro de E/S separadamente na leitura. Valide primeiro o vetor conhecido de bytes e os casos negativos.
2. **Criar a representação da imagem e do bloco.** `codificadorDefinirEntrada` e `decodificadorDefinirSaida` trabalham com posições fixas em `encX0…encX3` e `decOut0…decOut3`. No AMBTC, uma `struct` de imagem pode reunir dimensões, `maxval` e um buffer linear de pixels. Com um ponteiro para o raster, a largura como passo e a origem do bloco, o núcleo consegue percorrer 4×4 e 8×8 pelos mesmos laços. Use vetor temporário quando o algoritmo precisar ordenar amostras. Represente tons e mapa em uma `struct` de bloco e grave os campos individualmente conforme o contrato, evitando depender do alinhamento da memória. Teste o bloco 4×4 da Figura 3 antes da integração.
3. **Reaproveitar a estratégia dos testes e integrar as CLIs.** `testVector` e `golden` passam bytes esperados como uma lista de escalares. Em `tests/`, use vetores de bytes com comprimento explícito, idealmente agrupados numa `struct` de caso de teste junto com entrada e saída esperada. Isso permite percorrer casos de tamanhos diferentes com a mesma comparação. Use também arquivos truncados e com sobras preparados independentemente do encoder. Ligue PGM, AMBTC e bitstream nos executáveis e compare o tamanho em disco e os pixels pelo avaliador.
4. **Mudar uma variável por experimento.** Meça primeiro o corte pela média. Compare o limiar de menor erro sob o mesmo formato e só depois varie a precisão dos tons ou os modos por bloco. Para o experimento adaptativo, um vetor de candidatos por bloco pode registrar erro e bits, incluindo os IDs. Isso aplica ao AMBTC a ideia de comparar alternativas de `codificadorPlanejar` e dos simuladores, que hoje selecionam pela taxa exigida para preservar os escalares. As funções puras de largura de inteiros só entram se algum campo variável precisar delas. Por fim, teste a restauração com buffer inicial somente para leitura e sinalização do peso no binário, sob o mesmo orçamento de bytes da versão que refina os blocos.

### Dependências antes da limpeza

A tabela seguinte documenta os alvos e arquivos existentes na auditoria anterior. Eles foram removidos da árvore ativa e permanecem no histórico.

A reorganização moveu os fontes, cabeçalhos e testes anteriores para `legacy/` sem mudar seu conteúdo. A origem é `origin/fase-1.0-runtime-hardening`, commit `cdb55d4b073f7179c71b5bc36f2c064049867986`. Consulte os caminhos originais com, por exemplo, `git show cdb55d4:src/runtime/codificador/bit_writer.c`, sem precisar trocar de branch. [Árvore de origem no GitHub](https://github.com/ccauepereira/sensor-data/tree/cdb55d4b073f7179c71b5bc36f2c064049867986)

| Componente | Dependências no Makefile e nos testes | Decisão |
|---|---|---|
| `bit_writer.c`, `bit_reader.c` e cabeçalhos `writer.h`/`reader.h` | O par entra em `ENC_LIB`/`DEC_LIB`. `testes-runtime-primitives` lista as primitivas, os dois módulos de estado e ULEB128 explicitamente. Conformidade, testes profundos e exaustivos vinculam as duas bibliotecas. O teste de entradas inválidas usa `DEC_LIB`. | **Adaptar primeiro.** Preserve a ordem dos bits e o preenchimento em um contexto por arquivo. Leve a estratégia dos vetores de bytes, dos campos que cruzam bytes e dos testes de truncamento e padding. Os testes novos devem poder exercitar o contexto sem carregar o protocolo de sensores. |
| `inteiros.c`, `seletor.c`, `custos.c`, `benchmark.c` e `fase074rb.c` | As funções de inteiros entram em `COMMON_RUNTIME`, e o seletor em `ENC_LIB`. `custos.c` atende o simulador, testes básicos e adicionais e ambos os benchmarks. `benchmark-check` usa `testes_benchmark` e `rb-check` usa `testes-fase074rb`. | **Referência para melhorias.** Use a ideia de comparar custos de modos e de medir a diferença entre bits úteis e físicos. Para imagens, associe a cada candidato seu erro quadrático e custo real de sinalização. As fórmulas de sensores seguem com suas suítes. |
| `legacy/apps/{codificador,decodificador}.c`, `codec08.c` e `codec08.h` | Os dois CLIs 0.8 só dependem da interface de `codec08` e ficam fora dos alvos atuais. O par que `make codec` compila vem dos `main.c` do runtime 1.0. `codec08.c` e seu cabeçalho ainda são usados por `testes-codec08`, chamado por `check`. | **Fora da estrutura do AMBTC.** Os CLIs 0.8 podem sair em uma limpeza futura sem afetar os alvos atuais. Os fontes do codec e sua suíte seguem disponíveis para reproduzir os vetores exatos. |
| Runtime 1.0, ULEB128 do perfil, `spec_1_0.h`, modos e oráculo | `codec` e `check-runtime` usam os executáveis e as bibliotecas do runtime. As suítes de primitivas, conformidade, entradas inválidas, profunda e exaustiva dependem de partes desse conjunto. Conformidade e as duas suítes mais amplas também usam `tests/runtime/reference/oracle.c`. | **Fora da estrutura do AMBTC.** Preserve a reprodução da fase de sensores em alvos explícitos. Aquele protocolo e seu oráculo acompanham os testes do legado. |
| Simulador e suítes de sensores no alvo padrão | `all` compila o simulador e as suítes básica e adicional. `check` depende de `all` e usa seus executáveis. | **Retirados da execução implícita.** `make` mostra ajuda. `make all`, `make check-all` e os demais alvos explícitos mantêm as dependências e os testes históricos. |

Os fontes antigos estão disponíveis no commit `cdb55d4` da branch `fase-1.0-runtime-hardening`. A lógica de E/S e as estratégias de teste estão identificadas acima para guiar o primeiro módulo AMBTC. O [README](../../README.md#comentários-e-versão-de-apresentação) registra o uso de comentários em português no desenvolvimento e a preparação dos fontes exibidos na apresentação.

### Exemplo pequeno para apresentar ao grupo (módulo `bitstream` implementado)

O módulo [`bitstream.h`](../../include/formato/bitstream.h) / [`bitstream.c`](../../src/formato/bitstream.c) já está implementado e pode ser demonstrado ao grupo com um caso calculável à mão. Ele usa duas structs independentes (`EscritorBits` e `LeitorBits`), sem nenhuma variável global, gravando sempre o **bit mais significativo primeiro (MSB-first)** e completando o último byte com **zeros à direita**.

#### Passo a passo da escrita: `101` (3 bits) + `11` (2 bits) → `0xB8`

1. `iniciar_escritor(&escritor, arquivo)` começa com `byte_atual = 00000000`, `bits_usados = 0`.
2. `escrever_bits(&escritor, 5, 3)` valida que `5` cabe em 3 bits (`5 < 2³ = 8`) e empurra os bits `1`, `0`, `1` um a um para `byte_atual`:
   - entra `1` → `00000001` (`bits_usados = 1`)
   - entra `0` → `00000010` (`bits_usados = 2`)
   - entra `1` → `00000101` (`bits_usados = 3`)
3. `escrever_bits(&escritor, 3, 2)` valida que `3 < 2² = 4` e empurra `1`, `1`:
   - entra `1` → `00001011` (`bits_usados = 4`)
   - entra `1` → `00010111` (`bits_usados = 5`)
4. `finalizar_escritor(&escritor)` vê que faltam `8 - 5 = 3` bits para fechar o byte, desloca `byte_atual << 3` → `10111000` (`128 + 32 + 16 + 8 = 184 = 0xB8`), grava `0xB8` com `fputc` e chama `fflush`. Resultado: `bits_escritos = 5`, `bits_padding = 3`, `bytes_escritos = 1`.

#### Passo a passo da leitura de `0xB8`

1. `iniciar_leitor(&leitor, arquivo)` começa com `bits_restantes = 0`.
2. `ler_bits(&leitor, 3, &c1)` lê `0xB8` (`10111000`) do arquivo (`bits_restantes = 8`) e retira os 3 bits mais altos: `1`, `0`, `1` → `c1 = 5`, sobrando `bits_restantes = 5` (`11000`).
3. `ler_bits(&leitor, 2, &c2)` retira os próximos 2 bits: `1`, `1` → `c2 = 3`, sobrando `bits_restantes = 3` (`000`).
4. `finalizar_leitor(&leitor, true)` verifica os 3 bits restantes (exige todos `0`; se fosse `0xB9`, retorna `BITSTREAM_ERR_PADDING`) e tenta ler mais um byte (exige `EOF` sem erro de E/S; se houver `0xB8 0x00`, retorna `BITSTREAM_ERR_BYTES_EXTRAS`).

#### Como isso se conecta ao AMBTC

Com as mesmas funções, gravar o bloco da Figura 3 (`escrever_byte(&e, 194)`, `escrever_byte(&e, 25)` e os 16 bits do mapa `1100 0111 0001 0001`) gera exatamente os 4 bytes **`C2 19 C7 11`**, já verificados automaticamente por `make check-bitstream`. E como todo estado fica dentro da struct, dois arquivos podem ser gravados ou lidos intercaladamente com dois contextos separados.

#### O que já está implementado vs. ideias futuras

- **Já implementado:** módulos de bitstream (`include/bitstream.h`, `src/bitstream.c`, `tests/test_bitstream.c`), PGM (`include/pgm.h`, `src/pgm.c`, `tests/test_pgm.c`) e núcleo AMBTC de um bloco 4×4 em memória (`include/ambtc.h`, `src/ambtc.c`, `tests/test_ambtc.c`), executáveis por `make check` e documentados em [`docs/bitstream.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/bitstream.md), [`docs/pgm.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/pgm.md) e [`docs/ambtc.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/ambtc.md).
- **Ainda pendente (núcleo base):** cabeçalho e formato binário da imagem inteira, particionamento da imagem em blocos, executáveis (`encoder`, `decoder`, `avaliador`), métricas (`MSE`, `PSNR`, `bpp`) e geração de `resultados.csv`.
- **Ideias futuras (ainda não implementadas nem medidas):** limiar de menor erro, quantização de tons e blocos adaptativos (categorias A e B) e filtro aprendido por imagem descritos abaixo. Nenhum ganho de PSNR ou bpp é assumido sem medições reais.

### Explicação acessível da Figura 3 para apresentar à equipe (Ana Marcela, Bruno e Ruan)

Esta seção resume o cálculo exato da **Figura 3** do enunciado (`trabalho_final.pdf`, §2.1) exatamente como o módulo [`include/ambtc.h`](../../include/ambtc/ambtc.h) / [`src/ambtc.c`](../../src/ambtc/ambtc.c) executa, para facilitar a explicação em conjunto com **Ana Marcela Lucena Pontes**, **Bruno Vinicius Peregrino Bomfim** e **Ruan Fernandes Azevedo**.

#### 1. O bloco 4×4 original (16 pixels)

Lemos a matriz linha por linha, da esquerda para a direita e de cima para baixo (índices `0` a `15`):

```text
Linha 0 (índices  0..3):  121  114   56   47
Linha 1 (índices  4..7):   37  200  247  255
Linha 2 (índices  8..11):  16    0   12  169
Linha 3 (índices 12..15):  43    5    7  251
```

#### 2. Soma e média do bloco

- Somamos os 16 pixels: `338 + 739 + 197 + 306 = 1580`.
- A média real é `1580 / 16 = 98,75`.
- **Truque limpo em C sem ponto flutuante:** em vez de dividir por `16` e perder a fração `,75` (ou usar `double`), comparamos **`16 × pixel >= 1580`**. É exatamente a mesma conta matemática de `pixel >= 1580 / 16`, porque multiplicar os dois lados por `16` não muda a desigualdade — e o maior valor possível (`16 × 255 = 4080`) cabe com folga em `uint32_t`.

#### 3. Separando cada pixel nos dois grupos e montando o mapa de 16 bits

Regra:
- se `16 × pixel >= 1580` → **bit `1`** (grupo alto);
- se `16 × pixel < 1580` → **bit `0`** (grupo baixo).

No `uint16_t mapa`, o primeiro pixel (índice `0`) entra no **bit 15** (mais significativo) e o último pixel (índice `15`) entra no **bit 0** (menos significativo), ou seja, `bit = 15 - indice`:

| Linha | Pixels | `16 × pixel >= 1580`? | 4 bits da linha | Nibble hex |
|---|---|---|---|---|
| 0 | `121, 114, 56, 47` | `1936(V), 1824(V), 896(F), 752(F)` | `1 1 0 0` | `C` |
| 1 | `37, 200, 247, 255` | `592(F), 3200(V), 3952(V), 4080(V)` | `0 1 1 1` | `7` |
| 2 | `16, 0, 12, 169` | `256(F), 0(F), 192(F), 2704(V)` | `0 0 0 1` | `1` |
| 3 | `43, 5, 7, 251` | `688(F), 80(F), 112(F), 4016(V)` | `0 0 0 1` | `1` |

Juntando os quatro grupos de 4 bits na ordem das linhas: `1100 0111 0001 0001` em binário = **`0xC711`** em hexadecimal.

#### 4. Calculando os dois tons representativos (`a` e `b`)

Cada grupo é resumido pela sua média arredondada para o inteiro mais próximo (com empate exato em `0,5` arredondado para cima usando `(soma + quantidade / 2) / quantidade`):

- **Grupo alto (`bit 1`):** 7 pixels (`121, 114, 200, 247, 255, 169, 251`), soma = `1357`.
  - Conta real: `1357 / 7 = 193,857...` → **`a = 194`**.
  - Conta inteira no código: `(1357 + 7 / 2) / 7 = (1357 + 3) / 7 = 1360 / 7 = 194`.
- **Grupo baixo (`bit 0`):** 9 pixels (`56, 47, 37, 16, 0, 12, 43, 5, 7`), soma = `223`.
  - Conta real: `223 / 9 = 24,777...` → **`b = 25`**.
  - Conta inteira no código: `(223 + 9 / 2) / 9 = (223 + 4) / 9 = 227 / 9 = 25`.

#### 5. Caso especial: bloco totalmente uniforme

Se os 16 pixels forem todos iguais (por exemplo, todos `128`), então `16 × 128 == 2048 == soma`. Todos os pixels recebem bit `1` (`mapa = 0xFFFF`), o grupo alto fica com `16` pixels e o grupo baixo fica com **`0` pixels**. Para evitar divisão por zero, o código testa `if (quantidade_baixos == 0U)` e define diretamente `tom_alto = tom_baixo = pixels[0]`, exatamente como manda a §2.1 do PDF.

#### 6. Reconstruindo o bloco no decodificador

O decodificador recebe **apenas** `tom_alto = 194`, `tom_baixo = 25` e `mapa = 0xC711`. Para cada posição `i` de `0` a `15`, ele lê o bit `(mapa >> (15 - i)) & 1`: se for `1`, grava `194`; se for `0`, grava `25`. O resultado bate pixel a pixel com a Figura 3(c) do PDF:

```text
194  194   25   25
 25  194  194  194
 25   25   25  194
 25   25   25  194
```

Para conferir na prática na hora da reunião da equipe, basta rodar `make check-ambtc` (ou `make check` para rodar também `bitstream` e `pgm`).

### Teste proposto com bytes calculados à mão

Use o bloco da Figura 3 como teste unitário do payload. Na ordem ilustrativa **alto, baixo, mapa em ordem de linhas, MSB primeiro**, a média é `1580/16 = 98,75`, o grupo alto tem soma 1357 em 7 pixels e o baixo 223 em 9 pixels. Logo `a = 194 = C2` e `b = 25 = 19`. As linhas do mapa são `1100 0111 0001 0001`, o que dá `C7 11`. Confira **`C2 19 C7 11`**, o comprimento de quatro bytes e os 16 pixels reconstruídos. Alinhe a expectativa de bytes ao contrato quando a ordem for aprovada. Use também um vetor com cabeçalho e imagem de 128×128 para a CLI, já que a entrada 4×4 é um teste do bloco isolado. Para o avaliador, um único erro de 2 em quatro pixels dá MSE 1 e PSNR ≈ 48,13 dB. Essas verificações do AMBTC aguardam a implementação.

## Ideias do Cauê

1. **AMBTC básico como referência.** Implemente blocos 4×4 com dois tons de 8 bits e mapa de 16 bits. Confira o bloco do professor com alto 194 e baixo 25. Os 32 bits por bloco equivalem a 2,0 bpp antes do cabeçalho. Lema e Mitchell apresentam a formulação AMBTC na §II e comparam seus erros com os de um quantizador de dois níveis na §III. Quando implementada, a referência da equipe seguirá a representação em dois tons exigida pelo Lab. [Lema e Mitchell, 1984](https://doi.org/10.1109/TCOM.1984.1095973)
2. **Limiar de menor erro, inspirado em Delp e Mitchell.** A §III descreve ordenar amostras e testar os limiares possíveis para minimizar o erro quadrático de um quantizador de dois níveis. Na versão da equipe, teste o corte pela média e os cortes entre intensidades distintas, com o mesmo formato para ambos. Avalie o erro usando os tons depois de quantizados e expandidos, como ficarão na saída do decoder. Inclua a média como candidata e trate o bloco constante. Para a categoria A, teste separadamente dois tons de 7 bits em 4×4. São `(7 + 7 + 16)/16 = 1,875` bpp de dados, com os demais bits sujeitos ao teto por arquivo. [Delp e Mitchell, 1979](https://doi.org/10.1109/TCOM.1979.1094560)
3. **Mais detalhe onde faz diferença, inspirado em Yang et al.** O artigo descreve modos para blocos com e sem bordas, discute níveis adicionais e codificação dos mapas e apresenta resultados próprios (§§3.1–3.3 e 4.1). O exemplo 4×4 da §3.3 também serve para conferir a separação em grupos. Para o Lab, teste um tom só em blocos suaves e gaste a economia em blocos onde mapas mais precisos ou tons extras reduzam mais o erro. Inclua o custo do ID de cada modo e dos campos adicionais. [Yang et al., 2020](https://www.mdpi.com/2076-3417/10/20/7340)
4. **Categoria B, até 1 bpp.** Para cada bloco 8×8, compare um tom, mapa reduzido (por exemplo, 16 decisões compartilhadas por regiões 2×2), mapa completo de 64 bits e subdivisão em quatro blocos 4×4. Comece pelos modos baratos e priorize os refinamentos com maior redução do erro quadrático por bit adicional, com desempate determinístico. Um bloco com mapa completo ocupa mais de 64 bits ao se somarem os tons e o modo, então precisa ser compensado por outros blocos. Reserve cabeçalho e arredondamento para bytes e verifique o teto por imagem com o arquivo inteiro. Ainda falta determinar quais modos e tamanhos passam no lote oficial em até 60 segundos.
5. **Restauração aprendida por imagem.** O Cool-Chic ajusta parâmetros a cada imagem, transmite parâmetros quantizados e mede taxa e distorção no próprio codec (§§2.1, 2.4 e 3.1). O AV1 documenta o precedente de o encoder calcular parâmetros e transmiti-los, incluindo a projeção da diferença entre o original e a reconstrução sobre correções no filtro autoguiado (§VII-C, especialmente VII-C.2 e Fig. 38). Esses estudos motivam o ajuste e a sinalização. A proposta abaixo testa um filtro próprio para as emendas do AMBTC. [Ladune et al., Cool-Chic](https://arxiv.org/abs/2212.05458) · [Han et al., AV1](https://arxiv.org/abs/2008.06091)

### Experimento de restauração

No encoder, reconstrua os blocos exatamente como o decoder. Para cada pixel de emenda, use a reconstrução `R` para calcular uma diferença `d` entre o valor de um vizinho do outro lado da emenda e o pixel atual. Defina como combinar vizinhos nos cruzamentos e aplique todas as correções lendo o mesmo raster inicial. Com o original `I`, ajuste um peso por mínimos quadrados, `w = soma(d × (I − R)) / soma(d²)`, considerando todos os pixels de emenda da imagem. Use peso zero se o denominador for zero. Teste um intervalo de suavização e uma grade quantizada que caiba em um byte. Avalie o erro depois da quantização, do arredondamento e da limitação à faixa válida.

Grave no binário a indicação de uso e o peso quantizado. O decoder obtém as emendas da geometria dos blocos e calcula `R + w × d` com os dados reconstruídos, inclusive para a imagem surpresa. Um teste manual com reconstrução `[80, 120]` e original `[90, 110]` usa `d = [40, −40]` e ajusta `w = 0,25`. Numa grade com passo `1/256`, o código 64 produz `[90, 110]`. O peso zero deve conservar a reconstrução.

Compare duas versões completas sob o mesmo orçamento em bytes por imagem. Uma reserva espaço para a sinalização e aplica o filtro. A outra usa esse espaço para refinar blocos. Meça PSNR do PGM efetivamente decodificado, bytes em disco e tempo de encoder e decoder. Compare o conjunto oficial e registre separadamente os exemplos com ruído. Se houver ganho sob o mesmo orçamento, teste um segundo peso para pixels do interior e conte sua sinalização. A vantagem de PSNR e o custo em tempo para o AMBTC ainda precisam ser medidos.

## Prompts pessoais

**Auditar reaproveitamento**

> Leia primeiro o SKILL.md e depois o documento do desafio. Audite só o escritor de bits legado. Antes de qualquer adaptação, explique a função, seus chamadores, as entradas, as saídas e os globais de que depende. Limite a proposta a uma mudança por vez, com nomes claros em português e uma responsabilidade por função. Confira um caso pequeno com um byte calculado à mão e mostre os comandos, os resultados observados e como eu explicaria a rotina na apresentação.

**Testar uma melhoria do AMBTC**

> Leia primeiro o SKILL.md e depois o documento do desafio. Mude só a seleção do limiar de um bloco 4×4, comparando o corte pela média com o de menor erro no mesmo formato, com a mesma quantização de tons. Explique qualquer trecho legado e seus chamadores antes de adaptá-lo. Use nomes claros em português e uma responsabilidade por função. Faça um teste de bloco pequeno, informe valores esperados, comandos e resultados e mostre como a equipe pode explicar a diferença na apresentação.

**Testar o filtro**

> Leia primeiro o SKILL.md e depois o documento do desafio. Teste uma mudança por vez. Nesta rodada, ajuste e aplique só o peso das emendas. Explique qualquer trecho legado antes de adaptá-lo. Use nomes claros em português e uma responsabilidade por função. Confira o peso quantizado e a saída em um exemplo pequeno, com comandos e resultados. Compare dois arquivos completos no mesmo orçamento e informe PSNR, bytes em disco e tempo. Mostre como posso explicar na apresentação de onde vem o peso e como o decoder o usa.

## Revisão do bitstream e limpeza

O módulo de bits da árvore principal mantém a ordem MSB, o preenchimento em zero e os testes com bytes exatos e entradas truncadas. O histórico do projeto de sensores está em `cdb55d4`, consultável com `git show cdb55d4:src/runtime/codificador/bit_writer.c`. CONST, DELTA e o filtro aprendido permanecem como experimentos futuros descritos acima.

## Exemplo de leitura PGM

Uma imagem P2 `2 1` com `maxval 15` e pixels `3 15` gera largura 2, altura 1 e vetor `[3, 15]`. Inicialize `ImagemPGM imagem = {0}`, chame `pgm_ler("imagem.pgm", &imagem)` e confira o retorno com `pgm_mensagem`. No sucesso, `imagem.pixels[0]` vale 3. Libere com `pgm_liberar(&imagem)`. O mesmo vetor pode ser escrito em P2 ou P5 com `pgm_escrever`. Para P5, o leitor consome exatamente o raster antes de tratar o LF final aceito nos arquivos oficiais.

## Proposta de Cauê: AMBTC com volante de taxa–distorção

A proposta de Cauê é combinar AMBTC, escolha matemática de como gastar os bits de cada imagem e, se for útil, uma recuperação final de qualidade. O nome **volante** designa o mecanismo de decisão no encoder: ele compara alternativas para os blocos e distribui o orçamento. Ele não recupera informação perdida por mágica nem tem acesso ao original no decoder. As ferramentas de IA ajudaram a discutir e organizar a proposta; registre a contribuição real de cada pessoa e ferramenta.

As técnicas de taxa–distorção, AMBTC, predição e restauração têm precedentes na literatura: a contribuição proposta por Cauê é a combinação e adaptação ao desafio, ainda não comprovada como inédita ou superior. Os artigos citados na seção anterior fundamentam ideias específicas; não atribua uma técnica ao artigo sem verificar o texto.

### A matemática do volante

Para cada imagem original `I`, encontre uma representação AMBTC e sua reconstrução `R` que reduzam `SSE = soma((I - R)²)`, mantendo `8 × bytes_do_arquivo ≤ limite_bpp × largura × altura`. Para imagens de mesmo tamanho e faixa, minimizar SSE equivale a minimizar MSE e maximizar PSNR. A contagem inclui cabeçalho, modos, tons, mapas, parâmetros, padding e todo o restante do arquivo. A nota segue o critério oficial; não confundir a otimização por imagem com média de SSE ou MSE no conjunto.

Uma maneira de procurar candidatos é usar `custo = erro + λ × bits`, escolhendo modos que tenham menor custo. Outra é comparar `redução_do_erro / bits_adicionais` entre refinamentos válidos. São estratégias de busca, não prova de melhor solução inteira. Dependências de predição ou codificação adaptativa podem mudar o custo de escolhas posteriores. O encoder deve conferir o arquivo final em disco; a taxa estimada é apenas uma ferramenta de decisão.

Fluxo proposto: **PGM → análise e candidatos AMBTC → volante → quantização e escrita → arquivo binário → decoder independente → restauração opcional → PGM reconstruído**. O encoder deve simular fielmente a reconstrução do decoder; a restauração, caso usada, recebe somente dados transmitidos e pixels reconstruídos. Arredondamento, saturação, ordem e representação dos parâmetros precisam ser especificados.

### Fases e missões sugeridas

Os itens abaixo são um plano, não um relato de implementação. Use um prompt por missão e revise o resultado antes da seguinte; prompts adicionais podem ser necessários para corrigir falhas.

| Fase | Missão e algoritmo | Evidência para avançar | Prompts previstos |
|---|---|---|---:|
| 0 | Conferir PDF, estado real do Git e trabalhos locais; revisar o bloco AMBTC existente. | Teste da matriz oficial, tons 194 e 25, mapa conforme convenção adotada; registrar divergências. | 1 |
| 1 | Fechar contrato mínimo de arquivo e construir encoder, decoder e avaliador de referência AMBTC 4×4, aproveitando PGM e bitstream existentes. | Ida e volta com arquivo real, CLI independente e métricas verificadas; a referência com dois tons de 8 bits pode exceder o limite por causa do cabeçalho. | 2 |
| 2 | Testar precisão de tons, começando por 7 e 6 bits, e cortes que minimizem erro após quantização. | Comparação justa com o mesmo formato e bytes reais; testar o vetor do professor separadamente da variante otimizada. | 2 |
| 3 | Criar modos AMBTC para regiões suaves e texturizadas; avaliar 8×8 com mapa reduzido e subdivisão 4×4 para a categoria B. | Identificação de modo e todos os custos incluídos; comprovar que a proposta é permitida pelo enunciado. | 2 |
| 4 | Implementar volante com candidatos, custos e controle de orçamento; começar com busca simples e determinística. | Comparação com força bruta em poucos blocos; limites respeitados no arquivo inteiro em cada imagem. | 2 |
| 5 | Testar o reaproveitamento das ideias CONST e DELTA e, se justificadas, predição e Rice. | Comparar codec completo com e sem cada técnica, incluindo custo de sinalização e tempo. | 2 |
| 6 | Testar a recuperação de Cauê: filtro de emendas com peso ajustado por imagem e enviado no arquivo. | Comparação sob mesmo teto e sem vazamento do original para o decoder; manter somente se compensar em PSNR e tempo. | 1 |
| 7 | Avaliar as 39 imagens, imagem surpresa quando disponibilizada, determinismo, tempo e entrega. | CSV reproduzível, bpp real, PSNR e tempos por imagem, CLI e apresentação conferidos. | 2 |

**Estimativa: 14 prompts iniciais**, entregues um por vez. Não é quantidade fixa: os resultados e a revisão da equipe podem mudar a sequência. Na fase 3, os modos não devem descaracterizar o AMBTC obrigatório; confirmar com o professor antes de depender de rampa pura, DCT ou variantes cujo enquadramento seja incerto.

### Reaproveitamento do projeto de sensores

- **Bitstream:** o módulo `include/bitstream.h` / `src/bitstream.c` já está implementado e testado (`make check-bitstream`), mantendo ordem MSB-first e padding em zero. A finalidade é armazenar o formato real quando o cabeçalho e o fluxo completo forem fechados.
- **CONST:** a ideia de representar valores iguais pode inspirar um modo de bloco uniforme. O código antigo tratava sequências de sensores, então requer adaptação e sinalização próprias para imagens.
- **DELTA:** diferenças podem inspirar a codificação dos tons usando blocos vizinhos já reconstruídos. O ganho depende da distribuição dos dados e do custo real; não copiar o protocolo antigo como se fosse um formato de imagem.
- **Seleção e custos:** os antigos cálculos e benchmarks servem de referência para organizar escolhas, mas no AMBTC deve-se contabilizar também distorção, cabeçalho e arquivo físico. O histórico antigo deve ser consultado pelo commit registrado na auditoria.

### Ideias condicionais, sem promessas

- **Predição e entropia:** medir resíduos, estimativas e sobretudo tamanho dos arquivos reais; testar Rice primeiro se os dados justificarem. Entropia empírica não é tamanho final nem garante ganho.
- **Gradiente e aprendizado:** o filtro linear com um peso permite solução por mínimos quadrados; testar gradiente não é necessário para esse caso. Quantização, clipping e custo de sinalização precisam entrar na medição.
- **ResEncoder, redes e modo rampa:** ficam como pesquisa opcional após existir uma solução válida e mensurável. Não presumir permissão, velocidade ou ganho; confirmar regras, custo de pesos e capacidade da equipe de explicar.
- **Envoltória convexa e λ:** úteis para estudar alternativas ao seletor simples, mas não garantem ótimo discreto quando os tamanhos e as escolhas interagem; testar contra força bruta em exemplos pequenos.

### Dados, perfil observado e fronteira com experimentos futuros

**Já verificado no checkout atual:**

- Os 39 PGMs oficiais em `dados/oficiais/` e os 5 exemplos com ruído em `dados/exemplos/` estão presentes localmente (ignorados pelo `.gitignore`) e foram lidos sem falhas pelo módulo PGM (`make check-pgm` e execução em lote sobre os 44 arquivos).
- Os módulos de base **`bitstream`**, **`pgm`**, o **núcleo AMBTC de um bloco `4×4`**, a **referência A0** (`include/formato_a0.h`, `src/formato_a0.c`, `apps/encoder.c`, `apps/decoder.c`, `tests/test_a0.c`) e o módulo de **métricas/avaliador** (`include/metricas.h`, `src/metricas.c`, `apps/avaliador.c`, `tests/test_metricas.c`) estão implementados e testados com compilação separada (`make check`).
- O perfil exploratório foi preservado em [`scripts/perfil_datasets.py`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/scripts/perfil_datasets.py) e [`docs/perfil/`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/perfil/README.md) (`oficiais-perfil.csv` e `exemplos-perfil.csv`) e reexecutado sobre os datasets locais com resultado idêntico byte a byte:
  - **Método:** blocos `4×4` sem sobreposição, amplitude `max - min`, preditor causal sobre pixels originais (`(esquerda + cima) // 2` no interior, vizinho disponível nas bordas e `0` em `(0,0)`), resíduos `pixel - pred` e mediana calculada por imagem.
  - **Números observados (39 oficiais / `614.400` blocos `4×4` e 5 exemplos / `45.056` blocos `4×4`):** nos oficiais, mediana de `9,39%` dos blocos com amplitude `<= 8`, `40,50%` com amplitude `<= 16`, `40,20%` dos resíduos de pixel no intervalo `[-2, 2]` e entropia empírica marginal mediana de `4,74` bits/resíduo.
  - **Limite de interpretação:** entropia empírica marginal não representa tamanho real de arquivo, e o perfil de pixels originais não comprova ganho de `CONST`, `DELTA` ou predição sobre tons AMBTC.

**Ainda pendente (não implementado nem medido):**

- Avaliação oficial em lote das 39 imagens (`resultados.csv`, PSNR médio, bpp máximo e tempo do encoder — Fase 2.3) e todos os experimentos futuros (bit fantasma A1, corte ótimo A2, quantização de tons, modos/volante A3, categoria B, reaproveitamento de `CONST`/`DELTA` e filtro de restauração por imagem).
- Lembrete de taxa: 32 bits por bloco `4×4` no AMBTC básico já correspondem a `2,0` bpp **antes do cabeçalho**, enquanto as categorias A (`<= 2,0` bpp) e B (`<= 1,0` bpp) consideram o tamanho completo do arquivo por imagem.

### Resumo curto da referência A0 para apresentar à equipe

1. **Como a imagem é dividida em blocos:** o `encoder` exige imagens quadradas oficiais (`128`, `256`, `512` ou `1024`) e percorre blocos `4×4` sem sobreposição da esquerda para a direita e de cima para baixo (`(L/4)²` blocos inteiros — chegando a `65.536` blocos em `1024×1024`, por isso os contadores usam `size_t` e nunca `uint16_t`).
2. **O que é gravado para cada bloco:** primeiro vai o cabeçalho compacto A0 (`AB` + byte de controle com versão `1`, código do lado, bloco `4×4` e flag de `maxval`, mais 1 byte opcional se `maxval` for diferente de `255`). Depois, cada bloco `4×4` grava exatamente **4 bytes MSB-first**: tom alto `a` (1 byte), tom baixo `b` (1 byte) e os 16 bits do mapa (2 bytes, com o primeiro pixel no bit 15). No bloco da Figura 3, isso gera **`C2 19 C7 11`**; em blocos uniformes, gera `v v FF FF`.
3. **Como o decoder reconstrói a imagem:** o `decoder` lê apenas o arquivo binário (sem acesso ao PGM original), valida assinatura, versão, código de bloco, `maxval`, cada bloco (`0 <= b <= a <= maxval` e mapa canônico) e exige EOF imediato após o último bloco. Para cada bloco, troca bit `1` por `a` e bit `0` por `b`, recompõe a grade inteira na mesma ordem de varredura e grava o PGM preservando o `maxval` declarado (`P5` por padrão, ou `P2` com `--p2`). Tanto `encoder` quanto `decoder` exigem um **caminho de saída novo** (usando abertura exclusiva `wbx` para proteger entradas, aliases e destinos preexistentes).
4. **Por que a A0 ultrapassa 2 bpp com o cabeçalho:** cada bloco `4×4` tem `16` pixels e ocupa `32` bits, ou seja, **exatamente `2,0` bpp só de payload**. Os `2` bytes (ou `3` bytes com `maxval` explícito) do cabeçalho somam um pequeno excesso sobre `2,0` bpp (por exemplo, `4.098` bytes em `128×128` = `2,0009765625` bpp). Como a Categoria A exige `<= 2,0` bpp contando o arquivo inteiro, a A0 serve como referência correta e mensurável antes das melhorias.
5. **O que ainda falta para testar o volante:** agora já temos `encoder`, `decoder` e `avaliador`; o próximo passo (Fase 2.3) é medir a linha de base oficial nas 39 imagens (`resultados.csv` e tempo por imagem) e, em seguida, introduzir modos candidatos com custos diferentes (por exemplo, bit fantasma/bloco uniforme sem mapa, quantização de tons, blocos maiores ou subdivisão) para que o volante tenha alternativas reais de taxa e distorção para comparar sob o orçamento de cada imagem.

### Resumo curto do avaliador e das métricas para apresentar à equipe

- **O que são MSE, PSNR e bpp:**
  - **MSE (erro quadrático médio):** média dos quadrados das diferenças entre cada pixel original e o pixel reconstruído (`SSE / (largura × altura)`). Quanto menor, melhor (`0` significa reconstrução exata).
  - **PSNR (razão sinal-ruído de pico, em dB):** mede a qualidade em escala logarítmica usando pico `255` (`10 × log10(255² / MSE)`). Quanto maior, mais próxima a reconstrução está do original; quando `MSE == 0`, o PSNR é infinito.
  - **bpp (bits por pixel):** mede a taxa real do arquivo comprimido inteiro (`8 × bytes_do_arquivo / (largura × altura)`). Quanto menor, maior a compressão (o PGM original tem `8` bpp).
- **Qual arquivo entra em cada conta:** o `./avaliador` lê `entrada.pgm` e `reconstruida.pgm` (gravada pelo `decoder` independente) para calcular **MSE e PSNR**, e conta os **bytes físicos reais** de `saida.bin` (cabeçalho + payload + eventual padding) para calcular o **bpp**. Ele não valida a sintaxe interna do bitstream (para continuar funcionando quando o formato mudar nas versões futuras).
- **Por que A0 ultrapassa ligeiramente 2 bpp:** os blocos `4×4` sozinhos já gastam `32 / 16 = 2,0` bpp; somando os `2` (ou `3`) bytes do cabeçalho, uma imagem `128×128` ocupa `4.098` bytes (`2,000977` bpp) e uma `1024×1024` ocupa `262.146` bytes (`2,000015` bpp). Como as categorias exigem o arquivo inteiro abaixo do limite (`8 × bytes <= 2 × W × H` na A e `<= W × H` na B), A0 é apenas o ponto de partida de referência.
- **Como o avaliador compara versões futuras:** a cada melhoria (A1, A2, volante A3, categoria B), executamos `encoder` → `decoder` → `avaliador` sobre as mesmas 39 imagens oficiais gerando um `resultados.csv` limpo por versão, comparando de forma justa o `bpp` real (pelo tamanho exato em bytes) e o `PSNR` médio.

Use imagens sintéticas pequenas para testes com resposta calculável e o conjunto oficial para medições repetíveis; os cinco exemplos com ruído são análises adicionais. Não ajuste parâmetros globais sobre todo o conjunto e apresente isso como generalização: reserve imagens para validação quando houver parâmetros compartilhados.

Por imagem, registre bytes completos, bpp, PSNR do PGM realmente decodificado, tempo de compressão e descompressão, versão e parâmetros. Verifique separadamente os tetos A e B, inclusive a imagem que mais se aproxima do limite. Consulte o PDF vigente para definir detalhes de tempo, formatos, dimensões e apresentação; se o enunciado ou a interpretação estiverem incertos, confirme com Daniel.

### Resumo curto da variante experimental A1 ("bit fantasma" — Fase 3.1)

- **Ideia central sem alterar a reconstrução:** a A1 usa exatamente os mesmos tons `a`, `b` e mapa de 16 bits calculados pelo núcleo `ambtc_codificar_bloco_4x4`. Quando `a == b`, grava apenas `t0 = a` e `t1 = b` (16 bits, sem mapa). Quando `a != b`, coloca em `t0` o tom usado pelo pixel 0 e em `t1` o outro tom (aceitando `t0 < t1`), gravando apenas os 15 bits dos pixels `1..15` (`0` escolhe `t0`, `1` escolhe `t1`, total de 31 bits).
- **Cabeçalho e despacho automático:** mantém o envelope compacto `0xAB` de 2 bytes (`maxval = 255`) ou 3 bytes (`maxval` em `1..254`), mudando a versão (bits `7..5` do byte 1) para **`2`**: `AB 40` (128×128), `AB 48` (256×256), `AB 50` (512×512) e `AB 58` (1024×1024). O mesmo `./decoder` lê a versão do cabeçalho e decodifica A0 ou A1 sem flag externa; no `./encoder`, A0 continua padrão e A1 é selecionada com `--formato a1`.
- **Regra canônica adotada:** quando `t0 != t1`, rejeita `map15 == 0` (decisão de formato, porque o bloco só usaria `t0`); `map15 == 0x7FFF` é válido (pixel 0 usa `t0` e os outros 15 usam `t1`). Blocos são concatenados sem padding intermediário, com `0..7` bits zero apenas no último byte do arquivo.
- **O que já foi verificado vs. previsão para a Fase 3.2:** verificado em vetores independentes (incluindo Figura 3 `C2 19 71 DC` e cruzamentos de byte) e em imagem sintética `128×128` (`2.697` bytes em A1 vs `4.098` em A0, com zero diferenças nos `16.384` pixels). Para `ruler.512.pgm` (`9.786` blocos de 1 tom e `6.598` de 2 tons no baseline A0), a **PREVISÃO** sob cabeçalho de 2 bytes é `45.142` bytes (`1,37762451171875` bpp) — ainda **não medida**; a medição oficial nas 39 imagens fica para a **Fase 3.2**.
