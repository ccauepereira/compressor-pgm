# AMBTC por limiar consciente da taxa — Sessão 11

Investigação isolada de H0/A2, H1 (todos os cortes por intensidade com médias arredondadas) e H1T (mesmos mapas com tons otimizados por classes de custo). Referência: `64490d00168398871bd371f3706a8495e252c09d`. Os resultados históricos não mostraram ganho de `min J` nas famílias que o harness combinou; depois, a auditoria dirigida localizou uma cobertura incompleta da DP ao compará-la com a família S10. Portanto, os números S11 não refutam em geral H1/H1T nem cobrem toda a fronteira S10. H2/H2T não foram avaliadas. Veja `../ambtc_s12_mapa_espacial/auditoria_s10_s11.md` e o certificado reproduzível na pasta da Operação 40 dB.

## Reprodução

Com `imagens_pgm.zip` e um diretório de saída que ainda não existe:

```sh
experimentos/ambtc_s11_limiar_taxa/reproduzir.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s11-repro
```

O script constrói uma cópia temporária do commit de referência, valida os 39 hashes, executa `make all check` com avisos estritos e `-Werror`, as duas suítes Python, os oráculos de cortes/limites e os mesmos harnesses com AddressSanitizer e UndefinedBehaviorSanitizer. Os CSVs, logs e escolhas identificáveis são gravados no diretório passado. A referência remota não é necessária para compilar os harnesses, mas `git archive` do commit deve estar disponível no repositório local.

## Artefatos

- `hipotese.md`: previsão H1/H1T registrada antes das medições.
- `oraculo_cortes.c`: H0/H1/H1T local, custos escritos pelo bitstream, SSE por grupos e raster, testes de mesa e amostra real determinística.
- `limite_dual.c`: constrói frontiers por custo e combina as quatro fronteiras por DP com o menu original de cada macrobloco. Inclui `misto.c` somente da cópia temporária da referência.
- `relatorio.md`: fundamentação, resultados favoráveis e contrários, limites duais por imagem, decisão e hipótese H2.
- `resultados/cortes_amostra.csv`: matrizes, mapas, tons, custos e SSE para cortes e pontos de fronteira.
- `resultados/relevancia_local.csv`: oportunidades locais H1/H1T por imagem.
- `resultados/limite_dual.csv`: lambda, orçamento, SSE, limites inferiores, teto de PSNR, pontos novos e competição por macrobloco.
- `resultados/escolhas_macrobloco.csv`: quatro mapas/tons identificados para a melhor combinação AMBTC de cada imagem e delta `J` frente à fronteira completa existente.
- `resultados/oraculo.log`, `testes_c.log`, logs Python, sanitizadores e `hashes_entradas.log`: transcrições de validação.
- `manifest.sha256`: hashes relativos, verificáveis com `sha256sum -c manifest.sha256` a partir desta pasta.

Não há fontes oficiais modificados, arquivos de imagem, bitstreams, reconstruções, executáveis nem patch de integração neste pacote. H2 é apenas conceitual e não tem código experimental.
