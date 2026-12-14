# Pacote de envio: compressor PGM (Categoria B)

Pacote montado em 14/12/2026 a partir da main do GitHub (commit `5b51517`), com as correções da auditoria. Antes de enviar, leia a seção "O que a equipe ainda deve preencher".

**Escopo histórico:** a montagem e as verificações descritas neste arquivo pertencem ao checkout `compressor-pgm` no commit indicado; o checkout atual está no repositório `sensor-data`. Não trate os resultados abaixo como validação nova do HEAD atual sem repetir os comandos neste checkout.

## O que há no pacote

| Pasta ou arquivo | Conteúdo |
| --- | --- |
| `apps/`, `include/`, `src/` | Encoder, decoder e avaliador em C11, sem comentários no corpo e com o cabeçalho de identificação |
| `ferramentas/` | Utilitário que gera a cópia sem comentários (`make apresentacao`) |
| `tests/` | 8 suítes em C (53.310 verificações) e 5 módulos Python (24 testes) |
| `scripts/` | Benchmark, demonstração e verificação, usados pelo Makefile |
| `dados/oficiais/` | As 37 imagens oficiais, sem `ruler.512` e `gray21.512` |
| `resultados/categoria_b/resultados.csv` | CSV oficial gerado pelo avaliador (37 linhas + cabeçalho) |
| `resultados/categoria_b/artefatos.sha256` | Manifesto SHA-256 dos 74 artefatos |
| `saidas/bitstreams/`, `saidas/reconstruidas/` | 37 bitstreams `.bin` e 37 imagens reconstruídas `.pgm` |
| `docs/estudo/` | Notebook de estudo do algoritmo |
| `Makefile`, `README.md` | Compilação, execução, tabela de evolução e declaração de IA |

Ficaram fora deste pacote, mas continuam no GitHub: os guias da equipe (`docs/equipe/`) e os relatórios internos de validação (`docs/entrega/`). O README aponta para eles pelo link do GitHub.

## Conferência feita nesta pasta

Feita no Ubuntu/WSL com GCC 15.2.0 e GNU Make 4.4.1: `make clean`, `make`, `make test`, `make benchmark` e `make verificar` passaram. Os números foram 37/37 imagens até 1 bpp, 1.163.264 bytes, PSNR médio 36,647659 dB, CSV idêntico e 74/74 hashes. A pasta `saidas/` também confere com o manifesto (74/74).

## Correções aplicadas em relação à main

1. Foram incluídos os 37 bitstreams e as 37 reconstruções em `saidas/`. O `.gitignore` já permitia esses arquivos.
2. Linha "Compilador": o marcador `[CONFERIR NA ENTREGA]` saiu dos 33 fontes C/H, e a linha ficou `gcc versao 13.3.0`. É o GCC em que o CSV e o manifesto oficiais foram gerados (`resultados/metadados.txt`).
3. README: a estrutura de pastas e os links para o material interno foram ajustados, a seção 9 agora cita os artefatos em `saidas/` e a pendência 4 está resolvida.
4. README, seção 11: os registros de Cauê e Ruan foram montados a partir do Git, e o uso do Codex informado pelo Ruan foi incluído. O texto é igual ao de `Task_14_12/atualizacoes/README.md`.

## O que a equipe ainda deve preencher ANTES de enviar

1. **Declaração de IA (README, seção 11):** o uso do Codex pelo Ruan já está registrado. Ainda faltam os itens marcados **[CONFIRMAR COM CAUÊ]**, **[CONFIRMAR COM RUAN]** e **[CONFIRMAR COM CAUÊ E RUAN]**: as ferramentas que o Cauê usou, se o Ruan também usou "agy" ou Claude, os prompts dos dois e as partes do código que tiveram apoio de IA. Também é preciso dizer quem usou o Antigravity (Gemini) e confirmar os dois prompts de exemplo da seção 11.5. Os trechos estão marcados com **[A EQUIPE PRECISA INFORMAR]**. Pelo PDF, IA não declarada dá nota zero. Não deixe a IA inventar esses dados.
2. **Planilha da competição:** atualizar a linha da equipe com o hash do commit final que contém este pacote e com "Uso de IA: Sim". O hash registrado antes era o `147c0c7`, que usava o CSV antigo.
3. **Tempo no laboratório (60 s por imagem):** ainda não foi medido lá. Localmente, o encoder mais lento ficou entre 4,4 e 30,4 s.
4. **Resposta do professor sobre `maxval` e o LF final do P5:** ainda não há registro.
5. **Notebook:** abrir no GitHub ou no Jupyter para ver se renderiza bem.
6. **(Opcional) Linha "Compilador":** se o professor pedir a versão do laboratório, trocar `13.3.0` pela que `gcc --version` mostrar lá, nos 34 arquivos.

Depois de resolver esses itens, copie o conteúdo desta pasta por cima da main do repositório. Não apague `docs/equipe/` nem `docs/entrega/`, porque o README aponta para eles. Faça o commit, o push e mande ao professor o link do GitHub, como pede o PDF.
