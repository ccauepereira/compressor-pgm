# 04 — Organização do repositório: main × trabalho-final


### SOBE PARA A MAIN (já está lá e está correto)

- `apps/encoder.c`, `decoder.c`, `avaliador.c`
- `include/` e `src/` (pgm, ambtc, bitstream, metricas, volante, formato_volante, interpolacao_mapa)
- `tests/*.c` (7 suítes)
- `Makefile`, `.gitignore`
- `dados/oficiais/` (39 PGM com a nota de origem USC-SIPI)
- `resultados/categoria_b/resultados.csv`, `artefatos_v1_m01.sha256`, `resultados/metadados.txt`
- `scripts/avaliar_volante.py`

### SOBE, MAS PRECISA DE AJUSTES

- `README.md`: tabela de evolução, declaração de IA completa, Windows, como gerar os artefatos da apresentação.
- `docs/equipe/marcela.md`, `fernandes.md`, `bruno.md`, `caue.md`: tirar A0/A1 e os links para arquivos que não estão na main, ou trocar por links fixos para a `trabalho-final`.
- `docs/equipe/SKILL.md`: atualizar o trecho "serão escritos".
- `docs/estudo/notebook_estudos.ipynb`: conferir se ainda bate com o código da main.
- Cabeçalho `Compilador:` nos 24 fontes.
- **Candidatos vindos da `trabalho-final` (decisão da equipe):** `docs/ambtc.md`, `docs/pgm.md`, `docs/bitstream.md` e `docs/arquitetura.md` ajudam a explicar, mas têm caminhos antigos (ex.: `include/bitstream.h`, `[PREENCHER]`). Também entraria aqui a demonstração do AMBTC básico que o Fernandes está preparando.

### FICA NA TRABALHO-FINAL

- `experimentos/` inteiro (a0, a1, a2, b2_maratona, b_mapa_parcial, correcoes_volante, histogramas, marcela_volante_b, passarinho, pesquisa_b, testes_legados, validacao_bruno, volante40, volante_pos_auditoria)
- PASSARINHO, VOLANTE misto (V5), preditivo/resíduo (V6): `passarinho.*`, `misto.*`, `predicao.*`, `residual.*`, `test_passarinho.c`, `test_misto.py`, `test_predicao.py` e as flags correspondentes do encoder
- `scripts/avaliar_lote.py`, `avaliar_passarinho.py`, `avaliar_correcoes_volante.py`, `perfil_datasets.py`
- `docs/auditoria_v1_0.md`, `anotacao_commit_v1.md`, `bruno-reconstrucao-maxval.md`, `desafio.md`, `docs/perfil/`, `docs/equipe/ideias_volante_btv.md`, `roteiro_trabalho_final.*`
- `docs/referencias/codigo-professor/` (código do professor: não redistribuir na entrega)
- `resultados/categoria_a/` e `resultados/artefatos.sha256` (a main compete só na B)

Observação: a correção do preenchimento (31,956364 dB) e a V6 (36,566664 dB) existem só na `trabalho-final`. Se alguma delas for para a main, o CSV, o manifesto e o README têm de ser gerados de novo no mesmo commit.

