# VOLANTE Categoria B — relatório técnico cumulativo

**Atualizado em:** 12 de dezembro de 2026
**Responsável pela investigação:** Ana Marcela Lucena Pontes
**Branch de trabalho:** `experimento/marcela-volante-b`
**Escopo desta atualização:** Sessões 00, 01, 02A, 02B e 03; experimento isolado M01 de viabilidade lambda.

Este registro reúne evidências técnicas para revisão da equipe e do professor. A proposta M01 é experimental e ainda não foi integrada à referência V1. Nenhuma mensagem foi enviada a Ruan e nenhuma aprovação da equipe é presumida.

## 1. Objetivos e escopo de M1, M2 e M3

A responsabilidade declarada pela responsável inclui M1, M2 e M3 da Categoria B. `docs/equipe/marcela.md` descreve a frente AMBTC/encoder. `docs/equipe/ideias_volante_btv.md` apresenta uma proposta de divisão da Categoria B entre Marcela e Ruan e ressalva que ela não foi automaticamente aceita. Os documentos consultados não definem identificadores M1/M2/M3 nem os associam a subtarefas individualizadas. Este relatório preserva os identificadores declarados pela responsável sem lhes atribuir uma correspondência nova. O escopo técnico registrado aqui é a investigação de seleção e candidatos V1, sem alterar a divisão formal da equipe.

## 2. Fundamentação matemática

Para macrobloco `i`, seja `j` a representação escolhida, `eᵢⱼ` seu SSE e `cᵢⱼ` seu custo em bits. Com cabeçalho `h`, teto `T` e uma opção por bloco, o problema é minimizar `Σᵢ eᵢⱼ` sujeito a `h + Σᵢ cᵢⱼ ≤ T`. A modalidade uniforme é a reserva segura. Define-se a folga `F = T − h − Σᵢ cᵢ,uniforme`.

Para uma opção candidata de menor erro que o uniforme, o ganho é `g = SSE_uniforme − SSE_candidato` e o custo marginal é `d = bits_candidato − bits_uniforme`. O seletor lambda escolhe por bloco a opção com maior `g − λd`, comparada ao seguro, cujo score é zero. Uma busca binária altera `λ` até encontrar uma taxa que satisfaça a folga. A seleção é discreta: blocos idênticos podem trocar juntos de modo, produzindo saltos de custo. Logo, uma aproximação numérica da penalidade não garante, por si só, que a seleção agregada caiba no orçamento.

Uma alternativa `A` domina `B` apenas quando `c_A ≤ c_B` e `e_A ≤ e_B`, com ao menos uma desigualdade estrita. Comparar só o erro com a opção mais detalhada não implementa uma poda geral de Pareto. Esta observação é o fundamento de DIV-002, independente de M01.

## 3. Metodologia experimental

1. Os resultados históricos da Sessão 02B foram preservados. A reprodução atual não depende desses diretórios temporários: `reproduzir_m01.sh` extrai `origin/trabalho-final` pelo hash fixado com `git archive` e aplica os patches versionáveis em `/tmp` novo.
2. Criou-se uma cópia M01 separada a partir da composição V1. Toda alteração C ficou nessa cópia.
3. Reproduziram-se os dois PGM P5 de quadrantes de 128×128, com `maxval=255` implícito e `maxval=180` explícito. Cada tile 8×8 se repete para cobrir a imagem. As matrizes estão em `casos/`.
4. Compararam-se onze padrões determinísticos: uniforme 73, branco 255, gradiente, xadrez 4×4, quadrantes e ruído em `maxval=255`; uniforme 73, gradiente, xadrez, quadrantes e ruído em `maxval=180`. O ruído usa semente `20261212 + maxval`.
5. Em cada saída decodificada foram conferidos dimensões, `maxval`, comprimento do raster e faixa das amostras; o SSE foi somado diretamente dos pixels. Um utilitário separado percorre o bitstream, conta modos e obtém bits úteis e padding pelo contador de bits do leitor.
6. Compararam-se os nove bitstreams V1 já válidos por igualdade byte a byte. Os dois casos antes recusados não têm bitstream de baseline para comparação de bytes.
7. Mediram-se tempos com relógio de parede em uma execução por caso. São referências pontuais, não benchmark estatístico.

Não foi executada campanha de 100 mil instâncias nem lote com imagens oficiais nesta sessão. As expectativas dos commits fixados só são impostas quando se usa `--regression-m01`; sem essa opção, o script registra medições sem impor esses valores a versões futuras. A reprodução limpa mais recente passou por `make -B check` e pela validação `--regression-m01` em diretório novo.

## 4. Referências Git e procedência dos arquivos

| Referência | Hash | Uso nesta investigação |
|---|---|---|
| `HEAD` local | `ebe2ea39bf6c01c5b75ca2bf3a29b6b3d751ec44` | estado da branch de trabalho antes desta atualização |
| `origin/trabalho-final` | `6c2976f1de9597294c47ce92d45234bc66d8cb71` | árvore-base completa para compor o ambiente experimental |
| V1 do Bruno | `4ffb009cb8cbad863a718578a85c4ea0284a2b09` | fontes V1 copiadas para a composição isolada |
| branch remota `arquivos-bruno` | `debca2bf0541c91ab5484346e5830a82589aaa13` | referência consultada; sem integração posterior registrada na sessão |

O V1 é combinado com a árvore-base em `/tmp`, sem modificar a árvore principal. `patches/composicao-v1.patch` contém somente os arquivos textuais necessários à composição; `patches/test-v0-versao-5.patch` registra a adaptação temporária do fixture antigo, e `patches/M01-lambda-viable.patch` contém a alteração experimental. `referencias.sha256` lista apenas arquivos versionáveis e verificáveis em outro checkout; `referencias_historicas.md` registra separadamente hashes históricos que apontavam para `/tmp`. Nenhum arquivo oficial ou fonte do Bruno foi copiado para a árvore principal.

## 5. Funcionamento dos seletores V0, multiopção e V1

- **V0:** inicia na opção segura e trata cada promoção ao detalhado como item de mochila 0–1. Ordena por razão ganho SSE/custo adicional; desempata por custo e índice raster. A heurística pode perder para enumeração exata.
- **Multiopção da bancada:** cada macrobloco é um grupo com uma lista de opções. Mantém uma opção por bloco e atualiza as promoções marginais após cada escolha. Os resultados de 1.000 instâncias abstratas foram ótimos em 692 casos; em 40 instâncias derivadas de pixels, em 35. Um caso dirigido demonstra que acrescentar uma opção pode piorar o resultado da heurística sem alterar as opções anteriores.
- **V1:** constrói opções uniforme, interpolada, completa e detalhada 4×4; aplica filtros e seleciona modos por penalização lambda, seguida por preenchimento guloso e trocas locais. O V1 é um comparador distinto de geração e seleção, não uma chamada equivalente ao seletor multiopção.
- **Oráculos dos testes:** enumeração exata fornece a melhor seleção para a instância e lista de opções entregues; não é um algoritmo de produção escalável.

O detalhe dos contratos de custos, cabeçalho e função objetivo continua em `README.md` nesta pasta. O presente relatório não altera aquela documentação anterior.

## 6. Divergências identificadas

### DIV-001 — Seleção por lambda pode ultrapassar o orçamento

- **Identificada:** 12/12/2026. **Referência:** V1 `4ffb009` (`src/formato_v1.c`), composto sobre `6c2976f`.
- **Local:** `selecionar_por_lambda` e limites da bisseção em `v1_codificar_volente`; a rotina final de serialização também confere o orçamento.
- **Esperado:** a seleção retornada pelo lambda e as etapas seguintes devem respeitar `bits_adicionais ≤ folga_bits`; a aplicação não deve publicar stream acima do teto.
- **Observado no baseline:** em ambas as imagens de quadrantes, 256 blocos foram selecionados como detalhados, consumindo 14.336 bits adicionais, acima da folga. O codificador retorna erro interno e não publica o `.bin`.
- **Reprodução determinística:** P5 128×128; em cada tile 8×8, quatro linhas superiores são divididas em 4 pixels de tom baixo e 4 de tom médio; quatro linhas inferiores usam tons alto e máximo. `maxval=255`: `[51,102,153,255]`; `maxval=180`: `[36,72,108,180]`. Matrizes em `casos/quadrantes_8x8.csv` e `casos/quadrantes_mv180.csv`.
- **Números confirmados:** teto 2.048 bytes/16.384 bits; 256 uniformes a 9 bits; cabeçalho 16 bits implícito ou 24 explícito; reserva inicial 2.320/2.328; folga 14.064/14.056. Candidato uniforme `(9 bits, 364.144 SSE)` ou `(9,181.440)`; interpolado `(43,104.048)` ou `(43,51.840)`; completo `(91,104.048)` ou `(91,51.840)`; detalhado `(65,0)`. Cada promoção detalhada custa 56 bits e dá ganho 364.144/181.440. Maior razão: 6.502,571428… ou 3.240. Limite original inferior 0; superior igual à maior razão. O empate de score zero favorece o ganho positivo: 256 detalhados, 14.336 bits adicionais; totais 16.656 e 16.664, excesso 272/280 bits. Retorno CLI não zero; apenas logs ficaram em `repro03`, sem arquivo final publicado.
- **Hipótese e causa:** hipótese confirmada pela reprodução. A fronteira do lambda coincide com o empate de score. Como os 256 candidatos são idênticos, uma mudança infinitesimal da penalidade troca os 256 modos em conjunto. A bisseção aproxima o limite superior sem assegurar um vetor factível; termina com 256 escolhas detalhadas. A guarda final impede escrever acima do orçamento, mas converte a violação interna em falha de codificação.
- **Gravidade/impacto:** alta para disponibilidade em entradas que induzam esse salto; a entrada fica sem bitstream V1 apesar de a base segura caber.
- **Proposta experimental:** iniciar acima da maior razão positiva ganho/custo, medir explicitamente o custo. Preservar uma seleção viável; cada sondagem inviável move o limite inferior, e cada sondagem viável atualiza o limite superior e a cópia da melhor seleção factível. Validar novamente antes do ajuste e da serialização.
- **Arquivos potencialmente afetados:** `src/formato_v1.c` sob responsabilidade da frente V1; teste/build e documentação da frente VOLANTE. A integração do arquivo de referência exige alinhamento prévio com Ruan e responsáveis de V1/decoder.
- **Correção experimental:** M01 na cópia temporária: o lambda retorna uma seleção inicial admissível; o preenchimento subsequente aceita 251 promoções e mantém 5 uniformes. `maxval=255`: 16.376 bits úteis, 2.047 bytes, 8 bits de teto restantes; `maxval=180`: 16.384 bits úteis, 2.048 bytes, teto exato. SSE final é 1.820.720 e 907.200, igual ao V0 nesses casos. O custo de qualidade decorre de manter cinco blocos seguros para cumprir o orçamento.
- **Regressão/testes:** 1.359 verificações do novo teste lambda; 184 V1; 139 VOLENTE; `make check` com 54.132 verificações. Nove saídas V1 previamente válidas permaneceram byte a byte idênticas. ASan/UBSan e `-Werror` passaram com LeakSanitizer desativado pela restrição de `ptrace` do ambiente.
- **Revisão defensiva:** entre o fim das trocas locais e `iniciar_escritor`, o código não contém uma guarda agregada dos bits selecionados. As etapas incrementais e a checagem da serialização já existem. Uma guarda global antes de montar o cabeçalho tornaria o contrato explícito; proposta mínima e não aplicada: `if (bits_usados > orcamento.folga_bits || orcamento.bits_base > orcamento.limite_bits || bits_usados > orcamento.limite_bits - orcamento.bits_base) { erro = A1_ERR_INTERNO; goto liberar; }`. A ordem evita subtração sem sinal quando a base excede o teto. Essa defesa fica separada do patch M01.
- **Limitações:** teste sintético, sem imagens oficiais; tempos de uma execução; teste estrito com `-Wconversion -Wsign-conversion -Wshadow -Werror` identifica warnings preexistentes em `desempacotar_mapa16` e `empacotar_mapa16`. Não se atribui a M01 uma melhoria universal de SSE.
- **Status técnico:** reproduzida; causa confirmada; correção M01 validada em ambiente isolado. **Aprovação da equipe: pendente.**

### DIV-002 — Filtro descarta candidato não dominado

- **Identificada:** 12/12/2026. **Referência:** `4ffb009`; `src/formato_v1.c`, geração e filtragem das opções.
- **Local:** filtro que invalida candidato interpolado/completo quando seu SSE excede o SSE detalhado, ainda que tenha menor custo.
- **Esperado:** manter opções não dominadas pela relação conjunta custo/SSE.
- **Observado:** na matriz de quadrantes, interpolado `(43 bits, 104.048 SSE)` é descartado diante de uniforme `(9,364.144)` e detalhado `(65,0)`. Para `maxval=180`, `(43,51.840)` também fica entre `(9,181.440)` e `(65,0)`. O interpolado economiza 22 bits ante o detalhado e melhora SSE em relação ao uniforme, portanto não é dominado.
- **Reprodução/métricas:** mesmas imagens e procedimento da DIV-001; instrumentação da Sessão 02B verificou a validade estrutural antes do filtro e `dominated=0` para o interpolado. Não foi verificada no corpus oficial.
- **Hipótese/causa:** confirmada no código e caso sintético. A poda usa apenas comparação de SSE com o modo detalhado e não testa dominância em taxa e distorção simultaneamente.
- **Gravidade/impacto:** pode excluir uma alternativa útil com restrição apertada e tornar o conjunto elegível incompleto.
- **Proposta:** construir a fronteira de Pareto entre candidatos válidos e comparar com o oráculo. **Não implementada nesta sessão.**
- **Arquivos afetados:** geração/filtro em `src/formato_v1.c`, testes e contrato de candidatos; categoria B, com alinhamento do responsável pelo V1 antes de integração.
- **Correção experimental/testes:** nenhuma nesta sessão. M01 preserva o filtro. Os testes atuais não validam a fronteira integral.
- **Previsão matemática exata (não executada pelo encoder com o filtro alterado):** foram enumeradas todas as distribuições inteiras `(uniforme, interpolado, detalhado)` cuja soma é 256 e cujo total de bits cabe em 16.384. O completo foi excluído por ser dominado pelo interpolado (mesmo SSE, custo maior). Em `maxval=255`, o ótimo entre esses modos é `(0,13,243)`: SSE `13×104.048 = 1.352.624`; `16 + 13×43 + 243×65 = 16.370` bits úteis, 6 bits de padding e 2.047 bytes. A M01 `(5,0,251)` tem SSE 1.820.720; a redução prevista é 25,70938969% e o ganho de PSNR é 1,29066074 dB. Em `maxval=180`, o ótimo também é `(0,13,243)`: SSE `13×51.840 = 673.920`; `24 + 13×43 + 243×65 = 16.378` bits úteis, 6 bits de padding e 2.048 bytes. Frente à M01 `(5,0,251)`, SSE 907.200, a redução prevista é 25,71428571% e o ganho de PSNR é 1,29094696 dB. Enumeração independente confirmou que nenhuma outra distribuição desses três modos tem SSE menor sob o teto. São previsões combinatórias, não bitstreams medidos com DIV-002 corrigida.
- **Limitações:** evidência de filtragem em duas imagens sintéticas, sem corpus oficial; não atribuir o candidato não dominado ao defeito lambda.
- **Status técnico:** divergência reproduzida e causa confirmada; correção pendente. **Aprovação da equipe: pendente.**

### DIV-003 — Possíveis substituições prejudiciais no ajuste pós-lambda

- **Identificada:** 12/12/2026. **Referência:** `4ffb009`; ajuste guloso em `v1_codificar_volente` (`src/formato_v1.c`).
- **Comportamento esperado:** trocar a opção de um bloco apenas quando a seleção global preserva orçamento e não piora o objetivo ou quando há justificativa marginal explícita.
- **Comportamento observado:** o branch de ajuste pode aceitar uma alternativa de menor custo sem comparar seu ganho SSE com a opção corrente. Nos onze padrões analisados, a instrumentação da Sessão 02B observou zero trocas aceitas. M01 também não forneceu um caso de regressão atribuível ao ajuste.
- **Reprodução/entrada/métricas:** inspeção da condição `novo_custo >= custo_atual` e execução dos onze padrões 128×128. Não existe contraexemplo com SSE final pior confirmado.
- **Hipótese:** existe caminho lógico para piora intermediária; não está demonstrado que resulte em piora final, pois a busca local posterior pode restaurar opções se ainda couberem.
- **Gravidade/impacto:** risco de qualidade ainda hipotético; nenhum impacto medido na amostra.
- **Proposta/arquivos:** antes de mudança, construir caso dirigido e medir SSE antes/depois; potencialmente `src/formato_v1.c` e testes. Alinhar com o responsável V1.
- **Correção experimental/testes:** nenhuma. Não alterar o ajuste nesta sessão.
- **Limitações:** ausência de contraexemplo concreto e cobertura limitada aos padrões sintéticos.
- **Status técnico:** hipótese aberta, não confirmada como divergência observada. **Aprovação da equipe: não solicitada enquanto não houver proposta comprovada.**

## 7. Contraexemplos reproduzíveis

1. **Salto lambda / teto:** as duas matrizes `quadrantes_8x8.csv` e `quadrantes_mv180.csv`, repetidas no PGM 128×128. No baseline, escolhas 256× detalhado; M01 reserva solução admissível e termina com 251 detalhados + 5 uniformes.
2. **Candidato não dominado:** o mesmo tile produz uniforme, interpolado e detalhado com custos e SSE da DIV-002. O completo é dominado pelo interpolado, pois ambos têm SSE igual, mas o completo usa 91 bits.
3. **Substituição prejudicial:** ainda não há contraexemplo reproduzido. Não é correto apresentar possibilidade lógica como fato medido.

## 8. Propostas de melhoria

| ID | Categoria | Proposta | Dependência de alinhamento |
|---|---|---|---|
| M01 / DIV-001 | A — seletor VOLANTE | Guardar seleção admissível durante a bisseção e conferir `bits_usados ≤ folga` antes do pós-processamento e da escrita | Código V1 de referência: discutir com Ruan e responsável antes de integrar |
| DIV-002 | B — geração/filtragem | Podar por dominância custo/SSE entre opções válidas | Alinhamento com responsável pela geração V1 antes de integrar |
| DIV-003 | A — seletor | Criar contraexemplo e aferir o efeito de substituições no SSE antes de propor mudança | Alinhamento V1 necessário se resultar em edição de código |
| Testes e reprodução | D — infraestrutura | Adicionar teste dirigido, matriz e script autocontido de composição | Revisão da equipe; não altera formato |
| Registros | E — documentação | Relatório cumulativo, patch isolado e material individual ignorado | Revisão da equipe/professor |

## 9. Resultados comparativos

O arquivo `resultados/m01_comparacao.csv` contém status, SSE, MSE, PSNR, bytes físicos, bpp, tempo medido, bits úteis, folga até o teto, padding e modos para V1 baseline e M01, além de V0 como referência na mesma entrada.

| Padrão (maxval) | V1 baseline | V1 M01 | SSE baseline → M01 | Resultado principal |
|---|---|---|---:|---|
| Uniforme (255) | 290 B, válida | 290 B | 0 → 0 | bitstream idêntico |
| Branco 255 | 354 B, válida | 354 B | 0 → 0 | bitstream idêntico; uniforme usa escape de 11 bits/bloco |
| Gradiente (255) | 2.045 B | 2.045 B | 97.499 → 97.499 | idêntico |
| Xadrez (255) | 1.378 B | 1.378 B | 0 → 0 | idêntico |
| Quadrantes (255) | recusada | 2.047 B | sem SSE final → 1.820.720 | 251 detalhados, 5 uniformes; 8 bits até teto |
| Ruído (255) | 2.045 B | 2.045 B | 51.647.626 → 51.647.626 | idêntico |
| Uniforme (180) | 291 B | 291 B | 0 → 0 | idêntico |
| Gradiente (180) | 2.046 B | 2.046 B | 50.929 → 50.929 | idêntico |
| Xadrez (180) | 1.379 B | 1.379 B | 0 → 0 | idêntico |
| Quadrantes (180) | recusada | 2.048 B | sem SSE final → 907.200 | 251 detalhados, 5 uniformes; teto exato |
| Ruído (180) | 2.046 B | 2.046 B | 25.822.241 → 25.822.241 | idêntico |

Nas nove entradas V1 anteriormente bem-sucedidas, não houve piora nem mudança observável: os nove bitstreams coincidiram byte a byte, e SSE, bytes e modos permaneceram iguais. Os tempos pontuais variam entre execuções e não sustentam conclusão de desempenho. Os dois casos corrigidos respeitam o teto físico de 2.048 bytes e tiveram SSE igual ao V0 guloso correspondente, mas esse resultado não caracteriza todo o espaço de imagens.

Nos fluxos M01 de quadrantes, a previsão de bits úteis confere com o arquivo: 16.376 bits = 2.047 bytes para o maxval implícito; 16.384 bits = 2.048 bytes para o explícito. O padding é zero em ambos. O SSE foi recalculado diretamente a partir dos pixels reconstruídos pelo decoder e conferido com o avaliador.

## 10. Decisões e alinhamentos com a equipe

**Resumo técnico destinado a Ruan (rascunho; não enviado):**

- Problema: `selecionar_por_lambda` calcula `score = ganho − λ×custo` e escolhe maior ganho quando o score empata. A busca usa como limite superior a maior razão ganho/custo. Em 256 macroblocos iguais, esse empate seleciona os 256 modos detalhados, passando a folga em 272 ou 280 bits.
- Caso: PGM 128×128 de quadrantes 4×4 repetidos, `maxval=255` implícito e `maxval=180` explícito; matrizes e hashes versionáveis neste diretório.
- Antes/depois: baseline retorna erro e não publica stream. M01 deixa cinco macroblocos uniformes e seleciona 251 detalhados; gera 2.047/2.048 bytes, SSE 1.820.720/907.200, decoder íntegro e orçamento respeitado.
- Justificativa: `λ_sup = max(g/d)+1` é medido; a cópia da última escolha factível só é substituída por sondagem com bits dentro da folga. O resultado lambda é revalidado antes de preenchimento e escrita.
- Patch mínimo: `patches/M01-lambda-viable.patch`. O patch toca seletor, helper interno, Makefile e teste. O patch de fixture de compatibilidade é separado.
- Impacto: não muda candidatos, filtros, interpolação, cabeçalho, formato binário ou decoder; muda somente as escolhas emitidas pelo encoder V1 em casos no limiar. A mudança de fonte V1 precisa de revisão de Ruan e responsáveis afetados.
- Testes: `check-v1` (184), `check-volente` (139), teste novo (1.359), suíte C completa (54.132); ASan/UBSan passou. Nove fluxos existentes são byte a byte iguais.
- Decisão para discussão: revisar a estratégia de limite e desempate, confirmar a propriedade de monotonicidade para os custos de modos atuais, aprovar ou pedir alternativa, e definir integração e revisão do decoder/formato antes de qualquer código definitivo.

Nenhuma mensagem foi enviada. A aprovação de Ruan, do responsável pelo V1 e da equipe está **pendente**. As categorias C (formato e decoder) não foram modificadas; ainda assim, a integração de qualquer fonte que compõe o protocolo V1 requer alinhamento prévio.

## 11. Comandos de reprodução

A reprodução de ponta a ponta exige Git com as duas referências locais, `patch`, `tar`, GCC, Make e Python 3. Use um caminho de saída novo:

```bash
git status --short
git branch --show-current
git rev-parse HEAD
git rev-parse origin/trabalho-final
git rev-parse origin/arquivos-bruno

bash experimentos/marcela_volante_b/reproduzir_m01.sh /tmp/volante-m01-repro-nova
```

O script extrai `6c2976f` sem trocar a branch, aplica a composição registrada, cria uma cópia, aplica fixture temporário e M01, compila, roda `make check` apenas na cópia M01 e executa os onze padrões. A tabela CSV final fica sob o diretório de saída. Para reproduzir somente a rodada comparativa em cópias já compiladas, use:

```bash
python3 experimentos/marcela_volante_b/rodar_sinteticas.py \
  --baseline /tmp/volante-m01-repro-nova/baseline \
  --m01 /tmp/volante-m01-repro-nova/m01 \
  --output /tmp/volante-m01-repro-nova/resultados
```

O script recusa diretório de resultados não vazio para evitar colisões com a regra do encoder que só publica destinos novos. Os CSVs registram medição de uma execução. Para repetir, use outro diretório de resultados.

## 12. Limitações e pendências

- Revisão independente humana e aprovação do time para a mudança V1 pendentes.
- DIV-002 segue sem correção; DIV-003 segue hipótese não demonstrada.
- Nenhuma imagem oficial foi usada nesta rodada. Não realizar a campanha grande até alinhar a fronteira de candidatos e o corpus.
- Os tempos são de uma execução e não são comparáveis como benchmark de máquina.
- O teste de conversões estritas com `-Wconversion -Wsign-conversion -Wshadow -Werror` não compila por warnings existentes em `src/formato_v1.c:50` e `:58`; isso não é introduzido por M01. A build normal com `-Wall -Wextra -pedantic` não emitiu warnings. ASan/UBSan foi executado com `-Werror`; LeakSanitizer foi desativado devido à limitação de `ptrace` do ambiente.
- O CSV usa PSNR com pico 255 conforme o avaliador. SSE zero aparece como PSNR infinito.
- A saída dos testes pode criar arquivos apenas dentro da cópia temporária M01.

## 13. Declaração de uso de IA

**Auditoria independente assistida pelo ChatGPT, reportada pela responsável nesta sessão:** extração do V1 original do patch de composição; conferência de hashes dos fontes original/corrigido; compilação isolada das funções reais lambda com `-std=c11 -Wall -Wextra -Werror -pedantic`; reprodução do excesso original de 14.336 bits adicionais; confirmação de viabilidade; 2.000 instâncias abstratas determinísticas sem exceder a folga, com recontagem independente dos custos selecionados; recálculo dos SSEs das matrizes, das métricas das 31 codificações válidas e dos hashes dos dois PGM de quadrantes. Essa validação isolada não equivale à suíte completa nem à execução integral do compressor. O harness isolado e o log das 2.000 instâncias não foram fornecidos como arquivos neste repositório; os resultados são registrados como evidência comunicada, sem atribuí-los à execução do Codex.

**Validação executada pelo Codex nesta cópia local:** aplicação dos patches de composição/M01, build e suíte `make check`, execução dos onze padrões por encoder/decoder, cálculo de SSE diretamente dos PGM reconstruídos, comparação byte a byte dos nove pares de bitstreams baseline/M01, leitura independente de bits/modos pelo utilitário C, execução ASan/UBSan, conferência dos hashes versionáveis e reprodução limpa sem os diretórios temporários antigos da Sessão 02B. A execução limpa mais recente terminou com `REGRESSION-M01: 11 casos, orçamento/reconstrução/modos validados; 9 bitstreams baseline idênticos.` Esses testes são atribuídos ao Codex, não ao ChatGPT.

**Revisão humana:** aprovação de integração pela equipe, inclusive alinhamento com Ruan e responsáveis pelo V1, permanece pendente. A validação em imagens oficiais também permanece pendente.

## 14. Sessão 04 — M2 e validação adversarial de Pareto

### Estado e contribuição de equipe

O estado inicial desta sessão estava limpo, na branch `experimento/marcela-volante-b`, no checkpoint `ebb71bd1df6b46e45e72ac12f7b9eb10496f4427`. O fetch foi executado; as referências consultadas foram `origin/trabalho-final=6c2976f1de9597294c47ce92d45234bc66d8cb71`, `origin/arquivos-bruno=debca2bf0541c91ab5484346e5830a82589aaa13` e `origin/experimento/mapa-parcial=da4f81386f9fbdc92e41eb064ed14e94f7239f6a`. A branch de arquivos Bruno traz artefatos de histograma e não afeta a hipótese M2. A branch de mapa parcial contém a bancada V0 experimental descrita adiante. Não foi identificada contribuição nova de Ruan sobre a mudança Pareto nas referências examinadas.

### Quedas históricas de PSNR e disponibilidade de imagens

Nos CSVs da maratona que comparam diretamente Base B e VOLENTE V0, não há queda de PSNR: 39 imagens oficiais e cinco exemplos. Há perdas em outra comparação histórica: os cenários simulados B–F da bancada `b_mapa_parcial` comparados com A (VOLENTE V0). Elas não medem M2/Pareto e os bytes desses cenários são previstos pelo modelo.

Quedas registradas, com cenário comparado explicitado:

| CSV | Imagem | Comparação | Δ PSNR |
|---|---|---|---:|
| `b_mapa_parcial/oficiais.csv` | `4.1.06` | E − A | −0,038501503 dB |
| `b_mapa_parcial/oficiais.csv` | `4.2.03` | E − A | −0,038455565 dB |
| `b_mapa_parcial/oficiais.csv` | `5.1.10` | E − A | −0,031543077 dB |
| `b_mapa_parcial/oficiais.csv` | `5.2.10` | E − A | −0,024713078 dB |
| `b_mapa_parcial/oficiais.csv` | `7.1.01` | E − A | −0,010076888 dB |
| `b_mapa_parcial/oficiais.csv` | `7.1.05` | E − A | −0,022138851 dB |
| `b_mapa_parcial/oficiais.csv` | `7.1.06` | E − A | −0,025921504 dB |
| `b_mapa_parcial/oficiais.csv` | `7.1.07` | E − A | −0,010432527 dB |
| `b_mapa_parcial/oficiais.csv` | `7.1.10` | E − A | −0,016635737 dB |
| `b_mapa_parcial/oficiais.csv` | `7.2.01` | B − A | −0,000701152 dB |
| `b_mapa_parcial/oficiais.csv` | `7.2.01` | F3 − A | −0,005450827 dB |
| `b_mapa_parcial/oficiais.csv` | `ruler.512.pgm` | C − A | −0,359020319 dB |
| `b_mapa_parcial/oficiais.csv` | `ruler.512.pgm` | E − A | −0,373841019 dB |
| `b_mapa_parcial/oficiais.csv` | `ruler.512.pgm` | F1 − A | −0,222688593 dB |
| `b_mapa_parcial/cascalho.csv` | `cascalho_128` | E − A | −0,022995713 dB |
| `b_mapa_parcial/cascalho.csv` | `cascalho_256` | E − A | −0,029685057 dB |
| `b_mapa_parcial/cascalho.csv` | `cascalho_512` | E − A | −0,039883132 dB |
| `b_mapa_parcial/extras.csv` | `mosaico_1024.pgm` | E − A | −0,039325037 dB |

As fontes locais consultadas indicam que os PGMs oficiais e extras vieram de pastas de Downloads em rodada anterior; nesta sessão não estão em `dados/` nem foram localizados como PGM/PPM/PBM sob `/home/marcelalpnts`. Os cinco exemplos com ruído já constavam como ausentes na rodada anterior. Não há referência textual recuperável ao nome da imagem de ponte nos documentos/CSVs locais examinados; portanto não atribuímos um nome por suposição. Sem os originais, não há experimento de imagens real nem reconstruções M2 para comparação visual nesta sessão.

### Bancada e validação

Os novos arquivos estão em `experimentos/marcela_volante_b/m2/`: contrato e validação independente (`bancada_m2.h/.c`), testes dirigidos (`testes_m2.c`), gerador determinístico (`piloto_m2.c`), resumo/verificador (`resumir_piloto.py`), reprodução (`rodar_piloto.sh`), README e CSV/JSON. Foram reutilizados o VOLENTE guloso de `src/volente_btv.c`, o seletor multiopção e estruturas de `experimentos/b_mapa_parcial/modelo.c`, o helper real `v1_selecionar_lambda_viavel` via composição temporária M01 e a enumeração de distribuições DIV-002 já registrada. Nenhum arquivo oficial foi editado.

Cada opção conserva macrobloco, modo, custo inteiro em bits e SSE. A instância conserva cabeçalho, orçamento e número de blocos. `m2_validar` recompõe seleção, SSE, bits úteis, `ceil(bits/8)` bytes, padding, folga, bpp previsto e viabilidade sem aceitar os contadores do seletor como prova. O oráculo percorre uma opção de cada bloco, poda quando o custo parcial excede o orçamento, minimiza SSE e devolve seleção ótima. A enumeração é exponencial no pior caso; há limite de 20 milhões de visitas recursivas. Uma implementação independente em teste verifica o oráculo nas instâncias pequenas. Não há DP para grandes instâncias.

O teste M2 terminou com **45 verificações, 0 falhas**, compilado com `-std=c11 -Wall -Wextra -pedantic -Werror`. Os testes cobrem orçamento sem folga e exatamente cheio, inviabilidade, empates/ganhos nulos, SSE ótimo zero, conjuntos dominados e não dominados, contraexemplo de mochila e multiopção, casos de quadrantes M01 e DIV-002. Nas matrizes de quadrantes 8×8 da M01, o oráculo de distribuição recupera para `maxval=255` a combinação de 251 detalhados + 5 uniformes, SSE 1.820.720, 16.376 bits úteis e 2.047 bytes; para `maxval=180`, 251 detalhados + 5 uniformes, SSE 907.200, 16.384 bits e 2.048 bytes. Na matriz DIV-002, a enumeração por contagens de modo (não por escolhas individuais dos 256 blocos) confirma as distribuições documentadas `(0,13,243)` e `(0,13,243)` para os dois casos; seus totais observados são, respectivamente, SSE 1.352.624 / 16.370 bits / 2.047 bytes e SSE 673.920 / 16.378 bits / 2.048 bytes. A enumeração verifica custo e reconstrução sem visitar `3^256` arranjos. A reprodução independente iniciou em diretório novo, recompôs M01 sem depender dos temporários da Sessão 02B, passou a suíte M01 e terminou com `REGRESSION-M01: 11 casos, orçamento/reconstrução/modos validados; 9 bitstreams baseline idênticos`; então compilou e passou a M2 e gerou os 9.000 registros. O caminho usado foi `/tmp/volante-m2-repro-20261212`.

### Desenho justo e resultados do piloto

O piloto determinístico usa seed `20261213`, 1.000 instâncias: Grupo A (duas opções por bloco) e Grupo B (quatro opções por bloco), 500 cada. Em ambos, os mesmos custos, SSEs e orçamento são analisados com conjunto original e Pareto. Cada grupo cobre cinco perfis, com 100 casos por perfil. O CSV possui 9.000 linhas porque registra múltiplos seletores/vistas por instância. A bancada não converte custos nem SSEs. O seletor multiopção recebe sua fronteira em ordem crescente de custo e SSE não crescente, limitação de sua estrutura existente.

Todos os 500 resultados por método e vista foram viáveis e determinísticos. No Grupo A, V0 e multiopção foram ótimos em 500/500; o helper lambda puro em 400/500 (gap médio 3.225,6; máximo 28.000); e a simulação de reparos em 500/500. A vista Pareto é idêntica nesse grupo porque os dois candidatos permanecem.

No Grupo B, resultados agregados (o gap é SSE do seletor menos SSE ótimo; bytes/bpp são previstos):

| Vista / seletor | Ótimos (500) | Gap SSE médio / máximo | Bits ociosos médios | Tempo CPU médio (µs) | Modos U/I/C/D |
|---|---:|---:|---:|---:|---|
| Original / guloso multiopção | 385 | 982,348 / 51.459 | 32,458 | 0,888 | 1398/91/467/1268 |
| Pareto / guloso multiopção | 355 | 1.102,156 / 31.920 | 26,508 | 0,988 | 1213/377/448/1186 |
| Original / helper lambda M01 | 341 | 6.496,314 / 54.464 | 81,738 | 5,880 | 1705/89/177/1253 |
| Pareto / helper lambda M01 | 287 | 9.677,848 / 72.231 | 80,234 | 7,654 | 1574/364/180/1106 |
| Original / lambda + simulação de reparos | 374 | 1.076,462 / 51.459 | 32,098 | 10,982 | 1394/91/462/1277 |
| Pareto / lambda + simulação de reparos | 233 | 16.491,174 / 154.887 | 25,952 | 14,934 | 1143/596/494/991 |
| Original / oráculo exato | 500 | 0 / 0 | 29,280 | não cronometrado | 1297/75/294/1558 |
| Pareto / oráculo exato | 500 | 0 / 0 | 23,276 | não cronometrado | 1038/605/322/1259 |

Comparação Pareto menos original, mantendo cada mesma heurística e a instância: no guloso multiopção SSE subiu em 12 casos, caiu em 173 e igualou em 315; PSNR abstrato caiu em 12; o gap ao ótimo aumentou em 112. No helper, SSE subiu em 53, caiu em 115 e igualou em 332; gap aumentou em 178. Após reparos, SSE subiu em 137, caiu em 96 e igualou em 267; gap aumentou em 238. Nenhum método violou orçamento, mas mais bits ficaram ociosos em 30 casos no multiopção, 71 no helper e 55 após reparos. O aumento máximo de SSE foi respectivamente 31.920, 72.231 e 154.887; a maior queda de PSNR abstrato foi −0,6971 dB, −1,4426 dB e −3,62711 dB. Isso mostra piora de preenchimento/qualidade em alguns casos, apesar de ampliar opções.

Exemplos verificáveis no CSV/JSON: instância 693, perfil heterogêneo, Pareto aumenta SSE do multiopção de 183.329 para 215.249 (+31.920), enquanto o ótimo permanece 183.329; bits úteis passam de 248 para 222, deixando 26 bits adicionais ociosos. No helper, a mesma instância vai a 255.560 (+72.231), com mais 58 bits ociosos. Instância 991, perfil intermediário, reparos com Pareto vai de SSE 118.668 para 273.555 (+154.887), queda simulada de 3,62711 dB, apesar de o ótimo Pareto ser 118.668. Em reparos contra helper dentro da vista Pareto, houve regressão em 150/500, melhora em 142 e igualdade em 208. Na vista original, regressões foram 11/500, melhoras 132 e igualdade 357.

O oráculo exato não regrediu com Pareto: em 247/500 instâncias o SSE ótimo caiu; nas outras 253 igualou. Não se trata de prova de ganho em imagens reais, mas é uma propriedade esperada da expansão de conjunto viável. A heurística, ao contrário, pode mudar decisões anteriores por causa da ordem/razão e das trocas locais; portanto não se pode concluir que preservar mais alternativas melhora a saída de cada algoritmo.

Os campos PSNR são calculados a partir do SSE abstrato com 64 pixels por bloco e pico 255, não são PSNR de imagem. Bpp/bytes são previstos e não houve bitstream M2. Tempo é `clock()` de seleção, uma rodada; memória não medida. “Reparos” é uma simulação da rotina de preenchimento e três rodadas de trocas locais, não encoder V1 completo. Os dados não representam integração de Pareto de Ruan.

### Decisão e próximo experimento

Com estes contraexemplos, recomenda-se **não aprovar a aplicação direta do filtro Pareto aos seletores heurísticos atuais**. Revisar o algoritmo de seleção/reparos ou adicionar uma proteção que compare com a solução de referência e impeça regressões; depois repetir a campanha em imagens reais e revisar com Ruan/equipe. O resultado favorável do oráculo deve ser preservado como evidência matemática da expansão do conjunto de opções, mas não mascara as regressões da heurística. A comparação isolada entre V1 original, V1+M01 e V1+M01+Pareto, com SSE/PSNR físico, bpp, modos, tempo, orçamento e reconstruções, fica pendente porque as imagens originais não estão disponíveis localmente. Nenhum filtro temporário foi aplicado ao encoder.

Para a próxima campanha de 100 mil instâncias: fixar e registrar sementes independentes por grupo/perfil; gerar uma vez as instâncias e alimentar cada seletor com os mesmos dados; gravar hash/configuração do gerador; reportar contagens e distribuição de gaps (média, mediana, quantis, máximo), PSNR abstrato apenas rotulado como tal, orçamento/ociosidade, modos, tempo em múltiplas rodadas e memória medida com ferramenta declarada. Separar Grupo A e B, preservar todos os casos extremos em fixture e validar uma amostra por enumeração exata independente. Não iniciar a campanha antes da revisão do piloto e da confirmação do corpus real.

### Alterações, IA e estado

O Codex implementou apenas infraestrutura experimental M2, testes, scripts e documentação cumulativa/individual; revisou CSVs históricos e buscou imagens localmente. A reprodução limpa e os testes acima foram executados pelo Codex. A auditoria assistida pelo ChatGPT e suas 2.000 instâncias abstratas mencionadas na seção 13 continuam atribuídas somente ao registro anterior, sem harness/logs no repositório. A aprovação humana, validação oficial e alinhamento com Ruan permanecem pendentes. Nenhum `git add`, commit, push, merge, rebase ou alteração oficial foi feito nesta sessão.

## 15. Complemento da Sessão 05 — corpus oficial e comparação E0–E3

### Corpus e estado do projeto

O ZIP localizado foi `~/Downloads/imagens_pgm.zip` (SHA-256 `828767e2f021f5f3b71c500ad157169d215f89f67a1597e525cacec09755dcc4`). A listagem continha uma entrada de diretório `/` e 39 arquivos; o diretório foi ignorado. Antes da extração, os nomes eram basenames `.pgm` sem caminhos internos. Os 39 hashes foram comparados ao manifesto de `experimentos/a0/entradas.sha256` e coincidiram; só então os arquivos foram extraídos. `sha256sum -c` confirmou 39/39. Todos são P5, `maxval=255`: 14 imagens 256×256, 22 de 512×512 e 3 de 1024×1024. `dados/oficiais/` permanece ignorado pelo Git.

O estado inicial desta continuação manteve branch `experimento/marcela-volante-b`, HEAD `ebb71bd1df6b46e45e72ac12f7b9eb10496f4427` e as alterações M2 da seção anterior. `git fetch --all --prune` foi executado. As referências examinadas permaneceram `origin/trabalho-final=6c2976f1de9597294c47ce92d45234bc66d8cb71`, `origin/arquivos-bruno=debca2bf0541c91ab5484346e5830a82589aaa13` e `origin/experimento/mapa-parcial=da4f81386f9fbdc92e41eb064ed14e94f7239f6a`. Não houve troca de branch, merge, rebase, reset, clean, commit ou push. Nenhum fonte oficial foi alterado; o patch E2 só foi aplicado à cópia temporária.

### Filtros e versões ensaiadas

A inspeção do V1 recomposto encontrou dois cortes ligados ao SSE do modo detalhado que impediam candidatos não dominados de entrar na seleção: `v1_analisar_macrobloco` marcava interpolado/completo inválido se seu SSE fosse maior que o detalhado; e a montagem da lista de promoções repetia a exigência `SSE_candidato ≤ SSE_detalhado`. O critério `SSE_candidato < SSE_uniforme` continua correto porque o seguro tem custo inferior e domina uma opção que não melhora o erro.

O patch temporário [M02-pareto-eligibility.patch](/home/marcelalpnts/Faculdade/Lab_Prog/Trabalho_Final/sensor-data/experimentos/marcela_volante_b/patches/M02-pareto-eligibility.patch) substitui esses cortes por comparação estrita de dominância `(custo total, SSE)` contra as outras opções válidas, incluindo o seguro. Só opções não dominadas permanecem elegíveis. Geração de candidatos, regra lambda, preenchimento/trocas, decoder e formato não foram simultaneamente alterados.

- **E0:** V1 original, recomposto do commit-base.
- **E1:** E0 com M01.
- **E2:** E1 com o patch Pareto temporário acima.
- **E3:** proteção **externa** que compara bitstreams E1/E2 já codificados e decodificados, verifica orçamento e copia o de menor SSE. Não implementa escolha protegida dentro do encoder.

O experimento reproduzível está em `experimentos/marcela_volante_b/m2/reproduzir_oficiais.sh` e `rodar_oficiais.py`. Primeiro foram rodadas 11 prioritárias (ponte, ruler e imagens de perdas históricas); depois, as 39. A comparação mede SSE diretamente dos pixels do PGM original e da reconstrução, refaz MSE/PSNR com pico 255, confere dimensões/maxval, lê bytes/bits/modos do bitstream e verifica padding/orçamento. Reconstruções, bitstreams e painéis foram mantidos fora do Git em `/tmp/volante-oficiais-final-validacao-completa-20261212/`; os CSVs/JSON são os artefatos textuais reprodutíveis.

### Resultado nas 39 imagens

| Versão | PSNR médio (dB) | Bytes físicos médios | bpp médio | Tempo médio local (s) | Encode/decode ok | Violação 1 bpp | Modos totais U/I/C/D |
|---|---:|---:|---:|---:|---:|---:|---|
| E0 | 31,896792 | 30.841,33 | 0,976297 | 0,042950 | 39/39 | 0 | 81.461 / 245 / 2.984 / 68.910 |
| E1 | 31,896792 | 30.841,33 | 0,976297 | 0,039974 | 39/39 | 0 | 81.461 / 245 / 2.984 / 68.910 |
| E2 | 29,172857 | 30.844,92 | 0,976507 | 0,046878 | 39/39 | 0 | 39.302 / 59.630 / 3.545 / 51.123 |
| E3 | 31,896792 | 30.841,33 | 0,976297 | não é encoder | 39/39 | 0 | 81.461 / 245 / 2.984 / 68.910 |

E0 e E1 produziram hashes de bitstream iguais em **39/39**; nenhum dado do corpus foi alterado por M01. Em E2, houve **37 regressões, 2 empates e 0 melhorias** contra E1; a média de PSNR caiu **2,723934 dB**. Não houve SSE zero, então a média usa os 39 PSNRs finitos, sem tratamento especial de infinitos. Todas as codificações e decodificações passaram, dimensões e maxval foram preservados e não houve violação do teto. E2 mudou o tamanho físico em 31 imagens. Deixou mais bits ociosos em 6 imagens, menos em 31 e igual em 2; globalmente os bits ociosos somados foram 208.022 em E1 e 206.882 em E2. Isso não se converteu em ganho de qualidade.

E3 escolheu E1 em **39/39** imagens. Assim, externamente manteve a qualidade/orçamento E1 e não incorporou nenhuma regressão E2; também não obteve ganho de E2, pois E2 não foi melhor em nenhuma imagem. O resultado é proteção por escolha entre dois fluxos completos, não evidência de que um guarda interno ao encoder seja correto ou barato.

O contador independente de candidatos encontrou 445.364 opções válidas geradas no corpus. Pelo filtro E1, 152.263 ficaram elegíveis; a fronteira E2 reteve 431.388 opções não dominadas. E2 acrescentou 283.273 opções não dominadas que o corte por SSE detalhado excluía e removeu 4.148 opções que E1 ainda admitia, mas que eram dominadas por outra alternativa. A rotina de auditoria reavaliou a fronteira de custo/SSE independentemente em cada macrobloco das 39 imagens, sem divergências.

O número de modos mudou fortemente: nos 153.600 macroblocos totais, E1 selecionou 81.461 uniformes, 245 interpolados, 2.984 completos e 68.910 detalhados; E2 selecionou 39.302, 59.630, 3.545 e 51.123. O tempo médio E2-E1 nesta rodada foi +0,006905 s por imagem (cerca de +17,3%). É uma amostra local única; ordem, cache e máquina afetam o valor. Não representa o tempo no laboratório.

### Casos prioritários e imagens com perdas anteriores

A imagem da ponte é **`5.2.10.pgm`**. E0/E1 obtiveram SSE 42.288.690, MSE 161,318550, PSNR 26,053961 dB, 32.766 bytes, 0,999938965 bpp, 262.128 bits úteis, padding zero e 16 bits de folga. Distribuição: 2.149 uniformes, 0 interpolados, 1 completo e 1.946 detalhados. E2 teve SSE 51.830.407, MSE 197,717312, PSNR 25,170357 dB (−0,883604 dB), 32.765 bytes, 0,999908447 bpp, 262.114 bits, 6 padding, 30 bits de folga. Modos: 951/1.699/7/1.439. Respeitou o teto, porém usou mais modo interpolado sem melhorar o erro.

Em `ruler.512.pgm`, E0/E1 tiveram SSE 30.496.792, MSE 116,336029, PSNR 27,473661 dB, 32.768 bytes, 1 bpp, 262.138 bits, padding 6 e folga 6; modos 1.381/0/2.715/0. E2 teve SSE 63.055.419, MSE 240,537334, PSNR 24,318979 dB (−3,154683 dB), 32.768 bytes, 1 bpp, 262.140 bits, padding 4 e folga 4; modos 1.319/99/2.648/30.

As imagens com quedas históricas listadas na seção 14 foram comparadas de novo, mas as quedas antigas não eram V1: eram cenários simulados B–F contra A (V0) na bancada de mapa parcial. E0/E1 agora coincidem. Na comparação nova E2−E1, os PSNRs foram: `4.1.06` −3,396848; `4.2.03` −1,136581; `5.1.10` −1,210136; `5.2.10` −0,883604; `7.1.01` −1,271686; `7.1.05` −0,719914; `7.1.06` −0,521811; `7.1.07` −0,893122; `7.1.10` −0,384101; `7.2.01` −1,772035; e `ruler.512.pgm` −3,154683 dB. Essas são regressões medidas da nova E2; não reatribuímos a ela os resultados históricos.

A maior queda no corpus foi `4.1.03.pgm`: −6,276039 dB (SSE 1.180.199 → 5.006.787). E2 empatou em `5.1.13.pgm` e `gray21.512.pgm`; não houve melhoria.

O painel solicitado da ponte está em [ponte_painel.png](/tmp/volante-oficiais-final-validacao-completa-20261212/prioritarias/ponte_painel.png); o recorte comum ampliado, escolhido pela soma de erros, está em [ponte_recortes.png](/tmp/volante-oficiais-final-validacao-completa-20261212/prioritarias/ponte_recortes.png). Os mapas absolutos de erro usam a escala fixa 0–255. Os 39 bitstreams/reconstruções permanecem preservados em `/tmp/volante-oficiais-final-validacao-completa-20261212/corpus_39/` e as prioridades em `.../prioritarias/`; nenhum raster original, reconstrução em massa ou executável foi adicionado ao repositório.

### Retorno à bancada M2: instâncias 693 e 991

O novo `inspecionar_instancias.c`, incluído em `rodar_piloto.sh`, recria as instâncias com seed `20261213` e grava cada opção por bloco, elegibilidade em ambas as vistas, escolhas dos seletores, custo e SSE em `resultados/instancias_693_991.csv`. A reprodução M2 limpa terminou com 45 verificações e 0 falhas, 9.000 linhas/1.000 instâncias e a inspeção dirigida. Os resultados antigos do piloto são preservados.

- Instância 693 (heterogênea, orçamento 248 bits): o oráculo segue em SSE 183.329 com 248 bits em ambas as vistas. Na Pareto, o guloso multiopção sobe para 215.249 (gap 31.920, 222 bits, 26 ociosos); o helper lambda chega a 255.560 (gap 72.231, 190 bits, 58 ociosos). A simulação de reparos melhora um pouco o helper (253.781, 229 bits), mas fica 70.452 acima do ótimo. A lista detalhada mostra que os novos interpolados de menor custo mudam o caminho heurístico; isso não remove a solução ótima da fronteira.
- Instância 991 (intermediária, orçamento 368 bits): multiopção, helper e oráculo retornam SSE 118.668 com 367 bits em ambas as vistas. Os reparos Pareto mudam o bloco 0 de uniforme (9 bits, SSE 34.535) para completo (91 bits, SSE 5.280), mas para financiar esse custo trocam quatro detalhados de 65 bits por interpolados de 43 bits nos blocos 2–5. SSEs desses quatro sobem de 7.948/7.574/3.305/11.286 para 27.431/84.963/43.899/57.962. O resultado final fica em 361 bits, SSE 273.555 (gap 154.887), com 7 bits ociosos. É uma substituição pós-lambda prejudicial observável: os reparos locais gastam muito SSE em quatro blocos para ganhar SSE em um bloco.

### Conclusão e alinhamento

O teste em imagens confirma o risco visto na M2 sintética: ampliar as alternativas não garante melhora da heurística. Para o E2 efetivamente testado, o balanço nas 39 imagens é totalmente desfavorável; recomendamos **rejeitar a integração dessa regra ao seletor atual ou revisar a estratégia de seleção/reparos**. A proteção E3 por comparação externa evitou regressões ao custo de não selecionar E2 nenhuma vez; não é implementação embarcada. A aprovação de Ruan/equipe permanece pendente. Não houve envio de mensagem. A campanha definitiva de 100 mil casos não foi executada.

**Resumo não enviado para Cauê e Ruan:** o arquivo `experimentos/marcela_volante_b/m2/resumo_para_caue_ruan.md` reúne a decisão e os números principais. Nenhuma comunicação externa foi feita.

## 16. Sessão 06 — campanha M2 de 100 mil instâncias e auditoria final

### Preservação e auditoria independente do corpus

No início desta sessão, a branch continuava experimento/marcela-volante-b no checkpoint ebb71bd1df6b46e45e72ac12f7b9eb10496f4427. git fetch --all --prune foi executado. As alterações M2 anteriores foram preservadas. A campanha e a auditoria foram feitas em arquivos experimentais; nenhum fonte oficial recebeu alteração. Não houve staging, commit, push, merge, rebase, reset ou clean.

O script independente m2/auditar_oficiais.py recalculou SHA-256, SSE, MSE, PSNR, dimensões, maxval, tamanho dos bitstreams, padding e orçamento diretamente nos arquivos do corpus e nas reconstruções em /tmp. Confirmou 39/39 hashes; 14 imagens 256×256, 22 de 512×512 e 3 de 1024×1024; zero falhas de reconstrução/orçamento; E0/E1 idênticos byte a byte em 39/39; E2 com 37 regressões, 2 empates e nenhuma melhora; E3 igual ao fluxo E1 em 39/39. PSNR recalculado médio: E0/E1/E3 31,8967915064 dB e E2 29,1728573133 dB. Nenhum SSE foi zero. Resultado em m2/resultados/oficiais_auditoria_independente.json.

E3 é proteção externa: compara bitstreams completos, verifica reconstruções e copia o de menor SSE viável. Não é um guarda dentro do encoder nem um seletor protegido implementado no V1. Nas 39 imagens, escolheu E1 sempre porque E2 nunca melhorou.

### Bancada e equivalência dos candidatos

O seletor multiopção constrói uma cadeia com custo crescente e SSE estritamente decrescente, descartando opções dominadas no adaptador; o helper lambda M01 recebe a lista de opções. Para a campanha, cada vista original/Pareto foi reduzida uma vez a uma fronteira canônica estritamente não dominada por custo total e SSE. O mesmo objeto, custos, SSEs e orçamento foram então entregues a cada seletor e ao oráculo da vista. A comparação entre vistas usa a mesma instância e o mesmo orçamento. A canonização comum remove opções redundantes sem alterar o ótimo.

O adaptador V0 roda no grupo binário, com duas opções por bloco. O helper chama a implementação C real v1_selecionar_lambda_viavel da composição M01, usando valores abstratos. O oráculo enumera uma opção por macrobloco, poda ramos acima do orçamento e tem teto de 20 milhões de visitas. A enumeração independente dos testes continua passando. Nesta campanha de 4–6 macroblocos e até quatro opções, concluíram 200.000 avaliações exatas (duas vistas de cada uma das 100.000 instâncias); zero ficou sem solução do oráculo. As duas vistas não são contadas como duas instâncias independentes.

lambda_reparos_simulado reproduz a ordenação de promoções, preenchimento de folgas e três rodadas de substituições locais do V1+M01 sobre opções abstratas. Não chama v1_codificar, não reconstrói blocos e não mede candidatos reais, bitstreams físicos ou tempo do encoder. Assim, testa adversarialmente regras do seletor, não PSNR de imagem. Foram adicionados snapshots das etapas; os testes M2 passaram com 55 verificações e zero falhas.

### Campanha e resultados agregados

Foram gerados 100.000 IDs distintos (0–99.999), 50.000 por grupo. O SSE seguro do primeiro macrobloco é 20000 + ID, assinatura injetiva. Seed 20261213; gerador LCG de 32 bits: estado = estado*1664525 + 1013904223, usando estado >> 8. Há cinco perfis, com 10.000 instâncias por grupo/perfil: apertado, intermediário, abundante, heterogêneo e empates. A tem duas opções; B até quatro. Cada instância foi gerada uma vez; original/Pareto mantêm custo, SSE e orçamento correspondentes.

O resumo contém 90 linhas por perfil/vista/seletor, cada uma baseada em 10.000 IDs, e não linhas repetidas contadas como novas entradas. As comparações Pareto/original são pareadas sobre 50.000 IDs do grupo B por seletor. A execução concluiu 200.000/200.000 chamadas exatas, sem falhas do oráculo, do seletor ou violações de orçamento. Os histogramas de gaps absolutos/relativos constam do CSV; gap relativo infinito e SSE ótimo zero têm contadores separados. Ambos ocorreram zero vezes.

| Grupo B / vista | Ótimos | Gap SSE médio / máximo | Bits ociosos médios | bpp previsto | Tempo médio (µs) |
|---|---:|---:|---:|---:|---:|
| Multiopção original | 80,386% | 677,6 / 64.805 | 29,48 | 0,749862 | 0,706 |
| Multiopção Pareto | 73,894% | 805,3 / 45.365 | 22,38 | 0,772752 | 0,814 |
| Helper lambda original | 67,582% | 5.564,4 / 105.382 | 69,45 | 0,625721 | 8,695 |
| Helper lambda Pareto | 58,640% | 8.620,3 / 105.382 | 66,50 | 0,635209 | 11,693 |
| Reparos simulados original | 78,166% | 893,0 / 69.113 | 29,41 | 0,750066 | 15,540 |
| Reparos simulados Pareto | 49,602% | 11.033,5 / 173.071 | 21,99 | 0,774312 | 21,451 |
| Oráculo original | 100% | 0 / 0 | 26,38 | 0,758934 | 1,357 |
| Oráculo Pareto | 100% | 0 / 0 | 19,49 | 0,781227 | 3,936 |

No Grupo A, V0, multiopção e reparos foram ótimos em 100%; helper lambda puro em 79,998%, gap médio 2.320,5 e máximo 64.951. Os tempos são clock() de seleção abstrata em C, na máquina local; não estimam tempo no laboratório. Memória não foi medida.

| Seletor no grupo B | Pareto melhora | Empata | Pareto piora |
|---|---:|---:|---:|
| Multiopção | 18.193 (36,386%) | 30.811 (61,622%) | 996 (1,992%) |
| Helper lambda | 11.618 (23,236%) | 34.337 (68,674%) | 4.045 (8,090%) |
| Lambda + reparos simulados | 13.184 (26,368%) | 26.368 (52,736%) | 10.448 (20,896%) |

Preservar mais pontos traz ganhos em algumas instâncias, mas também regressões. O ótimo matemático permaneceu ótimo em ambas as vistas. A taxa ótima dos reparos caiu de 78,166% para 49,602% e o maior gap subiu de 69.113 para 173.071. Menos bits ociosos e mais bpp em Pareto não significaram menor SSE.

### Localização das perdas

Snapshots por etapa agregam as duas vistas do Grupo B: 100.000 avaliações seletor-vista, correspondentes a 50.000 instâncias distintas.

| Etapa | Gap médio ao ótimo | Delta SSE médio ante a etapa anterior | Casos com SSE pior |
|---|---:|---:|---:|
| Helper lambda | 7.092,4 | — | — |
| Após preenchimento guloso | 36.826,2 | −29.733,8 | 38.947 |
| Após troca local 1 | 5.963,3 | +30.862,9 | 0 |
| Após troca local 2 | 5.963,3 | 0 | 0 |
| Após troca local 3 | 5.963,3 | 0 | 0 |

Delta positivo significa queda no SSE. O preenchimento aceita uma alternativa mais barata para substituir a atual sem exigir melhora do SSE daquele bloco; por isso foi a maior origem medida de perda. A primeira rodada local recuperou a perda líquida média e não piorou nos snapshots. As rodadas 2 e 3 não mudaram o gap médio, o que não prova que nenhum modo tenha mudado.

Propostas para um estudo futuro, sem implementação nesta sessão: impedir que o preenchimento aumente o SSE total; avaliar trocas pelo delta SSE total da solução viável; manter o resultado lambda como incumbente e publicar reparo apenas se não regredir; e impedir que candidatos novos mudem a rota sem benefício de SSE sob o mesmo orçamento. A evidência das imagens oficiais (E2 pior em 37/39) sustenta rejeitar Pareto direto no seletor atual. O resultado favorável do oráculo permanece: expandir candidatos não remove o ótimo, mas não garante comportamento melhor da heurística.

### Arquivos, reprodução e limitações

A campanha determinística guarda resumos/histogramas, contraexemplos completos para os até 40 piores casos por seletor e código suficiente para regenerar todos os IDs; não guarda 100.000 linhas redundantes. Os CSVs são campanha_100k_resumo.csv, campanha_100k_pareto_vs_original.csv, campanha_100k_etapas.csv e campanha_100k_contraexemplos.csv, acompanhados de campanha_100k_resumo.json e manifesto SHA-256. Comandos:

    bash experimentos/marcela_volante_b/m2/rodar_campanha_100k.sh /tmp/volante-m2-100k-repro
    python3 experimentos/marcela_volante_b/m2/resumir_campanha_100k.py /tmp/volante-m2-100k-repro/resultados
    python3 experimentos/marcela_volante_b/m2/auditar_oficiais.py <csv> <diretorio-de-artefatos> dados/oficiais

O gerador cobre 4–6 blocos sintéticos, não a escala das imagens. Os tempos são locais e de seleção; memória não medida. Validação humana e aprovação da equipe permanecem pendentes. Nenhum fonte oficial foi alterado.

A decisão continua sendo rejeitar a integração direta de Pareto ao seletor V1 atual, preservar M01 e estudar as regras de preenchimento/troca com garantia explícita de não regressão. Não houve integração oficial.

A reprodução dirigida adicional de 693/991 executou novamente o piloto em /tmp/volante-m2-piloto-auditoria-20261212, sem substituir o CSV histórico no repositório. As métricas permaneceram iguais às já registradas: 693 Pareto multi/helper/reparos em SSE 215.249/255.560/253.781 contra ótimo 183.329; 991 reparos Pareto em 273.555 contra ótimo 118.668, enquanto multi/helper permanecem em 118.668. O novo CSV dirigido tem 384 linhas de dados (mais cabeçalho).

## 17. Sessão 07 — seleção gulosa binária S1

### Preservação e escopo

O início e o fim da sessão registraram a branch `experimento/marcela-volante-b` no HEAD `ebb71bd1df6b46e45e72ac12f7b9eb10496f4427`. `git fetch --all --prune` foi concluído. As referências remotas consultadas incluem `origin/trabalho-final=6c2976f1de9597294c47ce92d45234bc66d8cb71`, `origin/arquivos-bruno=debca2bf0541c91ab5484346e5830a82589aaa13` e `origin/experimento/mapa-parcial=da4f81386f9fbdc92e41eb064ed14e94f7239f6a`; as referências M2 anteriores permaneceram preservadas. Não houve staging, commit, push, merge, rebase, reset ou clean. Nenhum fonte oficial do V1 foi modificado.

S1 é uma substituição experimental somente da seleção: reserva o uniforme, reduz opções não uniformes elegíveis ao menor SSE e menor custo no empate, então usa `volente_selecionar_guloso` do V0 para escolher promoções sob a folga. Não chama lambda nem reparos. O filtro original, geração de candidatos, serialização e decoder foram conservados. Pareto não foi aplicado.

### Hipótese e auditoria dos candidatos

A hipótese foi confirmada no escopo do filtro original. A2 procura os cortes de duas classes por intensidade em cada quadrante 4×4; SSE quadrático tem solução ótima com classes ordenadas por intensidade, e o arredondamento inteiro dos tons é o mesmo usado na reconstrução. Assim, o melhor A2 de cada quadrante não é pior que qualquer reconstrução com dois tons aplicada a esse quadrante. Somados os quatro quadrantes, `SSE_detalhado <= SSE_global` para os modos interpolado e completo. Como o filtro só mantém modo global com `SSE_global <= SSE_detalhado`, cada candidato global admitido empata com o detalhado. Os empates de intensidade, arredondamento e normalização dos rótulos podem alterar o mapa escolhido, mas não essa desigualdade de SSE reconstruído.

O instrumento comparou cada SSE previsto com a reconstrução direta dos quatro modos nas 39 entradas SHA-256 conferidas. Foram 153.600 macroblocos e 614.400 linhas candidato-modo. 598.964 opções eram estruturalmente válidas e foram recontadas sem divergências; 287.616 modos globais estruturais foram excluídos pelo corte original. As 157.748 opções não uniformes que passaram o corte tinham um único SSE em cada macrobloco. Todas as 153.600 instâncias locais se reduzem à reserva uniforme mais no máximo uma promoção na fronteira custo/SSE. Não houve contraexemplo à hipótese; o arquivo CSV de exceções contém apenas o cabeçalho.

### Comparação E1 e S1 no corpus oficial

E1 é V1+M01; S1 é a cópia isolada com o seletor binário. As repetições prioritárias foram executadas primeiro: cinco por versão em `5.2.10.pgm`, `ruler.512.pgm` e `4.1.03.pgm`; nas outras 36, três por versão. Cada execução validou hash de entrada, decode, dimensões, `maxval`, SSE previsto e recontado, bytes/padding, determinismo e teto físico de 1 bpp.

| Resultado | E1 | S1 |
|---|---:|---:|
| PSNR médio real | 31,896791506 dB | 31,956363716 dB |
| Número de imagens com SSE melhor / igual / pior | — | 10 / 29 / 0 |
| Maior ganho individual | — | +2,319885250 dB (`ruler.512.pgm`) |
| Maior perda individual | — | 0 dB |
| Falha de encode/decode, divergência prevista-real ou violação de 1 bpp | — | 0 |

Na ponte, SSE foi de 42.288.690 para 42.274.078 (+0,001500876 dB), com +4 bits úteis e 12 bits de folga em S1. `4.1.03.pgm` melhorou 36 unidades de SSE (+0,000132476 dB). Em `ruler.512.pgm`, SSE caiu de 30.496.792 para 17.875.806, mantendo 1,000000 bpp e 6 bits de folga. As 39 linhas comparativas, as repetições e o detalhamento de custo/SSE por candidato estão em `experimentos/marcela_volante_b/s1/resultados/`.

Os totais de modos ficaram iguais em E1/S1: 81.461 uniformes, 245 interpolados, 2.984 completos e 68.910 detalhados. Duas imagens mudaram as contagens internas por modo; a diferença de folga S1−E1 variou de −4 a +19 bits (mediana zero; 1 imagem com mais bits ociosos, 37 iguais e 1 com menos). O ganho de qualidade decorreu de quais blocos foram promovidos, não de aumento agregado de uma classe de modo.

Tempos locais: mediana das medianas por imagem, com mediana e MAD das repetições reportadas no CSV. A seleção CPU teve razão pareada S1/E1 de 0,1510 (redução mediana de 84,90% por imagem); o tempo total wall teve razão 0,8993 (redução de 10,07%). A geração/análise de candidatos teve razão pareada 0,9614; a diferença é pequena e não permite afirmar redução robusta. A medição usou `clock()` no trecho instrumentado e `time.perf_counter()` no processo completo, em Intel Core Ultra 7 255H, GCC 15.3.0 e Linux x86_64; não representa o laboratório. Memória não medida.

### Limite guloso e decisão

O seletor não resolve a mochila 0–1. 468 pequenas instâncias foram montadas com promoções reais elegíveis e custos/SSE copiados da matriz de candidatos; o helper C foi comparado a enumeração exata. O helper e a implementação C concordaram em 468/468. 462/468 foram ótimas e seis ficaram abaixo do ótimo; o maior gap foi 88.881 unidades (4,9422% do SSE de ganho ótimo). O contraexemplo 0–1 `(ganho,custo)={(12,6),(9,5),(9,5)}`, capacidade 10, seleciona ganho 12 contra ótimo 18. Assim, o resultado oficial favorável não demonstra otimalidade nem garante generalização.

A proposta S1 teve ganho medido nas 39 imagens, sem regressões neste corpus, e reduziu fortemente o trecho de seleção local. Recomenda-se mantê-la como candidata experimental para revisão técnica; integração ao V1 oficial continua pendente de validação humana e alinhamento com a equipe. A evidência dos contraexemplos exatos deve acompanhar qualquer discussão sobre a gulosa.

### Reprodução e arquivos

`experimentos/marcela_volante_b/s1/reproduzir_s1.sh` recompõe V1, aplica M01 e depois S1 em cópias no diretório indicado, executa as suítes e a comparação repetida. A pasta `s1/` contém patch isolado, código/testes, instrumentador, scripts de auditoria, matriz completa, resultados agregados, instâncias exatas, contraexemplos e manifestos. `estudos_marcela/07_volante_guloso_simplificado.md` é material individual ignorado pelo Git. As reconstruções e executáveis da campanha ficam fora do repositório. Validação humana e autorização de integração seguem pendentes.

A matriz integral de candidatos, com 614.400 registros, é regenerável e tem aproximadamente 84 MiB; ela não é distribuída no Git. Seu SHA-256 é registrado separadamente em `s1/resultados/candidatos_oficiais_39.sha256`. O manifesto `s1/referencias.sha256` cobre apenas arquivos obrigatórios do checkout. A matriz tem onze colunas, listadas no README S1, e os resumos por imagem, as três amostras prioritárias, as 468 instâncias exatas e os seis contraexemplos permanecem versionados.

## 18. Sessão 08 — consolidação, DIV-003 e declaração de IA

### Verificação da branch e do escopo

A consolidação foi iniciada na branch `experimento/marcela-volante-b`, no checkpoint anterior ao trabalho M2/S1 `ebb71bd1df6b46e45e72ac12f7b9eb10496f4427`. O checkpoint continua sendo o HEAD de base, sem divergência local de fontes oficiais. As referências remotas foram atualizadas com `git fetch --all --prune`; a referência remota desta branch permaneceu no mesmo checkpoint. As alterações consolidadas estão limitadas à documentação, patches de composição/experimento, ferramentas isoladas, testes e resultados resumidos. Não houve edição dos fontes oficiais do V1.

### DIV-003: condição do preenchimento guloso

Na referência V1 auditada, o trecho comentado “Preenche sobras com candidatos em ordem de ganho por bit” aplica a condição:

```c
if (candidato->modo == modos[candidato->indice] ||
    novo_custo >= custo_atual ||
    bits_usados - custo_atual + novo_custo > orcamento.folga_bits) {
    continue;
}
```

Por inspeção, a condição rejeita o modo corrente e qualquer modo com custo igual ou maior; portanto esse estágio não promove um bloco que consuma bits adicionais, mesmo quando resta folga. Permite substituir o modo por outro mais barato, mas não testa explicitamente se a variação líquida de SSE da solução é favorável. As promoções restantes ficam para a busca local posterior. Isso confirma uma restrição do código auditado, classificada como DIV-003, mas não demonstra que ela explique integralmente o ganho observado pela S1. A condição não foi alterada nesta sessão e não se atribui responsabilidade individual.

DIV-001 é o defeito de viabilidade do lambda corrigido experimentalmente pela M01. DIV-002 é a perda de alternativas causada pela filtragem original; a alteração direta dessa elegibilidade foi rejeitada diante das regressões de Pareto. DIV-003 é a restrição acima no preenchimento guloso. S1 é uma estratégia alternativa de seleção com resultados favoráveis nas 39 imagens medidas, mas não é solução exata ou universal e não possui aprovação de integração da equipe.

### Validação de reprodução desta consolidação

A reprodução M2 do piloto foi executada em `/tmp/volante-m2-session08-piloto`, recompôs M01 sem temporários antigos, passou os testes M01 e M2 (55 verificações M2, zero falhas), reproduziu 1.000 instâncias/9.000 linhas, validou os resumos e reexportou 693/991 sem substituir os resultados registrados. A campanha de 100.000 instâncias foi repetida em diretório novo, com resultados direcionados para esse diretório. O script de reprodução oficial foi ajustado para também gravar CSVs e reconstruções no diretório de saída fornecido, preservando os históricos do repositório. Os artefatos oficiais da execução reportada continuam separados dos dados abstratos da bancada.

Na S1, testes dirigidos, reprodução M01, comparação oficial e oráculo exato foram executados em cópias isoladas. A matriz completa regenerada durante a reprodução não deve ser copiada ao checkout: seu hash, número de registros, esquema e comando permanecem documentados. Os manifestos do checkout e das imagens de entrada têm escopos diferentes. A campanha oficial usa os PGM locais verificados por SHA-256; imagens, reconstruções e binários não são incluídos no commit.

Na repetição S1 desta consolidação, os agregados não temporais voltaram a coincidir: média E1 31,896791506 dB, S1 31,956363716 dB, diferença +0,059572210 dB; 10 melhorias, 29 empates, nenhuma regressão, falha ou violação de orçamento. A razão mediana pareada do tempo de seleção foi 0,1380 (redução local de 86,20%) e do tempo total wall foi 0,8927 (redução de 10,73%). As medições de tempo variam com a execução e substituem os valores da Sessão 07 apenas como repetição desta sessão; o CSV histórico continua preservado.

### Declaração de uso de IA

- **ChatGPT:** contribuiu com a fundamentação matemática da viabilidade e da simplificação binária, planejamento dos experimentos, elaboração de prompts para as sessões de execução, revisão técnica independente e proposta experimental da S1. Temas de prompts relevantes incluem auditar a seleção lambda, refutar a dominância de Pareto com candidatos e imagens equivalentes, validar a bancada contra enumeração exata, investigar a fronteira binária sob o filtro A2 e auditar o preenchimento guloso.
- **Codex:** nesta consolidação, revisou os artefatos, ajustou destinos de reprodução para evitar sobrescrever resultados históricos, atualizou a documentação/manifestações e executou as verificações descritas. A implementação/instrumentação e as campanhas anteriores são atribuídas ao Codex somente conforme os registros das sessões correspondentes; esta declaração não transfere a execução a ChatGPT.
- **Arquivos experimentais afetados:** `experimentos/marcela_volante_b/RELATORIO_TECNICO.md`, `m2/`, `s1/`, os patches experimentais e as exceções específicas do `.gitignore`. Fontes oficiais do V1 não foram modificados.
- **Verificação:** suítes automatizadas, reprodução em diretórios novos, recálculo/validação de hashes e métricas, comparação com enumeração exata, auditoria dos limites físicos e revisão de `git diff --check`.
- **Limitações e revisão pendente:** enumeração exata limitada a 20 milhões de visitas por instância; M2 contém reparos simulados e métricas abstratas que não equivalem ao encoder completo; a matriz S1 completa é regenerável, mas não versionada; tempos são locais; nenhuma auditoria assistida substitui revisão humana. Aprovação da equipe e validação humana para integração oficial permanecem pendentes. Pareto direto está rejeitado experimentalmente; a S1 segue como evidência/proposta experimental.
