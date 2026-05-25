module dct_ext_ci (
    input  wire [31:0] dataa,
    input  wire [31:0] datab,
    input  wire [2:0]  n,
    output reg  [31:0] result
);

    wire signed [15:0] a  = dataa[15:0];
    wire signed [15:0] b  = dataa[31:16];
    wire signed [15:0] x0 = dataa[15:0];
    wire signed [15:0] x1 = dataa[31:16];
    wire signed [15:0] x2 = datab[15:0];
    wire signed [15:0] x3 = datab[31:16];

    localparam signed [15:0] c1 = 16'sd1420;
    localparam signed [15:0] c2 = 16'sd1338;
    localparam signed [15:0] c3 = 16'sd1204;
    localparam signed [15:0] c5 = 16'sd805;
    localparam signed [15:0] c6 = 16'sd554;
    localparam signed [15:0] c7 = 16'sd283;

    always @(*) begin
        case (n)
            3'd0: result = a*c2 + b*c6;
            3'd1: result = a*c6 - b*c2;
            3'd2: result = x0*c7 - x1*c5 + x2*c3 - x3*c1;
            3'd3: result = x0*c5 - x1*c1 + x2*c7 + x3*c3;
            3'd4: result = x0*c3 - x1*c7 - x2*c1 - x3*c5;
            3'd5: result = x0*c1 + x1*c3 + x2*c5 + x3*c7;
            default: result = 32'sd0;
        endcase
    end

endmodule