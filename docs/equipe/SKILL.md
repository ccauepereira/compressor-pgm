# Guia da Equipe para Desenvolvimento com IA

Este guia orienta o uso responsável e produtivo de ferramentas de IA no desenvolvimento do compressor AMBTC para imagens PGM em C.

> **Nota sobre guias específicos:** os guias individuais de **PGM**, **encoder**, **decoder** e **avaliador** serão escritos após a equipe distribuir formalmente as funções e fechar o contrato binário inicial em [`docs/arquitetura.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md).

---

## 1. Regras de trabalho com IA

1. **Leia o enunciado e o código antes de editar**
   - Sempre confira os requisitos do PDF do enunciado, [`docs/arquitetura.md`](https://github.com/ccauepereira/sensor-data/blob/trabalho-final/docs/arquitetura.md) e os headers existentes em `include/` antes de pedir qualquer código.
   - Nunca peça para a IA inventar formatos, flags de CLI ou regras de cálculo sem conferir se já foram combinados pela equipe.

2. **Peça uma mudança de cada vez**
   - Quebre a tarefa em unidades pequenas (ex.: *"implementar apenas o parser de cabeçalho PGM P5"* ou *"escrever testes de padding no bitstream"*).
   - Evite pedir múltiplos módulos ou refatorações amplas no mesmo prompt; diffs curtos são mais fáceis de revisar e depurar.

3. **Confira sempre com um exemplo pequeno**
   - Antes de testar em imagens grandes, valide a lógica com uma entrada mínima e calculável na mão (ex.: matriz PGM `4x4` constante, `4x4` com dois níveis conhecidos ou `5x5` para testar borda).
   - Em C, compile sempre com `-Wall -Wextra -pedantic -std=c11` (e sanitizers como `-fsanitize=address,undefined` quando disponível) para pegar estouros de buffer, ponteiros nulos e vazamentos cedo.

4. **Registre como a sugestão foi testada**
   - Ao abrir PR ou commitar código produzido com auxílio de IA, registre brevemente:
     - o que foi alterado e revisado por você;
     - qual comando de compilação/teste foi executado;
     - qual entrada pequena/caso de teste comprovou o comportamento;
     - qualquer ajuste manual feito após a resposta da IA.

---

## 2. Prompt inicial reutilizável

Copie e adapte o bloco abaixo sempre que iniciar uma nova sessão com IA neste repositório:

```text
Você está trabalhando no repositório do trabalho final de compressão de imagens PGM com AMBTC em C (C11), na branch `trabalho-final`.

Antes de propor ou editar qualquer arquivo:
1. Leia `README.md`, `docs/arquitetura.md` e os headers/fontes relacionados à minha tarefa.
2. Confira o contrato técnico combinado pela equipe (especialmente o formato binário entre encoder e decoder, quando aplicável).
3. Não altere arquivos em `legacy/` nem crie dependências fora da biblioteca padrão C (exceto `-lm` quando necessário).

Regras para sua resposta e código:
- Faça apenas UMA mudança pequena e bem delimitada por vez.
- Preserve comentários existentes e mantenha compilação limpa com `gcc -Wall -Wextra -pedantic -std=c11`.
- Valide entradas inválidas, erros de E/S, alocação de memória e limites de buffer explicitamente.
- Após implementar, teste com um exemplo pequeno e determinístico e me informe exatamente quais comandos e casos de teste você executou e o que passou.

Minha tarefa atual é:
[DESCREVA AQUI O MÓDULO/FUNÇÃO ESPECÍFICA, EX.: "implementar a leitura de cabeçalho PGM P2/P5 em src/pgm.c e um teste pequeno em tests/"]
```
