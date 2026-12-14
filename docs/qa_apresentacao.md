# QA de apresentação

A rodada foi executada a partir de 5966efb na branch trabalho-final. O remoto consultado diretamente respondeu com 135f965 para trabalho-final. Os relatórios e arquivos locais não rastreados foram preservados.

O notebook recebeu identificadores únicos, correções de comandos e identificação de seções históricas. A validação com nbformat passou e o nbconvert gerou HTML. A tentativa de captura visual com Firefox não gerou imagem, portanto a renderização visual de fórmulas, tabelas e diagramas no Jupyter e no GitHub permanece pendente.

A ferramenta de Bruno foi testada com comentários de linha e bloco, literais, barras invertidas, caracteres, macros com continuação, cabeçalho e código sem comentários. Foi corrigido o caso de comentário de linha seguido de barra invertida e quebra de linha, que deixava ativo o texto da linha seguinte. Um teste adicional mostrou uma limitação ainda aberta: se a barra e o asterisco que iniciam um comentário forem separados por barra invertida e quebra de linha, o compilador interpreta o comentário, mas a ferramenta preserva esse comentário no corpo da cópia. A ferramenta portanto não garante a remoção para todas as formas aceitas de C e precisa ser corrigida e auditada antes de ser adotada como processo geral.

A cópia gerada na rodada foi compilada e passou nas oito suítes C e 20 testes Python. Os bitstreams e imagens reconstruídas das sete imagens prioritárias coincidiram com os da cópia normal. Esse resultado cobre os fontes presentes e os sete vetores medidos.

Os artefatos do lote serial estão em /tmp/sensor-qa-apresentacao.FBYSBt/artefatos/, incluindo 39 arquivos binários e 39 PGMs em D/, resultados.csv, comparacao.csv, resumo.json e manifestos. As entradas extraídas de 212a19b conferiram com o manifesto antes e depois. A configuração AC/0 no código 5966efb obteve 36,647658779 dB na média auxiliar das mesmas 37 imagens finitas, 39 arquivos dentro de 1 bpp e 1.188.226 bytes. gray21 e ruler tiveram SSE zero e PSNR inf. A média oficial exige confirmação do professor.

As medições foram realizadas com GCC 13.3.0, -O2 e avisos estritos, em Intel Core i5-1035G1. O maior tempo de parede observado de encoder foi 11,315 s em 5.3.02.pgm, uma execução serial por imagem. A medição no computador do laboratório continua pendente.

O teste completo de make check passou e 22 testes Python passaram após a correção da ferramenta. O CSV e os hashes das 39 saídas coincidiram com os artefatos medidos anteriormente. A primeira execução dos testes de regressão acusou o aviso -Wcomment no vetor proposital, que foi mantido e compilado com -Wno-comment para exercitar a continuação de linha. O PDF original não foi localizado.

O .gitignore ignora arquivos *.bin e dados/oficiais, enquanto PGMs e resultados.csv fora dessas pastas permanecem visíveis, sujeitos às demais regras. Não foi alterado. A localização definitiva dos arquivos e a lista completa de ferramentas de IA, versões e revisão humana exigem decisão da equipe.
