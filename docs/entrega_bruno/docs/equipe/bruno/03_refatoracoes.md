# 03 — Refatorações e propostas para a main, com testes antes e depois

Todos os patches foram feitos **sobre a cópia local do `sensor-data-main`**, um tema por commit e sem mudança de algoritmo.
**Não tocam** em `experimentos/` e não alteram código de `ambtc/` ou `volante/`. O patch 0002 muda só a linha `Compilador:` do cabeçalho de 8 arquivos dessas pastas e está separado para ser aplicado ou não, conforme o Fernandes e a Marcela combinarem.

## Como testei (antes e depois de cada patch)

Ambiente: gcc 15.2.0 no Ubuntu/WSL. No Windows desta máquina o MinGW está sem bibliotecas e o `make` não existe, então executei no WSL os comandos que o `mingw32-make -n` gera.

| Verificação | Antes (main original) | Depois (6 patches aplicados) |
|---|---|---|
| Compilação `-Wall -Wextra -pedantic -std=c11` | 0 avisos | 0 avisos |
| `make check` (7 suítes) | 7/7, `FALHAS=0` | 7/7, `FALHAS=0` |
| `resultados.csv` gerado × `resultados/categoria_b/resultados.csv` | idêntico (`cmp`) | idêntico (`cmp`) |
| 39 `.bin` + 39 `.pgm` × manifesto `artefatos_v1_m01.sha256` | 78/78 | 78/78 |
| PSNR médio / bpp máximo | 31,896791 dB / 1,000000 | 31,896791 dB / 1,000000 |
| Fontes sem comentários (`make sem-comentarios`) recompilados | — | CSV idêntico e 78/78 |
| `git am` dos 6 patches numa cópia limpa da main | — | aplica sem conflito |

## Os patches

| Patch | Tema | Arquivos | Muda o comportamento? |
|---|---|---|---|
| 0001 | Tira o `[CONFERIR NA ENTREGA]` da linha `Compilador:` | 16 arquivos de `apps/`, `include/` e `src/` (exceto ambtc e volante) e `tests/` | Não (só comentário de cabeçalho) |
| 0002 | Mesma correção em `ambtc/` e `volante/` | 8 arquivos | Não. **Avisar o Fernandes e a Marcela antes** |
| 0003 | Mensagem clara quando o arquivo de saída já existe | `apps/encoder.c`, `apps/decoder.c` (nova função `destino_ja_existe`) | Só a mensagem de erro. Antes: `Erro ao publicar ... falha de entrada/saida`; depois: `Erro: o arquivo de saida 'x' ja existe. Apague-o ou escolha outro nome.` Os arquivos gerados são os mesmos |
| 0004 | Makefile: `reproduzir`, `apresentacao` e ajuda para Windows | `Makefile` | Não; só alvos novos |
| 0005 | Ferramenta e alvo `sem-comentarios` (§6.7) | `ferramentas/remover_comentarios.c` (novo), `Makefile` | Não; os fontes de desenvolvimento ficam como estão |
| 0006 | README: Windows, alvos novos, tabela de evolução, AMBTC básico, declaração de IA | `README.md` | Não |

### Detalhes da ferramenta sem comentários (0005)

- `ferramentas/remover_comentarios.c` lê um `.c`/`.h` e grava uma cópia **sem** `//` e `/* */`. Mantém o bloco de identificação do início do arquivo (§6.2) e não mexe em texto entre aspas.
- `make sem-comentarios` gera `build/sem_comentarios/` com `apps/`, `src/` e `include/` limpos, recompila essa cópia e roda `make reproduzir` dentro dela.
- Depois de gerar, conferi que só restam as 13 linhas do cabeçalho em cada fonte e que o resultado continua idêntico (78/78).
- Uso na apresentação: abrir os arquivos de `build/sem_comentarios/`, ou, se a equipe preferir, copiá-los para uma branch `apresentacao`.

## O que **não** fiz, de propósito

- Renomear funções e variáveis ou dividir `volante.c` e `formato_volante.c`: o risco é alto a menos de um dia da apresentação, e esses arquivos são das frentes do Fernandes e da Marcela.
- Atualizar os guias `docs/equipe/*.md`: o conteúdo é de cada integrante (ver `04_organizacao_main.md`).
- Um modo do encoder para o AMBTC básico em imagem inteira: está com o Fernandes.
