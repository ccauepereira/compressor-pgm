# AMBTC RD — Sessão 10

Experimento isolado de otimização taxa-distorção dos tons AMBTC no V6. Referência: commit `64490d00168398871bd371f3706a8495e252c09d`. Nenhuma fonte oficial da árvore de trabalho foi modificada.

## Reprodução

Com o arquivo oficial `imagens_pgm.zip` e um diretório de saída novo:

```sh
./experimentos/ambtc_s10_taxa_distorcao/reproduzir.sh \
  ~/Downloads/imagens_pgm.zip /tmp/ambtc-s10-saida
```

O script extrai as entradas numa cópia temporária, valida os 39 hashes, aplica `patch_misto_s10_rd.diff`, executa o build/testes, enumeração exata, harness do seletor e o piloto com decodificação/métricas nas cinco imagens. Reconstruções e bitstreams ficam apenas no diretório de saída.

## Arquivos

- `relatorio_refutacao.md`: evidências contrárias e favoráveis, dual, limites e recomendação.
- `hipotese.md`: hipótese escrita antes da medição, com errata transparente da previsão de custo.
- `patch_misto_s10_rd.diff`: fonte experimental isolada para composição contra o commit fixado.
- `analisar_tons.c`: enumeração exata de tons, classes de custo, validação raster e amostra estratificada.
- `refutar_selector.c`: contraexemplo sintético executado pela função C `selecionar()`.
- `buscar_regressoes.py` e `detalhar_contraexemplo.py`: simulador exato da busca binária/preenchimento e busca em frontiers reais exportadas pelo encoder.
- `resultados/comparacao_95a.csv`: métricas completas do piloto baseline/patch.
- `resultados/quadrantes_amostra.csv`, `oraculo_amostra.log`: observações e contagens do oráculo.
- `resultados/regressoes_reais_busca.txt`: casos reais encontrados no escopo de busca descrito no relatório.
- `resultados/contraexemplo_real_4.2.03_849.json`: frontiers dos dois macroblocos, escolhas do seletor e ótimos exatos.
- `resultados/telemetria_rd.csv`, `limite_dual.csv`: contadores e medidas dual/RD do piloto.
- `resultados/relevancia_amostra.csv`: distribuição dos deltas A2, distância à âncora e proximidade aos degraus de custo.
- `manifest.sha256`: hashes dos arquivos textuais e dos resultados compactos deste pacote.

Os mapas de saída, fontes oficiais, objetos e binários não são incluídos. `resultados/` guarda somente artefatos compactos necessários para auditar a amostra; a exportação integral dos frontiers é regenerada temporariamente pelo patch.
