# Relatório final da entrega — compressor PGM (AMBTC + VOLANTE)

Para: Ruan · Data: 14/12/2026

## Escopo desta evidência

Este relatório registra uma validação histórica feita no checkout `compressor-pgm`, no commit `5b51517`, conforme os caminhos e branches descritos abaixo. O repositório aberto agora é `sensor-data`, integrado localmente com `origin/main` em `3f88782`; os números a seguir não são uma nova execução nem uma validação independente desse HEAD. Antes de usar este relatório como evidência final do checkout atual, rode `make verificar` nele e atualize os hashes e o log.

## Resumo

No checkout histórico descrito neste relatório, a versão da entrega foi verificada: **37 imagens, PSNR médio 36,647659 dB, 1.163.264 bytes, máximo 1,000000 bpp, CSV idêntico ao oficial e 74/74 hashes iguais.** O tempo local mais alto foi de 10,8 s por imagem. A medição no computador do laboratório continua pendente.

## Estado da main no checkout validado (registro histórico)

- A `main` avançou por fast-forward até `d760878` (mesmo commit da branch `entrega/main37-validacao`, da Marcela), sem merge e sem force push.
- Depois disso, Bruno subiu só documentação: o `README.md` reorganizado, o notebook corrigido e os arquivos desta pasta.
- A última verificação completa foi feita no commit `5b51517`. O código, o `Makefile`, os scripts, os testes e `resultados/` são idênticos aos do checkpoint `acb3c1b` validado pela Marcela.
- Para conferir o commit atual: `git log -1 --oneline`. Commits só de documentação não mudam o CSV nem os hashes.
- A `trabalho-final` não foi alterada; o último commit dela é de 13/12.

## O que foi feito

1. **`make verificar`** sem erro em Ubuntu no WSL2, GCC 15.2.0, `-Wall -Wextra -Werror -pedantic -O2 -std=c11`, zero avisos. Rodou primeiro na cópia local e de novo num clone da `main` no commit `5b51517`:
   - 8 suítes C com 53.310 verificações e 0 falhas; 24 testes Python OK;
   - benchmark: 37/37 imagens dentro de 1 bpp, 1.163.264 bytes, máximo 1,000000 bpp, PSNR médio 36,647659 dB;
   - `[OK] CSV idêntico` e `[OK] Hashes SHA-256: 74/74 artefatos idênticos`.
2. **Diff do `resultados.csv`:** `diff` e `cmp` entre o CSV gerado e `resultados/categoria_b/resultados.csv` não mostraram nenhuma diferença. O cabeçalho é `imagem,largura,altura,bytes,bpp,mse,psnr,parametros`, há 37 linhas, nenhum `inf`, e nenhum infinito é convertido.
3. **Tempo por imagem** (encoder + decoder, mesma configuração da entrega, notebook i5-1334U no WSL2): total de 82,8 s para as 37 imagens. As mais lentas são as 1024×1024: `7.2.01.pgm` 10,8 s, `5.3.02.pgm` 9,6 s e `5.3.01.pgm` 8,9 s. As outras ficaram abaixo de 3 s.
4. **README limpo** (`README.md`, na raiz do repositório): reorganizado em 12 seções, sem repetição de comandos e pendências. Mantém a tabela de evolução, os comandos `make`, todos os números e a declaração de IA.
5. **Notebook** (`docs/estudo/notebook_estudos.ipynb`): JSON válido, 31 células, links e figura OK. Seis células corrigidas (fórmulas no meio da frase, trechos de código desatualizados e links faltando). Detalhes em `docs/entrega/REVISAO_NOTEBOOK.md`.
6. **Declaração de IA** (README, seção 11): segue os itens do enunciado (§5) e traz os registros individuais de Marcela e de Bruno, além dos registros individuais de Cauê e de Ruan, montados a partir do histórico do repositório. O Bruno usou apenas o Claude, com versão não registrada. Detalhes em `docs/entrega/DECLARACAO_IA_PENDENCIAS.md`.
7. **Cópia para apresentação:** os 25 fontes de `apps/`, `include/` e `src/` já estão sem comentários no corpo, e os cabeçalhos estão preservados. `make apresentacao` gera a cópia, que compila e passa nos testes.

## Hashes de referência

| Item | Valor |
| --- | --- |
| Commit verificado da `main` | `5b51517e450bd0ffd1bbde9e23f1def7bf6e6238` |
| Último checkpoint de código (Marcela) | `acb3c1bfa60224c51d90f5980574434edd540ab7` |
| SHA-256 de `resultados/categoria_b/resultados.csv` (oficial = gerado) | `bab5e9c4846884239903e793bedf3a60b196fbe6adfa14630ae99f985bbe06c8` |
| SHA-256 de `resultados/categoria_b/artefatos.sha256` (37 `.bin` + 37 `.pgm`) | `69c187fc63e3fa26c823906e9dcb6284b65fc9662dbdc4ed0ab016485a72e72f` |

## O que ainda falta (depende de pessoas)

1. **Medir os 60 s por imagem no computador do laboratório**, principalmente as 1024×1024, e anotar o `gcc --version`.
2. **Trocar `[CONFERIR NA ENTREGA]`** nos cabeçalhos dos 33 fontes C/H pela versão real do GCC do laboratório (e ajustar `ferramentas/remover_comentarios.c`, que não tem o marcador). Isso muda só comentários de cabeçalho; depois, rodar `make verificar` de novo.
3. **Professor:** confirmar a política de `maxval` não atingido e do LF final em P5.
4. **Notebook no Jupyter:** a visualização no Jupyter ainda não foi registrada.
5. **Declaração de IA:** Cauê e Ruan já informaram que usaram IA para pensar nos algoritmos, com "agy", Claude e Codex (registrado no README). Faltam, marcados como **[CONFIRMAR COM CAUÊ E RUAN]**: o nome completo de "agy", quem usou cada ferramenta, as versões, os prompts e os arquivos.
6. **Bitstreams e reconstruções:** o commit `origin/main` integrado neste checkout versiona 37 `.bin` e 37 `.pgm` em `saidas/`. As reconstruções locais que estavam marcadas como removidas foram restauradas da versão do commit. O `make verificar` também gera uma cópia em `build/benchmark/` e confere seus 74 artefatos pelo manifesto.
7. **Revisão final da equipe** e ensaio da defesa.

## Onde está cada arquivo no repositório

- `README.md` (raiz): README limpo, com a declaração de IA.
- `docs/estudo/notebook_estudos.ipynb`: notebook com as correções simples.
- `docs/entrega/RELATORIO_FINAL.md`: este relatório.
- `docs/entrega/REVISAO_NOTEBOOK.md`: problemas encontrados no notebook.
- `docs/entrega/DECLARACAO_IA_PENDENCIAS.md`: o que falta na declaração de IA.
- `docs/entrega/CONTINUIDADE.md` e `docs/entrega/RELATORIO_VALIDACAO.md`: registro e validação da Marcela.
- `docs/entrega/evidencias/make_verificar.log`: saída completa do `make verificar`.
- `docs/entrega/evidencias/resultados_gerado.csv`: CSV gerado na verificação.
- `docs/entrega/evidencias/tempo_por_imagem.csv`: tempo de encoder e decoder por imagem.
