CC = gcc
CFLAGS = -Wall -Wextra -pedantic -O2 -std=c11
LDFLAGS = -lm
EXE := $(if $(filter Windows_NT,$(OS)),.exe,)
.DEFAULT_GOAL := all

# Trabalho Final: compressor de imagens PGM com AMBTC e VOLANTE (Categoria B, <= 1 bpp).
BUILD_DIR = build
INC_DIR = include

PROGRAMAS = encoder$(EXE) decoder$(EXE) avaliador$(EXE)

# Configuracao escolhida para entrega (mapa compacto com residuo opcional no VOLANTE).
ENCODER_FLAGS ?= --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos
BENCH_PARAM ?= ambtc_mapa_D

# Objetos compartilhados pelo encoder, decoder e pelas suites de teste.
OBJETOS_BASE = $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o $(BUILD_DIR)/ambtc.o
OBJETOS_VOLANTE = $(BUILD_DIR)/interpolacao_mapa.o $(BUILD_DIR)/formato_volante.o \
	$(BUILD_DIR)/volante.o $(BUILD_DIR)/passarinho.o $(BUILD_DIR)/misto.o $(BUILD_DIR)/predicao.o $(BUILD_DIR)/residual.o
OBJETOS_TESTES = $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm \
	$(BUILD_DIR)/test_ambtc $(BUILD_DIR)/test_volante \
	$(BUILD_DIR)/test_volante_lambda $(BUILD_DIR)/test_metricas \
	$(BUILD_DIR)/test_maxval $(BUILD_DIR)/test_passarinho
OBJETOS_COMPILADOS = $(OBJETOS_BASE) $(OBJETOS_VOLANTE) \
	$(BUILD_DIR)/metricas.o $(BUILD_DIR)/encoder.o $(BUILD_DIR)/decoder.o \
	$(BUILD_DIR)/avaliador.o $(patsubst %,%.o,$(OBJETOS_TESTES))

# Padroes de demonstracao e avaliacao em lote.
DEMO_IMG ?= $(if $(wildcard dados/oficiais/house.pgm),dados/oficiais/house.pgm,$(firstword $(wildcard dados/oficiais/*.pgm dados/exemplos/*.pgm)))
BENCH_DIR ?= dados/oficiais
IMAGENS_VALIDACAO = $(wildcard dados/oficiais/*.pgm) $(wildcard dados/exemplos/*.pgm)

.PHONY: all run test check demo demo-v4 benchmark benchmark-v4 apresentacao clean help \
	check-bitstream check-pgm check-ambtc check-volante \
	check-volante-lambda check-metricas check-maxval check-passarinho validar-imagens

# ---------------------------------------------------------------------------
# Alvos principais
# ---------------------------------------------------------------------------

all: $(PROGRAMAS)

help:
	@echo "Comandos principais:"
	@echo "  make            - compila encoder, decoder e avaliador (com -O2)"
	@echo "  make run        - demonstra a configuracao escolhida em uma imagem (nova pasta em build/)"
	@echo "  make test       - executa todas as suites de teste em C e Python"
	@echo "  make benchmark  - avalia as imagens de BENCH_DIR com a configuracao escolhida em build/benchmark/"
	@echo "  make clean      - remove executaveis, objetos e temporarios em build/ (preserva dados/ e resultados/)"
	@echo "  make help       - exibe esta ajuda"
	@echo ""
	@echo "Comandos auxiliares:"
	@echo "  make check           - compila e executa apenas as 8 suites de teste em C"
	@echo "  make demo            - alias de demonstracao da configuracao escolhida em build/demo/"
	@echo "  make apresentacao    - gera copia sem comentarios no corpo em build/apresentacao/"
	@echo "  make benchmark-v4    - avalia a referencia historica sem flags adicionais em build/benchmark-v4/"
	@echo "  make demo-v4         - demonstra a referencia historica sem flags adicionais em build/demo-v4/"
	@echo "  make validar-imagens - valida leitura PGM e preservacao de maxval nas imagens em dados/"

# ---------------------------------------------------------------------------
# Compilacao separada dos modulos organizados por responsabilidade
# ---------------------------------------------------------------------------

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/pgm.o: src/imagem/pgm.c include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/ambtc.o: src/ambtc/ambtc.c include/ambtc/ambtc.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/bitstream.o: src/formato/bitstream.c include/formato/bitstream.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/interpolacao_mapa.o: src/volante/interpolacao_mapa.c include/volante/interpolacao_mapa.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/formato_volante.o: src/volante/formato_volante.c include/volante/predicao.h include/volante/formato_volante.h include/volante/misto.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/volante.o: src/volante/volante.c include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/passarinho.o: src/volante/passarinho.c include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/misto.o: src/volante/misto.c include/volante/residual.h include/volante/predicao.h include/volante/misto.h include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/predicao.o: src/volante/predicao.c include/volante/predicao.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/residual.o: src/volante/residual.c include/volante/residual.h include/volante/predicao.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/metricas.o: src/avaliacao/metricas.c include/avaliacao/metricas.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/encoder.o: apps/encoder.c include/volante/predicao.h include/volante/volante.h include/volante/misto.h include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/decoder.o: apps/decoder.c include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/avaliador.o: apps/avaliador.c include/avaliacao/metricas.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_%.o: tests/test_%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_bitstream.o: include/formato/bitstream.h
$(BUILD_DIR)/test_pgm.o: include/imagem/pgm.h
$(BUILD_DIR)/test_ambtc.o: include/ambtc/ambtc.h
$(BUILD_DIR)/test_volante.o: include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h
$(BUILD_DIR)/test_volante_lambda.o: include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h
$(BUILD_DIR)/test_metricas.o: include/avaliacao/metricas.h include/imagem/pgm.h
$(BUILD_DIR)/test_maxval.o: include/avaliacao/metricas.h include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/imagem/pgm.h
$(BUILD_DIR)/test_passarinho.o: include/volante/volante.h include/volante/passarinho.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h

# Linkedicao dos tres executaveis principais.
encoder$(EXE): $(BUILD_DIR)/encoder.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

decoder$(EXE): $(BUILD_DIR)/decoder.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

avaliador$(EXE): $(BUILD_DIR)/avaliador.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/remover_comentarios$(EXE): ferramentas/remover_comentarios.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

ifneq ($(EXE),)
.PHONY: encoder decoder avaliador
encoder: encoder$(EXE)
decoder: decoder$(EXE)
avaliador: avaliador$(EXE)
endif

# ---------------------------------------------------------------------------
# Suites de verificacao em C e Python
# ---------------------------------------------------------------------------

$(BUILD_DIR)/test_bitstream: $(BUILD_DIR)/test_bitstream.o $(BUILD_DIR)/bitstream.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_pgm: $(BUILD_DIR)/test_pgm.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_ambtc: $(BUILD_DIR)/test_ambtc.o $(BUILD_DIR)/ambtc.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_volante: $(BUILD_DIR)/test_volante.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_volante_lambda: $(BUILD_DIR)/test_volante_lambda.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_metricas: $(BUILD_DIR)/test_metricas.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_maxval: $(BUILD_DIR)/test_maxval.o $(BUILD_DIR)/metricas.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_passarinho: $(BUILD_DIR)/test_passarinho.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

check-passarinho: $(BUILD_DIR)/test_passarinho
	./$<

check-bitstream: $(BUILD_DIR)/test_bitstream
	./$<

check-pgm: $(BUILD_DIR)/test_pgm
	./$<

check-ambtc: $(BUILD_DIR)/test_ambtc
	./$<

check-volante: $(PROGRAMAS) $(BUILD_DIR)/test_volante
	./$(BUILD_DIR)/test_volante

check-volante-lambda: $(PROGRAMAS) $(BUILD_DIR)/test_volante_lambda
	./$(BUILD_DIR)/test_volante_lambda

check-metricas: $(PROGRAMAS) $(BUILD_DIR)/test_metricas
	./$(BUILD_DIR)/test_metricas

check-maxval: $(BUILD_DIR)/test_maxval
	./$<

check: check-bitstream check-pgm check-ambtc check-volante check-volante-lambda \
	check-metricas check-maxval check-passarinho

test: check
	python3 -m unittest discover -s tests -v

# ---------------------------------------------------------------------------
# Demonstracao e avaliacao em lote (configuracao escolhida, <= 1 bpp)
# ---------------------------------------------------------------------------

run: $(PROGRAMAS)
	@if [ -z "$(DEMO_IMG)" ] || [ ! -f "$(DEMO_IMG)" ]; then \
		echo "Nenhuma imagem PGM encontrada. Coloque imagens em dados/oficiais/ ou informe DEMO_IMG=caminho/imagem.pgm."; \
		exit 1; \
	fi; \
	pasta=$$(mktemp -d "$(BUILD_DIR)/execucao.XXXXXX") || exit 1; \
	echo "Demonstracao (configuracao escolhida) com: $(DEMO_IMG)"; \
	./encoder$(EXE) "$(DEMO_IMG)" "$$pasta/imagem.bin" $(ENCODER_FLAGS) --estatisticas && \
	./decoder$(EXE) "$$pasta/imagem.bin" "$$pasta/reconstruida.pgm" && \
	./avaliador$(EXE) "$(DEMO_IMG)" "$$pasta/reconstruida.pgm" "$$pasta/imagem.bin" \
		--parametros "$(BENCH_PARAM)" --csv "$$pasta/resultados.csv" && \
	echo "Arquivos produzidos em $$pasta:" && \
	echo "  - $$pasta/imagem.bin" && \
	echo "  - $$pasta/reconstruida.pgm" && \
	echo "  - $$pasta/resultados.csv"

demo: $(PROGRAMAS)
	@if [ -z "$(DEMO_IMG)" ] || [ ! -f "$(DEMO_IMG)" ]; then \
		echo "Nenhuma imagem PGM encontrada para demonstracao."; \
		echo "Coloque as imagens oficiais em dados/oficiais/ ou informe DEMO_IMG=caminho/imagem.pgm."; \
		exit 1; \
	fi
	@rm -rf $(BUILD_DIR)/demo
	@mkdir -p $(BUILD_DIR)/demo
	@echo "Demonstracao (configuracao escolhida) com: $(DEMO_IMG)"
	./encoder$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo/comprimida.bin" $(ENCODER_FLAGS) --estatisticas
	./decoder$(EXE) "$(BUILD_DIR)/demo/comprimida.bin" "$(BUILD_DIR)/demo/reconstruida.pgm"
	./avaliador$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo/reconstruida.pgm" "$(BUILD_DIR)/demo/comprimida.bin" \
		--parametros "$(BENCH_PARAM)" --csv "$(BUILD_DIR)/demo/resultados.csv"
	@echo "Saidas salvas em $(BUILD_DIR)/demo/"

benchmark: $(PROGRAMAS)
	@set -e; \
	encontradas=0; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		encontradas=$$((encontradas + 1)); \
	done; \
	if [ "$$encontradas" -eq 0 ]; then \
		echo "Nenhuma imagem PGM encontrada em $(BENCH_DIR)/."; \
		echo "Coloque as 39 imagens oficiais em dados/oficiais/ ou informe BENCH_DIR=caminho/das/imagens."; \
		exit 1; \
	fi; \
	rm -rf $(BUILD_DIR)/benchmark; \
	mkdir -p $(BUILD_DIR)/benchmark/bitstreams $(BUILD_DIR)/benchmark/reconstruidas; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		base=$$(basename "$$img" .pgm); \
		./encoder$(EXE) "$$img" "$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" $(ENCODER_FLAGS); \
		./decoder$(EXE) "$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" "$(BUILD_DIR)/benchmark/reconstruidas/$$base.pgm"; \
		./avaliador$(EXE) "$$img" "$(BUILD_DIR)/benchmark/reconstruidas/$$base.pgm" \
			"$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" \
			--parametros "$(BENCH_PARAM)" --csv "$(BUILD_DIR)/benchmark/resultados.csv" >/dev/null; \
	done; \
	LC_ALL=C awk -F, 'NR > 1 { \
		n++; \
		bytes_totais += $$4 + 0; \
		if ($$5 + 0 > max_bpp) max_bpp = $$5 + 0; \
		if ($$4 * 8 <= $$2 * $$3) ok_b++; \
		if ($$7 == "inf") { infs++; } else { soma_psnr += $$7 + 0; finitos++; } \
	} END { \
		printf "Avaliadas: %d imagens (%s)\n", n, "$(BENCH_DIR)"; \
		printf "Dentro do limite de 1.0 bpp: %d/%d | bytes totais: %d | bpp maximo: %.6f\n", ok_b, n, bytes_totais, max_bpp; \
		if (infs > 0) \
			printf "PSNR medio: inf (%d sem erro; media auxiliar das %d finitas: %.6f dB)\n", infs, finitos, (finitos > 0 ? soma_psnr / finitos : 0); \
		else \
			printf "PSNR medio: %.6f dB\n", (n > 0 ? soma_psnr / n : 0); \
		printf "CSV completo: %s\n", "$(BUILD_DIR)/benchmark/resultados.csv"; \
	}' "$(BUILD_DIR)/benchmark/resultados.csv"

# ---------------------------------------------------------------------------
# Referencia historica anterior (encoder sem flags adicionais)
# ---------------------------------------------------------------------------

demo-v4: $(PROGRAMAS)
	@if [ -z "$(DEMO_IMG)" ] || [ ! -f "$(DEMO_IMG)" ]; then \
		echo "Nenhuma imagem PGM encontrada para demonstracao."; exit 1; \
	fi
	@rm -rf $(BUILD_DIR)/demo-v4
	@mkdir -p $(BUILD_DIR)/demo-v4
	@echo "Demonstracao da referencia historica (sem flags adicionais) com: $(DEMO_IMG)"
	./encoder$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo-v4/comprimida.bin"
	./decoder$(EXE) "$(BUILD_DIR)/demo-v4/comprimida.bin" "$(BUILD_DIR)/demo-v4/reconstruida.pgm"
	./avaliador$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo-v4/reconstruida.pgm" "$(BUILD_DIR)/demo-v4/comprimida.bin" \
		--parametros "volante" --csv "$(BUILD_DIR)/demo-v4/resultados.csv"
	@echo "Saidas salvas em $(BUILD_DIR)/demo-v4/"

benchmark-v4: $(PROGRAMAS)
	@set -e; \
	encontradas=0; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		encontradas=$$((encontradas + 1)); \
	done; \
	if [ "$$encontradas" -eq 0 ]; then \
		echo "Nenhuma imagem PGM encontrada em $(BENCH_DIR)/."; exit 1; \
	fi; \
	rm -rf $(BUILD_DIR)/benchmark-v4; \
	mkdir -p $(BUILD_DIR)/benchmark-v4/bitstreams $(BUILD_DIR)/benchmark-v4/reconstruidas; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		base=$$(basename "$$img" .pgm); \
		./encoder$(EXE) "$$img" "$(BUILD_DIR)/benchmark-v4/bitstreams/$$base.bin"; \
		./decoder$(EXE) "$(BUILD_DIR)/benchmark-v4/bitstreams/$$base.bin" "$(BUILD_DIR)/benchmark-v4/reconstruidas/$$base.pgm"; \
		./avaliador$(EXE) "$$img" "$(BUILD_DIR)/benchmark-v4/reconstruidas/$$base.pgm" \
			"$(BUILD_DIR)/benchmark-v4/bitstreams/$$base.bin" \
			--parametros "volante" --csv "$(BUILD_DIR)/benchmark-v4/resultados.csv" >/dev/null; \
	done; \
	LC_ALL=C awk -F, 'NR > 1 { \
		n++; \
		bytes_totais += $$4 + 0; \
		if ($$5 + 0 > max_bpp) max_bpp = $$5 + 0; \
		if ($$4 * 8 <= $$2 * $$3) ok_b++; \
		if ($$7 == "inf") { infs++; } else { soma_psnr += $$7 + 0; finitos++; } \
	} END { \
		printf "Referencia historica avaliada: %d imagens (%s)\n", n, "$(BENCH_DIR)"; \
		printf "Dentro do limite de 1.0 bpp: %d/%d | bytes totais: %d | bpp maximo: %.6f\n", ok_b, n, bytes_totais, max_bpp; \
		if (infs > 0) \
			printf "PSNR medio: inf (%d sem erro; media auxiliar das %d finitas: %.6f dB)\n", infs, finitos, (finitos > 0 ? soma_psnr / finitos : 0); \
		else \
			printf "PSNR medio: %.6f dB\n", (n > 0 ? soma_psnr / n : 0); \
		printf "CSV completo: %s\n", "$(BUILD_DIR)/benchmark-v4/resultados.csv"; \
	}' "$(BUILD_DIR)/benchmark-v4/resultados.csv"

# ---------------------------------------------------------------------------
# Copia limpa para apresentacao (sem comentarios no corpo, cabecalho preservado)
# ---------------------------------------------------------------------------

apresentacao: $(BUILD_DIR)/remover_comentarios$(EXE)
	@set -e; \
	rm -rf $(BUILD_DIR)/apresentacao; \
	mkdir -p $(BUILD_DIR)/apresentacao/apps $(BUILD_DIR)/apresentacao/ferramentas $(BUILD_DIR)/apresentacao/tests; \
	cp Makefile $(BUILD_DIR)/apresentacao/Makefile; \
	cp -r tests/. $(BUILD_DIR)/apresentacao/tests/; \
	./$(BUILD_DIR)/remover_comentarios$(EXE) ferramentas/remover_comentarios.c $(BUILD_DIR)/apresentacao/ferramentas/remover_comentarios.c; \
	for f in apps/*.c include/*/*.h src/*/*.c; do \
		[ -f "$$f" ] || continue; \
		mkdir -p "$(BUILD_DIR)/apresentacao/$$(dirname "$$f")"; \
		./$(BUILD_DIR)/remover_comentarios$(EXE) "$$f" "$(BUILD_DIR)/apresentacao/$$f"; \
	done; \
	echo "Copia de apresentacao gerada em $(BUILD_DIR)/apresentacao/"

validar-imagens: $(BUILD_DIR)/test_pgm $(BUILD_DIR)/test_maxval
	@if [ -z "$(strip $(IMAGENS_VALIDACAO))" ]; then \
		echo "Nenhuma imagem PGM encontrada em dados/oficiais/ ou dados/exemplos/."; \
		echo "Coloque as imagens localmente antes de executar 'make validar-imagens'."; \
		exit 1; \
	fi
	./$(BUILD_DIR)/test_pgm $(IMAGENS_VALIDACAO)
	./$(BUILD_DIR)/test_maxval $(IMAGENS_VALIDACAO)

# Remove apenas executaveis e temporarios em build/ (preserva dados/, resultados/ e saidas/).
clean:
	rm -rf $(BUILD_DIR)/demo $(BUILD_DIR)/demo-v4 $(BUILD_DIR)/benchmark $(BUILD_DIR)/benchmark-v4 \
		$(BUILD_DIR)/apresentacao $(BUILD_DIR)/execucao.*
	rm -f encoder decoder avaliador $(PROGRAMAS) $(OBJETOS_COMPILADOS) $(OBJETOS_TESTES) \
		$(addsuffix .exe,$(OBJETOS_TESTES)) $(BUILD_DIR)/remover_comentarios$(EXE) \
		$(BUILD_DIR)/maxval_tmp_* $(BUILD_DIR)/tmp_bitstream_io.bin \
		$(BUILD_DIR)/pgm_fixture.tmp $(BUILD_DIR)/pgm_saida.tmp \
		"$(BUILD_DIR)/pgm professor entrada.pgm" "$(BUILD_DIR)/pgm professor saida.pgm" \
		$(BUILD_DIR)/volante_test_* $(BUILD_DIR)/met_test_*
