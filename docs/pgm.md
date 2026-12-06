# Módulo PGM (`include/pgm.h` e `src/pgm.c`)

Este documento descreve o módulo de leitura, validação e escrita de imagens em tons de cinza no formato **PGM (`P2` ASCII e `P5` binário)** na branch `trabalho-final`.

---

## 1. Estrutura de dados e posse de memória

```c
typedef struct {
    size_t largura;
    size_t altura;
    unsigned int maxval;
    uint8_t *pixels;
} ImagemPGM;
```

- `largura` e `altura`: dimensões positivas da imagem, validadas contra overflow em `largura * altura`.
- `maxval`: limite superior das amostras (`1` a `255`).
- `pixels`: vetor linear alocado dinamicamente com `largura * altura` bytes em ordem de linhas (*row-major*: `indice = y * largura + x`).
- **Posse de memória:** inicialize sempre com `ImagemPGM imagem = {0};` antes de chamar `pgm_ler`. Em caso de sucesso, a struct passa a ser dona do buffer `pixels`; chame `pgm_liberar(&imagem)` antes de reutilizar a struct para evitar vazamento de memória. Em caso de falha, `pgm_ler` não altera `*imagem`.

---

## 2. Contrato das funções

| Função | Responsabilidade |
|---|---|
| `ErroPGM pgm_ler(const char *caminho, ImagemPGM *imagem)` | Lê uma imagem `P2` ou `P5` de `caminho`, valida cabeçalho, dimensões, `maxval`, faixa das amostras e dados excedentes, e preenche `*imagem` apenas em sucesso. |
| `ErroPGM pgm_escrever(const char *caminho, const ImagemPGM *imagem, int formato)` | Valida metadados e amostras e grava a imagem em `PGM_FORMATO_P2` (`2`) ou `PGM_FORMATO_P5` (`5`). Em P2, quebra linhas respeitando o limite recomendado de 70 caracteres do Netpbm. Em falha de E/S após abertura, remove o arquivo parcial. |
| `pgm_escrever_fluxo` | Escreve P2 ou P5 em um `FILE *` já aberto em modo binário. O chamador verifica o fechamento e gerencia o caminho. O decoder usa essa função para gravar pelo fluxo criado de modo exclusivo. |
| `void pgm_liberar(ImagemPGM *imagem)` | Libera `imagem->pixels` e zera todos os campos (seguro para `NULL`). |
| `int pgm_dimensoes_trabalho(const ImagemPGM *imagem)` | Retorna `1` se a imagem for quadrada com lado `128`, `256`, `512` ou `1024` (§2.3 do enunciado), e `0` caso contrário. |
| `const char *pgm_mensagem(ErroPGM erro)` | Retorna descrição textual em português para cada código de `ErroPGM`. |

### Códigos de erro (`ErroPGM`)

- `PGM_OK`: operação concluída sem erros.
- `PGM_ARGUMENTO`: ponteiro nulo ou formato de escrita diferente de `2` (`P2`) e `5` (`P5`).
- `PGM_IO`: erro ao abrir, ler, gravar ou fechar o arquivo.
- `PGM_FORMATO`: assinatura diferente de `P2`/`P5`, caractere inválido (inclusive byte NUL `0x00`) ou número negativo/não decimal.
- `PGM_DIMENSOES`: largura/altura zero, overflow na leitura da dimensão ou overflow em `largura * altura`.
- `PGM_MAXVAL`: `maxval` igual a `0`, maior que `255` ou overflow numérico em `maxval`.
- `PGM_AMOSTRA`: amostra maior que `maxval` ou overflow numérico em amostra P2.
- `PGM_TRUNCADO`: arquivo vazio, comentário interrompido por EOF no cabeçalho ou raster incompleto.
- `PGM_MEMORIA`: falha em `malloc`.
- `PGM_EXCEDENTE`: dados extras inesperados após o raster.

---

## 3. Regras de parsing, `maxval` e dados excedentes

- **Comentários e espaços:** comentários iniciados por `#` terminam em `LF` (`\n`) ou `CR` (`\r`), conforme a especificação Netpbm, e são aceitos em qualquer ponto permitido do cabeçalho e entre amostras de `P2`.
- **Transição para o raster `P5`:** exatamente um caractere de espaço em branco encerra o cabeçalho após `maxval`; imediatamente depois, todos os `largura * altura` bytes são lidos como pixels, inclusive `0x23` (`#`), `0x0A` (`\n`), `0x20` (` `) e `0x00`.
- **Política de `maxval`:** embora a §4 do PDF descreva `maxval` como o maior elemento da matriz, 29 das 39 imagens oficiais declaram `maxval = 255` com pixel máximo menor que 255. O módulo segue a especificação Netpbm, tratando `maxval` como limite superior permitido (`1..255` e `0 <= pixel <= maxval`).
- **Política de bytes após o raster `P5`:** o enunciado (§4) especifica `W * H` bytes no raster, mas 4 das 39 imagens oficiais (`4.1.05.pgm`, `4.2.07.pgm`, `5.1.14.pgm`, `5.2.10.pgm`) e os 5 exemplos com ruído possuem exatamente um `LF` (`0x0A`) após o raster. O leitor aceita **0 bytes extras ou exatamente 1 único `LF`**, rejeitando dois `LF`s, `CRLF`, espaços ou quaisquer outros bytes (`PGM_EXCEDENTE`). Em `P2`, espaços em branco e comentários finais são aceitos e demais dados são rejeitados.

> **Decisão pendente:** confirmar com o professor a manutenção da política de `maxval` como limite superior e da tolerância a um único `LF` final em `P5` para a imagem surpresa.

---

## 4. Verificações e preparação para apresentação

- **Testes unitários e negativos:** `make check-pgm` compila separadamente `build/pgm.o` e `build/test_pgm.o`, linka `build/test_pgm` e executa a suíte de [`tests/test_pgm.c`](../tests/test_pgm.c) (incluindo verificação pixel a pixel de P2/P5, bytes `0x23`/`0x0A`/`0x20`, NUL em tokens, overflows específicos por campo, excedentes, `pgm_dimensoes_trabalho`, limites de linha P2 e invariante em falha).
- **Lote oficial e exemplos:** para validar cópias extraídas fora do repositório, execute `find DIRETORIO -name '*.pgm' | sort | xargs ./build/test_pgm`.
- **Versão de apresentação (§6 do PDF):** os arquivos `include/pgm.h`, `src/pgm.c` e `tests/test_pgm.c` mantêm comentários de desenvolvimento em `trabalho-final` e o cabeçalho obrigatório com campos `[PREENCHER]`. Antes da apresentação (`main`), preencha os dados da equipe e remova os comentários do corpo mantendo apenas o cabeçalho obrigatório.
