#include "Vdot4.h"
#include <iostream>
#include <cassert>
#include "verilated_vcd_c.h"

int read_y(const Vdot4& dut){ // avoids issues w negative numbers instead of using dut.y
    int val = dut.y;
    if(val >= 1 << 17){
        val -= 1 << 18;
    }
    return val;
}

void tick(Vdot4& dut, VerilatedVcdC& trace){
    dut.clk = 0;
    dut.eval();
    trace.dump(Verilated::time());
    Verilated::timeInc(5); //100mhz waveform sim

    dut.clk = 1;
    dut.eval();
    trace.dump(Verilated::time());
    Verilated::timeInc(5);
}

int main() {
    Verilated::traceEverOn(true);

    Vdot4 dut;
    VerilatedVcdC trace;

    dut.trace(&trace, 99);
    trace.open("dot4.vcd");

    // Initial reset
    dut.rst = 1;
    dut.in_valid = 0;

    tick(dut, trace);
    assert(dut.out_valid == 0);
    dut.rst = 0;
    dut.in_valid = 1;
    for (int i = 0; i < 4; i++) { // case 1: expected 70
        dut.a[i] = i + 1;
        dut.b[i] = i + 5;
    }

    tick(dut, trace);
    assert(dut.out_valid == 0);
    for (int i = 0; i < 4; i++) { // case 2: expected 0
        dut.a[i] = 0;
        dut.b[i] = 0;
    }

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 70);
    dut.a[0] = -3; // case 3: expected -6
    dut.b[0] = 2;
    for (int i = 1; i < 4; i++) {
        dut.a[i] = 0;
        dut.b[i] = 0;
    }

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 0);
    dut.a[0] = 3; // case 4: expected 1
    dut.a[1] = -2;
    dut.a[2] = 5;
    dut.a[3] = 4;
    dut.b[0] = 2;
    dut.b[1] = 7;
    dut.b[2] = -3;
    dut.b[3] = 6;

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == -6);
    for (int i = 0; i < 4; i++) { // case 5: expected 64516
        dut.a[i] = 127;
        dut.b[i] = 127;
    }

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 1);
    for (int i = 0; i < 4; i++) { // case 6: expected 65536
        dut.a[i] = -128;
        dut.b[i] = -128;
    }

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 64516);
    for (int i = 0; i < 4; i++) { // case 7: expected -65024
        dut.a[i] = -128;
        dut.b[i] = 127;
    }

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 65536);
    dut.in_valid = 0; //drain

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == -65024);

    tick(dut, trace);
    assert(dut.out_valid == 0);




    // bubble 


    dut.rst = 1;
    dut.in_valid = 0;
    tick(dut, trace);
    dut.rst = 0;
    dut.in_valid = 1;
    for (int i = 0; i < 4; i++) { // case 7: expected -65024
        dut.a[i] = -128;
        dut.b[i] = 127;
    }
    assert(dut.out_valid == 0);

    tick(dut, trace);
    dut.in_valid = 0;
    assert(dut.out_valid == 0);
    
    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == -65024);
    dut.in_valid = 1;
    for (int i = 0; i < 4; i++) { // case 6: expected 65536
        dut.a[i] = -128;
        dut.b[i] = -128;
    }
    
    tick(dut, trace);
    dut.a[0] = -3; // case 3: expected -6
    dut.b[0] = 2;
    for (int i = 1; i < 4; i++) {
        dut.a[i] = 0;
        dut.b[i] = 0;
    }
    assert(dut.out_valid == 0);

    tick(dut, trace);
    dut.in_valid = 0;
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 65536);

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == -6);

    tick(dut, trace);
    assert(dut.out_valid == 0);
    dut.in_valid = 1;
    for (int i = 0; i < 4; i++) { // case 1: expected 70
        dut.a[i] = i + 1;
        dut.b[i] = i + 5;
    }

    tick(dut, trace);
    dut.in_valid = 0;
    assert(dut.out_valid == 0);

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 70);

    tick(dut, trace);
    assert(dut.out_valid == 0);
    


    // mid pipeline interrupt


    tick(dut, trace);
    dut.in_valid = 1;
    for (int i = 0; i < 4; i++) { // case 7: expected -65024
        dut.a[i] = -128;
        dut.b[i] = 127;
    }
    assert(dut.out_valid == 0);

    tick(dut, trace);
    for (int i = 0; i < 4; i++) { // case 6: expected 65536
        dut.a[i] = -128;
        dut.b[i] = -128;
    }
    assert(dut.out_valid == 0);
    dut.rst = 1;

    tick(dut, trace);
    dut.rst = 0;
    dut.in_valid = 1;
    dut.a[0] = -3; // case 3: expected -6
    dut.b[0] = 2;
    for (int i = 1; i < 4; i++) {
        dut.a[i] = 0;
        dut.b[i] = 0;
    }
    assert(dut.out_valid == 0);

    tick(dut, trace);
    for (int i = 0; i < 4; i++) { // case 1: expected 70
        dut.a[i] = i + 1;
        dut.b[i] = i + 5;
    }
    assert(dut.out_valid == 0);

    tick(dut, trace);
    dut.in_valid = 0;
    assert(dut.out_valid == 1);
    assert(read_y(dut) == -6);

    tick(dut, trace);
    assert(dut.out_valid == 1);
    assert(read_y(dut) == 70);

    tick(dut, trace);
    assert(dut.out_valid == 0);


    dut.final();
    trace.close();
    return 0;
}

