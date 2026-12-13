# Entrega do Bruno: reconstrução, SSE, Makefile, maxval e resultados

Tudo foi refeito do zero a partir da branch `trabalho-final` (commit `d214822`). Nenhum arquivo existente do repositório foi alterado e nada foi enviado ao GitHub.

## 1. Estrutura: tudo na pasta `bruno/`

```text
sensor-data/
└── bruno/
    ├── ENTREGA.md                         este guia
    ├── Makefile.bruno                     Makefile proposto (roda da raiz)
    ├── Makefile.diff                      diferença para o Makefile da raiz (só leitura)
    ├── tests/
    │   ├── test_reconstrucao_v0.c         reconstrução e SSE
    │   └── test_maxval.c                  maxval
    ├── docs/
    │   └── bruno-reconstrucao-maxval.md   relatório com resultados
    └── resultados/
        ├── metadados.txt                  commit, compilador e comandos
        ├── categoria_b/                   --formato v0 --volente guloso
        │   ├── resultados.csv
        │   ├── bitstreams/*.bin           39 arquivos
        │   └── reconstruidas/*.pgm        39 arquivos
        └── categoria_a/                   --formato a1 --corte otimo
            ├── resultados.csv
            ├── bitstreams/*.bin           39 arquivos
            └── reconstruidas/*.pgm        39 arquivos
```

A pasta `arquivos_bruno/` continua no repositório só com a tentativa antiga (que já estava commitada); nada dela foi apagado. Se o Cauê concordar, ela pode ser removida num commit à parte.

## 1.1 Usando o `bruno.zip`

O `bruno.zip` já contém a pasta `bruno/` inteira (165 arquivos, incluindo os `.bin`). Extraia-o **na raiz do repositório**, ou seja, dentro de `ProjetoFinal\sensor-data`: no Windows, clique com o botão direito no zip → "Extrair tudo..." → escolha a pasta `sensor-data`. Ao final deve existir `sensor-data\bruno\ENTREGA.md` (e não `sensor-data\bruno\bruno\...`). Se a pasta `bruno` já existir com os mesmos arquivos, pode substituir: o conteúdo é idêntico.

## 2. Como usar o Makefile

O Makefile novo é um arquivo à parte (a regra era não alterar arquivos existentes). Rode **da raiz do repositório**, onde está o `Makefile` original:

```sh
make -f bruno/Makefile.bruno check            # 11 suítes C
make -f bruno/Makefile.bruno check-python     # suítes Python de tests/
make -f bruno/Makefile.bruno validar-imagens  # testes nas imagens de dados/oficiais e dados/exemplos
make -f bruno/Makefile.bruno clean
```

Ele compila o código da equipe normalmente (`src/`, `apps/`, `tests/`) e pega as duas suítes novas em `bruno/tests/`. Se o Cauê aprovar, as mudanças podem ir para o `Makefile` da raiz num commit separado.

`validar-imagens` procura os PGMs direto em `dados/oficiais/`. As suas imagens estão em `dados/oficiais/imagens_pgm/`; mova-as um nível acima antes de rodar.

## 3. Resultados

- **Reconstrução:** um decoder de referência escrito do zero dá exatamente os mesmos pixels que o decoder oficial: 0 pixels diferentes em 101 imagens sintéticas e nas 39 oficiais.
- **SSE:** o SSE dos pixels reconstruídos é igual ao SSE que o encoder usou para decidir cada macrobloco e igual ao do avaliador, em todos os casos.
- **Makefile:** as dependências estavam certas, mas o `make check` não rodava as suítes Python, nenhum alvo testava as imagens reais e no Windows os `.exe` não eram tratados. O `bruno/Makefile.bruno` corrige isso.
- **maxval:** preservado em todo o caminho (leitura, P2/P5, encoder, decoder, avaliador). Ponto para o professor: o PSNR usa pico 255 mesmo com maxval baixo.

**39 imagens oficiais** (SHA-256 39/39 iguais ao manifesto `experimentos/a0/entradas.sha256`):

| | Categoria B (VOLANTE) | Categoria A (A2) |
|---|---:|---:|
| Dentro do teto | 39/39 (≤ 1 bpp) | 39/39 (≤ 2 bpp) |
| bpp médio / máximo | 0,976903 / 1,000000 | 1,882478 / 1,937744 |
| PSNR médio | **31,722597 dB** | infinito (`ruler.512.pgm` sem erro); 33,810045 dB nas outras 38 |

Os valores repetem exatamente os já registrados em `experimentos/b2_maratona/` e `experimentos/a2/`. `validar-imagens` nas 39: PGM 148, reconstrução/SSE 1.248, maxval 624 verificações, todas com 0 falhas.

## 4. Passo a passo no VS Code e Git (para quem nunca fez)

**0. (Só se precisar clonar de novo)** `Ctrl+Shift+P` → `Git: Clone` → cole `https://github.com/ccauepereira/sensor-data` → escolha a pasta `ProjetoFinal` → "Open". Depois clique no nome da branch no canto inferior esquerdo e escolha `origin/trabalho-final`.

**1. Abrir a pasta.** `File` → `Open Folder...` → `ProjetoFinal\sensor-data`.

**2. Atualizar.** Ícone de controle de versão (terceiro da barra lateral, parece um galho) → `...` → `Pull`.

**3. Criar uma branch sua.** Clique no nome da branch no canto inferior esquerdo (`trabalho-final`) → `+ Create new branch...` → `bruno/reconstrucao-maxval` → Enter. A pasta `bruno/` vai junto.

**4. Adicionar os arquivos pelo terminal.** O repositório ignora `*.bin`, então os bitstreams não aparecem na lista do VS Code. Abra o terminal (`Ctrl+'`) na pasta `sensor-data` e rode:

```sh
git add bruno
git add -f bruno/resultados/categoria_a/bitstreams bruno/resultados/categoria_b/bitstreams
git status
```

O `git status` deve mostrar em verde só arquivos dentro de `bruno/` (165 arquivos novos: 6 da tarefa + 159 em `resultados/`). Não pode aparecer nada como `modified`, nem `encoder.exe`, `decoder.exe`, `avaliador.exe` ou `build/`, nem as imagens de `dados/`.

**5. Commit.** No VS Code, escreva na caixa de mensagem:

```
test: pasta bruno com conferencia de reconstrucao, SSE, maxval e resultados.csv
```

e clique em **Commit**. (Pelo terminal: `git commit -m "test: pasta bruno com conferencia de reconstrucao, SSE, maxval e resultados.csv"`.)

**6. Publicar.** Clique em **Publish Branch** (pelo terminal: `git push -u origin bruno/reconstrucao-maxval`). Se pedir login, use a conta do GitHub com acesso ao repositório.

**7. Avisar o Cauê** com a mensagem da seção 5 e o link `https://github.com/ccauepereira/sensor-data/tree/bruno/reconstrucao-maxval`.

## 5. Texto para o Cauê

> Cauê, refiz do zero as três tarefas, sem alterar nenhum arquivo que já existia. Está tudo na pasta `bruno/` da branch `bruno/reconstrucao-maxval`.
>
> 1) **Reconstrução e SSE.** Os testes que já existiam passam (`make check` e as duas suítes Python, que nenhum alvo do Makefile rodava). Criei `bruno/tests/test_reconstrucao_v0.c`, com um decoder de referência escrito do zero. Em 101 imagens sintéticas e nas 39 oficiais: 0 pixels diferentes do decoder oficial, SSE de cada macrobloco igual ao que o encoder previu, SSE total igual ao do avaliador, e tudo dentro de 1 bpp.
>
> 2) **Makefile.** `bruno/Makefile.bruno` (separado, com os comentários originais e os novos marcados `[Bruno]`), usado com `make -f bruno/Makefile.bruno check`. Acrescenta as suítes Python, um alvo para as imagens reais e o tratamento dos `.exe` no Windows. Se você aprovar, as mudanças vão para o `Makefile` da raiz.
>
> 3) **maxval.** `bruno/tests/test_maxval.c`: maxval preservado em todo o caminho, 0 falhas. Ponto para o professor: o PSNR usa pico 255 sempre; com maxval 15 dá 43,6 dB em vez de 19,0 dB.
>
> **resultados.csv** das 39 oficiais em `bruno/resultados/`: Categoria B 39/39 dentro de 1 bpp, PSNR médio 31,72 dB, bpp máximo 1,000000; Categoria A (A2) 39/39 dentro de 2 bpp, bpp máximo 1,937744. Os números batem com os da maratona B2 e do lote A2. A pasta `arquivos_bruno/` é a tentativa antiga; posso apagá-la num commit separado se você concordar.

## 6. Rascunho de mensagem para a Marcela

> Oi, Marcela! Passando como está o VOLANTE, do lado da reconstrução:
>
> - O VOLANTE da `trabalho-final` (seletor guloso do V0) está reconstruindo certo. Fiz um decoder de referência independente e ele dá exatamente os mesmos pixels que o decoder oficial nas 39 imagens oficiais.
> - O SSE que o encoder usa para decidir cada macrobloco (`sse_seguro` e `sse_detalhado`) é exatamente o SSE dos pixels reconstruídos. A conta de ganho que entra no seletor está correta.
> - O orçamento de 1 bpp bate: 39/39 dentro do teto, várias 512×512 usando exatamente 32.768 bytes. Quando o maxval não é 255, o byte extra do cabeçalho já é descontado.
> - Rodei de novo as 39 oficiais: PSNR médio 31,72 dB (Base B dava 22,82 dB). O guloso não é ótimo: na bancada da maratona, ficou a 0,88% do ótimo em média, com casos de até 47%. É o que o oráculo exato da sua etapa M2 vai medir melhor.
> - Em `bruno/Makefile.bruno` tem `make -f bruno/Makefile.bruno check-python`, que roda a `test_volente_integracao.py`. Quando você tiver um modo novo com bitstream e decoder, me passa que eu adapto o teste de reconstrução para conferir pixel a pixel e o SSE.
>
> Está tudo na pasta `bruno/` da branch `bruno/reconstrucao-maxval`.
