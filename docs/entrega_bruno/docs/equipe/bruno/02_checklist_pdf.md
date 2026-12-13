# 02 — Checklist do PDF da proposta (sensor-data-main)

Situação da main **como está hoje**. A coluna "Resolvido por" indica os itens que os patches desta pasta resolvem (ver `03_refatoracoes.md`).


Legenda: **Atende** / **Não atende** / **Precisa verificar**.

### Funcionalidade

| Requisito | Situação hoje | Como verifiquei | Resolvido por |
|---|---|---|---|
| PGM P2 e P5 (§4, §6.1) | Atende | `test_pgm` 109/0; P2 com `#` lido; decoder grava P5 e P2 | — |
| maxval ≤ 255 | Atende | `test_maxval` 434/0 | — |
| Recusar imagens fora do padrão (§2.3) | Atende | Casos #10 do 01_rodar_do_zero.md | — |
| AMBTC básico (§2.1) | Atende parcialmente | `ambtc_codificar_bloco_4x4` em `src/ambtc/ambtc.c`; `test_ambtc` confere a Figura 3 (194/25). **Não há** como rodar o AMBTC básico numa imagem inteira pela linha de comando | — |
| Mapa como bits reais | Atende | Mapa `uint16_t`, gravado com operadores bit a bit em `src/formato/bitstream.c`; `test_bitstream` 202/0 | — |
| Encoder, decoder, avaliador separados | Atende | Três `main` em `apps/`, três executáveis | — |
| Decoder só com o bitstream | Atende | `apps/decoder.c` só aceita `<bin> <pgm> [--p2/--p5]`; as 39 reconstruções batem com o manifesto | — |
| Mesmo decoder, sem dados de imagem | Atende | O mesmo executável decodifica as 39. `grep` por nomes de imagens no código não encontrou nada | — |
| Cabeçalho do bitstream | Atende | `formato_volante.h`: assinatura 0xAB, versão, lado da imagem, lado do bloco | — |
| Só biblioteca padrão (§3.4.3) | Atende | Includes padrão; sem `system`/`popen` | — |

### Categoria B

| Requisito | Situação hoje | Como verifiquei | Resolvido por |
|---|---|---|---|
| Cada imagem ≤ 1 bpp | Atende | 39/39 (#5 do 01) | — |
| Arquivo físico completo | Atende | Avaliador usa o tamanho em disco; 8×32765/262144 = 0,999908 | — |
| `resultados.csv` no formato (§3.3) | Atende | Cabeçalho e separadores corretos. Fica em `resultados/categoria_b/`, não na raiz: **precisa verificar** se o professor aceita | — |
| Reprodutível pelo commit (§3.4.1) | Atende (no conteúdo) / Precisa verificar (commit) | CSV idêntico e 78/78 hashes. Não deu para ver o hash do commit, porque não há `.git` | — |
| PSNR médio sem `inf` | Atende | Nenhuma imagem com `inf` na main | — |
| ≤ 60 s por imagem (§3.4.4) | Atende (aqui) / Precisa verificar (laboratório) | Máximo de 0,99 s neste notebook; a folga é grande | — |

### Entrega e apresentação

| Requisito | Situação hoje | Como verifiquei | Resolvido por |
|---|---|---|---|
| Cabeçalho de identificação (§6.2) | Atende parcialmente | Os 24 `.c/.h` têm nomes e matrículas, mas todos estão com `Compilador: gcc versao 13.3.0 [CONFERIR NA ENTREGA]` | **Resolvido pelos patches 0001 e 0002**
 || Compilação separada (§6.2) | Atende | Makefile: um `.o` por módulo + linkedição | — |
| Declaração de uso de IA (§5) | **Não atende por completo** | A seção existe, mas: faltam versões; faltam os arquivos e funções que tiveram contribuição de IA e como foram verificados; faltam exemplos de prompts; **o Claude não está citado** | **Parcial no patch 0006**: tabela pronta, com o Claude; a equipe preenche versões e prompts ([PREENCHER])
 || README com compilação e execução (§6.9) | Atende parcialmente | Tem `make` e uso direto; falta Windows (`mingw32-make`) | **Resolvido no patch 0006**
 || Tabela de evolução bpp/PSNR (§3.3, §6.9) | **Não atende** | Não existe tabela. Só há o resultado final | **Resolvido no patch 0006** (A0 → A1 → A2 → V1+M01)
 || Bitstreams e reconstruções disponíveis (§2.3) | **Não atende** | `saidas/` só tem `.gitkeep`, e o `.gitignore` exclui os `.bin`. Hoje só dá para gerar na hora (`make benchmark`) | **Patch 0004**: `make apresentacao` gera os 39 .bin e 39 .pgm em `saidas/`. Versionar ou não fica para a Rochelle decidir
 || Código sem comentários na apresentação (§6.7) | **Não atende (hoje)** | Cada fonte tem de 13 a 72 linhas de comentário. O próprio README lista isso como pendência | **Patch 0005**: `make sem-comentarios` gera a cópia sem comentários e confere os 78 hashes
 || Indentação (§6.6) | Atende | Leitura e compilação sem avisos | — |
| Guias da equipe atualizados | Não atende | `docs/equipe/marcela.md` e `fernandes.md` falam de A0/A1 e `formato_a0.h`, que não existem na main; vários links apontam para a `trabalho-final`; o `SKILL.md` diz que os guias "serão escritos" | — |

