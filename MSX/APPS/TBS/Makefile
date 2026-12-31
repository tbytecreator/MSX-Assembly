PASMO ?= pasmo

.PHONY: all test clean
all: .dist/TBS.COM

.dist/TBS.COM: $(wildcard src/*.ASM src/*.INC)
	@mkdir -p .dist
	$(PASMO) -I src src/TBS.ASM $@ .dist/TBS.sym

test: all
	python3 tests/test_tbs.py

clean:
	rm -f .dist/TBS.COM .dist/TBS.sym
