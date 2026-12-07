# Módulo PGM (`include/pgm.h` e `src/pgm.c`)

Este documento descreve o módulo de leitura, validação e escrita de imagens em tons de cinza no formato **PGM (`P2` ASCII e `P5` binário)** na branch `trabalho-final`.

---

## 1. Estrutura de dados e posse de memória

```c
struct pgm {
    int tipo;
    int c;
    int r;
    int mv;
    unsigned char *pData;
};
```

A disposição e os tipos dos campos vêm do `pgm.c` de Daniel Ferreira, distribuído em `pgm.zip` (linhas 4–14). `tipo` vale 2 ou 5, `c` e `r` são colunas e linhas, `mv` é o `maxval` e `pData` contém o raster linear em ordem de linhas. O leitor verifica que as dimensões positivas cabem em `int` e que o produto cabe em `size_t` antes de alocar.

Uma cópia byte a byte dos fontes recebidos está em [`docs/referencias/codigo-professor/`](referencias/codigo-professor/): `pgm.c`, `ler.c` e `ttime.c`. Esse diretório é material de consulta e não faz parte das regras do Makefile. Os executáveis `.e` recebidos não foram copiados. **A implementação PGM ativa compilada pelo projeto (`include/pgm.h` e `src/pgm.c`) foi adaptada** a partir desse material — preservando `struct pgm` e as três assinaturas originais, mas reescrevendo leitura, escrita, validação e liberação de memória para portabilidade e segurança. Ainda está **pendente confirmar com o prof. Daniel** se ele exige usar o arquivo `pgm.c` original integralmente ou se aceita a implementação adaptada mantendo sua interface e estrutura.

Inicialize com `struct pgm imagem = {0};`. A leitura aloca `pData` e transfere o buffer ao chamador em sucesso. Use `pgm_liberar(&imagem)` antes de reutilizar uma imagem que possui memória. `pgm_liberar` libera o raster e zera os cinco campos. O material do professor aloca com `malloc`. O exemplo termina sem liberar e não fornece função de liberação.

## 2. Contrato das funções

O ZIP contém um único `pgm.c`, sem cabeçalho separado. O exemplo chama `readPGMImage(&img, argv[1])`, `writePGMImage(&img, argv[2])` e `viewPGMImage(&img)`. A adaptação mantém as três assinaturas em `include/pgm.h` e usa a mesma implementação de leitura e escrita para as três CLIs.

| Função | Responsabilidade |
|---|---|
| `void readPGMImage(struct pgm *imagem, char *caminho)` | Lê P2/P5. Em falha, imprime o diagnóstico em stderr e mantém a struct. O encoder usa essa entrada com uma struct inicialmente zerada. |
| `void writePGMImage(struct pgm *imagem, char *caminho)` | Escreve no formato de `tipo` e preserva `mv`. Em falha, imprime o diagnóstico em stderr. O original gravava sempre P5 com 255. |
| `void viewPGMImage(struct pgm *imagem)` | Exibe os metadados e os pixels de uma imagem válida, em ordem de linhas. |
| `pgm_ler` | Devolve `ErroPGM` para permitir que o chamador trate a falha. O avaliador usa esse retorno para liberar o primeiro raster quando o segundo PGM falha. |
| `pgm_escrever` | Devolve `ErroPGM` e aceita um formato explícito. Valida os dados antes da abertura e remove o arquivo parcial se a escrita falhar. |
| `pgm_escrever_fluxo` | Escreve no fluxo binário temporário aberto pelo decoder. O chamador trata o fechamento e publica o arquivo completo em um destino novo. |
| `pgm_liberar` | Libera a memória da imagem, zera seus campos e aceita `NULL`. |
| `pgm_dimensoes_trabalho` | Confere imagem quadrada de lado 128, 256, 512 ou 1024, conforme §2.3. |
| `pgm_mensagem` | Descreve cada resultado de `ErroPGM` em português. |

A recuperação de erros, o suporte a escrita P2 e a preservação de `mv` são extensões do projeto. `readPGMImage` e `writePGMImage` devolvem o controle ao chamador após o diagnóstico. Os utilitários com retorno de erro usam o mesmo parser e gravador e permitem que as CLIs preservem a limpeza em caso de falha.

### Códigos de erro (`ErroPGM`)

- `PGM_OK`: operação concluída sem erros.
- `PGM_ARGUMENTO`: ponteiro nulo ou formato de escrita diferente de `2` (`P2`) e `5` (`P5`).
- `PGM_IO`: erro ao abrir, ler, gravar ou fechar o arquivo.
- `PGM_FORMATO`: assinatura diferente de `P2`/`P5`, caractere inválido (inclusive byte NUL `0x00`) ou número negativo/não decimal.
- `PGM_DIMENSOES`: dimensão não positiva, maior que `INT_MAX` ou produto que excede `SIZE_MAX`.
- `PGM_MAXVAL`: `maxval` igual a `0`, maior que `255` ou overflow numérico em `maxval`.
- `PGM_AMOSTRA`: amostra maior que `maxval` ou overflow numérico em amostra P2.
- `PGM_TRUNCADO`: arquivo vazio, comentário interrompido por EOF no cabeçalho ou raster incompleto.
- `PGM_MEMORIA`: falha em `malloc`.
- `PGM_EXCEDENTE`: dados extras inesperados após o raster.

---

## 3. Regras de parsing, `maxval` e dados excedentes

- **Comentários e espaços:** comentários iniciados por `#` terminam em `LF` (`\n`) ou `CR` (`\r`), conforme a especificação Netpbm, e são aceitos em qualquer ponto permitido do cabeçalho e entre amostras de `P2`.
- **Transição para o raster `P5`:** o separador depois de `maxval` encerra o cabeçalho. Quando a linha da assinatura usa CRLF, o parser reconhece um CRLF no fim do cabeçalho. Em P5 com assinatura terminada em LF, um CR isolado depois de `maxval` encerra o cabeçalho sozinho, preservando um possível pixel inicial LF. O raster tem `c * r` bytes, inclusive `0x00`, `0x0A`, `0x0D`, `0x1A` e `0x23`.
- **Política de `maxval`:** embora a §4 do PDF descreva `maxval` como o maior elemento da matriz, 29 das 39 imagens oficiais declaram `maxval = 255` com pixel máximo menor que 255. O módulo segue a especificação Netpbm, tratando `maxval` como limite superior permitido (`1..255` e `0 <= pixel <= maxval`).
- **Política de bytes após o raster `P5`:** o enunciado (§4) especifica `W * H` bytes no raster, mas 4 das 39 imagens oficiais (`4.1.05.pgm`, `4.2.07.pgm`, `5.1.14.pgm`, `5.2.10.pgm`) e os 5 exemplos com ruído possuem exatamente um `LF` (`0x0A`) após o raster. O leitor aceita **0 bytes extras ou exatamente 1 único `LF`**, rejeitando dois `LF`s, `CRLF`, espaços ou quaisquer outros bytes (`PGM_EXCEDENTE`). Em `P2`, espaços em branco e comentários finais são aceitos e demais dados são rejeitados.

> **Decisões pendentes com o prof. Daniel:**
> 1. Confirmar se a entrega exige usar o arquivo original `pgm.c` (`docs/referencias/codigo-professor/pgm.c`) integralmente ou se basta preservar sua estrutura (`struct pgm`) e interface (`readPGMImage`, `writePGMImage`, `viewPGMImage`) com a implementação ativa adaptada em `include/pgm.h` e `src/pgm.c`.
> 2. Confirmar a manutenção da política de `maxval` como limite superior e da tolerância a um único `LF` final em `P5` para a imagem surpresa.

---

## 4. Portabilidade do leitor

O `readPGMImage` original (linhas 35–85) abre com `"r"`, avança o cabeçalho com `fseek` relativo e lê o P5 com `fread`. Em Linux, ao testar um cabeçalho CRLF, a entrada de raster `00 0A 0D 1A` saiu como `0A 00 0A 0D`. A mesma versão gravou `maxval=255` para entrada com `180` e aceitou um raster truncado com dois bytes faltantes.

No runtime C do Windows, o modo texto pode converter o par `0D 0A` em `0A` e tratar `1A` como EOF. Esses bytes valem como pixels em P5. O módulo usa `fopen` com `"rb"` para leitura e `"wb"` para escrita, verifica os retornos e analisa o cabeçalho sem `fseek` relativo. Os mesmos modos da biblioteca padrão servem nas duas plataformas. [Modos de arquivo no runtime da Microsoft](https://learn.microsoft.com/en-us/cpp/c-runtime-library/file-translation-constants?view=msvc-170)

O teste de regressão cobre cabeçalho CRLF, raster com `00 0A 0D 1A`, pixel LF inicial, nomes com espaços, P2, P5 e truncamento. Foi executado em Linux. Para repetir em um checkout de teste no Windows com GCC ou MinGW, crie `build`, compile com `gcc -std=c11 -Wall -Wextra -Werror -Iinclude src/pgm.c tests/test_pgm.c -o build/test_pgm.exe` e execute `build/test_pgm.exe` a partir da raiz.

## 5. Verificações e preparação para apresentação

- **Testes unitários e negativos:** `make check-pgm` compila separadamente `build/pgm.o` e `build/test_pgm.o`, linka `build/test_pgm` e executa a suíte de [`tests/test_pgm.c`](../tests/test_pgm.c) (incluindo verificação pixel a pixel de P2/P5, bytes `0x23`/`0x0A`/`0x20`, NUL em tokens, overflows específicos por campo, excedentes, `pgm_dimensoes_trabalho`, limites de linha P2 e invariante em falha).
- **Lote oficial e exemplos:** para validar cópias extraídas fora do repositório, execute `find DIRETORIO -name '*.pgm' | sort | xargs ./build/test_pgm`.
- **Versão de apresentação (§6 do PDF):** os arquivos `include/pgm.h`, `src/pgm.c` e `tests/test_pgm.c` mantêm comentários de desenvolvimento em `trabalho-final` e o cabeçalho obrigatório com campos `[PREENCHER]`. Antes da apresentação (`main`), preencha os dados da equipe e remova os comentários do corpo mantendo apenas o cabeçalho obrigatório.

### Comandos da revisão em Linux

Execute cada configuração numa cópia isolada limpa do checkout. As três configurações passaram com 109 verificações PGM, 109 A2 e 1.332 no total. A suíte Python passou com 27 testes em uma cópia sem diretório `.git`.

```bash
make check
make check CFLAGS='-Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror'
make check CFLAGS='-Wall -Wextra -pedantic -std=c11 -Wconversion -Wsign-conversion -Wshadow -Werror -g -fsanitize=address,undefined -fno-pie -no-pie'
python3 -B tests/test_avaliar_lote.py -v
```
