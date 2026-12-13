# 05 — Pontos que dependem da decisão da Rochelle

1. **Planilha (fecha 13/12 às 23h59):** qual resultado registrar. A main (31,896791 dB, bpp máx 1,000000) é reproduzível e rápida. As versões melhores (31,96 dB; 36,57 dB com 2 imagens `inf` e até 47 s por imagem) estão só na `trabalho-final`.
2. **Hash do commit** na planilha: precisa ser o commit da main que contém o `resultados/categoria_b/resultados.csv`. Os patches desta pasta **não** mudam esse CSV, então o resultado continua o mesmo.
3. **Quais patches aplicar na main** (0001 a 0006). O 0002 mexe no cabeçalho de arquivos do Fernandes e da Marcela.
4. **Versão do compilador no cabeçalho:** os patches deixam `gcc versao 13.3.0`, a versão registrada em `resultados/metadados.txt`. Se for compilar com outra versão no laboratório, trocar antes.
5. **Bitstreams e reconstruções:** versionar em `saidas/` (precisa liberar no `.gitignore`) ou gerar na hora com `make apresentacao`.
6. **Apresentação sem comentários:** usar `build/sem_comentarios/` (patch 0005) ou criar uma branch `apresentacao` com esses arquivos.
7. **Declaração de IA:** cada integrante preencher os `[PREENCHER]` do README (versões e prompts reais).
8. **Documentos da `trabalho-final`** que sobem para a main (lista em `04_organizacao_main.md`).
9. **`resultados.csv` na raiz:** o PDF fala em "arquivo resultados.csv"; hoje ele está em `resultados/categoria_b/`. Confirmar com o professor ou copiar para a raiz.
10. **Regra do PSNR `inf`** com o professor (só importa se escolherem uma versão com reconstrução exata).
