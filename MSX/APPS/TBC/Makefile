PASMO ?= pasmo
OUT   := .dist

all: $(OUT)/TBC.COM

$(OUT)/TBC.COM: $(wildcard SRC/*.ASM SRC/*.INC)
	@mkdir -p $(OUT)
	$(PASMO) -I SRC SRC/TBC.ASM $@ $(OUT)/TBC.sym

# Compila, copia o programa para DOS/A e inicia o openMSX Flatpak.
run:
	bash make.sh

test: all
	bash TESTS/view.sh
	bash TESTS/exec.sh
	bash TESTS/sort.sh
	bash TESTS/mem.sh
	bash TESTS/dos2.sh

test-view: all
	bash TESTS/view.sh

# Memory Mapper e MegaRAM (MSX-DOS 1).
test-mem: all
	bash TESTS/mem.sh

# MSX-DOS 2 e Nextor: veja as variaveis no inicio de TESTS/dos2.sh.
test-dos2: all
	bash TESTS/dos2.sh

clean:
	rm -f $(OUT)/TBC.COM $(OUT)/TBC.sym

.PHONY: all run test test-view test-mem test-dos2 clean
