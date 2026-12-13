# M2 / Pareto — resumo técnico para discussão

**Rascunho; não enviado.** Todos os resultados abaixo vêm de cópias temporárias E0–E3, sem alteração do V1 oficial.

## Resultado medido

O corpus oficial foi conferido contra `experimentos/a0/entradas.sha256`: 39/39 hashes coincidem. A comparação completa registrou 39 sucessos de encode/decode por versão e zero violações de 1 bpp.

- E0 (V1 original) e E1 (V1 + M01) geraram bitstreams byte a byte idênticos em 39/39 imagens. PSNR médio: 31,896792 dB.
- E2 (E1 + fronteira Pareto local custo/SSE) regrediu em 37 imagens, empatou em duas e não melhorou nenhuma. PSNR médio: 29,172857 dB, queda média de 2,723934 dB versus E1.
- A ponte `5.2.10.pgm`: E1 PSNR 26,053961 dB, SSE 42.288.690; E2 PSNR 25,170357 dB, SSE 51.830.407 (−0,883604 dB).
- `ruler.512.pgm`: E1 27,473661 dB, SSE 30.496.792; E2 24,318979 dB, SSE 63.055.419 (−3,154683 dB).
- Maior queda: `4.1.03.pgm`, −6,276039 dB. E2 empatou em `5.1.13.pgm` e `gray21.512.pgm`.
- E3 fez seleção externa entre bitstreams já produzidos. Escolheu E1 nas 39 imagens: protegeu o resultado E1, mas não capturou ganho porque E2 não melhorou nenhuma.

E2 respeitou orçamento e decodificou em todo o corpus. A qualidade caiu mesmo com taxas físicas praticamente iguais. E2 alterou o tamanho em 31 imagens. O PSNR usa os 39 valores finitos; nenhum SSE zero ocorreu. Os tempos locais foram uma execução por imagem e não predizem a máquina do laboratório.

## Alteração em teste

Foram removidos os dois cortes por `SSE ≤ SSE_detalhado` que podavam modos interpolado/completo e aplicada dominância estrita por custo total e SSE contra todas as opções válidas, incluindo uniforme. A geração dos candidatos, decoder e formato binário não mudaram. O patch `patches/M02-pareto-eligibility.patch` foi usado somente numa cópia temporária.

Esse resultado não é a mesma comparação histórica B–F contra A/V0. Por exemplo, as quedas antigas de `5.2.10` e `ruler` vieram de cenários simulados da bancada de mapas parciais; E0/E1 não diferem nessas imagens. Os dados da comparação nova estão em `m2/resultados/oficiais_comparacao.csv`.

## M2 adversarial

Na instância 991, o helper lambda e o oráculo obtêm SSE 118.668. Os reparos com Pareto usam 361 bits, SSE 273.555 (gap 154.887): promovem um bloco de uniforme para completo e financiam o custo rebaixando quatro blocos detalhados para interpolado. Na 693, o oráculo continua em SSE 183.329; o multiopção Pareto fica em 215.249 e o helper em 255.560. A lista de opções/decisões está em `m2/resultados/instancias_693_991.csv`.

## Recomendação

Rejeitar ou revisar a integração da filtragem Pareto nos seletores heurísticos atuais. A fronteira preserva o ótimo matemático, mas a evidência no encoder e os contraexemplos M2 mostram regressões nas heurísticas. E3 é um comparador externo, não uma solução protegida dentro do encoder. Qualquer nova proposta precisa evitar essas substituições, repetir comparação com oráculo e validar novamente no corpus real. Nenhuma integração foi autorizada ou realizada.

## Campanha M2 de 100 mil (resultado da Sessão 06)

A campanha definitiva produziu 100.000 instâncias determinísticas únicas: 50.000 binárias e 50.000 multiopção, cinco perfis. Foram concluídas 200.000 avaliações exatas, duas vistas (original/Pareto) por ID. Todos os seletores respeitaram orçamento; zero falhas e zero casos inconclusivos. Os seletores receberam uma fronteira canônica comum em cada vista.

No grupo multiopção, Pareto melhorou/empatou/piorou SSE em 18.193/30.811/996 instâncias do guloso, 11.618/34.337/4.045 do helper e 13.184/26.368/10.448 dos reparos simulados. O oráculo permaneceu ótimo em ambas as vistas. A taxa ótima dos reparos caiu de 78,166% original para 49,602% Pareto; gap médio 893 para 11.034 e máximo 69.113 para 173.071. No registro dos estágios, o preenchimento aumentou o gap médio em 29.733,8 SSE e piorou SSE em 38.947 de 100.000 avaliações vista; a primeira troca local recuperou 30.862,9 em média.

Esses valores são de custos/SSE sintéticos com 4–6 blocos. O reparo é simulado, tempo é local de seleção e memória não foi medida. Eles fundamentam rejeitar Pareto direto ao seletor atual, mas não predizem qualidade do encoder para outro corpus. A auditoria oficial independente também refez métricas do corpus: E2 regrediu em 37/39 e E3 foi proteção externa escolhendo E1 em 39/39.
