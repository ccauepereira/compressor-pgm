CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
EXE := $(if $(filter Windows_NT,$(OS)),.exe,)
PYTHON ?= python3
.DEFAULT_GOAL := all

# Trabalho Final: compressor de imagens PGM com AMBTC e VOLANTE.
BUILD_DIR = build
INC_DIR = include

PROGRAMAS = encoder$(EXE) decoder$(EXE) avaliador$(EXE)

# Objetos compartilhados pelo encoder, decoder e pelas suítes de teste.
OBJETOS_BASE = $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o $(BUILD_DIR)/ambtc.o
OBJETOS_FORMATOS = $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/formato_a1.o \
	$(BUILD_DIR)/formato_v0.o $(BUILD_DIR)/formato_v1.o \
	$(BUILD_DIR)/interpolacao_mapa.o $(BUILD_DIR)/volente_btv.o
OBJETOS_TESTES = $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm \
	$(BUILD_DIR)/test_ambtc $(BUILD_DIR)/test_a0 $(BUILD_DIR)/test_a1 \
	$(BUILD_DIR)/test_a2 $(BUILD_DIR)/test_v0 $(BUILD_DIR)/test_v1 \
	$(BUILD_DIR)/test_v1_lambda $(BUILD_DIR)/test_volente_btv \
	$(BUILD_DIR)/test_metricas $(BUILD_DIR)/test_reconstrucao_v0 \
	$(BUILD_DIR)/test_maxval
OBJETOS_COMPILADOS = $(OBJETOS_BASE) $(OBJETOS_FORMATOS) \
	$(BUILD_DIR)/metricas.o $(BUILD_DIR)/encoder.o $(BUILD_DIR)/decoder.o \
	$(BUILD_DIR)/avaliador.o $(patsubst %,%.o,$(OBJETOS_TESTES))

# Padrões de demonstração e avaliação em lote (usando o modo estável <= 1 bpp).
DEMO_IMG ?= $(if $(wildcard dados/oficiais/house.pgm),dados/oficiais/house.pgm,$(firstword $(wildcard dados/oficiais/*.pgm dados/exemplos/*.pgm)))
BENCH_DIR ?= dados/oficiais
BENCH_FLAGS ?= --formato v0 --volente guloso
BENCH_PARAM ?= volante_categoria_b
IMAGENS_VALIDACAO = $(wildcard dados/oficiais/*.pgm) $(wildcard dados/exemplos/*.pgm)

.PHONY: all check demo benchmark clean help \
	check-bitstream check-pgm check-ambtc check-a0 check-a1 check-a2 \
	check-v0 check-v1 check-v1-lambda check-volente check-metricas \
	check-reconstrucao check-maxval check-python validar-imagens \
	bancada-mapa-parcial check-mapa-parcial

# ---------------------------------------------------------------------------
# Alvos principais
# ---------------------------------------------------------------------------

# Compila os três programas principais (encoder, decoder e avaliador).
all: $(PROGRAMAS)

help:
	@echo "Comandos principais:"
	@echo "  make              - compila encoder, decoder e avaliador"
	@echo "  make check        - compila e executa todas as suites de teste em C"
	@echo "  make demo         - demonstra compressao, decodificacao e avaliacao em 1 imagem"
	@echo "  make benchmark    - avalia o conjunto oficial (dados/oficiais/*.pgm) em build/benchmark/"
	@echo "  make clean        - remove executaveis, objetos e arquivos temporarios de build/"
	@echo "  make help         - exibe esta ajuda"
	@echo ""
	@echo "Comandos auxiliares e experimentais:"
	@echo "  make check-python       - executa as suites de integracao e lote em Python"
	@echo "  make validar-imagens    - valida leitura PGM, reconstrucao e maxval nas imagens de dados/"
	@echo "  make check-mapa-parcial - testa a bancada experimental de simulacao em memoria"

# ---------------------------------------------------------------------------
# Compilação separada dos módulos e programas
# ---------------------------------------------------------------------------

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_%.o: tests/test_%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Dependências explícitas de cabeçalhos.
$(BUILD_DIR)/bitstream.o: include/bitstream.h
$(BUILD_DIR)/pgm.o: include/pgm.h
$(BUILD_DIR)/ambtc.o: include/ambtc.h
$(BUILD_DIR)/formato_a0.o: include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/formato_a1.o: src/formato_interno.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/formato_v0.o: src/formato_interno.h include/formato_v0.h include/formato_v1.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/formato_v1.o: src/formato_interno.h src/formato_v1_lambda.h include/formato_v1.h include/interpolacao_mapa.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/interpolacao_mapa.o: include/interpolacao_mapa.h
$(BUILD_DIR)/volente_btv.o: include/volente_btv.h
$(BUILD_DIR)/metricas.o: include/metricas.h include/pgm.h

$(BUILD_DIR)/encoder.o: apps/encoder.c include/formato_v0.h include/formato_v1.h include/volente_btv.h include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/decoder.o: apps/decoder.c include/formato_v0.h include/formato_v1.h include/volente_btv.h include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/avaliador.o: apps/avaliador.c include/metricas.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_bitstream.o: include/bitstream.h
$(BUILD_DIR)/test_pgm.o: include/pgm.h
$(BUILD_DIR)/test_ambtc.o: include/ambtc.h
$(BUILD_DIR)/test_a0.o: include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_a1.o: include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_a2.o: include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_v0.o: include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_v1.o: include/formato_v1.h include/formato_v0.h include/interpolacao_mapa.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_v1_lambda.o: src/formato_v1_lambda.h src/formato_interno.h include/formato_v1.h include/formato_v0.h include/interpolacao_mapa.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_volente_btv.o: include/volente_btv.h include/formato_v0.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_metricas.o: include/metricas.h include/pgm.h
$(BUILD_DIR)/test_reconstrucao_v0.o: include/metricas.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_maxval.o: include/metricas.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h

# Linkedicao dos três executáveis principais.
encoder$(EXE): $(BUILD_DIR)/encoder.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

decoder$(EXE): $(BUILD_DIR)/decoder.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

avaliador$(EXE): $(BUILD_DIR)/avaliador.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

ifneq ($(EXE),)
.PHONY: encoder decoder avaliador
encoder: encoder$(EXE)
decoder: decoder$(EXE)
avaliador: avaliador$(EXE)
endif

# ---------------------------------------------------------------------------
# Suítes de verificação em C
# ---------------------------------------------------------------------------

$(BUILD_DIR)/test_bitstream: $(BUILD_DIR)/test_bitstream.o $(BUILD_DIR)/bitstream.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_pgm: $(BUILD_DIR)/test_pgm.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_ambtc: $(BUILD_DIR)/test_ambtc.o $(BUILD_DIR)/ambtc.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a0: $(BUILD_DIR)/test_a0.o $(BUILD_DIR)/formato_a0.o $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a1: $(BUILD_DIR)/test_a1.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/formato_a0.o $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_a2: $(BUILD_DIR)/test_a2.o $(BUILD_DIR)/formato_a1.o $(BUILD_DIR)/formato_a0.o $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_v0: $(BUILD_DIR)/test_v0.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_v1: $(BUILD_DIR)/test_v1.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_v1_lambda: $(BUILD_DIR)/test_v1_lambda.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_volente_btv: $(BUILD_DIR)/test_volente_btv.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_metricas: $(BUILD_DIR)/test_metricas.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_reconstrucao_v0: $(BUILD_DIR)/test_reconstrucao_v0.o $(BUILD_DIR)/metricas.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_maxval: $(BUILD_DIR)/test_maxval.o $(BUILD_DIR)/metricas.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

check-bitstream: $(BUILD_DIR)/test_bitstream
	./$<

check-pgm: $(BUILD_DIR)/test_pgm
	./$<

check-ambtc: $(BUILD_DIR)/test_ambtc
	./$<

check-a0: $(PROGRAMAS) $(BUILD_DIR)/test_a0
	./$(BUILD_DIR)/test_a0

check-a1: $(PROGRAMAS) $(BUILD_DIR)/test_a1
	./$(BUILD_DIR)/test_a1

check-a2: $(PROGRAMAS) $(BUILD_DIR)/test_a2
	./$(BUILD_DIR)/test_a2

check-v0: $(PROGRAMAS) $(BUILD_DIR)/test_v0
	./$(BUILD_DIR)/test_v0

check-v1: $(PROGRAMAS) $(BUILD_DIR)/test_v1
	./$(BUILD_DIR)/test_v1

check-v1-lambda: $(PROGRAMAS) $(BUILD_DIR)/test_v1_lambda
	./$(BUILD_DIR)/test_v1_lambda

check-volente: $(PROGRAMAS) $(BUILD_DIR)/test_volente_btv
	./$(BUILD_DIR)/test_volente_btv

check-metricas: $(PROGRAMAS) $(BUILD_DIR)/test_metricas
	./$(BUILD_DIR)/test_metricas

check-reconstrucao: $(BUILD_DIR)/test_reconstrucao_v0
	./$<

check-maxval: $(BUILD_DIR)/test_maxval
	./$<

check: check-bitstream check-pgm check-ambtc check-a0 check-a1 check-a2 \
	check-v0 check-v1 check-v1-lambda check-volente check-metricas check-reconstrucao check-maxval

# ---------------------------------------------------------------------------
# Demonstração e avaliação em lote do conjunto oficial
# ---------------------------------------------------------------------------

demo: $(PROGRAMAS)
	@if [ -z "$(DEMO_IMG)" ] || [ ! -f "$(DEMO_IMG)" ]; then \
		echo "Nenhuma imagem PGM encontrada para demonstracao."; \
		echo "Coloque uma imagem PGM em dados/oficiais/ ou informe DEMO_IMG=caminho/imagem.pgm."; \
		exit 1; \
	fi
	@rm -rf $(BUILD_DIR)/demo
	@mkdir -p $(BUILD_DIR)/demo
	@echo "Demonstracao com: $(DEMO_IMG)"
	./encoder$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo/comprimida.bin" $(BENCH_FLAGS)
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
		echo "Extraia as 39 imagens oficiais em dados/oficiais/ antes de rodar 'make benchmark'."; \
		exit 1; \
	fi; \
	rm -rf $(BUILD_DIR)/benchmark; \
	mkdir -p $(BUILD_DIR)/benchmark/bitstreams $(BUILD_DIR)/benchmark/reconstruidas; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		base=$$(basename "$$img" .pgm); \
		./encoder$(EXE) "$$img" "$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" $(BENCH_FLAGS); \
		./decoder$(EXE) "$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" "$(BUILD_DIR)/benchmark/reconstruidas/$$base.pgm"; \
		./avaliador$(EXE) "$$img" "$(BUILD_DIR)/benchmark/reconstruidas/$$base.pgm" \
			"$(BUILD_DIR)/benchmark/bitstreams/$$base.bin" \
			--parametros "$(BENCH_PARAM)" --csv "$(BUILD_DIR)/benchmark/resultados.csv" >/dev/null; \
	done; \
	LC_ALL=C awk -F, 'NR > 1 { \
		n++; \
		if ($$5 + 0 > max_bpp) max_bpp = $$5 + 0; \
		if ($$4 * 8 <= $$2 * $$3) ok_b++; \
		if ($$7 == "inf") { infs++; } else { soma_psnr += $$7 + 0; finitos++; } \
	} END { \
		printf "Avaliadas: %d imagens (%s)\n", n, "$(BENCH_DIR)"; \
		printf "Dentro do limite de 1.0 bpp: %d/%d | bpp maximo: %.6f\n", ok_b, n, max_bpp; \
		if (infs > 0) \
			printf "PSNR medio: inf (%d sem erro; media das %d finitas: %.6f dB)\n", infs, finitos, (finitos > 0 ? soma_psnr / finitos : 0); \
		else \
			printf "PSNR medio: %.6f dB\n", (n > 0 ? soma_psnr / n : 0); \
		printf "CSV completo: %s\n", "$(BUILD_DIR)/benchmark/resultados.csv"; \
	}' "$(BUILD_DIR)/benchmark/resultados.csv"

# Remove artefatos de compilação e diretórios temporários gerados em build/.
clean:
	rm -rf $(BUILD_DIR)/demo $(BUILD_DIR)/benchmark
	rm -f encoder decoder avaliador $(PROGRAMAS) $(OBJETOS_COMPILADOS) $(OBJETOS_TESTES) \
		$(addsuffix .exe,$(OBJETOS_TESTES)) $(BUILD_DIR)/maxval_tmp_* \
		$(BUILD_DIR)/tmp_bitstream_io.bin $(BUILD_DIR)/pgm_fixture.tmp \
		$(BUILD_DIR)/pgm_saida.tmp "$(BUILD_DIR)/pgm professor entrada.pgm" \
		"$(BUILD_DIR)/pgm professor saida.pgm" $(BUILD_DIR)/a0_test_* \
		$(BUILD_DIR)/a1_test_* $(BUILD_DIR)/a2_test_* $(BUILD_DIR)/v0_test_* \
		$(BUILD_DIR)/met_test_* $(BUILD_DIR)/bancada_mapa_parcial $(BUILD_DIR)/test_mapa_parcial \
		$(BUILD_DIR)/mapa_parcial_bancada.o $(BUILD_DIR)/mapa_parcial_modelo.o $(BUILD_DIR)/mapa_parcial_testes.o

# ---------------------------------------------------------------------------
# Verificações auxiliares e bancada experimental (fora do fluxo padrão)
# ---------------------------------------------------------------------------

check-python: $(PROGRAMAS)
	$(PYTHON) -B tests/test_volente_integracao.py
	$(PYTHON) -B -m unittest tests/test_avaliar_lote.py

validar-imagens: $(BUILD_DIR)/test_pgm $(BUILD_DIR)/test_reconstrucao_v0 $(BUILD_DIR)/test_maxval
	@if [ -z "$(strip $(IMAGENS_VALIDACAO))" ]; then \
		echo "Nenhuma imagem PGM encontrada em dados/oficiais/ ou dados/exemplos/."; \
		exit 1; \
	fi
	./$(BUILD_DIR)/test_pgm $(IMAGENS_VALIDACAO)
	./$(BUILD_DIR)/test_reconstrucao_v0 $(IMAGENS_VALIDACAO)
	./$(BUILD_DIR)/test_maxval $(IMAGENS_VALIDACAO)

MAPA_DIR = experimentos/b_mapa_parcial

$(BUILD_DIR)/mapa_parcial_%.o: $(MAPA_DIR)/%.c $(MAPA_DIR)/modelo.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/mapa_parcial_bancada.o: include/metricas.h

$(BUILD_DIR)/bancada_mapa_parcial: $(BUILD_DIR)/mapa_parcial_bancada.o $(BUILD_DIR)/mapa_parcial_modelo.o $(BUILD_DIR)/metricas.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_mapa_parcial: $(BUILD_DIR)/mapa_parcial_testes.o $(BUILD_DIR)/mapa_parcial_modelo.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

bancada-mapa-parcial: $(BUILD_DIR)/bancada_mapa_parcial

check-mapa-parcial: $(BUILD_DIR)/test_mapa_parcial
	./$<
