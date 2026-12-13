# Sessão 09 — AMBTC básico e resíduo

Trabalho experimental sobre a referência `64490d00168398871bd371f3706a8495e252c09d` (`trabalho-final`). Nenhum fonte oficial foi alterado. Esta pasta reúne os artefatos de pesquisa da Sessão 09.

## Conteúdo

- `guia_funcoes.md`: mapa de funções e linhas dos módulos AMBTC/VOLANTE.
- `figura3.c` e `reproduzir_figura3.sh`: demonstração A1/A2 via APIs existentes; o executável fica em `/tmp`.
- `matriz_8x8.c`, `matriz_8x8.csv` e `reproduzir_matriz.sh`: seis blocos sintéticos, usando APIs reais de formação da base, transformação e análise residual.
- `piloto_95a_127a.csv` e `piloto_95a_127a_resumo.json`: cinco imagens, duas variantes, resultados do encoder/decoder/avaliador reais.
- `diagnostico_residual.md`: interpretação e limitações.
- `reproduzir_piloto.sh`: refaz um `git archive` da referência, extrai as imagens fornecidas, valida hashes e executa o piloto. Requer `git`, `make`, `gcc`, `python3`, `unzip`, `sha256sum`, `/usr/bin/time`.
- `manifesto.sha256`: hashes dos artefatos deste diretório.

## Comandos

Na raiz do repositório:

```sh
experimentos/ambtc_s09/reproduzir_figura3.sh
experimentos/ambtc_s09/reproduzir_matriz.sh
experimentos/ambtc_s09/reproduzir_piloto.sh \
  ~/Downloads/imagens_pgm.zip /tmp/piloto-ambtc-s09
```

O piloto registra somente CSV/JSON no repositório. Bitstreams e reconstruções são saídas temporárias do experimento e não foram copiados para esta pasta. As 39 imagens oficiais não são parte deste pacote.

## Uso de IA

Codex foi usado para leitura de código, elaboração de scripts experimentais e execução/análise de reproduções. Os resultados são locais e assistidos por IA; revisão humana, validação na máquina do laboratório e aprovação da equipe continuam necessárias. Não se reivindica implementação ou aprovação oficial.
