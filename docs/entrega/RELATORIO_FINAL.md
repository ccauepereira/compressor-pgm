# Relatório final da entrega — compressor PGM (AMBTC + VOLANTE)

Para: Ruan · Data: 14/12/2026

## Resumo

A versão da entrega foi verificada de novo e está correta: **37 imagens, PSNR médio 36,647659 dB, 1.163.264 bytes, máximo 1,000000 bpp, CSV idêntico ao oficial e 74/74 hashes iguais.** O tempo local mais alto foi de 10,8 s por imagem, bem abaixo dos 60 s, mas a medição oficial ainda precisa ser feita no laboratório.

## O que foi feito

1. **`make verificar`** rodou sem erro na cópia `compressor-pgm-main` (Ubuntu no WSL2, GCC 15.2.0, `-Wall -Wextra -Werror -pedantic -O2 -std=c11`, zero avisos):
   - 8 suítes C com 53.310 verificações e 0 falhas; 24 testes Python OK;
   - benchmark: 37/37 imagens dentro de 1 bpp, 1.163.264 bytes, máximo 1,000000 bpp, PSNR médio 36,647659 dB;
   - `[OK] CSV idêntico` e `[OK] Hashes SHA-256: 74/74 artefatos idênticos`.
2. **Diff do `resultados.csv`:** `diff` e `cmp` entre o CSV gerado e `resultados/categoria_b/resultados.csv` não mostraram nenhuma diferença.
3. **Tempo por imagem** (encoder + decoder, mesma configuração da entrega, notebook i5-1334U no WSL2): total de 82,8 s para as 37 imagens. As mais lentas são as 1024×1024: `7.2.01.pgm` 10,8 s, `5.3.02.pgm` 9,6 s e `5.3.01.pgm` 8,9 s. As outras ficaram abaixo de 3 s. Os bitstreams dessa rodada são idênticos aos do benchmark.
4. **README limpo** (`README.md` nesta pasta): reorganizado em 12 seções, sem as repetições de comandos e pendências. Mantém a tabela de evolução, os comandos `make`, todos os números e a declaração de IA. Corrigi "4 módulos Python" (são 5) e um erro de digitação. As pendências viraram uma tabela com a situação de cada uma.
5. **Notebook:** JSON válido, 31 células, links e figura OK. Corrigi 6 células (fórmulas no meio da frase, trechos de código desatualizados e links faltando). Detalhes em `REVISAO_NOTEBOOK.md`.
6. **Declaração de IA:** a seção agora segue os itens do enunciado (§5), nas subseções 11.1 a 11.7. Entrou o registro individual do Bruno (seção 11.6), no estilo do da Marcela: ele usou apenas o Claude (versão não registrada) e o registro cobre todas as tarefas dele no projeto (guia PGM, reconstrução/SSE/maxval, validação do VOLANTE, histogramas, auditoria da main com 6 patches e a conferência final), com limites e o que entrou ou não no código entregue. Ainda faltam os registros de Cauê e Ruan, o dono do uso do Gemini e a confirmação de dois prompts de exemplo. Detalhes em `DECLARACAO_IA_PENDENCIAS.md`.

## Hashes de referência

| Arquivo | SHA-256 |
| --- | --- |
| `resultados/categoria_b/resultados.csv` (oficial = gerado) | `bab5e9c4846884239903e793bedf3a60b196fbe6adfa14630ae99f985bbe06c8` |
| `resultados/categoria_b/artefatos.sha256` (manifesto dos 74 artefatos) | `69c187fc63e3fa26c823906e9dcb6284b65fc9662dbdc4ed0ab016485a72e72f` |

As pastas em `Task_14_12` são cópias sem `.git`, então não dá para informar o hash do commit daqui. Pelos documentos da Marcela, o último checkpoint validado da branch `entrega/main37-validacao` é `acb3c1bfa60224c51d90f5980574434edd540ab7`. As duas cópias (`compressor-pgm-main` e `compressor-pgm-entrega-main37-validacao`) têm conteúdo idêntico.

## O que ainda falta (depende de pessoas)

1. **Medir os 60 s por imagem no computador do laboratório**, principalmente as 1024×1024, e anotar o `gcc --version`.
2. **Trocar `[CONFERIR NA ENTREGA]`** nos cabeçalhos dos 33 fontes C/H pela versão real do GCC do laboratório (e ajustar `ferramentas/remover_comentarios.c`, que não tem o marcador).
3. **Professor:** confirmar a política de `maxval` não atingido e do LF final em P5.
4. **Notebook:** abrir no Jupyter e no GitHub e conferir fórmulas, tabelas e figura.
5. **Declaração de IA:** Cauê e Ruan preenchem os itens **[A EQUIPE PRECISA INFORMAR]** (registro individual, ferramentas, versões e prompts), e alguém confirma quem usou o Gemini. A parte do Bruno já está preenchida.
6. **Revisão final da equipe** e ensaio da defesa.
7. **Aplicar os arquivos desta pasta no repositório** (README e notebook), se a equipe aprovar. Nada foi enviado ao GitHub (sem push), e as branches `main` e `trabalho-final` não foram mexidas.

## Arquivos nesta pasta

- `RELATORIO_FINAL.md`: este relatório.
- `README.md`: README limpo, para substituir o da raiz do repositório.
- `notebook_estudos_corrigido.ipynb`: notebook com as correções simples.
- `REVISAO_NOTEBOOK.md`: problemas encontrados no notebook.
- `DECLARACAO_IA_PENDENCIAS.md`: o que falta na declaração de IA.
- `evidencias/make_verificar.log`: saída completa do `make verificar`.
- `evidencias/resultados_gerado.csv`: CSV gerado nesta rodada.
- `evidencias/tempo_por_imagem.csv`: tempo de encoder e decoder por imagem.
