module dct_mul_ci (
    input  wire [31:0] dataa,
    input  wire [31:0] datab,
    output wire [31:0] result
);

assign result = $signed(dataa) * $signed(datab);

endmodule