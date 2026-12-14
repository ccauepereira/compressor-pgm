CC = gcc
CFLAGS = -Wall -Wextra -pedantic -O2 -std=c11
LDFLAGS =
LDLIBS = -lm
BUILD_DIR = build
INC_DIR = include
EXE := $(if $(filter Windows_NT,$(OS)),.exe,)

ENCODER_FLAGS ?= --preditivo=95 --residuo-ajustado --omitir-flag-final --mapa-ambtc=ambos
BENCH_PARAM ?= preditivo=95;residuo-ajustado=1;omitir-flag-final=1;mapa-ambtc=ambos
BENCH_DIR ?= dados/oficiais
DEMO_IMG ?= $(if $(wildcard dados/oficiais/house.pgm),dados/oficiais/house.pgm,$(firstword $(wildcard dados/oficiais/*.pgm dados/exemplos/*.pgm)))
IMAGEM ?= $(DEMO_IMG)
IMAGENS_VALIDACAO = $(wildcard dados/oficiais/*.pgm) $(wildcard dados/exemplos/*.pgm)

FONTES_BASE = src/formato/bitstream.c src/imagem/pgm.c src/ambtc/ambtc.c
FONTES_VOLANTE = src/volante/interpolacao_mapa.c src/volante/formato_volante.c \
	src/volante/volante.c src/volante/passarinho.c src/volante/misto.c \
	src/volante/predicao.c src/volante/residual.c
FONTES_TESTES = tests/test_bitstream.c tests/test_pgm.c tests/test_ambtc.c \
	tests/test_volante.c tests/test_volante_lambda.c tests/test_metricas.c \
	tests/test_maxval.c tests/test_passarinho.c

OBJETOS_BASE = $(patsubst %.c,$(BUILD_DIR)/%.o,$(FONTES_BASE))
OBJETOS_VOLANTE = $(patsubst %.c,$(BUILD_DIR)/%.o,$(FONTES_VOLANTE))
OBJETOS_TESTES = $(patsubst %.c,$(BUILD_DIR)/%.o,$(FONTES_TESTES))
OBJETO_METRICAS = $(BUILD_DIR)/src/avaliacao/metricas.o
OBJETO_ENCODER = $(BUILD_DIR)/apps/encoder.o
OBJETO_DECODER = $(BUILD_DIR)/apps/decoder.o
OBJETO_AVALIADOR = $(BUILD_DIR)/apps/avaliador.o

NOMES_TESTES = bitstream pgm ambtc volante volante_lambda metricas maxval passarinho
BINARIOS_TESTES = $(addprefix $(BUILD_DIR)/tests/test_,$(addsuffix $(EXE),$(NOMES_TESTES)))
PROGRAMAS = encoder$(EXE) decoder$(EXE) avaliador$(EXE)
OBJETOS = $(OBJETOS_BASE) $(OBJETOS_VOLANTE) $(OBJETOS_TESTES) \
	$(OBJETO_METRICAS) $(OBJETO_ENCODER) $(OBJETO_DECODER) $(OBJETO_AVALIADOR)
DEPENDENCIAS = $(patsubst %.o,%.d,$(OBJETOS)) $(BUILD_DIR)/ferramentas/remover_comentarios.d

ifeq ($(V),1)
SILENCIAR =
else
SILENCIAR = @
endif

.DEFAULT_GOAL := all
.PHONY: all compilar run executar test testar check verificar verify avaliar demo demo-v4 \
	benchmark benchmark-v4 apresentacao clean limpar help ajuda validar-imagens \
	validar-build-dir \
	check-bitstream check-pgm check-ambtc check-volante check-volante-lambda \
	check-metricas check-maxval check-passarinho

all: $(PROGRAMAS)
compilar: all

help ajuda:
	@echo "Comandos disponíveis:"
	@echo "  make compilar             compila encoder, decoder e avaliador"
	@echo "  make executar [IMAGEM=..] codifica, decodifica e avalia uma imagem"
	@echo "  make testar               executa os testes C e Python"
	@echo "  make avaliar              processa as imagens de BENCH_DIR (padrão: dados/oficiais)"
	@echo "  make verificar            testes + benchmark + CSV + 74 hashes SHA-256"
	@echo "  make limpar               remove apenas saídas conhecidas do build"
	@echo "  make ajuda                mostra esta lista"
	@echo "  make demo                 demonstração em build/demo/"
	@echo "  make demo-v4              demonstração da referência histórica V4"
	@echo "  make benchmark-v4         benchmark completo da referência V4"
	@echo "  make check                apenas as oito suítes C"
	@echo "  make validar-imagens      valida PGM e maxval nas imagens locais"
	@echo "  make apresentacao         gera cópia sem comentários em build/apresentacao/"
	@echo "Variáveis: V=1 mostra comandos; BUILD_DIR, CFLAGS, LDFLAGS, LDLIBS,"
	@echo "           IMAGEM (ou DEMO_IMG), BENCH_DIR, ENCODER_FLAGS, BENCH_PARAM."

$(BUILD_DIR):
	$(SILENCIAR)mkdir -p "$@"

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(SILENCIAR)mkdir -p "$(dir $@)"
	@if [ "$(V)" != "1" ]; then printf '[COMPILANDO] %s\n' "$<"; fi
	$(SILENCIAR)$(CC) $(CFLAGS) -MMD -MP -MF "$(patsubst %.o,%.d,$@)" \
		-I$(INC_DIR) -c "$<" -o "$@"

encoder$(EXE) decoder$(EXE): %$(EXE): $(BUILD_DIR)/apps/%.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

avaliador$(EXE): $(OBJETO_AVALIADOR) $(OBJETO_METRICAS) $(BUILD_DIR)/src/imagem/pgm.o
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/ferramentas/remover_comentarios$(EXE): ferramentas/remover_comentarios.c | $(BUILD_DIR)
	$(SILENCIAR)mkdir -p "$(dir $@)"
	@if [ "$(V)" != "1" ]; then printf '[COMPILANDO] %s\n' "$<"; fi
	$(SILENCIAR)$(CC) $(CFLAGS) -MMD -MP -c "$<" -o "$(BUILD_DIR)/ferramentas/remover_comentarios.o"
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) "$(BUILD_DIR)/ferramentas/remover_comentarios.o" -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_bitstream$(EXE): $(BUILD_DIR)/tests/test_bitstream.o $(BUILD_DIR)/src/formato/bitstream.o
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_pgm$(EXE): $(BUILD_DIR)/tests/test_pgm.o $(BUILD_DIR)/src/imagem/pgm.o
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_ambtc$(EXE): $(BUILD_DIR)/tests/test_ambtc.o $(BUILD_DIR)/src/ambtc/ambtc.o
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_volante$(EXE) $(BUILD_DIR)/tests/test_volante_lambda$(EXE): \
	$(BUILD_DIR)/tests/%$(EXE): $(BUILD_DIR)/tests/%.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_metricas$(EXE): $(BUILD_DIR)/tests/test_metricas.o $(OBJETO_METRICAS) $(BUILD_DIR)/src/imagem/pgm.o
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_maxval$(EXE): $(BUILD_DIR)/tests/test_maxval.o $(OBJETO_METRICAS) $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

$(BUILD_DIR)/tests/test_passarinho$(EXE): $(BUILD_DIR)/tests/test_passarinho.o $(OBJETOS_VOLANTE) $(OBJETOS_BASE)
	@printf '[GERANDO] %s\n' "$@"
	$(SILENCIAR)$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(LDLIBS)

check-bitstream: $(BUILD_DIR)/tests/test_bitstream$(EXE)
	@"$<"
check-pgm: $(BUILD_DIR)/tests/test_pgm$(EXE)
	@"$<"
check-ambtc: $(BUILD_DIR)/tests/test_ambtc$(EXE)
	@"$<"
check-volante: $(BUILD_DIR)/tests/test_volante$(EXE)
	@"$<"
check-volante-lambda: $(BUILD_DIR)/tests/test_volante_lambda$(EXE)
	@"$<"
check-metricas: $(BUILD_DIR)/tests/test_metricas$(EXE)
	@"$<"
check-maxval: $(BUILD_DIR)/tests/test_maxval$(EXE)
	@"$<"
check-passarinho: $(BUILD_DIR)/tests/test_passarinho$(EXE)
	@"$<"

check: $(BINARIOS_TESTES) $(PROGRAMAS)
	@set -e; for teste in $(BINARIOS_TESTES); do "$$teste"; done

test testar: check
	python3 -m unittest discover -s tests -v

run executar: $(PROGRAMAS)
	@python3 scripts/rodar_demo.py --imagem "$(IMAGEM)" --build-dir "$(BUILD_DIR)" \
		--temporaria --encoder ./encoder$(EXE) --decoder ./decoder$(EXE) \
		--avaliador ./avaliador$(EXE) --flags "$(ENCODER_FLAGS)" \
		--parametros "$(BENCH_PARAM)" --estatisticas

demo: $(PROGRAMAS)
	@python3 scripts/rodar_demo.py --imagem "$(IMAGEM)" --build-dir "$(BUILD_DIR)" \
		--saida "$(BUILD_DIR)/demo" --encoder ./encoder$(EXE) --decoder ./decoder$(EXE) \
		--avaliador ./avaliador$(EXE) --flags "$(ENCODER_FLAGS)" \
		--parametros "$(BENCH_PARAM)" --estatisticas

demo-v4: $(PROGRAMAS)
	@python3 scripts/rodar_demo.py --imagem "$(IMAGEM)" --build-dir "$(BUILD_DIR)" \
		--saida "$(BUILD_DIR)/demo-v4" --encoder ./encoder$(EXE) --decoder ./decoder$(EXE) \
		--avaliador ./avaliador$(EXE) --parametros volante

benchmark: $(PROGRAMAS)
	@python3 scripts/rodar_benchmark.py --imagens "$(BENCH_DIR)" \
		--saida "$(BUILD_DIR)/benchmark" --build-dir "$(BUILD_DIR)" \
		--encoder ./encoder$(EXE) --decoder ./decoder$(EXE) \
		--avaliador ./avaliador$(EXE) --flags "$(ENCODER_FLAGS)" --parametros "$(BENCH_PARAM)"

benchmark-v4: $(PROGRAMAS)
	@python3 scripts/rodar_benchmark.py --imagens "$(BENCH_DIR)" \
		--saida "$(BUILD_DIR)/benchmark-v4" --build-dir "$(BUILD_DIR)" \
		--encoder ./encoder$(EXE) --decoder ./decoder$(EXE) --avaliador ./avaliador$(EXE) \
		--parametros volante --historico-v4

avaliar: benchmark

verify verificar: test benchmark
	@python3 scripts/verificar_benchmark.py \
		--csv-gerado "$(BUILD_DIR)/benchmark/resultados.csv" \
		--csv-referencia resultados/categoria_b/resultados.csv \
		--artefatos "$(BUILD_DIR)/benchmark" \
		--manifesto resultados/categoria_b/artefatos.sha256

apresentacao: $(BUILD_DIR)/ferramentas/remover_comentarios$(EXE)
	@set -e; \
	rm -rf "$(BUILD_DIR)/apresentacao"; \
	mkdir -p "$(BUILD_DIR)/apresentacao/apps" "$(BUILD_DIR)/apresentacao/ferramentas" \
		"$(BUILD_DIR)/apresentacao/include" "$(BUILD_DIR)/apresentacao/src" \
		"$(BUILD_DIR)/apresentacao/tests" "$(BUILD_DIR)/apresentacao/scripts"; \
	cp Makefile "$(BUILD_DIR)/apresentacao/Makefile"; \
	cp -r tests/. "$(BUILD_DIR)/apresentacao/tests/"; \
	cp -r scripts/. "$(BUILD_DIR)/apresentacao/scripts/"; \
	./"$(BUILD_DIR)/ferramentas/remover_comentarios$(EXE)" ferramentas/remover_comentarios.c \
		"$(BUILD_DIR)/apresentacao/ferramentas/remover_comentarios.c"; \
	for arquivo in apps/*.c include/*/*.h src/*/*.c; do \
		[ -f "$$arquivo" ] || continue; \
		mkdir -p "$(BUILD_DIR)/apresentacao/$$(dirname "$$arquivo")"; \
		./"$(BUILD_DIR)/ferramentas/remover_comentarios$(EXE)" "$$arquivo" \
			"$(BUILD_DIR)/apresentacao/$$arquivo"; \
	done; \
	echo "[APRESENTAÇÃO] árvore gerada em $(BUILD_DIR)/apresentacao/"

validar-imagens: $(BUILD_DIR)/tests/test_pgm$(EXE) $(BUILD_DIR)/tests/test_maxval$(EXE)
	@if [ -z "$(strip $(IMAGENS_VALIDACAO))" ]; then \
		echo "Nenhuma imagem PGM encontrada em dados/oficiais/ ou dados/exemplos/."; exit 1; \
	fi
	"$(BUILD_DIR)/tests/test_pgm$(EXE)" $(IMAGENS_VALIDACAO)
	"$(BUILD_DIR)/tests/test_maxval$(EXE)" $(IMAGENS_VALIDACAO)

validar-build-dir:
	@raiz_build='$(abspath build)'; diretorio_build='$(abspath $(BUILD_DIR))'; \
	case "$$diretorio_build" in \
		"$$raiz_build"|"$$raiz_build"/*) ;; \
		*) echo "Erro: limpar só aceita BUILD_DIR dentro de build/."; exit 2 ;; \
	esac; \
	case "$$diretorio_build" in \
		"$$raiz_build"/reference-*|"$$raiz_build"/auditoria-*) \
			echo "Erro: diretório de evidência preservado: $$diretorio_build"; exit 2 ;; \
		*) ;; \
	esac

limpar clean: validar-build-dir
	rm -rf "$(BUILD_DIR)/demo" "$(BUILD_DIR)/demo-v4" \
		"$(BUILD_DIR)/benchmark" "$(BUILD_DIR)/benchmark-v4" \
		"$(BUILD_DIR)/apresentacao" "$(BUILD_DIR)/san" "$(BUILD_DIR)/execucao."*
	rm -rf "$(BUILD_DIR)/apps" "$(BUILD_DIR)/src" "$(BUILD_DIR)/tests" "$(BUILD_DIR)/ferramentas"
	rm -f "$(BUILD_DIR)"/*.o "$(BUILD_DIR)"/*.d "$(BUILD_DIR)"/test_* \
		"$(BUILD_DIR)"/remover_comentarios$(EXE) \
		"$(BUILD_DIR)"/maxval_tmp_* "$(BUILD_DIR)"/tmp_bitstream_io.bin \
		"$(BUILD_DIR)"/pgm_fixture.tmp "$(BUILD_DIR)"/pgm_saida.tmp \
		"$(BUILD_DIR)/pgm professor entrada.pgm" "$(BUILD_DIR)/pgm professor saida.pgm" \
		"$(BUILD_DIR)"/volante_test_* "$(BUILD_DIR)"/met_test_*
	rm -f encoder decoder avaliador encoder.exe decoder.exe avaliador.exe

-include $(DEPENDENCIAS)
