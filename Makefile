W ?= 8
PIPE_CFG ?= 0
DIR := obj_dir/w$(W)_p$(PIPE_CFG)

.PHONY: sim wave clean sweep

sim: $(DIR)/Vdot4
	cd $(DIR) && ./Vdot4

$(DIR)/Vdot4: rtl/dot4.sv tb/tb_dot4.cpp Makefile
	mkdir -p $(DIR)
	verilator --cc --exe --build --trace --timescale 1ns/1ns --top-module dot4 \
		--Mdir $(DIR) -GW=$(W) -GPIPE_CFG=$(PIPE_CFG) \
	    -CFLAGS "-DTB_W=$(W) -DTB_CFG=$(PIPE_CFG)" rtl/dot4.sv $(abspath tb/tb_dot4.cpp)
wave: sim
	gtkwave $(DIR)/dot4.vcd

sweep: 
	@set -e; for w in 8 12 16; do for p in 0 1; do \
	    $(MAKE) sim W=$$w PIPE_CFG=$$p; \
	done; done

clean:
	rm -rf obj_dir