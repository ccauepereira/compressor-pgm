# Declaração de uso de IA: o que falta

Revisão da seção "Declaração de uso de IA" do README (§14 no original, §11 no README limpo), comparada com o enunciado (§5: ferramentas e versões, propósito, arquivos/funções, como a equipe verificou e exemplos de prompts) e com os guias em `docs/equipe/`.

Não há campos `[PREENCHER]` literais na declaração. O único `[PREENCHER]` do repositório está em `docs/equipe/ideias_volante_btv.md` e fala das matrículas, que já foram preenchidas (texto antigo). As lacunas reais estão abaixo. Nada foi inventado.

## O que a equipe precisa informar

1. **Modelo/versão das ferramentas de Marcela (ChatGPT e Codex).** Os registros não mostram a versão; o README diz isso de forma honesta, mas o enunciado pede a versão "quando disponível". Se ninguém souber, deixe escrito "versão não registrada".
2. **Cauê e Ruan: parcialmente resolvido em 14/12/2026.** Os dois informaram em conjunto, por mensagem repassada, que usaram IA para pensar nos algoritmos, com "agy", Claude e Codex. Isso entrou no README (tabela 11.1, itens 11.2 e 11.3). A seção 11.6 agora tem um registro individual para cada um, montado a partir do repositório (commits por autor, `git blame` no commit `5b51517`, `docs/equipe/caue.md`, `docs/equipe/fernandes.md` e `docs/anotacao_commit_v1.md`), sem separar as ferramentas por pessoa.

   **Uso do Codex por Ruan.** A pedido de Ruan, o Codex executou V1 nas imagens e no avaliador, analisou a branch experimental e conduziu testes sintéticos e comparações relacionados à seleção e ao PDF, usando cópias temporárias fora das fontes oficiais. As cópias e scripts auxiliares foram removidos a pedido. O README (11.1 e 11.6) registra essas tarefas separadamente da mensagem conjunta sobre ideação algorítmica, que não distribui as ferramentas por pessoa. Modelo, versão e prompts usados nessas tarefas não foram registrados. Continua pendente confirmar que ferramentas cada integrante usou na ideação e se o commit do V1 (`4ffb009`) teve apoio de IA.

   Ainda falta, marcado como **[CONFIRMAR COM CAUÊ]** ou **[CONFIRMAR COM CAUÊ E RUAN]**:
   - o nome completo da ferramenta "agy";
   - quem usou cada ferramenta;
   - modelos e versões;
   - exemplos de prompts;
   - arquivos e funções com contribuição de IA;
   - os 3 commits com autor "Codex" (`11eb24d`, `9aed5bc` e `12f6bae`) não dizem qual integrante os conduziu.

   Atenção: pelo `git blame`, as 389 linhas de `ferramentas/remover_comentarios.c` vêm de commits de Cauê, mas o registro do Bruno diz que a ferramenta faz parte do que ele entregou. Conferir com os dois e ajustar um dos registros.

   **Bruno: resolvido em 14/12/2026.** Ele informou que usou apenas o Claude. O README agora tem o registro individual dele (seção 11.6), cobrindo todas as tarefas dele no projeto, com prompts reais. Modelo e versão ficaram como "não registrados", sem versão presumida.
3. **Antigravity (Gemini) sem dono.** A declaração cita a ferramenta sem dizer quem usou (não foi o Bruno). O `docs/equipe/caue.md` menciona "o trabalho do Gemini" no módulo AMBTC (`include/ambtc.h`, `src/ambtc.c`) em andamento, mas `ambtc.c` não aparece na lista de arquivos com contribuição assistida. Confirmar quem usou e incluir os arquivos. Cauê e Ruan citaram "agy"; se for o Antigravity, falta só dizer quem usou e em quais arquivos.
4. **Cauê:** o notebook (célula 23) diz que Cauê usa "modelos de IA" para análise crítica adversarial. Agora há a lista conjunta ("agy", Claude e Codex), mas não a de cada um.
5. **Prompts de exemplo:** o primeiro é um resumo das regras do `SKILL.md` (o texto literal não está lá). Os outros dois não têm registro no repositório. Confirmar que foram usados ou trocar por prompts reais, por exemplo os que já estão em `docs/equipe/caue.md` (linha 236) e `docs/equipe/fernandes.md` (linha 204).
6. **Planilha:** o roteiro da equipe (`roteiro_trabalho_final.tex`) diz que a planilha também deve indicar uso de IA. Conferir se foi marcado.

## Inconsistências encontradas

- A lista de arquivos com contribuição assistida não cita a refatoração de nomes dos 8 módulos (`ambtc.c`, `interpolacao_mapa.c`, `metricas.c`, `pgm.c`, `bitstream.c`, `predicao.c`, `residual.c`, `misto.c`) registrada em `docs/entrega/CONTINUIDADE.md`. No README limpo isso foi acrescentado, com a fonte.
- O cabeçalho de `ferramentas/remover_comentarios.c` diz `gcc versao 13.3.0` **sem** o marcador `[CONFERIR NA ENTREGA]`, enquanto os outros 33 fontes C/H têm o marcador. Quando a versão do laboratório for confirmada, atualizar todos juntos.

No README, cada lacuna aparece marcada como **[A EQUIPE PRECISA INFORMAR]** ou **[CONFIRMAR COM ...]**, para ninguém esquecer antes da entrega.
