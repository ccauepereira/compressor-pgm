CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
EXE := $(if $(filter Windows_NT,$(OS)),.exe,)
.DEFAULT_GOAL := all

# Trabalho Final: compressor de imagens PGM com AMBTC e VOLANTE (Categoria B, <= 1 bpp).
BUILD_DIR = build
INC_DIR = include

PROGRAMAS = encoder$(EXE) decoder$(EXE) avaliador$(EXE)

# Objetos compartilhados pelo encoder, decoder e pelas suites de teste.
OBJETOS_BASE = $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o $(BUILD_DIR)/ambtc.o
OBJETOS_VOLANTE = $(BUILD_DIR)/interpolacao_mapa.o $(BUILD_DIR)/formato_volante.o \
	$(BUILD_DIR)/volante.o
OBJETOS_TESTES = $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm \
	$(BUILD_DIR)/test_ambtc $(BUILD_DIR)/test_volante \
	$(BUILD_DIR)/test_volante_lambda $(BUILD_DIR)/test_metricas \
	$(BUILD_DIR)/test_maxval
OBJETOS_COMPILADOS = $(OBJETOS_BASE) $(OBJETOS_VOLANTE) \
	$(BUILD_DIR)/metricas.o $(BUILD_DIR)/encoder.o $(BUILD_DIR)/decoder.o \
	$(BUILD_DIR)/avaliador.o $(patsubst %,%.o,$(OBJETOS_TESTES))

# Padroes de demonstracao e avaliacao em lote.
DEMO_IMG ?= $(if $(wildcard dados/oficiais/house.pgm),dados/oficiais/house.pgm,$(firstword $(wildcard dados/oficiais/*.pgm dados/exemplos/*.pgm)))
BENCH_DIR ?= dados/oficiais
BENCH_PARAM ?= volante
IMAGENS_VALIDACAO = $(wildcard dados/oficiais/*.pgm) $(wildcard dados/exemplos/*.pgm)

.PHONY: all check demo benchmark reproduzir apresentacao sem-comentarios clean help \
	check-bitstream check-pgm check-ambtc check-volante \
	check-volante-lambda check-metricas check-maxval validar-imagens

# ---------------------------------------------------------------------------
# Alvos principais
# ---------------------------------------------------------------------------

all: $(PROGRAMAS)

help:
	@echo "Comandos principais:"
	@echo "  make            - compila encoder, decoder e avaliador"
	@echo "  make check      - compila e executa todas as 7 suites de teste em C"
	@echo "  make demo       - demonstra o fluxo VOLANTE completo em 1 imagem PGM"
	@echo "  make benchmark  - avalia as imagens de BENCH_DIR (padrao: dados/oficiais) em build/benchmark/"
	@echo "  make reproduzir - roda o benchmark e confere CSV e 78 hashes com resultados/categoria_b/"
	@echo "  make apresentacao - copia bitstreams e reconstrucoes do benchmark para saidas/"
	@echo "  make sem-comentarios - gera em build/sem_comentarios/ os fontes sem comentarios (para a apresentacao) e confere os 78 hashes"
	@echo "  make clean      - remove executaveis, objetos e arquivos temporarios de build/"
	@echo "  make help       - exibe esta ajuda"
	@echo ""
	@echo "No Windows (MinGW): use mingw32-make no lugar de make; demo, benchmark e"
	@echo "reproduzir precisam de um sh (Git Bash ou MSYS2) no PATH."
	@echo ""
	@echo "Comando auxiliar:"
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

$(BUILD_DIR)/formato_volante.o: src/volante/formato_volante.c include/volante/formato_volante.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/volante.o: src/volante/volante.c include/volante/volante.h include/volante/formato_volante.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/metricas.o: src/avaliacao/metricas.c include/avaliacao/metricas.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/encoder.o: apps/encoder.c include/volante/volante.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/decoder.o: apps/decoder.c include/volante/volante.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/avaliador.o: apps/avaliador.c include/avaliacao/metricas.h include/imagem/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_%.o: tests/test_%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_bitstream.o: include/formato/bitstream.h
$(BUILD_DIR)/test_pgm.o: include/imagem/pgm.h
$(BUILD_DIR)/test_ambtc.o: include/ambtc/ambtc.h
$(BUILD_DIR)/test_volante.o: include/volante/volante.h include/volante/formato_volante.h include/volante/interpolacao_mapa.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h
$(BUILD_DIR)/test_volante_lambda.o: include/volante/volante.h include/volante/formato_volante.h include/ambtc/ambtc.h include/formato/bitstream.h include/imagem/pgm.h
$(BUILD_DIR)/test_metricas.o: include/avaliacao/metricas.h include/imagem/pgm.h
$(BUILD_DIR)/test_maxval.o: include/avaliacao/metricas.h include/volante/volante.h include/volante/formato_volante.h include/imagem/pgm.h

# Linkedicao dos tres executaveis principais.
encoder$(EXE): $(BUILD_DIR)/encoder.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

decoder$(EXE): $(BUILD_DIR)/decoder.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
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
# Suites de verificacao em C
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
	check-metricas check-maxval

# ---------------------------------------------------------------------------
# Demonstracao e avaliacao em lote (Categoria B, <= 1 bpp)
# ---------------------------------------------------------------------------

demo: $(PROGRAMAS)
	@if [ -z "$(DEMO_IMG)" ] || [ ! -f "$(DEMO_IMG)" ]; then \
		echo "Nenhuma imagem PGM encontrada para demonstracao."; \
		echo "Extraia as imagens oficiais em dados/oficiais/ ou informe DEMO_IMG=caminho/imagem.pgm."; \
		exit 1; \
	fi
	@rm -rf $(BUILD_DIR)/demo
	@mkdir -p $(BUILD_DIR)/demo
	@echo "Demonstracao VOLANTE com: $(DEMO_IMG)"
	./encoder$(EXE) "$(DEMO_IMG)" "$(BUILD_DIR)/demo/comprimida.bin"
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
		echo "Extraia as 39 imagens oficiais em dados/oficiais/ ou informe BENCH_DIR=caminho/das/imagens."; \
		exit 1; \
	fi; \
	rm -rf $(BUILD_DIR)/benchmark; \
	mkdir -p $(BUILD_DIR)/benchmark/bitstreams $(BUILD_DIR)/benchmark/reconstruidas; \
	for img in "$(BENCH_DIR)"/*.pgm; do \
		[ -f "$$img" ] || continue; \
		base=$$(basename "$$img" .pgm); \
		./encoder$(EXE) "$$img" "$(BUILD_DIR)/benchmark/bitstreams/$$base.bin"; \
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

RESULTADOS_B = resultados/categoria_b

reproduzir: benchmark
	cmp "$(BUILD_DIR)/benchmark/resultados.csv" "$(RESULTADOS_B)/resultados.csv"
	cd "$(BUILD_DIR)/benchmark" && sha256sum --quiet -c "../../$(RESULTADOS_B)/artefatos_v1_m01.sha256"
	@echo "Reproducao OK: resultados.csv identico e 78/78 artefatos conferidos."

apresentacao: benchmark
	mkdir -p saidas/bitstreams saidas/reconstruidas
	cp "$(BUILD_DIR)"/benchmark/bitstreams/*.bin saidas/bitstreams/
	cp "$(BUILD_DIR)"/benchmark/reconstruidas/*.pgm saidas/reconstruidas/
	@echo "Bitstreams e reconstrucoes copiados para saidas/."

FONTES_APRESENTACAO = $(wildcard apps/*.c src/*/*.c include/*/*.h)
DIR_SEM_COMENTARIOS = $(BUILD_DIR)/sem_comentarios

$(BUILD_DIR)/remover_comentarios$(EXE): ferramentas/remover_comentarios.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

sem-comentarios: $(BUILD_DIR)/remover_comentarios$(EXE)
	rm -rf $(DIR_SEM_COMENTARIOS)
	for fonte in $(FONTES_APRESENTACAO); do \
		mkdir -p "$(DIR_SEM_COMENTARIOS)/$$(dirname $$fonte)" && \
		./$(BUILD_DIR)/remover_comentarios$(EXE) "$$fonte" "$(DIR_SEM_COMENTARIOS)/$$fonte" || exit 1; \
	done
	cp Makefile "$(DIR_SEM_COMENTARIOS)/"
	cp -r resultados "$(DIR_SEM_COMENTARIOS)/"
	$(MAKE) -C "$(DIR_SEM_COMENTARIOS)" reproduzir BENCH_DIR=../../$(BENCH_DIR)
	@echo "Fontes sem comentarios em $(DIR_SEM_COMENTARIOS)/ (mesmo resultado e mesmos 78 hashes)."

validar-imagens: $(BUILD_DIR)/test_pgm $(BUILD_DIR)/test_maxval
	@if [ -z "$(strip $(IMAGENS_VALIDACAO))" ]; then \
		echo "Nenhuma imagem PGM encontrada em dados/oficiais/ ou dados/exemplos/."; \
		echo "Extraia as imagens localmente antes de executar 'make validar-imagens'."; \
		exit 1; \
	fi
	./$(BUILD_DIR)/test_pgm $(IMAGENS_VALIDACAO)
	./$(BUILD_DIR)/test_maxval $(IMAGENS_VALIDACAO)

# Remove artefatos de compilacao e temporarios de build/.
clean:
	rm -rf $(BUILD_DIR)/demo $(BUILD_DIR)/benchmark $(DIR_SEM_COMENTARIOS) $(BUILD_DIR)/remover_comentarios$(EXE)
	rm -f encoder decoder avaliador $(PROGRAMAS) $(OBJETOS_COMPILADOS) $(OBJETOS_TESTES) \
		$(addsuffix .exe,$(OBJETOS_TESTES)) $(BUILD_DIR)/maxval_tmp_* \
		$(BUILD_DIR)/tmp_bitstream_io.bin $(BUILD_DIR)/pgm_fixture.tmp \
		$(BUILD_DIR)/pgm_saida.tmp "$(BUILD_DIR)/pgm professor entrada.pgm" \
		"$(BUILD_DIR)/pgm professor saida.pgm" $(BUILD_DIR)/volante_test_* \
		$(BUILD_DIR)/met_test_*
