# Mapa de funções — AMBTC e VOLANTE

Linhas referem-se à árvore da referência `64490d0` indicada no README.

## Módulo AMBTC

Entrada AMBTC: 16 amostras `uint8_t` em ordem de linhas, faixa garantida pelo chamador até `maxval` (a API não recebe `maxval`). Saída `BlocoAMBTC4x4 {tom_alto, tom_baixo, mapa}`. Sem alocação dinâmica.

| Função | Arquivo/linhas | Cálculo e saída | Pré-condições/testes |
|---|---|---|---|
| `somar_pixels_bloco_4x4` (estática) | `src/ambtc/ambtc.c:18–27` | soma até 16 valores em `uint32_t` | buffer legível de 16 elementos; chamada por A1 |
| `arredondar_media_inteira` (estática) | `:34–36` | `(soma+n/2)/n`, empate arredondado para cima | `n>0`; usada para tons de ambos algoritmos |
| `mascara_bit_posicao_4x4` (estática) | `:39–42` | índice 0→bit 15, índice 15→bit 0 | índice 0..15; testes de Figura 3/mapa |
| `ordenar_pixels_bloco_4x4` (estática) | `:45–58` | insertion sort de cópia local, crescente | 16 bytes; usada apenas em A2 |
| `calcular_sse_grupo` (estática) | `:67–76` | `Q+n*c²−2*c*S`, SSE exato para tom inteiro | grupo não vazio; limites cabem em 32 bits |
| `ambtc_calcular_sse_bloco_4x4` | `:78–102` | soma `(original−tom_do_bit)²`, retorna `AMBTC_OK` | três ponteiros válidos; testes de Figura 3 e argumentos inválidos |
| `ambtc_codificar_bloco_4x4` (A1) | `:104–148` | média do bloco por comparação inteira `16*p >= soma`; acumula grupos, arredonda suas médias e empacota o mapa | ponteiros válidos; grupo baixo pode ser vazio somente no bloco constante e é tratado sem divisão por zero; testes de uniformes, empates, extremos e Figura 3 |
| `ambtc_codificar_bloco_4x4_otimo` (A2) | `:150–246` | inicializa com A1; ordena pixels e verifica limiares entre intensidades distintas; mantém candidato com menor SSE inteiro | ponteiros válidos, faixa da amostra garantida; testes indiretos no fluxo VOLANTE e Figura 3 do demonstrador |
| `ambtc_obter_bit_mapa_4x4` | `:248–265` | extrai `(mapa >> (15−i)) & 1` | `i<16`; testa ponteiro nulo/índice inválido |
| `ambtc_decodificar_bloco_4x4` | `:267–282` | expande os 16 bits aos dois tons correspondentes | bloco e destino válidos; testes de round-trip, uniformes e Figura 3 |
| `ambtc_mensagem_erro` | `:284–295` | texto do enum de erro | enum conhecido ou desconhecido |

`include/ambtc/ambtc.h:21–83` declara dimensões, contrato, estrutura e APIs. `tests/test_ambtc.c:55–102` fixa a entrada da Figura 3; linhas 104 em diante verificam A1, e `main` em `:562–575` lista as suítes. Resultado no commit: 119 verificações, 0 falhas.

## Onde o VOLANTE usa cada representação

- `src/volante/volante.c:249–280`: `analisar_detalhado_4x4` divide um 8×8 em quatro quadrantes 4×4 e chama **A2** em cada quadrante (linhas 261–267). Soma SSE e custo dos quatro resultados.
- `src/volante/formato_volante.c:162–220,496–512`: transforma bloco AMBTC em representação compacta e calcula custo serializado; tons iguais usam forma uniforme (16 bits), diferentes usam formato de dois tons (31 bits).
- `src/volante/formato_volante.c:728–770`: reconstrói quatro quadrantes A2, base interpolada ou mapa completo.
- `src/volante/volante.c:120–135,187–247,284–377`: constrói modo uniforme e mapas 4×4/8×8. A versão interpolada interpola um mapa 4×4 e ajusta os tons contra os pixels do 8×8; a otimização de mapas pode testar inversões dos 16 bits.
- Portanto, a API A1 está disponível/testada no módulo e no demonstrador, mas o modo detalhado de produção usa A2. A base residual A usa um único mapa 4×4 interpolado para o macrobloco 8×8, não quatro quadrantes A2.

## Formato e custo

A estrutura em memória contém `uint8_t` para cada tom e `uint16_t` para mapa, mas isso não equivale automaticamente a 32 bits efetivamente gravados no formato VOLANTE: há prefixos, formas compactas e predição de tons. O formato compacto de quadrantes é tarifado pelo código real (`volante_custo_quadrante_ambtc`). A base interpolada também tem custo de modo, tons preditos e mapa reduzido compactado (`custo_binario` em `misto.c:396–402`).

## Resíduo

`src/volante/misto.c:396–402` mede custo binário da base: 3 bits de modo + tons + mapa. `:404–437` percorre bases, gera coeficientes, avalia candidatos e registra custos/SSE. Quando `VOLANTE_PRED_BASE_AMBTC` está ativo, testa base uniforme e base interpolada, e contabiliza um bit seletor em ambos os ramos (`:421`). A faixa de critérios de ajuste depende de `ajustar_residuo` (`:409`).

`src/volante/residual.c:17–66` implementa a transformação cosseno inteira em duas passagens e zigue-zague. `:139–195` percorre passos e truncamentos, quantiza, acumula a reconstrução inteira e mede SSE com arredondamento/saturação. `:197–255` escreve presença, magnitude/sinal e comprimento. `:296–339` lê, reconstrói inversamente e limita pixels ao maxval. O decoder encaminha a base e resíduo em `misto.c:987–1021`.

O teste `tests/test_predicao.py::test_residuo_com_base_ambtc_passos_e_grupos` valida a gramática com a extensão; todo o script de teste executado contra binários isolados também decodifica bitstreams gerados sem passar a imagem original ao decoder.
