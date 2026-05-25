module quant_ci (
    input  wire [31:0] dataa,
    input  wire [31:0] datab,
    output wire [31:0] result
);

wire signed [31:0] coeff = $signed(dataa);
wire signed [31:0] iq    = $signed(datab);
wire signed [31:0] prod  = coeff * iq;

assign result = (prod + 32'sd16384) >>> 15;

endmodule