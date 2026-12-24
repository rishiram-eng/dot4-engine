.PHONY: sim wave clean

sim: obj_dir/Vdot4
	./obj_dir/Vdot4

obj_dir/Vdot4: rtl/dot4.sv tb/tb_dot4.cpp Makefile
	verilator --cc --exe --build --trace --timescale 1ns/1ns --top-module dot4 rtl/dot4.sv tb/tb_dot4.cpp

wave: sim
	gtkwave dot4.vcd

clean:
	rm -rf obj_dir dot4.vcd