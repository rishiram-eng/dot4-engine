module dot4 #(
    parameter int W = 8,
    parameter int PIPE_CFG = 1
)(
    input logic signed [W-1:0] a [0:3], b [0:3],
    input logic clk, rst, in_valid,
    output logic signed [2*W+1:0] y,
    output logic out_valid
);

    logic signed [W-1:0] a_reg [0:3]; 
    logic signed [W-1:0] b_reg [0:3];
    localparam int L = (PIPE_CFG == 0) ? 2 : 3;
    logic [L-1:0] valid_pipe;

    logic signed [2*W-1:0] prod [0:3];
    logic signed [2*W-1:0] prod_stage [0:3];
    logic signed [2*W:0] addi [0:1];

    always_ff @(posedge clk) begin
        if(rst) begin
            valid_pipe <= '0;
        end
        else begin
            // stage1 <= in_valid;
            // out_valid <= stage1;

            valid_pipe <= {valid_pipe[L-2:0], in_valid};
            
        end
        a_reg <= a;
        b_reg <= b;
        y <= addi[0]+addi[1];
    end

    assign out_valid = valid_pipe[L-1];

    generate
        if(PIPE_CFG == 0) begin : gen_a
            assign prod_stage = prod;
        end
        else begin : gen_b
            always_ff @(posedge clk) begin
                prod_stage <= prod;
            end
        end
    endgenerate
    
    for(genvar i = 0; i < 4; i++) begin : prods
        assign prod[i] = a_reg[i]*b_reg[i];
    end
    assign addi[0] = prod_stage[0]+prod_stage[1];
    assign addi[1] = prod_stage[2]+prod_stage[3];


endmodule