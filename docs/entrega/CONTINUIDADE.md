# Continuidade da entrega — compressor PGM

Atualizado em 14/12/2026 (horário de Fortaleza). Este arquivo descreve um checkpoint reproduzível para Bruno.

**Registro histórico:** os caminhos, branches e instruções abaixo referem-se ao checkout `compressor-pgm` e aos checkpoints anotados em cada seção. O checkout atual desta pasta é `sensor-data`; não use os estados de `main`, `trabalho-final` ou worktrees descritos aqui como estado Git atual sem conferi-los primeiro.

## Atualização de estado — 14/12/2026, tarde

- A `main` avançou por fast-forward até `d760878319dba22bf167a4f4790351aaa2d1a883`, o mesmo commit da branch `entrega/main37-validacao`, sem merge e sem force push. As menções a `origin/main` em `f10f9a8` e a "publicação aguardando autorização" neste arquivo descrevem o momento em que ele foi escrito.
- Depois de `d760878`, Bruno subiu na `main` só documentação: `README.md` reorganizado, `docs/estudo/notebook_estudos.ipynb` corrigido e `docs/entrega/RELATORIO_FINAL.md`, `REVISAO_NOTEBOOK.md`, `DECLARACAO_IA_PENDENCIAS.md` e `evidencias/`. Código, `Makefile`, scripts, testes, `dados/` e `resultados/` continuam idênticos ao checkpoint `acb3c1b`.
- Verificação no commit `5b51517e450bd0ffd1bbde9e23f1def7bf6e6238` da `main` (Ubuntu/WSL2, GCC 15.2.0, `-Werror`): `make verificar` passou com 53.310 verificações C, 24 testes Python, 37/37 imagens até 1 bpp, 1.163.264 bytes, PSNR médio 36,647659 dB, CSV idêntico e 74/74 hashes. `make apresentacao` gerou a cópia, que compilou e passou nos testes.
- A `trabalho-final` não foi alterada (último commit em 13/12).
- Pendências humanas e de laboratório continuam as mesmas listadas abaixo. Novidades: tempo local máximo de 10,8 s por imagem (não substitui o laboratório) e notebook corrigido em 6 células; a visualização no Jupyter ainda não foi registrada.

## Estado do Git

- Repositório: `git@github.com:ccauepereira/compressor-pgm.git`.
- Worktree isolado: `../compressor-pgm-entrega` (resolvido a `/home/marcelalpnts/Faculdade/Lab_Prog/Trabalho_Final/compressor-pgm-entrega`).
- Branch de continuidade: `entrega/main37-validacao`.
- Base da validação: `12f6bae3cf467e774f812b83ced8f24d69cf4dac` (bundle `main37.bundle`).
- `origin/main` observado: `f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66`. Esse commit é ancestral de `12f6bae`; a relação foi confirmada com `git merge-base --is-ancestor`.
- Para ver o HEAD mais recente publicado: `git fetch origin && git rev-parse HEAD && git rev-parse origin/entrega/main37-validacao`.
- O checkpoint inicial da branch foi publicado com upstream configurado. Checkpoints publicados: `cf822683f2a227f99e5ce519194d30504460bfab` (auditoria/harness), `751203f7c479c49520537b268d8a45f297b49ff4` (AMBTC), `5d7d782b48d714ca7a9efa72ab40a1534a35209c` (interpolação), `cfce917a91ed8b5068dec97f8b449a6fff2b0243` (correções documentais/notebook) e `048fae2d5bc420f6d159606aeef7c95d1f34b1c0` (métricas).
- O último checkpoint de código e configuração antes deste fechamento é acb3c1bfa60224c51d90f5980574434edd540ab7, com a simplificação do Makefile. Os oito módulos prioritários foram concluídos e validados; o checkpoint acb3c1b é ancestral de origin/entrega/main37-validacao. origin/main permanece f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66. A limpeza de comentários concluiu sem modificar os 34 fontes C/H, que já estavam sem comentários no corpo. A main e trabalho-final não foram alteradas.

## Bruno: obter e reproduzir

Em uma máquina com SSH autorizado e ferramentas listadas abaixo:

```sh
git clone --branch entrega/main37-validacao git@github.com:ccauepereira/compressor-pgm.git compressor-pgm-entrega
cd compressor-pgm-entrega
git rev-parse HEAD
gcc --version
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11' compilar
make testar
make executar IMAGEM=dados/oficiais/house.pgm
make verificar
python3 scripts/auditar_robustez.py --saida build/auditoria-robustez-bruno
```

Dependências: GCC C11, GNU Make, Python 3 padrão; o avaliador usa `libm` para `log10`. O verificador de CSV/SHA-256 usa somente `hashlib` da biblioteca padrão, sem depender de `sha256sum`. Os programas de compressão, descompressão e avaliação são C independentes. Entradas oficiais (37 PGM) e manifestos estão versionados. Não precisa de arquivos locais da Marcela. O diretório indicado ao harness deve ainda não existir; ele se recusa a substituir resultados.

## Checkpoint estável medido

## Benchmarks separados

| Rodada | Código/HEAD | O que foi executado | Resultado usado? |
| --- | --- | --- | --- |
| Referência estável | Worktree separado no commit exato `12f6bae3cf467e774f812b83ced8f24d69cf4dac` | Build estrito, 8 suítes C (53.310 verificações), 24 testes Python, benchmark completo, `cmp` do CSV e 74 hashes | Sim: 37 imagens, PSNR médio `36,647659 dB`, `1.163.264` bytes, máximo `1,000000 bpp`, zero acima do limite; CSV idêntico; 74/74 |
| Refatorações | Branch `entrega/main37-validacao` após `751203f` e `5d7d782` | Build/testes estritos, benchmark completo, CSV e 74 hashes; depois ASan/UBSan com leak detection nos testes | Sim: mesmos números, CSV idêntico e 74/74; nenhuma reclamação dos sanitizadores |
| Repetição redundante interrompida | Uma execução separada de `make benchmark` | Interrompida manualmente após 24 bitstreams gerados | Não; não é usada como benchmark completo nem para CSV/hashes |

A referência `12f6bae` é o último commit estável destinado à possível publicação na `main`. `f10f9a8` é ancestral de `12f6bae`, e `12f6bae` é ancestral da branch de continuidade; publicar a referência é fast-forward possível com as refs atualmente observadas. A publicação aguardava autorização explícita; em 14/12 a `main` avançou por fast-forward até `d760878` (ver "Atualização de estado"). A referência reproduzida fica em `/tmp/compressor-pgm-baseline-12f6bae` neste ambiente; esse worktree não é requisito para Bruno.

A média foi computada sem converter infinitos para números finitos; os 37 valores do CSV são finitos. O harness de segurança adicional e seus limites estão descritos no relatório. O worktree temporário da referência não altera o worktree original nem `trabalho-final`.

Auditoria adicional: `scripts/auditar_robustez.py` passou em 17 fluxos encoder→decoder→avaliador, com dimensões 128/256/512/1024, P2/P5, maxval 15, casos uniformes, rampas, bordas horizontal/diagonal, textura e aleatoriedade determinística (seed `20261214`). Todos os 17 bitstreams ficaram sob o teto físico (máximo 1 bpp). Foram rejeitados 8 PGM malformados (magic inválido, dimensão retangular, maxval 0/256, P2/P5 truncados, amostra fora do maxval, dimensão não permitida). A comparação de SSE foi recalculada diretamente; MSE do CSV tem quatro casas e foi comparado dentro de sua precisão. Saída pré-existente permaneceu intacta; repetição produziu bitstream idêntico; decoder recusou bitstream truncado e byte extra.

A suíte existente cobre vetores de padding malformado, bitstreams truncados/excedentes, limite físico exato e um bit além, PGM P2/P5, limites de maxval, determinismo e recusa de saídas existentes. Não houve defeito observado nos casos executados; isto não prova ausência de defeitos para todas as entradas.

## Alterações e trabalho em curso

- `cf82268` adicionou relatório e harness independente.
- `751203f` refatorou identificadores locais de `src/ambtc/ambtc.c`.
- `5d7d782` esclareceu coordenadas/cantos e constantes derivadas em `src/volante/interpolacao_mapa.c`, mantendo fórmula e ordem dos termos.
- Módulos refatorados e validados: `src/ambtc/ambtc.c`, `src/volante/interpolacao_mapa.c`, `src/avaliacao/metricas.c`, `src/imagem/pgm.c`, `src/formato/bitstream.c`, `src/volante/predicao.c`, `src/volante/residual.c` e `src/volante/misto.c`.
- Todos os seis módulos priorizados na Sessão 14 (`metricas.c`, `pgm.c`, `bitstream.c`, `predicao.c`, `residual.c`, `misto.c`) têm commits separados e foram validados individualmente. A limpeza de comentários foi auditada antes deles: nenhum dos 34 `.c/.h` rastreados exigiu edição, pois a ferramenta encontrou os corpos já limpos.
- O checkpoint `8c599fd` renomeia identificadores locais no parser, leitura/escrita e visualização PGM. Build estrito e testes C/Python passaram (53.310 verificações C + 24 Python); benchmark completo de 37 imagens repetiu PSNR médio 36,647659 dB, 1.163.264 bytes totais, máximo 1,000000 bpp, 0 acima do limite. O CSV foi idêntico e os 74 hashes passaram. `git diff --check` passou antes do commit. Equivalência foi observada no escopo testado; não é prova para toda entrada.
- O checkpoint `5718e2f` esclarece nomes de valores de bits, bytes lidos, acumuladores e padding. A suíte estrita passou (53.310 verificações C + 24 Python); benchmark de 37 imagens repetiu os mesmos agregados, CSV byte a byte idêntico e 74/74 hashes. `git diff --check` passou antes do commit.
- O checkpoint `26d9730` esclarece os campos de largura e os nomes de valores intermediários da codificação de tons e índices preditivos. A suíte estrita passou (53.310 verificações C + 24 Python); benchmark de 37 imagens repetiu os mesmos agregados, CSV idêntico e 74/74 hashes. Nenhuma fórmula ou representação foi intencionalmente alterada.
- O checkpoint `f9137a7` esclarece nomes de quantização, custo de fluxo, coeficientes e pixels reconstruídos. A suíte estrita passou (53.310 verificações C + 24 Python); benchmark de 37 imagens repetiu os mesmos agregados, CSV idêntico e 74/74 hashes. Nenhuma fórmula ou representação foi intencionalmente alterada.
- O checkpoint `dd2404b` esclarece nomes dos pixels de entrada/reconstruídos, parâmetros de divisão/arredondamento, limites e reconstrução de quadrantes. A suíte estrita passou (53.310 verificações C + 24 Python); benchmark de 37 imagens repetiu os mesmos agregados, CSV idêntico e 74/74 hashes. Nenhuma conta ou regra de seleção foi intencionalmente alterada.
- Validação integrada final do estado `dd2404b`: suíte estrita e benchmark das 37 imagens acima; ASan/UBSan em build isolado `build/san`, com `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` e `UBSAN_OPTIONS=halt_on_error=1`, passaram nas suítes (53.310 verificações C e 24 Python), sem relatório de sanitizador.
- Depois da limpeza/auditoria de comentários, a ferramenta não encontrou diferenças em nenhum dos 34 `.c/.h` rastreados; os fontes finais já estavam sem comentários de corpo. A auditoria e os testes ASan/UBSan pós-limpeza estão registrados no commit separado `0d44c63`; não houve edição de fonte decorrente dessa etapa.
- Para os resultados exatos do HEAD: `git log -1 --oneline`; para alterações locais: `git status --short`.
- **Limpeza de comentários:** a ferramenta `build/remover_comentarios` foi aplicada a todos os 34 `.c/.h` rastreados, inclusive testes e a própria ferramenta; os cabeçalhos de identificação ficaram byte a byte íntegros, as 34 saídas foram idempotentes e coincidiram byte a byte com os fontes. Isso confirma que os fontes já não tinham comentários no corpo; nenhum `.c/.h` precisou mudar. A validação pós-limpeza passou build estrito, 53.310 checks C, 24 Python, ASan/UBSan com leak detection, benchmark, CSV, 74 hashes e `git diff --check`. O commit separado registra essa auditoria.
- O harness independente fica em `scripts/auditar_robustez.py`; arquivos gerados são ignorados em `build/`.
- Nenhuma lógica do algoritmo, formato binário ou decoder foi alterada. Os oito módulos prioritários foram concluídos; não há outra refatoração autorizada neste encerramento. A simplificação do Makefile foi validada e publicada em acb3c1b.

## Pendências do README e do enunciado

1. Medir tempo na máquina real do laboratório (60 s por imagem): **pendente de teste no laboratório**. Tempo local não substitui esse teste.
2. Professor confirmar política para `maxval` como limite superior sem ocorrência obrigatória e para LF final após raster P5: **pendente de verificação humana**.
3. Conferir renderização visual do notebook no Jupyter e GitHub: **pendente de verificação humana**.
4. Completar versões exatas das ferramentas de IA por integrante e confirmar declaração/prompts/contribuições: **pendente de verificação humana**.
5. Confirmar compilador da máquina do laboratório e substituir `[CONFERIR NA ENTREGA]` nos cabeçalhos quando houver evidência: **pendente de teste no laboratório**. A máquina local usou GCC 15.3.0 nesta rodada; `resultados/metadados.txt` documenta GCC 13.3.0 na medição anterior.
6. Revisão humana final por todos, defesa e conferência das regras de apresentação/entrega: **pendente de verificação humana**.
7. Atualizar a documentação da refatoração somente depois de mudanças efetivamente aprovadas; não remover pendências sem evidência.

A matriz detalhada e procedimentos estão em [RELATORIO_VALIDACAO.md](RELATORIO_VALIDACAO.md). A versão individual de preparação oral não está versionada: `estudos_marcela/13_defesa_final.md` (ignorada pelo Git).

## Defeitos, riscos e próxima tarefa

Não foi encontrado contraexemplo de segurança funcional na auditoria executada. Risco remanescente: cobertura finita de imagens e sementes, diferença de máquina/compilador e limite de tempo de laboratório ainda não medido. A repetição redundante do benchmark no diretório `build/benchmark` foi interrompida após 24 arquivos produzidos; ela não foi usada como resultado. O checkpoint completo permanece preservado em `build/reference-12f6bae/` local, e uma reprodução limpa é `make benchmark` (o alvo recria `build/benchmark`).

Próxima tarefa recomendada para Bruno: obter a branch entrega/main37-validacao, conferir o HEAD e as pendências abaixo, e decidir com a equipe os próximos passos. A validação humana da Marcela confirmou make executar e make verificar no checkpoint acb3c1b: 53.310 verificações C sem falhas, 24 testes Python, 37/37 imagens até 1 bpp, PSNR médio 36,647659 dB, 1.163.264 bytes, CSV idêntico e 74/74 hashes. A revisão humana e laboratorial ainda pendente está listada explicitamente; não integrar à main sem autorização separada. (Atualização: a integração por fast-forward até `d760878` já foi feita.)
## Sessão 15 — Refatoração do Makefile

- Referência no início: `f30936a`; branch `entrega/main37-validacao`, worktree limpo e sincronizado, `origin/main` em `f10f9a8`. `trabalho-final` e `main` não foram alteradas.
- O Makefile passou de 338 para 238 linhas. As regras individuais de compilação e listas manuais de cabeçalhos foram substituídas por uma regra padrão com `-MMD -MP`; os testes de dependências provaram a recompilação após uma alteração de cabeçalho em diretório temporário. Os loops repetidos de `benchmark`/`benchmark-v4` e os fluxos `run`/`demo`/`demo-v4` foram centralizados em dois scripts Python padrão. O alvo `verificar` e o script de verificação comparam CSV e SHA-256 sem alterar as referências.
- Comandos curtos: `compilar`, `executar IMAGEM=...`, `testar`, `avaliar`, `verificar`, `limpar`, `ajuda`. Os nomes antigos, V4, alvos individuais `check-*`, `validar-imagens` e `apresentacao` foram mantidos. `V=1` mostra os comandos de compilação.
- Validação: build limpo e incremental estritos; cabeçalho alterado em cópia isolada; oito suítes C (53.310 verificações), 24 testes Python; 37 imagens no benchmark, PSNR médio 36,647659 dB, 1.163.264 bytes, bpp máximo 1,000000; CSV idêntico e 74/74 hashes; `make verificar` passou; ASan/UBSan/LSan passaram nas suítes em cópia descartável; árvore de apresentação passou as 24 provas Python e as oito suítes C; a ferramenta de comentários foi executada em 34 fontes e produziu arquivos byte a byte iguais.
- Testados os fluxos `executar IMAGEM=...`, `demo`, `demo-v4`, `avaliar`, `verificar`, `benchmark-v4`, `apresentacao`, `limpar` e `ajuda`. O modo V4 produz atualmente 31,124067 dB, 1.161.699 bytes e máximo 0,999985 bpp. Seu CSV/manifesto histórico diverge em 18/74 hashes. A receita do Makefile original `f30936a` gerou CSV byte a byte igual ao alvo refatorado; esta divergência já existia antes da mudança do Makefile e os arquivos históricos foram preservados. A causa histórica específica não foi investigada nesta sessão.
- O material individual fica em `estudos_marcela/15_makefile.md` e é ignorado pelo Git. O documento explica alvos, dependências automáticas, variáveis, regras padrão, variáveis automáticas, flags, incremento, `.PHONY`, limpeza segura e perguntas para a defesa.
- Limite: execução em Linux; Windows não foi testado nesta sessão. Os fontes C, formato binário e algoritmos não foram alterados.


## Sessão 16 — Fechamento e transferência definitiva

- Checkpoint validado de código/configuração: acb3c1bfa60224c51d90f5980574434edd540ab7; antes das correções documentais, origin/entrega/main37-validacao estava sincronizada com esse commit. origin/main = f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66 e é ancestral da branch. O bundle estável 12f6bae3cf467e774f812b83ced8f24d69cf4dac também é ancestral.
- Validação humana informada por Marcela: ela executou make executar e make verificar. O resultado confirmou 53.310 verificações C sem falhas, 24 testes Python aprovados, 37/37 imagens dentro de 1 bpp, PSNR médio 36,647659 dB, 1.163.264 bytes, CSV idêntico e 74/74 hashes SHA-256. Não repetimos a suíte completa porque fontes, scripts e configuração não mudaram desde o checkpoint.
- Confirmação independente sem recompressão: scripts/verificar_benchmark.py comparou o CSV gerado já disponível com o CSV versionado e verificou os 74 hashes; ambos passaram.
- Oito módulos prioritários concluídos: ambtc.c, interpolacao_mapa.c, metricas.c, pgm.c, bitstream.c, predicao.c, residual.c e misto.c. A ferramenta de remoção de comentários foi auditada nos 34 arquivos C/H e não encontrou diferenças; os corpos já estavam sem comentários. Sessão 15 simplificou o Makefile (338 para 238 linhas), adicionou os aliases em português e o alvo verificar.
- Candidato estável para publicação isolada na main: 12f6bae3cf467e774f812b83ced8f24d69cf4dac, fast-forward desde origin/main. O HEAD refatorado acb3c1b é o estado validado da branch de continuidade, mas sua integração à main depende de autorização explícita da Marcela. Nenhuma publicação na main foi feita nesta sessão.
- Divergência V4: os resultados arquivados em resultados_v4_historico.csv e artefatos_v4_historico.sha256 não coincidem com a reprodução atual de make benchmark-v4. A reprodução atual mediu 31,124067 dB, 1.161.699 bytes e máximo de 0,999985 bpp; 18/74 hashes do manifesto histórico divergem. A receita do Makefile original f30936a reproduziu o mesmo CSV atual. Os arquivos históricos foram preservados e a causa específica da divergência não foi investigada. Isso não afeta a configuração escolhida, conferida pelo alvo verificar.
- Pendências humanas/laboratoriais: medir o limite de 60 segundos por imagem no computador do laboratório; confirmar com o professor a política de maxval não atingido e LF após raster P5; registrar modelo/versão exatos das ferramentas de IA por integrante (não inferir modelos do Codex ou ChatGPT); verificar a versão do compilador do laboratório e resolver os marcadores de cabeçalho; inspecionar visualmente o notebook no Jupyter e no GitHub; concluir revisão humana da equipe, defesa e requisitos de apresentação.
- Instruções para Bruno: obtenha a branch com git clone --branch entrega/main37-validacao git@github.com:ccauepereira/compressor-pgm.git; confira git rev-parse HEAD; rode make executar IMAGEM=dados/oficiais/house.pgm e make verificar. Leia esta lista de pendências e o RELATORIO_VALIDACAO.md. A reprodução dos testes completos pode ser feita quando houver alteração de fontes, scripts ou configuração, ou quando Bruno precisar de confirmação própria. Para a main, aguarde autorização expressa da Marcela e use somente fast-forward, sem force push. (Atualização: feito; a `main` está em `d760878` mais commits só de documentação.)
