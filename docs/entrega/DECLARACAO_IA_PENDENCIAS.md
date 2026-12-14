# Declaração de uso de IA: o que falta

Revisão da seção "Declaração de uso de IA" do README (§14 no original, §11 no README limpo), comparada com o enunciado (§5: ferramentas e versões, propósito, arquivos/funções, como a equipe verificou e exemplos de prompts) e com os guias em `docs/equipe/`.

Não há campos `[PREENCHER]` literais na declaração. O único `[PREENCHER]` do repositório está em `docs/equipe/ideias_volante_btv.md` e fala das matrículas, que já foram preenchidas (texto antigo). As lacunas reais estão abaixo. Nada foi inventado.

## O que a equipe precisa informar

1. **Modelo/versão das ferramentas de Marcela (ChatGPT e Codex).** Os registros não mostram a versão; o README diz isso de forma honesta, mas o enunciado pede a versão "quando disponível". Se ninguém souber, deixe escrito "versão não registrada".
2. **Cauê e Ruan não têm registro individual.** Cada um precisa dizer se usou IA, qual ferramenta, a versão e para quê. Se não usou, escrever "não usou". **Bruno: resolvido em 14/12/2026.** Ele informou que usou apenas o Claude. O README agora tem o registro individual dele (seção 11.6), cobrindo todas as tarefas dele no projeto, com prompts reais. Modelo e versão ficaram como "não registrados", sem versão presumida.
3. **Antigravity (Gemini) sem dono.** A declaração cita a ferramenta sem dizer quem usou (não foi o Bruno). O `docs/equipe/caue.md` menciona "o trabalho do Gemini" no módulo AMBTC (`include/ambtc.h`, `src/ambtc.c`) em andamento, mas `ambtc.c` não aparece na lista de arquivos com contribuição assistida. Confirmar quem usou e incluir os arquivos.
4. **Cauê:** o notebook (célula 23) diz que Cauê usa "modelos de IA" para análise crítica adversarial, mas a declaração não registra quais.
5. **Prompts de exemplo:** o primeiro é um resumo das regras do `SKILL.md` (o texto literal não está lá). Os outros dois não têm registro no repositório. Confirmar que foram usados ou trocar por prompts reais, por exemplo os que já estão em `docs/equipe/caue.md` (linha 236) e `docs/equipe/fernandes.md` (linha 204).
6. **Planilha:** o roteiro da equipe (`roteiro_trabalho_final.tex`) diz que a planilha também deve indicar uso de IA. Conferir se foi marcado.

## Inconsistências encontradas

- A lista de arquivos com contribuição assistida não cita a refatoração de nomes dos 8 módulos (`ambtc.c`, `interpolacao_mapa.c`, `metricas.c`, `pgm.c`, `bitstream.c`, `predicao.c`, `residual.c`, `misto.c`) registrada em `docs/entrega/CONTINUIDADE.md`. No README limpo isso foi acrescentado, com a fonte.
- O cabeçalho de `ferramentas/remover_comentarios.c` diz `gcc versao 13.3.0` **sem** o marcador `[CONFERIR NA ENTREGA]`, enquanto os outros 33 fontes C/H têm o marcador. Quando a versão do laboratório for confirmada, atualizar todos juntos.

No README limpo, cada lacuna aparece marcada como **[A EQUIPE PRECISA INFORMAR]**, para ninguém esquecer antes da entrega.
