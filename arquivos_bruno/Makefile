CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11
LDFLAGS = -lm
PYTHON ?= python3
EXE := $(if $(filter Windows_NT,$(OS)),.exe,)
.DEFAULT_GOAL := help

# Trabalho Final: compressor de imagens PGM com AMBTC.
BUILD_DIR = build
INC_DIR = include

# Objetos compartilhados pelo encoder, decoder e pelos testes.
OBJETOS_BASE = $(BUILD_DIR)/bitstream.o $(BUILD_DIR)/pgm.o $(BUILD_DIR)/ambtc.o
OBJETOS_FORMATOS = $(BUILD_DIR)/formato_a0.o $(BUILD_DIR)/formato_a1.o \
	$(BUILD_DIR)/formato_v0.o $(BUILD_DIR)/volente_btv.o
OBJETOS_TESTES = $(BUILD_DIR)/test_bitstream $(BUILD_DIR)/test_pgm \
	$(BUILD_DIR)/test_ambtc $(BUILD_DIR)/test_a0 $(BUILD_DIR)/test_a1 \
	$(BUILD_DIR)/test_a2 $(BUILD_DIR)/test_v0 \
	$(BUILD_DIR)/test_volente_btv $(BUILD_DIR)/test_metricas \
	$(BUILD_DIR)/test_bruno_pgm $(BUILD_DIR)/test_bruno_v0
PROGRAMAS = encoder$(EXE) decoder$(EXE) avaliador$(EXE)
IMAGENS_OFICIAIS = $(wildcard dados/oficiais/*.pgm)
OBJETOS_COMPILADOS = $(OBJETOS_BASE) $(OBJETOS_FORMATOS) \
	$(BUILD_DIR)/metricas.o $(BUILD_DIR)/encoder.o $(BUILD_DIR)/decoder.o \
	$(BUILD_DIR)/avaliador.o $(patsubst %,%.o,$(OBJETOS_TESTES))

.PHONY: all check check-bitstream check-pgm check-ambtc check-a0 check-a1 \
	check-a2 check-v0 check-volente check-metricas check-bruno check-bruno-imagens \
	check-python validar-v0 clean help

# Cria a pasta dos objetos quando necessário.
$(BUILD_DIR):
	mkdir -p $@

# Cada .c é compilado separadamente; estas regras comuns só definem o comando.
$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/test_%.o: tests/test_%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

# Dependências explícitas garantem recompilação quando uma interface muda.
$(BUILD_DIR)/bitstream.o: include/bitstream.h
$(BUILD_DIR)/pgm.o: include/pgm.h
$(BUILD_DIR)/ambtc.o: include/ambtc.h
$(BUILD_DIR)/formato_a0.o: include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/formato_a1.o: src/formato_interno.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/formato_v0.o: src/formato_interno.h include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/volente_btv.o: include/volente_btv.h
$(BUILD_DIR)/metricas.o: include/metricas.h include/pgm.h

$(BUILD_DIR)/encoder.o: apps/encoder.c include/formato_v0.h include/volente_btv.h include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -c $< -o $@

$(BUILD_DIR)/decoder.o: apps/decoder.c include/formato_v0.h include/volente_btv.h include/formato_a0.h include/formato_a1.h include/ambtc.h include/bitstream.h include/pgm.h | $(BUILD_DIR)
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
$(BUILD_DIR)/test_volente_btv.o: include/volente_btv.h include/formato_v0.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h
$(BUILD_DIR)/test_metricas.o: include/metricas.h include/pgm.h
$(BUILD_DIR)/test_bruno_pgm.o: include/pgm.h
$(BUILD_DIR)/test_bruno_v0.o: include/formato_v0.h include/volente_btv.h include/formato_a1.h include/formato_a0.h include/ambtc.h include/bitstream.h include/pgm.h

ifneq ($(EXE),)
.PHONY: encoder decoder avaliador
encoder: encoder$(EXE)
decoder: decoder$(EXE)
avaliador: avaliador$(EXE)
endif

# Os executáveis usam as mesmas implementações; nenhum módulo é embutido no .c.
encoder$(EXE): $(BUILD_DIR)/encoder.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

decoder$(EXE): $(BUILD_DIR)/decoder.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

avaliador$(EXE): $(BUILD_DIR)/avaliador.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# Cada suíte C tem seu executável próprio e liga apenas os módulos necessários.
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

$(BUILD_DIR)/test_volente_btv: $(BUILD_DIR)/test_volente_btv.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_metricas: $(BUILD_DIR)/test_metricas.o $(BUILD_DIR)/metricas.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/test_bruno_pgm: $(BUILD_DIR)/test_bruno_pgm.o $(BUILD_DIR)/pgm.o
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/test_bruno_v0: $(BUILD_DIR)/test_bruno_v0.o $(OBJETOS_FORMATOS) $(OBJETOS_BASE)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# all compila os três programas e todas as suítes; check também as executa.
all: $(PROGRAMAS) $(OBJETOS_TESTES)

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

check-volente: $(PROGRAMAS) $(BUILD_DIR)/test_volente_btv
	./$(BUILD_DIR)/test_volente_btv

check-metricas: $(PROGRAMAS) $(BUILD_DIR)/test_metricas
	./$(BUILD_DIR)/test_metricas

check-bruno: $(BUILD_DIR)/test_bruno_pgm $(BUILD_DIR)/test_bruno_v0
	./$(BUILD_DIR)/test_bruno_pgm
	./$(BUILD_DIR)/test_bruno_v0

check-bruno-imagens: $(BUILD_DIR)/test_bruno_pgm $(BUILD_DIR)/test_bruno_v0
	@test -n "$(IMAGENS_OFICIAIS)" || { echo "Nenhum .pgm em dados/oficiais"; exit 1; }
	./$(BUILD_DIR)/test_bruno_pgm $(IMAGENS_OFICIAIS)
	./$(BUILD_DIR)/test_bruno_v0 $(IMAGENS_OFICIAIS)

check-python: $(PROGRAMAS)
	$(PYTHON) -m unittest tests/test_avaliar_lote.py

validar-v0: $(PROGRAMAS) $(BUILD_DIR)/test_bruno_pgm $(BUILD_DIR)/test_bruno_v0
	bash scripts/rodar_validacao_v0.sh dados/oficiais

check: check-bitstream check-pgm check-ambtc check-a0 check-a1 check-a2 check-v0 check-volente check-metricas check-bruno check-python

help:
	@echo "all             - compila encoder, decoder, avaliador e todas as suites"
	@echo "encoder         - compila o codificador A0/A1/A2/V0 (./encoder)"
	@echo "decoder         - compila o decodificador A0/A1/V0 (./decoder)"
	@echo "avaliador       - compila o avaliador de metricas (./avaliador)"
	@echo "check-bitstream - compila e executa os testes de bits"
	@echo "check-pgm       - compila e executa os testes PGM"
	@echo "check-ambtc     - compila e executa os testes do bloco AMBTC 4x4"
	@echo "check-a0        - compila e executa os testes do formato A0"
	@echo "check-a1        - compila e executa os testes do formato A1"
	@echo "check-a2        - compila e executa os testes da estratégia A2"
	@echo "check-v0        - compila e executa os testes do formato V0 e Base B"
	@echo "check-volente   - compila e executa o seletor VOLENTE BTV"
	@echo "check-metricas  - compila e executa os testes de métricas e CSV"
	@echo "check-bruno     - vetores 4x4, quadrantes, SSE V0 e ida e volta PGM sinteticos"
	@echo "check-bruno-imagens - os mesmos testes nas imagens de dados/oficiais"
	@echo "check-python    - executa os testes Python do avaliador em lote"
	@echo "validar-v0      - roda V0 nas oficiais e gera CSV, conferencia, paineis e hashes"
	@echo "check           - executa todas as suites C, Bruno e Python"
	@echo "clean           - remove executáveis, objetos e temporários conhecidos de build/"

# Remove só artefatos conhecidos; preserva qualquer outro arquivo em build/.
clean:
	rm -f $(PROGRAMAS) $(OBJETOS_COMPILADOS) $(OBJETOS_TESTES) \
		$(BUILD_DIR)/tmp_bitstream_io.bin $(BUILD_DIR)/pgm_fixture.tmp \
		$(BUILD_DIR)/pgm_saida.tmp "$(BUILD_DIR)/pgm professor entrada.pgm" \
		"$(BUILD_DIR)/pgm professor saida.pgm" $(BUILD_DIR)/a0_test_* \
		$(BUILD_DIR)/a1_test_* $(BUILD_DIR)/a2_test_* $(BUILD_DIR)/v0_test_* \
		$(BUILD_DIR)/met_test_* $(BUILD_DIR)/bruno_*
