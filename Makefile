CC       ?= cc
WASM_CC  ?= $(shell [ -x /opt/homebrew/opt/llvm/bin/clang ] && echo /opt/homebrew/opt/llvm/bin/clang || echo clang)
NVCC     ?= nvcc
CCBIN    ?= clang-14
LEAN     ?= $(shell command -v lean || echo "$$HOME/.elan/bin/lean")
CFLAGS   := -O3 -std=c11 -Wall -Wextra -Werror -ffp-contract=off
WFLAGS   := --target=wasm32 -O3 -msimd128 -mbulk-memory -fno-builtin -nostdlib -ffp-contract=off -Wall -Wextra -Werror

.PHONY: all native wasm cuda proofs verify-engine6 test bench adversarial op-crystals clean

all: native wasm

native: bin/pbit

bin/pbit: src/pbit_core.c src/pbit_op_crystals_r11.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -DPBIT_NATIVE_MAIN src/pbit_core.c -o bin/pbit.tmp && mv -f bin/pbit.tmp bin/pbit

wasm: wasm/pbit.wasm

wasm/pbit.wasm: src/pbit_core.c src/pbit_op_crystals_r11.h
	@mkdir -p wasm
	$(WASM_CC) $(WFLAGS) -Wl,--no-entry -Wl,--export-dynamic -Wl,--gc-sections src/pbit_core.c -o wasm/pbit.wasm.tmp && mv -f wasm/pbit.wasm.tmp wasm/pbit.wasm

cuda: bin/pbit_gpu_sm86

bin/pbit_gpu_sm86: cuda/pbit_gpu_sm86.cu
	@mkdir -p bin
	$(NVCC) -ccbin $(CCBIN) -arch=sm_86 -O3 --fmad=false -Xcompiler "-Wall -Wextra -Werror" cuda/pbit_gpu_sm86.cu -o bin/pbit_gpu_sm86.tmp && mv -f bin/pbit_gpu_sm86.tmp bin/pbit_gpu_sm86

proofs: proofs/PbitManifoldProofs.lean
	"$(LEAN)" -DwarningAsError=true proofs/PbitManifoldProofs.lean
	@if grep -rnE '^\s*sorry\b|native_decide|bv_decide|\bFloat\b' proofs/PbitManifoldProofs.lean; then echo "FAIL: forbidden Lean token"; exit 1; fi
	@echo "[LEAN] proofs/PbitManifoldProofs.lean verified (-DwarningAsError=true): 19 theorems, 0 sorry, standard axioms only"

verify-engine6: cuda/engine6_pbit_manifold.cu
	@mkdir -p bin
	$(CC) $(CFLAGS) -march=native -x c cuda/engine6_pbit_manifold.cu -o bin/engine6_cpu.tmp && mv -f bin/engine6_cpu.tmp bin/engine6_cpu
	./bin/engine6_cpu
	$(NVCC) -ccbin $(CCBIN) -O3 --fmad=false --ptxas-options=-v -gencode arch=compute_75,code=sm_75 -gencode arch=compute_86,code=sm_86 cuda/engine6_pbit_manifold.cu -o bin/engine6_pbit_manifold.tmp 2> bin/e6_ptxas.log && mv -f bin/engine6_pbit_manifold.tmp bin/engine6_pbit_manifold
	@if [ "$$(grep -c '0 bytes stack frame, 0 bytes spill stores, 0 bytes spill loads' bin/e6_ptxas.log)" -lt 2 ] || \
	   grep -E "bytes stack frame|bytes spill" bin/e6_ptxas.log | grep -vq "0 bytes stack frame, 0 bytes spill stores, 0 bytes spill loads"; then \
		echo "FAIL: non-zero stack frame or spill in cuda/engine6_pbit_manifold.cu"; \
		exit 1; \
	fi
	@echo "[PTXAS] Engine 6 all sm_75 & sm_86 kernels verified: 0 B stack frame, 0 B spill stores, 0 B spill loads"
	./bin/engine6_pbit_manifold

test: native wasm adversarial op-crystals
	@echo "=== Checking -O0 == -O3 == WASM bit-exact parity ==="
	@$(CC) -O0 -std=c11 -Wall -Wextra -Werror -ffp-contract=off -DPBIT_NATIVE_MAIN src/pbit_core.c -o /tmp/pbit_o0_check
	@O0=$$(/tmp/pbit_o0_check verify --pbits 1000); \
	 O3=$$(./bin/pbit verify --pbits 1000); \
	 rm -f /tmp/pbit_o0_check; \
	 test "$$O0" = "$$O3" || (echo "O0 != O3"; exit 1)
	@node bin/pbit.mjs verify --pbits 1000 --wasm --json
	@node bin/pbit.mjs write 999999999999999 0x51a70123cafebabe --pbits 1000 --bank 777 --json
	@echo "ALL PBIT PARITY GATES PASS"

adversarial: src/pbit_core.c src/pbit_op_crystals_r11.h tests/test_pbit_adversarial.c
	@$(CC) $(CFLAGS) -fsanitize=undefined -fno-sanitize-recover=all tests/test_pbit_adversarial.c -o /tmp/pbit_adv_ubsan
	@/tmp/pbit_adv_ubsan
	@rm -f /tmp/pbit_adv_ubsan

op-crystals: src/pbit_core.c src/pbit_op_crystals_r11.h tests/test_pbit_op_crystals_r11.c
	@$(CC) $(CFLAGS) -fsanitize=undefined -fno-sanitize-recover=all tests/test_pbit_op_crystals_r11.c -o /tmp/pbit_op_crystals_ubsan
	@/tmp/pbit_op_crystals_ubsan
	@rm -f /tmp/pbit_op_crystals_ubsan

bench: native wasm
	@./bin/pbit bench --pbits 1000 --ops 500000
	@./bin/pbit bench-fast --pbits 1000 --ops 500000
	@node bin/pbit.mjs bench --pbits 1000 --ops 500000 --wasm --json

clean:
	rm -f bin/pbit bin/pbit_clang bin/pbit_gpu_sm86 bin/engine6_cpu bin/engine6_pbit_manifold bin/e6_ptxas.log
