# Continuidade da entrega — compressor PGM

Atualizado em 14/12/2026 (horário de Fortaleza). Este arquivo descreve um checkpoint reproduzível para Bruno.

## Estado do Git

- Repositório: `git@github.com:ccauepereira/compressor-pgm.git`.
- Worktree isolado: `../compressor-pgm-entrega` (resolvido a `/home/marcelalpnts/Faculdade/Lab_Prog/Trabalho_Final/compressor-pgm-entrega`).
- Branch de continuidade: `entrega/main37-validacao`.
- Base da validação: `12f6bae3cf467e774f812b83ced8f24d69cf4dac` (bundle `main37.bundle`).
- `origin/main` observado: `f10f9a8cfb75fe45e3b2992b0f8cbf6a8f9e7e66`.
- Para ver o HEAD mais recente publicado: `git fetch origin && git rev-parse HEAD && git rev-parse origin/entrega/main37-validacao`.
- O checkpoint inicial da branch foi publicado com upstream configurado. Checkpoints publicados: `cf822683f2a227f99e5ce519194d30504460bfab` (auditoria/harness), `751203f7c479c49520537b268d8a45f297b49ff4` (nomes locais do AMBTC) e `5d7d782b48d714ca7a9efa72ab40a1534a35209c` (interpolação de mapas).
- O último checkpoint de código validado é `5d7d782b48d714ca7a9efa72ab40a1534a35209c`. Para obter o HEAD mais recente (incluindo atualizações deste documento), execute `git rev-parse HEAD`; compare com `git rev-parse origin/entrega/main37-validacao`. A `main` não foi alterada. Nenhuma lógica ou fonte oficial de algoritmo foi modificada; somente nomes locais em AMBTC mudaram.

## Bruno: obter e reproduzir

Em uma máquina com SSH autorizado e ferramentas listadas abaixo:

```sh
git clone --branch entrega/main37-validacao git@github.com:ccauepereira/compressor-pgm.git compressor-pgm-entrega
cd compressor-pgm-entrega
git rev-parse HEAD
gcc --version
make CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11'
make test
make run
make benchmark
cmp build/benchmark/resultados.csv resultados/categoria_b/resultados.csv
(cd build/benchmark && sha256sum -c ../../resultados/categoria_b/artefatos.sha256)
python3 scripts/auditar_robustez.py --saida build/auditoria-robustez-bruno
```

Dependências: GCC C11, Make, Python 3 padrão, `sha256sum`; o avaliador usa `libm` para `log10`. Os programas de compressão, descompressão e avaliação são C independentes. Entradas oficiais (37 PGM) e manifesto estão versionados. Não precisa de arquivos locais da Marcela. O diretório indicado ao harness deve ainda não existir; ele se recusa a substituir resultados.

## Checkpoint estável medido

Na referência `12f6bae`, compilação estrita sem avisos; as 8 suítes C passaram com 53.310 verificações e as suítes Python passaram com 24 testes. O alvo de apresentação também foi gerado e testado: `make apresentacao` seguido de `make -C build/apresentacao CFLAGS='-Wall -Wextra -Werror -pedantic -O2 -std=c11' test` passou com os mesmos 53.310 checks C e 24 testes Python. ASan e UBSan passaram na suíte `make test` (incluindo leak detection habilitado no processo usado).

Benchmark do bundle: 37 imagens; CSV byte a byte igual ao versionado; média aritmética PSNR `36,647659 dB` (valores finitos; SSE zero é infinito matemático, sem conversão); máximo `1,000000 bpp`; soma `1.163.264 bytes`; 0 imagens acima de 1 bpp. O manifesto confirmou exatamente 74 hashes: 37 bitstreams e 37 reconstruções. A verificação mais recente foi sobre os artefatos preservados localmente em `build/reference-12f6bae/`; para reproduzir do zero, siga os comandos acima. Esse diretório local não é dependência e não está versionado.

Auditoria adicional: `scripts/auditar_robustez.py` passou em 17 fluxos encoder→decoder→avaliador, com dimensões 128/256/512/1024, P2/P5, maxval 15, casos uniformes, rampas, bordas horizontal/diagonal, textura e aleatoriedade determinística (seed `20261214`). Todos os 17 bitstreams ficaram sob o teto físico (máximo 1 bpp). Foram rejeitados 8 PGM malformados (magic inválido, dimensão retangular, maxval 0/256, P2/P5 truncados, amostra fora do maxval, dimensão não permitida). A comparação de SSE foi recalculada diretamente; MSE do CSV tem quatro casas e foi comparado dentro de sua precisão. Saída pré-existente permaneceu intacta; repetição produziu bitstream idêntico; decoder recusou bitstream truncado e byte extra.

A suíte existente cobre vetores de padding malformado, bitstreams truncados/excedentes, limite físico exato e um bit além, PGM P2/P5, limites de maxval, determinismo e recusa de saídas existentes. Não houve defeito observado nos casos executados; isto não prova ausência de defeitos para todas as entradas.

## Alterações e trabalho em curso

- `cf82268` adicionou o relatório de validação/continuidade e harness sintético independente.
- `751203f` refatorou somente identificadores locais do módulo `src/ambtc/ambtc.c` (`i/j`, `c`, `dif`, nomes de acumuladores), sem mudar expressões ou contrato.
- `5d7d782` esclareceu nomes de linha/coluna/cantos e substituiu `7`/`49` por constantes derivadas no módulo `src/volante/interpolacao_mapa.c`; a fórmula e a ordem dos termos permanecem iguais.
- Após ambos: testes estritos e ASan/UBSan passaram (53.310 verificações C + 24 Python); o benchmark completo preservou CSV byte a byte e 74/74 hashes.
- Para os resultados exatos do HEAD: `git log -1 --oneline`; para alterações locais: `git status --short`.
- O harness independente fica em `scripts/auditar_robustez.py`; arquivos gerados são ignorados em `build/`.
- Nenhuma lógica do algoritmo, formato binário ou decoder foi alterada. A refatoração dos demais módulos permanece pendente e deve ser feita em commits pequenos, cada qual com regressão de hashes/CSV. Não misturar mudança não validada ao checkpoint de entrega.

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

Próxima tarefa recomendada para Bruno: fazer clone limpo desta branch e executar a sequência de reprodução acima; revisar o relatório/matriz e solicitar revisão humana das pendências de README. Depois, fazer refatoração de baixo risco em um único módulo, revisar diff, executar testes estritos e comparar os 74 hashes e o CSV antes/depois.

Condições para integração na `main`: validação reproduzida por Bruno, revisão deste relatório pela Marcela/equipe, resolução ou aceitação explícita de pendências do README, ausência de divergência remota e autorização humana explícita para publicar na `main`. A branch de continuidade pode receber checkpoints validados; nenhuma refatoração pode ser publicada na `main` sem essas condições.
