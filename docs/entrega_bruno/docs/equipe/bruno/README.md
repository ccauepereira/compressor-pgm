# Entrega do Bruno — organização, auditoria e preparação da main

Tudo aqui se refere ao **`sensor-data-main`** (repositório de entrega). Este material fica guardado na `trabalho-final`; o Cauê aplica na main o que for aprovado.

| Arquivo | Conteúdo |
|---|---|
| [01_rodar_do_zero.md](01_rodar_do_zero.md) | Prioridade 1: cada comando com o esperado, o que aconteceu, se deu certo e o que confunde |
| [02_checklist_pdf.md](02_checklist_pdf.md) | Prioridade 2: checklist do PDF (Atende / Não atende / Precisa verificar) com evidência e o patch que resolve |
| [03_refatoracoes.md](03_refatoracoes.md) | Prioridade 3: os 6 patches e os testes antes/depois (CSV idêntico, 78/78 hashes) |
| [04_organizacao_main.md](04_organizacao_main.md) | Prioridade 4: SOBE / SOBE COM AJUSTES / FICA NA TRABALHO-FINAL |
| [05_decisoes_rochelle.md](05_decisoes_rochelle.md) | O que depende de decisão antes de integrar |
| `patches_para_main/` | Prioridades 3 e 5: 6 patches (`git am`), um por tema |
| `arquivos_prontos_main/` | Os mesmos 27 arquivos já com os patches aplicados (README e Makefile propostos, ferramenta e fontes), para quem preferir copiar |

## Como aplicar na main (para o Cauê)

Num clone limpo, numa branch nova a partir da `main`:

```sh
git switch -c bruno/preparacao-main main
git am docs/equipe/bruno/patches_para_main/000*.patch   # ou só os aprovados
make check
make reproduzir        # precisa terminar com "Reproducao OK ... 78/78"
make sem-comentarios   # mesma conferência sobre a cópia sem comentários
```

Para aplicar só alguns, por exemplo sem o 0002: `git am docs/equipe/bruno/patches_para_main/000{1,3,4,5,6}*.patch`.
Se um patch não aplicar porque a main mudou: `git am --abort` e copie o arquivo correspondente de `arquivos_prontos_main/`.
