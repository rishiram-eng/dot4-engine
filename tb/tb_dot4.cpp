#include "Vdot4.h"
#include <iostream>
#include <cassert>
#include "verilated_vcd_c.h"
#include <array>
#include <cstdint>
#include <queue>

using Vector = std::array<int, 4>;

constexpr int W = 8;
constexpr int OUT_W = 2*W + 2;
constexpr int PIPE_CFG = 0;
constexpr int delay = (PIPE_CFG == 0) ? 2 : 3; //config A (adder tree) otherwise B ((((0+p1)+p2)+p3)+p4)

struct Expected{
    bool valid;
    int64_t y;
};

void reset_queue(std::queue<Expected>& pipeline){
    while(!pipeline.empty()){
        pipeline.pop();
    }
    for(int i = 0; i<delay-1; ++i){
        pipeline.push({false, 0});
    }
}

int64_t golden_model(const Vector& a, const Vector& b){
    int64_t sum = 0;
    for(int i = 0; i < 4; ++i){
        sum += static_cast<int64_t>(a[i])*b[i];
    }
    return sum;
}

void set_inputs(Vdot4& dut, const Vector& a, const Vector& b){
    for(int i = 0; i<4; ++i){
        dut.a[i] = a[i];
        dut.b[i] = b[i];
    }
}

int64_t read_y(const Vdot4& dut){ // avoid overflow
    int64_t val = static_cast<int64_t>(dut.y);
    if(val >= (1LL << (OUT_W - 1))){
        val -= (1LL << OUT_W);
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

void step(Vdot4& dut, VerilatedVcdC& trace, std::queue<Expected>& pipeline, const Vector& a, const Vector& b, bool valid, bool rst){
    set_inputs(dut, a, b);
    dut.in_valid = valid;
    dut.rst = rst;

    if(rst){
        reset_queue(pipeline);
        tick(dut, trace);
        assert(dut.out_valid == 0);
        return;
    }

    int64_t result = valid ? (golden_model(a,b)) : 0;
    pipeline.push({valid, result});

    tick(dut, trace);
    Expected expected = pipeline.front();
    pipeline.pop();
    assert(dut.out_valid == expected.valid);
    if(expected.valid){
        assert(read_y(dut) == expected.y);
    }

}

int main() {
    Verilated::traceEverOn(true);
    Vdot4 dut;
    VerilatedVcdC trace;
    dut.trace(&trace, 99);
    trace.open("dot4.vcd");
    std::queue<Expected> pipeline;

    //consecutive cases

    step(dut, trace, pipeline, {}, {}, false, true);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, {0,0,0,0}, {0,0,0,0}, true, false);
    step(dut, trace, pipeline, {-3,0,0,0}, {2,0,0,0}, true, false);
    step(dut, trace, pipeline, {3,-2,5,4}, {2,7,-3,6}, true, false);
    step(dut, trace, pipeline, {127,127,127,127}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, false);
    step(dut, trace, pipeline, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, {}, {}, false, false);
    }

    //bubble

    step(dut, trace, pipeline, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, {-128,-128,-128,-128}, {127,127,127,127}, false, false);
    step(dut, trace, pipeline, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, false);
    step(dut, trace, pipeline, {0,0,0,0}, {0,0,0,0}, true, false);
    step(dut, trace, pipeline, {1,3,6,3}, {-2,0,-534,1}, false, false);
    step(dut, trace, pipeline, {0,0,0,0}, {0,0,0,0}, false, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, false, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, false, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, {}, {}, false, false);
    }

    //mid reset

    step(dut, trace, pipeline, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, true);
    step(dut, trace, pipeline, {-3,0,0,0}, {2,0,0,0}, true, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, false, false);
    step(dut, trace, pipeline, {1,2,3,4}, {5,6,7,8}, false, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, {}, {}, false, false);
    }
    

    dut.final();
    trace.close();
    return 0;
}

