# Desafio final de Lab — compressão de imagens PGM

O Trabalho Final de Laboratório de Programação (Avaliação 04, IFCE Maracanaú, prof. Daniel Ferreira) pede um compressor com perdas em C para imagens PGM em tons de cinza. O objetivo é implementar o AMBTC de referêcia testar melhorias que aumentem a qualidade da reconstrução dentro de um limite de taxa. Os números de seção abaixo remetem ao enunciado oficial `trabalho_final.pdf`.

## AMBTC e entrada PGM

O AMBTC básico divide a imagem em blocos 4×4. Calcule a média de cada bloco e marque com 1 os pixels maiores ou iguais à média e com 0 os demais. Arredonde a média de cada grupo para o inteiro mais próximo. O grupo 1 dá o tom alto `a` e o grupo 0 dá o tom baixo `b`. Em um bloco uniforme, ambos os tons são iguais ao pixel original. Grave os dois tons em 8 bits cada e empacote o mapa em 16 bits com operações bit a bit. O decoder seleciona o tom indicado para cada pixel. A Figura 3 usa `a = 194` e `b = 25`. Cada bloco consome 32 bits, ou 2,0 bpp antes do cabeçalho (§2.1).

O formato PGM tem assinatura `P2` para amostras decimais em texto e `P5` para raster binário. O cabeçalho informa largura, altura e `maxval`. Trate os espaços e comentários iniciados por `#` na parte textual. Depois do separador que encerra o cabeçalho P5, bytes como `0x23` e `0x0A` podem ser pixels. Valide assinatura, dimensões, `maxval` entre 1 e 255, amostras de 0 a `maxval`, quantidade de pixels e falhas de E/S. Para P5 há um byte por pixel neste trabalho. O encoder deve recusar com mensagem clara imagens fora do padrão quadrado de lado 128, 256, 512 ou 1024. Use blocos inteiros de lado potência de dois a partir de 4 que caibam na imagem (§§2.3 e 4). [Especificação PGM do Netpbm](https://netpbm.sourceforge.net/doc/pgm.html)

A §4 descreve `maxval` como o maior elemento da matriz. O PGM o define como o limite permitido, e há arquivos oficiais com `maxval = 255` sem amostra 255. Quatro PGMs oficiais também têm um LF depois dos pixels esperados. Confirme com o professor o tratamento desse byte final e da redação de `maxval`. Os detalhes estão no [guia do Cauê](equipe/caue.md).

## Executáveis e avaliação

| Programa | Linha de comando do enunciado | Saída |
|---|---|---|
| `encoder` | `./encoder entrada.pgm saida.bin [parametros]` | Bitstream binário autossuficiente, com dimensões, tamanho de bloco, parâmetros usados e dados dos blocos. |
| `decoder` | `./decoder saida.bin reconstruida.pgm` | PGM reconstruído. O argumento de saída só indica onde gravar. O arquivo comprimido fornece todos os dados e parâmetros de reconstrução. |
| `avaliador` | `./avaliador entrada.pgm reconstruida.pgm saida.bin` | MSE, PSNR e bpp no terminal e uma linha de métricas em `resultados.csv`. |

- Compare imagens de mesmas dimensões. Calcule `MSE = soma((original − reconstruída)²) / (largura × altura)` e `PSNR = 10 × log10(255² / MSE)` em dB. Para imagens idênticas, o PSNR é infinito. Use pico 255 conforme a §2.2.
- Calcule `bpp = 8 × bytes_do_arquivo / (largura × altura)`. Conte o arquivo inteiro, incluindo cabeçalho, campos de controle e preenchimento final.
- Gere `resultados.csv` com o cabeçalho abaixo e uma linha por imagem. Use vírgula como separador, ponto decimal e campos sem vírgula interna. Descreva a configuração em `parametros` (§3.3).

```csv
imagem,largura,altura,bytes,bpp,mse,psnr,parametros
```

## Competição e reprodução

- Execute o fluxo sobre os 39 PGMs oficiais do Dropbox, distribuídos em `imagens_pgm.zip` (cópia local `imagens_pgm(1).zip`). Os cinco PGMs com ruído servem a testes adicionais. A conversão dos TIFFs é descrita no `README.txt` do conjunto. [USC SIPI, volume Miscellaneous](https://sipi.usc.edu/database/database.php?volume=misc)
- Categoria A aceita até **2,0 bpp por imagem** e categoria B até **1,0 bpp por imagem**. Verifique cada imagem pelo tamanho integral antes de arredondar para exibição. O AMBTC 4×4 de referência já ocupa 2,0 bpp só com os blocos, então um cabeçalho positivo ultrapassa o teto A.
- Entre submissões válidas, classifique pelo maior PSNR médio aritmético nas 39 imagens. O desempate usa menor bpp máximo e, em seguida, primeira atualização da linha. Na planilha do Classroom, use uma linha por equipe em cada categoria, com equipe, data/hora, commit, bpp máximo, PSNR médio com duas casas e uso de IA. O ranking fecha em 13/12/2026 às 23h59 (§§3.1–3.3).
- O encoder deve processar cada imagem oficial em até 60 segundos num computador do laboratório. Na apresentação, a equipe executará os programas sobre uma imagem surpresa. Use o mesmo decoder em todas as imagens, sem dados específicos de imagens embutidos no código. Tabelas genéricas são permitidas quando estão nos fontes e a equipe as explica. Use somente a biblioteca padrão C, sem bibliotecas de compressão e sem invocar programas externos pelos executáveis (§3.4).
- O commit da planilha deve conter o código e o `resultados.csv` que reproduz. Documente cada melhoria na mensagem do commit e na tabela de evolução do README. O professor pode recompilar e repetir a execução. Divergência de resultados pode desclassificar a submissão (§§3.3–3.4).
- Confirme com o professor como é pontuado o registro na planilha. Segundo o aviso de entrega mencionado no pedido, a planilha é opcional. A rubrica da §6 inclui o registro no item de melhorias e participação.

## Entrega, apresentação e IA

Disponibilize os fontes por link do GitHub, com instruções de compilação e execução no README, tabela de evolução de bpp e PSNR, `resultados.csv`, bitstreams e imagens reconstruídas. O PDF exige cabeçalhos de identificação nos fontes, organização em módulos, compilação separada e linkedição. Segundo o rascunho de entrega fornecido, um integrante envia o link e os demais enviam um TXT com o nome de quem submeteu. Confirme esse procedimento no aviso da atividade.

As notas são individuais e a equipe tem até quatro integrantes. Toda a equipe deve comparecer e cada integrante deve conseguir explicar qualquer trecho e todas as melhorias. Os fontes exibidos na apresentação devem ter apenas o comentário do cabeçalho de identificação previsto na §6. As apresentações estão previstas para 14/12/2026 às 07h40 e 18/12/2026 às 10h00, com ordem por sorteio. Código copiado, incluindo melhorias de outras equipes, recebe nota zero.

Na seção **Declaração de uso de IA** do README, informe ferramenta e versão quando disponível, finalidades, quais partes receberam auxílio, como a equipe revisou e validou as sugestões e exemplos dos principais prompts. A coluna “Uso de IA” da planilha deve refletir a versão publicada. Se a equipe dispensou IA por completo, inclua a declaração expressa de que não utilizou ferramentas de IA generativa. A equipe responde pelo código e uso identificado sem declaração recebe nota zero (§5).

Leia o [SKILL.md da equipe](equipe/SKILL.md) antes de abrir uma sessão com IA.