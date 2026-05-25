module bitstream_helper (
    clk,
    reset,
    address,
    read,
    write,
    writedata,
    readdata
);

    input         clk;
    input         reset;
    input  [2:0]  address;
    input         read;
    input         write;
    input  [31:0] writedata;
    output [31:0] readdata;

    reg [31:0] readdata;

    reg [31:0] code_reg;
    reg [31:0] lcode;
    reg [5:0]  bitindex;
    reg [31:0] bytecount_reg;

    /* Small output buffer for one command.
     * Current software drains after every putbits/flush,
     * so 8 bytes is enough: 4 data bytes + up to 4 stuffed zeros.
     */
    reg [7:0] outbuf [0:7];
    reg [3:0] out_count;
    reg [3:0] out_index;

    reg [31:0] data_masked;
    reg [31:0] mask32;
    reg [31:0] tmp_lcode;
    reg [7:0]  byteval;
    reg [5:0]  nbits_local;

    integer bits_in_next_word;
    integer outn;
    integer count;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            code_reg      <= 32'd0;
            lcode         <= 32'd0;
            bitindex      <= 6'd0;
            bytecount_reg <= 32'd0;
            out_count     <= 4'd0;
            out_index     <= 4'd0;
            readdata      <= 32'd0;
        end else begin
            if (write) begin
                case (address)

                    /* CTRL
                     * bit0 = INIT
                     * bit1 = FLUSH
                     */
                    3'd0: begin
                        if (writedata[0]) begin
                            code_reg      <= 32'd0;
                            lcode         <= 32'd0;
                            bitindex      <= 6'd0;
                            bytecount_reg <= 32'd0;
                            out_count     <= 4'd0;
                            out_index     <= 4'd0;
                        end else if (writedata[1]) begin
                            outn = 0;

                            if (bitindex != 0) begin
                                tmp_lcode = lcode << (32 - bitindex);
                                count = (bitindex + 7) >> 3;

                                if (count > 0) begin
                                    byteval = tmp_lcode[31:24];
                                    outbuf[outn] = byteval;
                                    outn = outn + 1;
                                    if (byteval == 8'hFF) begin
                                        outbuf[outn] = 8'h00;
                                        outn = outn + 1;
                                    end
                                end

                                if (count > 1) begin
                                    byteval = tmp_lcode[23:16];
                                    outbuf[outn] = byteval;
                                    outn = outn + 1;
                                    if (byteval == 8'hFF) begin
                                        outbuf[outn] = 8'h00;
                                        outn = outn + 1;
                                    end
                                end

                                if (count > 2) begin
                                    byteval = tmp_lcode[15:8];
                                    outbuf[outn] = byteval;
                                    outn = outn + 1;
                                    if (byteval == 8'hFF) begin
                                        outbuf[outn] = 8'h00;
                                        outn = outn + 1;
                                    end
                                end

                                if (count > 3) begin
                                    byteval = tmp_lcode[7:0];
                                    outbuf[outn] = byteval;
                                    outn = outn + 1;
                                    if (byteval == 8'hFF) begin
                                        outbuf[outn] = 8'h00;
                                        outn = outn + 1;
                                    end
                                end
                            end

                            lcode         <= 32'd0;
                            bitindex      <= 6'd0;
                            out_count     <= outn[3:0];
                            out_index     <= 4'd0;
                            bytecount_reg <= bytecount_reg + outn;
                        end
                    end

                    /* CODE */
                    3'd1: begin
                        code_reg <= writedata;
                    end

                    /* NBITS: perform original software PUTBITS behavior */
                    3'd2: begin
                        nbits_local = writedata[5:0];
                        outn = 0;

                        if (nbits_local != 0) begin
                            if (nbits_local >= 6'd32)
                                mask32 = 32'hFFFFFFFF;
                            else
                                mask32 = (32'h1 << nbits_local) - 1;

                            data_masked = code_reg & mask32;
                            bits_in_next_word = bitindex + nbits_local - 32;

                            if (bits_in_next_word < 0) begin
                                lcode     <= (lcode << nbits_local) | data_masked;
                                bitindex  <= bitindex + nbits_local;
                                out_count <= 4'd0;
                                out_index <= 4'd0;
                            end else begin
                                tmp_lcode = (lcode << (32 - bitindex)) | (data_masked >> bits_in_next_word);

                                byteval = tmp_lcode[31:24];
                                outbuf[outn] = byteval;
                                outn = outn + 1;
                                if (byteval == 8'hFF) begin
                                    outbuf[outn] = 8'h00;
                                    outn = outn + 1;
                                end

                                byteval = tmp_lcode[23:16];
                                outbuf[outn] = byteval;
                                outn = outn + 1;
                                if (byteval == 8'hFF) begin
                                    outbuf[outn] = 8'h00;
                                    outn = outn + 1;
                                end

                                byteval = tmp_lcode[15:8];
                                outbuf[outn] = byteval;
                                outn = outn + 1;
                                if (byteval == 8'hFF) begin
                                    outbuf[outn] = 8'h00;
                                    outn = outn + 1;
                                end

                                byteval = tmp_lcode[7:0];
                                outbuf[outn] = byteval;
                                outn = outn + 1;
                                if (byteval == 8'hFF) begin
                                    outbuf[outn] = 8'h00;
                                    outn = outn + 1;
                                end

                                lcode         <= data_masked;
                                bitindex      <= bits_in_next_word[5:0];
                                out_count     <= outn[3:0];
                                out_index     <= 4'd0;
                                bytecount_reg <= bytecount_reg + outn;
                            end
                        end else begin
                            out_count <= 4'd0;
                            out_index <= 4'd0;
                        end
                    end

                    default: begin
                    end
                endcase
            end

            if (read) begin
                case (address)

                    /* STATUS
                     * bits[7:0] = queued byte count available
                     * bit8 = full (unused here = 0)
                     * bit9 = empty
                     */
                    3'd3: begin
                        readdata <= {22'd0, ((out_count - out_index) == 0), 1'b0, 2'd0, (out_count - out_index)};
                    end

                    /* OUTBYTE: pops one byte */
                    3'd4: begin
                        if (out_index < out_count) begin
                            readdata <= {24'd0, outbuf[out_index]};
                            out_index <= out_index + 1;
                        end else begin
                            readdata <= 32'd0;
                        end
                    end

                    /* BYTECOUNT */
                    3'd5: begin
                        readdata <= bytecount_reg;
                    end

                    default: begin
                        readdata <= 32'd0;
                    end
                endcase
            end
        end
    end

endmodule