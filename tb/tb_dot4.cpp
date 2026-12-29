#include "Vdot4.h"
#include <iostream>
#include <cassert>
#include "verilated_vcd_c.h"
#include <array>
#include <cstdint>
#include <queue>
#include <random>
#include <cstdlib>

using Vector = std::array<int, 4>;

constexpr int W = 8;
constexpr int OUT_W = 2*W + 2;
constexpr int PIPE_CFG = 0;
constexpr int delay = (PIPE_CFG == 0) ? 2 : 3; //config A (adder tree) otherwise B ((((0+p1)+p2)+p3)+p4)
constexpr int MIN_VAL = -(1 << (W-1));
constexpr int MAX_VAL = (1 << (W-1)) - 1;
constexpr unsigned SEED = 42;



struct Expected{
    bool valid;
    int64_t y;
    Vector a;
    Vector b;
    int input_cycle;
};

void reset_queue(std::queue<Expected>& pipeline){
    while(!pipeline.empty()){
        pipeline.pop();
    }
    for(int i = 0; i<delay-1; ++i){
        pipeline.push({false, 0, {}, {}, 0});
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
    constexpr unsigned MASK = (1u << W) - 1;
    for(int i = 0; i<4; ++i){
        dut.a[i] = a[i] & MASK;
        dut.b[i] = b[i] & MASK;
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

void print_fail(const char* reason, int output_cycle, const Vdot4& dut, const Expected& expected){
    std::cerr << "\nFAIL: " << reason << "\n"
              << "Seed: " << SEED << "\n"
              << "Input cycle: " << expected.input_cycle << "\n"
              << "Output cycle: " << output_cycle << "\n"
              << "W: " << W << "\n"
              << "PIPE_CFG: " << PIPE_CFG << "\n\n"
              << "a = [" << expected.a[0] << ", " << expected.a[1] << ", " << expected.a[2] << ", " << expected.a[3] << "]\n"
              << "b = [" << expected.b[0] << ", " << expected.b[1] << ", " << expected.b[2] << ", " << expected.b[3] << "]\n\n"
              << "Expected: " << expected.y << " (valid=" << expected.valid << ")\n"
              << "Received: " << read_y(dut) << " (valid=" << static_cast<int>(dut.out_valid) << ")\n\n";
}

void step(Vdot4& dut, VerilatedVcdC& trace, std::queue<Expected>& pipeline, int& cycle, const Vector& a, const Vector& b, bool valid, bool rst){
    set_inputs(dut, a, b);
    dut.in_valid = valid;
    dut.rst = rst;

    if(rst){
        reset_queue(pipeline);
        tick(dut, trace);
        if (dut.out_valid != 0) {
            print_fail("Reset failed (out_valid != 0)", cycle, dut, {false, 0, a, b, cycle});
            trace.flush();
            trace.close();
            std::exit(EXIT_FAILURE);
        }
        cycle++;
        return;
    }

    int64_t result = valid ? (golden_model(a,b)) : 0;
    pipeline.push({valid, result, a, b, cycle});

    tick(dut, trace);
    Expected expected = pipeline.front();
    pipeline.pop();

    if (dut.out_valid != expected.valid) {
        print_fail("Valid mismatch", cycle, dut, expected);
        trace.flush();
        trace.close();
        std::exit(EXIT_FAILURE);
    }

    if (expected.valid && read_y(dut) != expected.y) {
        print_fail("Arithmetic mismatch", cycle, dut, expected);
        trace.flush();
        trace.close();
        std::exit(EXIT_FAILURE);
    }

    cycle++;
}

int main() {
    Verilated::traceEverOn(true);
    Vdot4 dut;
    VerilatedVcdC trace;
    dut.trace(&trace, 99);
    trace.open("dot4.vcd");
    std::queue<Expected> pipeline;

    constexpr int NUM_TESTS = 10000;

    int cycle = 1;

    std::mt19937 rng(SEED);
    std::uniform_int_distribution<int> operand(MIN_VAL, MAX_VAL);
    std::bernoulli_distribution valid_dist(0.8);
    std::bernoulli_distribution reset_dist(0.01);
    step(dut, trace, pipeline, cycle, {}, {}, false, true);

    for(int i = 0; i < NUM_TESTS; ++i){
        Vector a;
        Vector b;
        for(int j = 0; j<4; ++j){
            a[j] = operand(rng);
            b[j] = operand(rng);
        }
        bool valid = valid_dist(rng);
        bool reset = reset_dist(rng);
        step(dut, trace, pipeline, cycle, a, b, valid, reset);
    }
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, cycle, {}, {}, false, false);
    }

    //consecutive cases

    step(dut, trace, pipeline, cycle, {}, {}, false, true);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, cycle, {0,0,0,0}, {0,0,0,0}, true, false);
    step(dut, trace, pipeline, cycle, {-3,0,0,0}, {2,0,0,0}, true, false);
    step(dut, trace, pipeline, cycle, {3,-2,5,4}, {2,7,-3,6}, true, false);
    step(dut, trace, pipeline, cycle, {127,127,127,127}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, false);
    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, cycle, {}, {}, false, false);
    }

    //bubble

    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {127,127,127,127}, false, false);
    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, false);
    step(dut, trace, pipeline, cycle, {0,0,0,0}, {0,0,0,0}, true, false);
    step(dut, trace, pipeline, cycle, {1,3,6,3}, {-2,0,-34,1}, false, false);
    step(dut, trace, pipeline, cycle, {0,0,0,0}, {0,0,0,0}, false, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, false, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, false, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, cycle, {}, {}, false, false);
    }

    //mid reset

    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {127,127,127,127}, true, false);
    step(dut, trace, pipeline, cycle, {-128,-128,-128,-128}, {-128,-128,-128,-128}, true, true);
    step(dut, trace, pipeline, cycle, {-3,0,0,0}, {2,0,0,0}, true, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, true, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, false, false);
    step(dut, trace, pipeline, cycle, {1,2,3,4}, {5,6,7,8}, false, false);
    for(int i = 0; i < delay; ++i){
        step(dut, trace, pipeline, cycle, {}, {}, false, false);
    }
    

    dut.final();
    trace.close();
    return 0;
}

