module dot4 #(
    parameter int W = 8,
    parameter int PIPE_CFG = 0
)(
    input logic signed [W-1:0] a [0:3], b [0:3],
    input logic clk, rst, in_valid,
    output logic signed [2*W+1:0] y,
    output logic out_valid
);

    logic signed [W-1:0] a_reg [0:3]; 
    logic signed [W-1:0] b_reg [0:3];
    logic stage1;
    always_ff @(posedge clk) begin
        if(rst) begin
            out_valid <= 0;
            stage1 <= 0;
        end
        else begin
            stage1 <= in_valid;
            out_valid <= stage1;
        end
        a_reg <= a;
        b_reg <= b;
        y <= addi[0]+addi[1];
    end

    logic signed [2*W-1:0] prod [0:3];
    logic signed [2*W:0] addi [0:1];
    for(genvar i = 0; i < 4; i++) begin : prods
        assign prod[i] = a_reg[i]*b_reg[i];
    end
    assign addi[0] = prod[0]+prod[1];
    assign addi[1] = prod[2]+prod[3];


endmodule