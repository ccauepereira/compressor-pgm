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
